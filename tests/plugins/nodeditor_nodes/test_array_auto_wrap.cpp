#include "test_array_auto_wrap.h"

#include "Scene/ArrayGraphModel.h"

#include <QtNodes/NodeDelegateModelRegistry>

#include <QImage>
#include <QVideoFrame>

#include <memory>

using Daqster::ArrayGraphModel;
using QtNodes::ConnectionId;
using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::PortIndex;
using QtNodes::PortType;

namespace {

std::shared_ptr<VideoFrameData> makeFrame(int tint = 0)
{
    QImage img(32, 24, QImage::Format_RGB32);
    img.fill(QColor(tint % 256, (tint * 5) % 256, (tint * 11) % 256));
    QVideoFrame frame(img);
    if (!frame.isValid())
        return nullptr;
    return std::make_shared<VideoFrameData>(frame);
}

/// Registry + graph keeping the model instances reachable (the graph owns them
/// as unique_ptr and exposes no accessor). Mirrors the FanOutGraph helper.
struct WrapGraph
{
    WrapGraph()
        : registry(std::make_shared<NodeDelegateModelRegistry>())
    {
        registry->registerModel(
            [this] {
                auto model = std::make_unique<TestScalarSourceModel>();
                m_scalarSources.append(model.get());
                return model;
            },
            QStringLiteral("Test"));

        registry->registerModel(
            [this] {
                auto model = std::make_unique<TestTypedSourceModel>(m_typedSourceType);
                m_typedSources.append(model.get());
                return model;
            },
            QStringLiteral("Test"));

        registry->registerModel(
            [this] {
                auto model = std::make_unique<TestRecordingInputModel>(m_inputType);
                m_inputs.append(model.get());
                return model;
            },
            QStringLiteral("Test"));

        // registerModel probes the creator once to learn the model name; that
        // probe instance is destroyed immediately.
        m_scalarSources.clear();
        m_typedSources.clear();
        m_inputs.clear();

        graph = std::make_unique<ArrayGraphModel>(registry);
    }

    void setInputType(const NodeDataType &type) { m_inputType = type; }
    void setTypedSourceType(const NodeDataType &type) { m_typedSourceType = type; }

    NodeId addScalarSource()
    {
        const NodeId id = graph->addNode(QStringLiteral("TestScalarSource"));
        scalarSource = m_scalarSources.isEmpty() ? nullptr : m_scalarSources.last();
        return id;
    }

    NodeId addTypedSource()
    {
        const NodeId id = graph->addNode(QStringLiteral("TestTypedSource"));
        typedSource = m_typedSources.isEmpty() ? nullptr : m_typedSources.last();
        return id;
    }

    NodeId addInput()
    {
        const NodeId id = graph->addNode(QStringLiteral("TestRecordingInput"));
        input = m_inputs.isEmpty() ? nullptr : m_inputs.last();
        return id;
    }

    static ConnectionId link(NodeId outNode, PortIndex outPort, NodeId inNode, PortIndex inPort)
    {
        return ConnectionId{outNode, outPort, inNode, inPort};
    }

    std::shared_ptr<NodeDelegateModelRegistry> registry;
    std::unique_ptr<ArrayGraphModel> graph;
    NodeDataType m_inputType = ArrayData::typeFor(VideoFrameData().type());
    NodeDataType m_typedSourceType = ArrayData::typeFor(VideoFrameData().type());
    TestScalarSourceModel *scalarSource = nullptr;
    TestTypedSourceModel *typedSource = nullptr;
    TestRecordingInputModel *input = nullptr;

private:
    QList<TestScalarSourceModel *> m_scalarSources;
    QList<TestTypedSourceModel *> m_typedSources;
    QList<TestRecordingInputModel *> m_inputs;
};

} // namespace

void TestArrayAutoWrap::scalarToArrayConnectionAllowed()
{
    WrapGraph g;
    const NodeId source = g.addScalarSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.scalarSource);
    QVERIFY(g.input);

    QVERIFY(g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)));
}

