#pragma once

#include <QtNodes/Definitions>

namespace Daqster {

/// Optional per-node contract: the node refuses a connection to a port before
/// the graph adds the edge (e.g. a port that is inactive for the selected
/// model/descriptor). Implemented by a `NodeDelegateModel`; discovered with
/// `dynamic_cast` on the model instance. Generic mechanism — knows nothing
/// about models or AI.
class IConnectionFilter
{
public:
    virtual ~IConnectionFilter() = default;
    virtual bool portConnectionPossible(QtNodes::PortType portType,
                                         QtNodes::PortIndex portIndex) const = 0;
};

} // namespace Daqster
