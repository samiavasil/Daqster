#include "test_array_collector_node.h"

#include "NodeDataTypes/ArrayData.h"
#include "NodeDataTypes/TextData.h"
#include "NodeDataTypes/VideoFrameData.h"
#include "Processing/Generic/ArrayCollectorNode.h"

#include <QImage>
#include <QJsonObject>
#include <QSignalSpy>
#include <QVideoFrame>

#include <memory>

using QtNodes::NodeData;
using QtNodes::NodeDataType;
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

/// Explicitly configures a video-frame collector for tests that feed frames.
/// A freshly constructed ArrayCollectorNode is untyped and latches on the
/// first arriving element (elementTypeLatchesOnFirstElement).
void configureVideoCollector(ArrayCollectorNode &node)
{
    const NodeDataType type = VideoFrameData().type();
    node.onElementTypeChanged(type.id, type.name);
}

std::shared_ptr<ArrayData> lastArray(ArrayCollectorNode &node)
{
    return std::dynamic_pointer_cast<ArrayData>(node.outData(0));
}

std::shared_ptr<TextData> text(const QString &value)
{
    return std::make_shared<TextData>(value);
}

} // namespace

// ── Contract with the graph model ────────────────────────────────────────────

void TestArrayCollectorNode::portsAndDataTypes()
{
    ArrayCollectorNode node;
    QCOMPARE(node.nPorts(PortType::In), 1u);
    QCOMPARE(node.nPorts(PortType::Out), 1u);
    QCOMPARE(node.nPorts(PortType::None), 0u);

    // Untyped before the latch: empty in-port id accepts the first scalar,
    // and the out-port becomes Array<T> once the type is latched.
    QVERIFY(node.elementTypeId().isEmpty());
    QVERIFY(node.dataType(PortType::In, 0).id.isEmpty());
    QVERIFY(node.dataType(PortType::Out, 0).id.isEmpty());

    node.onElementTypeChanged(QStringLiteral("video-frame"),
                              QStringLiteral("Video Frame"));
    QCOMPARE(node.dataType(PortType::In, 0).id, QStringLiteral("video-frame"));
    QCOMPARE(node.dataType(PortType::Out, 0).id, QStringLiteral("array:video-frame"));
    QCOMPARE(node.dataType(PortType::Out, 0).name, QStringLiteral("Array<Video Frame>"));
}

void TestArrayCollectorNode::defaults()
{
    ArrayCollectorNode node;
    QCOMPARE(node.mode(), ArrayCollectorNode::Mode::Sliding);
    QCOMPARE(node.arraySize(), 4);
    QCOMPARE(node.intervalMs(), 1000);
    QVERIFY(node.elementTypeId().isEmpty());
    QCOMPARE(node.collectedCount(), 0);
    QCOMPARE(node.emittedCount(), 0);
    QCOMPARE(node.droppedCount(), 0);
}

void TestArrayCollectorNode::elementTypeLatchesOnFirstElement()
{
    ArrayCollectorNode node;
    node.onSizeChanged(2);

    QSignalSpy requested(&node, &QtNodes::NodeDelegateModel::requestNodeUpdate);
    QSignalSpy params(&node, &ArrayCollectorNode::paramsChanged);

    node.setInData(text(QStringLiteral("first")), 0);

    QCOMPARE(requested.count(), 1);
    QCOMPARE(params.count(), 1);
    QCOMPARE(node.elementTypeId(), QStringLiteral("text"));
    QCOMPARE(node.elementTypeName(), QStringLiteral("Text"));
    QCOMPARE(node.dataType(PortType::In, 0).id, QStringLiteral("text"));
    QCOMPARE(node.dataType(PortType::Out, 0).id, QStringLiteral("array:text"));
    QCOMPARE(node.dataType(PortType::Out, 0).name, QStringLiteral("Array<Text>"));

    node.setInData(text(QStringLiteral("second")), 0);
    auto array = lastArray(node);
    QVERIFY(array);
    QCOMPARE(array->type().id, QStringLiteral("array:text"));
    QCOMPARE(array->elementTypeId(), QStringLiteral("text"));
    QCOMPARE(array->maxItems(), 2);
    QCOMPARE(array->count(), 2);
}

void TestArrayCollectorNode::embeddedWidgetIsNull()
{
    ArrayCollectorNode node;
    QCOMPARE(node.embeddedWidget(), nullptr);
}

void TestArrayCollectorNode::nameAndCaption()
{
    ArrayCollectorNode node;
    QCOMPARE(node.name(), QStringLiteral("ArrayCollector"));
    QCOMPARE(node.caption(), QStringLiteral("Array Collector"));
}

// ── Overflow policies ────────────────────────────────────────────────────────

