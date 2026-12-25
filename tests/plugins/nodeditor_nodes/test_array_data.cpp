#include "test_array_data.h"

#include "NodeDataTypes/ArrayData.h"
#include "NodeDataTypes/TextData.h"
#include "NodeDataTypes/VideoFrameData.h"

#include <memory>
#include <type_traits>

using QtNodes::NodeData;
using QtNodes::NodeDataType;

void TestArrayData::typeIdIsElementTyped()
{
    const NodeDataType element = VideoFrameData().type();
    const NodeDataType arrayType = ArrayData::typeFor(element);

    QCOMPARE(arrayType.id, QStringLiteral("array:video-frame"));
    QCOMPARE(arrayType.name, QStringLiteral("Array<Video Frame>"));

    // Different element types give different container types: an
    // Array<video-frame> can never connect to an Array<image>.
    const NodeDataType imageArray = ArrayData::typeFor(NodeDataType{QStringLiteral("image"),
                                                                   QStringLiteral("Image")});
    QVERIFY(arrayType.id != imageArray.id);
    QCOMPARE(imageArray.id, QStringLiteral("array:image"));
}

void TestArrayData::emptyTypedContainerCarriesItsType()
{
    const NodeDataType element = VideoFrameData().type();
    const ArrayData container(element);

    QCOMPARE(container.count(), 0);
    QVERIFY(container.isEmpty());
    QCOMPARE(container.type().id, QStringLiteral("array:video-frame"));
    QCOMPARE(container.elementType().id, element.id);
    QCOMPARE(container.elementType().name, element.name);
}

void TestArrayData::wrapProducesOneElementContainer()
{
    auto text = std::make_shared<TextData>(QStringLiteral("hello"));
    auto wrapped = ArrayData::wrap(text, 42);

    QVERIFY(wrapped);
    QCOMPARE(wrapped->type().id, QStringLiteral("array:text"));
    QCOMPARE(wrapped->elementType().id, QStringLiteral("text"));
    QCOMPARE(wrapped->count(), 1);

    const auto &item = wrapped->items().first();
    QCOMPARE(item.data.get(), static_cast<NodeData *>(text.get()));
    QCOMPARE(item.timestampMs, qint64(42));
}

void TestArrayData::itemsPreserveOrderAndTimestamps()
{
    auto first = std::make_shared<TextData>(QStringLiteral("one"));
    auto second = std::make_shared<TextData>(QStringLiteral("two"));
    QVector<ArrayData::Item> items;
    items.push_back(ArrayData::Item{first, 100});
    items.push_back(ArrayData::Item{second, 200});

    const ArrayData container(TextData().type(), items);

    QCOMPARE(container.count(), 2);
    QCOMPARE(container.firstTimestampMs(), qint64(100));
    QCOMPARE(container.lastTimestampMs(), qint64(200));
    QCOMPARE(std::dynamic_pointer_cast<TextData>(container.items().at(0).data)->text(),
             QStringLiteral("one"));
    QCOMPARE(std::dynamic_pointer_cast<TextData>(container.items().at(1).data)->text(),
             QStringLiteral("two"));
}

void TestArrayData::nullWrapReturnsNull()
{
    QVERIFY(!ArrayData::wrap(nullptr));
}

void TestArrayData::helpersRecognizeArrayTypes()
{
    const NodeDataType arrayType{QStringLiteral("array:video-frame"),
                                 QStringLiteral("Array<Video Frame>")};
    const NodeDataType scalarType{QStringLiteral("video-frame"),
                                  QStringLiteral("Video Frame")};

    QVERIFY(ArrayData::isArrayType(arrayType));
    QVERIFY(ArrayData::isArrayTypeId(arrayType.id));
    QVERIFY(!ArrayData::isArrayType(scalarType));
    QVERIFY(!ArrayData::isArrayTypeId(scalarType.id));

    QCOMPARE(ArrayData::elementTypeIdFromArrayTypeId(arrayType.id),
             QStringLiteral("video-frame"));
    QVERIFY(ArrayData::elementTypeIdFromArrayTypeId(scalarType.id).isEmpty());
}

void TestArrayData::containerIsNotCopyable()
{
    static_assert(!std::is_copy_constructible<ArrayData>::value,
                  "ArrayData must not be copied by value");
    static_assert(!std::is_copy_assignable<ArrayData>::value,
                  "ArrayData must not be copied by value");
    QVERIFY(true);
}