void TestArrayAutoWrap::scalarToArrayWrapsOnDelivery()
{
    WrapGraph g;
    const NodeId source = g.addScalarSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.scalarSource);
    QVERIFY(g.input);

    g.graph->addConnection(WrapGraph::link(source, 0, sink, 0));

    const auto frame = makeFrame(1);
    QVERIFY(frame);
    g.scalarSource->publish(frame);

    QCOMPARE(g.input->receivedCount(), 1);
    auto wrapped = std::dynamic_pointer_cast<ArrayData>(g.input->lastData());
    QVERIFY2(wrapped, "the Array<T> input must receive an ArrayData, not the raw scalar");
    QCOMPARE(wrapped->count(), 1);
    QCOMPARE(wrapped->type().id, QStringLiteral("array:video-frame"));
    QCOMPARE(wrapped->elementType().id, QStringLiteral("video-frame"));
    QCOMPARE(wrapped->items().first().data.get(), static_cast<NodeData *>(frame.get()));
    QVERIFY(wrapped->items().first().timestampMs >= 0);
}

void TestArrayAutoWrap::addConnectionWrapsExistingData()
{
    WrapGraph g;
    const NodeId source = g.addScalarSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.scalarSource);
    QVERIFY(g.input);

    const auto frame = makeFrame(2);
    QVERIFY(frame);
    g.scalarSource->publish(frame); // data already present before connecting

    g.graph->addConnection(WrapGraph::link(source, 0, sink, 0));

    QCOMPARE(g.input->receivedCount(), 1);
    auto wrapped = std::dynamic_pointer_cast<ArrayData>(g.input->lastData());
    QVERIFY(wrapped);
    QCOMPARE(wrapped->count(), 1);
    QCOMPARE(wrapped->items().first().data.get(), static_cast<NodeData *>(frame.get()));
}

void TestArrayAutoWrap::arrayToScalarConnectionRejected()
{
    WrapGraph g;
    // Source emits Array<video-frame>; the sink wants a scalar video-frame.
    g.setTypedSourceType(ArrayData::typeFor(VideoFrameData().type()));
    g.setInputType(VideoFrameData().type());

    const NodeId source = g.addTypedSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.typedSource);
    QVERIFY(g.input);

    QVERIFY2(!g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)),
             "Array<T> -> T must stay forbidden");
}

void TestArrayAutoWrap::scalarToScalarStillWorks()
{
    WrapGraph g;
    g.setInputType(VideoFrameData().type());
    const NodeId source = g.addScalarSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.scalarSource);
    QVERIFY(g.input);

    QVERIFY(g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)));
    g.graph->addConnection(WrapGraph::link(source, 0, sink, 0));

    const auto frame = makeFrame(3);
    QVERIFY(frame);
    g.scalarSource->publish(frame);

    QCOMPARE(g.input->receivedCount(), 1);
    QVERIFY2(!std::dynamic_pointer_cast<ArrayData>(g.input->lastData()),
             "a scalar-to-scalar edge must not be wrapped");
    QCOMPARE(g.input->lastData().get(), static_cast<NodeData *>(frame.get()));
}

void TestArrayAutoWrap::arrayToArrayConnectionAllowed()
{
    WrapGraph g;
    g.setTypedSourceType(ArrayData::typeFor(VideoFrameData().type()));
    g.setInputType(ArrayData::typeFor(VideoFrameData().type()));

    const NodeId source = g.addTypedSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.typedSource);
    QVERIFY(g.input);

    QVERIFY(g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)));
    g.graph->addConnection(WrapGraph::link(source, 0, sink, 0));

    auto array = ArrayData::wrap(makeFrame(4), 7);
    QVERIFY(array);
    g.typedSource->publish(array);

    QCOMPARE(g.input->receivedCount(), 1);
    QCOMPARE(g.input->lastData().get(), static_cast<NodeData *>(array.get()));
}

void TestArrayAutoWrap::connectionFilterRejectsPort()
{
    WrapGraph g;
    const NodeId source = g.addTypedSource();
    const NodeId sink = g.addInput();
    QVERIFY(g.typedSource);
    QVERIFY(g.input);

    g.input->setAcceptConnections(false);
    QVERIFY2(!g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)),
             "IConnectionFilter must refuse the edge before it is added");

    g.input->setAcceptConnections(true);
    QVERIFY(g.graph->connectionPossible(WrapGraph::link(source, 0, sink, 0)));
}