void TestArrayCollectorNode::slidingModePublishesWhenFullThenEveryElement()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(3);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));

    QSignalSpy updated(&node, &QtNodes::NodeDelegateModel::dataUpdated);
    for (int i = 0; i < 2; ++i) {
        node.setInData(makeFrame(i), 0);
        QCOMPARE(updated.count(), 0); // partial buffer is not published
        QVERIFY(!node.outData(0));
    }

    node.setInData(makeFrame(2), 0);
    QCOMPARE(updated.count(), 1);
    auto window = lastArray(node);
    QVERIFY(window);
    QCOMPARE(window->count(), 3);
    QCOMPARE(window->maxItems(), 3);

    // After the buffer fills it keeps sliding and publishes on every element.
    node.setInData(makeFrame(3), 0);
    QCOMPARE(updated.count(), 2);
    window = lastArray(node);
    QCOMPARE(window->count(), 3);
    QCOMPARE(node.droppedCount(), 1);
}

void TestArrayCollectorNode::slidingBufferNeverGrowsBeyondSize()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(4);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));

    for (int i = 0; i < 10; ++i) {
        node.setInData(makeFrame(i), 0);
        QVERIFY(node.bufferedCount() <= 4);
    }

    QCOMPARE(node.bufferedCount(), 4);
    QCOMPARE(node.collectedCount(), 10);
    QCOMPARE(node.droppedCount(), 6);
    // Published from the 4th element onward: elements 4..10 -> 7 blocks.
    QCOMPARE(node.emittedCount(), 7);
    QCOMPARE(lastArray(node)->count(), 4);
}

void TestArrayCollectorNode::chunkModeEmitsThenClears()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(2);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Chunk));

    QSignalSpy updated(&node, &QtNodes::NodeDelegateModel::dataUpdated);

    node.setInData(makeFrame(0), 0);
    QCOMPARE(updated.count(), 0);
    QCOMPARE(node.bufferedCount(), 1);

    node.setInData(makeFrame(1), 0);
    QCOMPARE(updated.count(), 1);
    QCOMPARE(lastArray(node)->count(), 2);
    QCOMPARE(node.bufferedCount(), 0); // chunk cleared after publishing

    node.setInData(makeFrame(2), 0);
    QCOMPARE(updated.count(), 1); // new chunk is partial again
    QCOMPARE(node.bufferedCount(), 1);

    node.setInData(makeFrame(3), 0);
    QCOMPARE(updated.count(), 2);
    QCOMPARE(lastArray(node)->count(), 2);
    QCOMPARE(node.emittedCount(), 2);
    QCOMPARE(node.droppedCount(), 0);
}

void TestArrayCollectorNode::intervalModeEmitsAtMostOncePerInterval()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(4);
    node.onIntervalMsChanged(10000); // long interval: nothing else can pass
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Interval));

    QSignalSpy updated(&node, &QtNodes::NodeDelegateModel::dataUpdated);
    for (int i = 0; i < 6; ++i)
        node.setInData(makeFrame(i), 0);

    // The first element publishes immediately; the rest land inside the
    // interval. The buffer still slides and stays bounded.
    QCOMPARE(updated.count(), 1);
    QCOMPARE(lastArray(node)->count(), 1);
    QCOMPARE(node.collectedCount(), 6);
    QCOMPARE(node.bufferedCount(), 4);
    QCOMPARE(node.droppedCount(), 2);
}

// ── Zero-copy / counters ─────────────────────────────────────────────────────

void TestArrayCollectorNode::itemsShareTheInputSharedPointers()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(2);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));

    const auto first = makeFrame(0);
    const auto second = makeFrame(1);
    const auto third = makeFrame(2);
    node.setInData(first, 0);
    node.setInData(second, 0);
    node.setInData(third, 0);

    auto window = lastArray(node);
    QVERIFY(window);
    QCOMPARE(window->count(), 2);
    QCOMPARE(window->items().at(0).data.get(), static_cast<NodeData *>(second.get()));
    QCOMPARE(window->items().at(1).data.get(), static_cast<NodeData *>(third.get()));
}

void TestArrayCollectorNode::countersExposeCollectedEmittedDropped()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(3);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));

    for (int i = 0; i < 5; ++i)
        node.setInData(makeFrame(i), 0);

    QCOMPARE(node.collectedCount(), 5);
    QCOMPARE(node.emittedCount(), 3); // elements 3, 4, 5
    QCOMPARE(node.droppedCount(), 2);
}

// ── Input validation ─────────────────────────────────────────────────────────

void TestArrayCollectorNode::nullInputClearsBufferAndInvalidates()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(4);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));
    node.setInData(makeFrame(0), 0);
    node.setInData(makeFrame(1), 0);

    QSignalSpy invalidated(&node, &QtNodes::NodeDelegateModel::dataInvalidated);
    node.setInData(nullptr, 0);

    QCOMPARE(invalidated.count(), 1);
    QCOMPARE(node.bufferedCount(), 0);
    QVERIFY(!node.outData(0));
}

