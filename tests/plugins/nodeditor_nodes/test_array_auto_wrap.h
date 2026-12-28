#ifndef TESTARRAYAUTOWRAP_H
#define TESTARRAYAUTOWRAP_H

#include "NodeDataTypes/ArrayData.h"
#include "NodeDataTypes/VideoFrameData.h"
#include "capabilities/IConnectionFilter.h"

#include <QtNodes/NodeDelegateModel>
#include <QtTest>

#include <memory>

/// A source that publishes whatever VideoFrameData it is handed on port 0.
/// Lives in this header so AUTOMOC sees the Q_OBJECT.
class TestScalarSourceModel : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    TestScalarSourceModel() = default;

    QString name() const override { return QStringLiteral("TestScalarSource"); }
    QString caption() const override { return name(); }

    unsigned int nPorts(QtNodes::PortType portType) const override
    {
        return portType == QtNodes::PortType::Out ? 1u : 0u;
    }

    QtNodes::NodeDataType dataType(QtNodes::PortType, QtNodes::PortIndex) const override
    {
        return VideoFrameData().type();
    }

    std::shared_ptr<QtNodes::NodeData> outData(QtNodes::PortIndex) override { return m_last; }

    void setInData(std::shared_ptr<QtNodes::NodeData>, QtNodes::PortIndex) override {}

    QWidget *embeddedWidget() override { return nullptr; }

    void publish(std::shared_ptr<QtNodes::NodeData> data)
    {
        m_last = std::move(data);
        Q_EMIT dataUpdated(0);
    }

private:
    std::shared_ptr<QtNodes::NodeData> m_last;
};

/// A source with a configurable output type (used to prove the reverse
/// Array<T> -> T direction is rejected).
class TestTypedSourceModel : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    explicit TestTypedSourceModel(QtNodes::NodeDataType outType = ArrayData::typeFor(
                                      VideoFrameData().type()))
        : m_outType(std::move(outType))
    {}

    QString name() const override { return QStringLiteral("TestTypedSource"); }
    QString caption() const override { return name(); }

    unsigned int nPorts(QtNodes::PortType portType) const override
    {
        return portType == QtNodes::PortType::Out ? 1u : 0u;
    }

    QtNodes::NodeDataType dataType(QtNodes::PortType, QtNodes::PortIndex) const override
    {
        return m_outType;
    }

    std::shared_ptr<QtNodes::NodeData> outData(QtNodes::PortIndex) override { return m_last; }

    void setInData(std::shared_ptr<QtNodes::NodeData>, QtNodes::PortIndex) override {}

    QWidget *embeddedWidget() override { return nullptr; }

    void publish(std::shared_ptr<QtNodes::NodeData> data)
    {
        m_last = std::move(data);
        Q_EMIT dataUpdated(0);
    }

private:
    QtNodes::NodeDataType m_outType;
    std::shared_ptr<QtNodes::NodeData> m_last;
};

/// A consumer with a configurable input type that records what it was handed.
class TestRecordingInputModel : public QtNodes::NodeDelegateModel,
                                 public Daqster::IConnectionFilter
{
    Q_OBJECT

public:
    explicit TestRecordingInputModel(QtNodes::NodeDataType inType = ArrayData::typeFor(
                                         VideoFrameData().type()))
        : m_inType(std::move(inType))
    {}

    QString name() const override { return QStringLiteral("TestRecordingInput"); }
    QString caption() const override { return name(); }

    unsigned int nPorts(QtNodes::PortType portType) const override
    {
        return portType == QtNodes::PortType::In ? 1u : 0u;
    }

    QtNodes::NodeDataType dataType(QtNodes::PortType, QtNodes::PortIndex) const override
    {
        return m_inType;
    }

    std::shared_ptr<QtNodes::NodeData> outData(QtNodes::PortIndex) override { return nullptr; }

    void setInData(std::shared_ptr<QtNodes::NodeData> data, QtNodes::PortIndex) override
    {
        if (!data)
            return; // addConnection() pushes the current (null) out value first
        ++m_received;
        m_last = std::move(data);
    }

    QWidget *embeddedWidget() override { return nullptr; }

    int receivedCount() const { return m_received; }
    const std::shared_ptr<QtNodes::NodeData> &lastData() const { return m_last; }

    bool portConnectionPossible(QtNodes::PortType, QtNodes::PortIndex) const override
    {
        return m_acceptConnections;
    }

    void setAcceptConnections(bool accept) { m_acceptConnections = accept; }

private:
    QtNodes::NodeDataType m_inType;
    int m_received = 0;
    bool m_acceptConnections = true;
    std::shared_ptr<QtNodes::NodeData> m_last;
};

/**
 * @brief Graph-level tests for the scalar T -> Array<T>(1) auto-wrap
 * (REQ-SW-PL-112).
 */
class TestArrayAutoWrap : public QObject
{
    Q_OBJECT

private slots:
    void scalarToArrayConnectionAllowed();
    void scalarToArrayWrapsOnDelivery();
    void addConnectionWrapsExistingData();
    void arrayToScalarConnectionRejected();
    void scalarToScalarStillWorks();
    void arrayToArrayConnectionAllowed();
    void connectionFilterRejectsPort();
};

#endif // TESTARRAYAUTOWRAP_H
