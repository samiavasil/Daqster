#pragma once

// REQ-SW-PL-112: scalar T -> Array<T>(1) adaptation at the graph boundary.
//
// Implemented as a Daqster subclass of QtNodes::DataFlowGraphModel so the
// external `nodeeditor` submodule stays untouched. Both the headless engine
// (NodeRunner) and the NodeEditor IDE use this model (the IDE's ChatGraphModel
// derives from it), so connection checks and data delivery share ONE rule.

#include "NodeDataTypes/ArrayData.h"
#include "capabilities/IConnectionFilter.h"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/Definitions>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>

#include <QVariant>

#include <memory>
#include <stack>

namespace Daqster {

/**
 * @brief Graph model adding the explicit scalar -> Array<T>(1) adaptation.
 *
 * `T -> Array<T>` is allowed when the input port is `array:<T>`; the reverse
 * (`Array<T> -> T`) is never allowed. Exact `T -> T` and `Array<T> -> Array<T>`
 * keep the base behaviour. An untyped input port (empty type id) accepts a
 * scalar producer and lets the target node latch its type on the first element
 * (REQ-SW-PL-112 AC4).
 *
 * The adaptation happens in setPortData(), which is the single funnel for
 * addConnection(), onOutPortDataUpdated() and loadNode(), so both newly
 * connected edges and subsequent data updates wrap the payload with no copy
 * of the underlying shared_ptr.
 */
class ArrayGraphModel : public QtNodes::DataFlowGraphModel
{
public:
    using QtNodes::DataFlowGraphModel::DataFlowGraphModel;

    bool connectionPossible(QtNodes::ConnectionId const connectionId) const override
    {
        bool possible = QtNodes::DataFlowGraphModel::connectionPossible(connectionId);
        if (!possible) {
            const auto outType = portData(connectionId.outNodeId,
                                          QtNodes::PortType::Out,
                                          connectionId.outPortIndex,
                                          QtNodes::PortRole::DataType)
                                     .value<QtNodes::NodeDataType>();
            const auto inType = portData(connectionId.inNodeId,
                                         QtNodes::PortType::In,
                                         connectionId.inPortIndex,
                                         QtNodes::PortRole::DataType)
                                    .value<QtNodes::NodeDataType>();
            possible = autoWrapApplies(outType, inType)
                       && baseLayoutChecks(connectionId);
        }
        if (!possible)
            return false;

        // A node may refuse a port (e.g. inactive for the selected descriptor)
        // before the edge exists; both endpoints are asked.
        return portFilterAllows(connectionId.outNodeId, QtNodes::PortType::Out,
                                connectionId.outPortIndex)
               && portFilterAllows(connectionId.inNodeId, QtNodes::PortType::In,
                                   connectionId.inPortIndex);
    }

    bool setPortData(QtNodes::NodeId nodeId,
                     QtNodes::PortType portType,
                     QtNodes::PortIndex portIndex,
                     QVariant const &value,
                     QtNodes::PortRole role = QtNodes::PortRole::Data) override
    {
        QVariant adapted = value;
        if (portType == QtNodes::PortType::In && role == QtNodes::PortRole::Data
            && value.isValid()) {
            auto data = value.value<std::shared_ptr<QtNodes::NodeData>>();
            if (data) {
                const auto inType = portData(nodeId,
                                             QtNodes::PortType::In,
                                             portIndex,
                                             QtNodes::PortRole::DataType)
                                        .value<QtNodes::NodeDataType>();
                if (autoWrapApplies(data->type(), inType))
                    adapted = QVariant::fromValue(
                        std::shared_ptr<QtNodes::NodeData>(ArrayData::wrap(data)));
            }
        }
        return QtNodes::DataFlowGraphModel::setPortData(nodeId, portType, portIndex, adapted, role);
    }

    /// True for the one implicit adaptation: scalar T -> Array<T>, or an
    /// untyped input port (latch) receiving a scalar.
    static bool autoWrapApplies(const QtNodes::NodeDataType &outType,
                                const QtNodes::NodeDataType &inType)
    {
        if (outType.id.isEmpty() || ArrayData::isArrayTypeId(outType.id))
            return false;
        if (inType.id.isEmpty())
            return true; // untyped target latches its element type on delivery
        return inType.id == ArrayData::typeIdFor(outType.id);
    }

private:
    bool portFilterAllows(QtNodes::NodeId nodeId,
                          QtNodes::PortType portType,
                          QtNodes::PortIndex portIndex) const
    {
        auto *model = const_cast<ArrayGraphModel *>(this)
                          ->delegateModel<QtNodes::NodeDelegateModel>(nodeId);
        if (!model)
            return true;
        if (auto *filter = dynamic_cast<Daqster::IConnectionFilter *>(model))
            return filter->portConnectionPossible(portType, portIndex);
        return true;
    }

    /// Same port-vacancy, bounds and loop checks as
    /// DataFlowGraphModel::connectionPossible(), using only the public API.
    bool baseLayoutChecks(QtNodes::ConnectionId const connectionId) const
    {
        auto getNodeId = [&](QtNodes::PortType const portType) {
            return portType == QtNodes::PortType::Out ? connectionId.outNodeId
                                                      : connectionId.inNodeId;
        };
        auto getPortIndex = [&](QtNodes::PortType const portType) {
            return portType == QtNodes::PortType::Out ? connectionId.outPortIndex
                                                      : connectionId.inPortIndex;
        };
        auto checkPortBounds = [&](QtNodes::PortType const portType) {
            const auto nodeId = getNodeId(portType);
            const auto portCountRole = (portType == QtNodes::PortType::Out)
                                           ? QtNodes::NodeRole::OutPortCount
                                           : QtNodes::NodeRole::InPortCount;
            const std::size_t portCount = nodeData(nodeId, portCountRole).toUInt();
            return getPortIndex(portType) < portCount;
        };
        auto portVacant = [&](QtNodes::PortType const portType) {
            const auto nodeId = getNodeId(portType);
            const auto portIndex = getPortIndex(portType);
            const auto connected = connections(nodeId, portType, portIndex);
            const auto policy = portData(nodeId,
                                         portType,
                                         portIndex,
                                         QtNodes::PortRole::ConnectionPolicyRole)
                                    .value<QtNodes::ConnectionPolicy>();
            return connected.empty() || (policy == QtNodes::ConnectionPolicy::Many);
        };

        if (!portVacant(QtNodes::PortType::Out) || !portVacant(QtNodes::PortType::In)
            || !checkPortBounds(QtNodes::PortType::Out)
            || !checkPortBounds(QtNodes::PortType::In))
            return false;

        std::stack<QtNodes::NodeId> filo;
        filo.push(connectionId.inNodeId);
        while (!filo.empty()) {
            const auto id = filo.top();
            filo.pop();
            if (id == connectionId.outNodeId)
                return false;
            const std::size_t nOutPorts = nodeData(id, QtNodes::NodeRole::OutPortCount).toUInt();
            for (QtNodes::PortIndex index = 0; index < nOutPorts; ++index) {
                for (auto const &cid : connections(id, QtNodes::PortType::Out, index))
                    filo.push(cid.inNodeId);
            }
        }
        return true;
    }
};

} // namespace Daqster