void TestArrayCollectorNode::wrongElementTypeClearsBufferAndInvalidates()
{
    ArrayCollectorNode node;
    configureVideoCollector(node); // explicitly video-frame
    node.setInData(makeFrame(0), 0);

    QSignalSpy invalidated(&node, &QtNodes::NodeDelegateModel::dataInvalidated);
    node.setInData(text(QStringLiteral("not a frame")), 0);

    QCOMPARE(invalidated.count(), 1);
    QCOMPARE(node.bufferedCount(), 0);
    QVERIFY(!node.outData(0));
}

// ── Configuration ────────────────────────────────────────────────────────────

void TestArrayCollectorNode::elementTypeCanBeChanged()
{
    ArrayCollectorNode node;
    node.onElementTypeChanged(QStringLiteral("text"), QStringLiteral("Text"));
    node.onSizeChanged(2);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));

    QCOMPARE(node.dataType(PortType::In, 0).id, QStringLiteral("text"));
    QCOMPARE(node.dataType(PortType::Out, 0).id, QStringLiteral("array:text"));
    QCOMPARE(node.dataType(PortType::Out, 0).name, QStringLiteral("Array<Text>"));

    node.setInData(text(QStringLiteral("a")), 0);
    node.setInData(text(QStringLiteral("b")), 0);

    auto array = lastArray(node);
    QVERIFY(array);
    QCOMPARE(array->count(), 2);
    QCOMPARE(array->elementType().id, QStringLiteral("text"));
    QCOMPARE(std::dynamic_pointer_cast<TextData>(array->items().at(0).data)->text(),
             QStringLiteral("a"));
}

void TestArrayCollectorNode::sizeChangeClampsAndTrims()
{
    ArrayCollectorNode node;
    configureVideoCollector(node);
    node.onSizeChanged(0);
    QCOMPARE(node.arraySize(), 1);
    node.onSizeChanged(1000);
    QCOMPARE(node.arraySize(), 64);

    node.onSizeChanged(3);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Sliding));
    for (int i = 0; i < 3; ++i)
        node.setInData(makeFrame(i), 0);
    QCOMPARE(node.bufferedCount(), 3);

    node.onSizeChanged(2);
    QCOMPARE(node.bufferedCount(), 2);
    QCOMPARE(node.droppedCount(), 1);
}

void TestArrayCollectorNode::saveLoadRoundTrip()
{
    ArrayCollectorNode node;
    node.onElementTypeChanged(QStringLiteral("image"), QStringLiteral("Image"));
    node.onSizeChanged(5);
    node.onIntervalMsChanged(250);
    node.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Chunk));

    const QJsonObject saved = node.save();
    QCOMPARE(saved.value(QStringLiteral("elementTypeId")).toString(), QStringLiteral("image"));
    QCOMPARE(saved.value(QStringLiteral("size")).toInt(), 5);
    QCOMPARE(saved.value(QStringLiteral("intervalMs")).toInt(), 250);
    QCOMPARE(saved.value(QStringLiteral("mode")).toString(), QStringLiteral("chunk"));
    QVERIFY(saved.contains(QStringLiteral("model-name")));
    QCOMPARE(saved.value(QStringLiteral("model-name")).toString(),
             QStringLiteral("ArrayCollector"));

    ArrayCollectorNode restored;
    restored.load(saved);
    QCOMPARE(restored.elementTypeId(), QStringLiteral("image"));
    QCOMPARE(restored.elementTypeName(), QStringLiteral("Image"));
    QCOMPARE(restored.arraySize(), 5);
    QCOMPARE(restored.intervalMs(), 250);
    QCOMPARE(restored.mode(), ArrayCollectorNode::Mode::Chunk);
    QCOMPARE(restored.dataType(PortType::Out, 0).id, QStringLiteral("array:image"));
}

void TestArrayCollectorNode::untypedSaveKeepsLatchOnLoad()
{
    ArrayCollectorNode node;
    node.onSizeChanged(3);
    const QJsonObject saved = node.save();
    QVERIFY(saved.value(QStringLiteral("elementTypeId")).toString().isEmpty());

    ArrayCollectorNode restored;
    restored.load(saved);
    QVERIFY(restored.elementTypeId().isEmpty());
    restored.setInData(text(QStringLiteral("hello")), 0);
    QCOMPARE(restored.elementTypeId(), QStringLiteral("text"));
    QCOMPARE(restored.dataType(PortType::Out, 0).id, QStringLiteral("array:text"));
}

void TestArrayCollectorNode::paramsChangedEmittedOnLoad()
{
    ArrayCollectorNode node;
    ArrayCollectorNode source;
    source.onSizeChanged(7);
    source.onModeChanged(static_cast<int>(ArrayCollectorNode::Mode::Interval));

    QSignalSpy spy(&node, &ArrayCollectorNode::paramsChanged);
    node.load(source.save());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(node.arraySize(), 7);
}
