#pragma once

// REQ-SW-PL-112: generic typed container (`Array<T>`).
//
// Canonical definition lives HERE, in the public Daqster framework
// (`src/plugins/common/NodeDataTypes/`), not in the external nodeeditor
// submodule: QtNodes::NodeData is a public base class, so Daqster can extend
// the NodeData type system without forking the graph library. The
// scalar -> Array<T>(1) graph rule lives in Daqster::ArrayGraphModel
// (`src/plugins/common/Scene/ArrayGraphModel.h`), which subclasses
// QtNodes::DataFlowGraphModel and is used by both NodeRunner and the IDE.

#include <QtNodes/NodeData>

#include <QtCore/QString>
#include <QtCore/QVector>
#include <QtGlobal>

#include <memory>
#include <utility>

/**
 * @brief One element of an ArrayData container (REQ-SW-PL-112 AC1).
 *
 * Holds the exact shared_ptr<NodeData> the producer published plus an optional
 * arrival timestamp (ms), so metadata like a video frame timestamp is not lost.
 */
struct ArrayItem
{
    std::shared_ptr<QtNodes::NodeData> data;
    qint64 timestampMs = 0;
};

/**
 * @brief Typed container of NodeData elements as one graph data type.
 *
 * Generalizes FrameWindowData: carries up to maxItems() elements of the SAME
 * NodeData type as a single block. Each item holds the shared_ptr the producer
 * published plus an optional arrival timestamp, so metadata like a video frame
 * timestamp is preserved. Zero-copy: only reference counts are bumped, payloads
 * are never copied.
 *
 * The container is element-type-specific at runtime: type().id is
 * "array:<elementTypeId>" (e.g. "array:video-frame"), so an Array<video-frame>
 * can never connect to an Array<image>. Copy/assignment are deleted so a
 * container is never duplicated by value.
 */
class ArrayData : public QtNodes::NodeData
{
public:
    using Item = ArrayItem;
    /// No explicit capacity limit (used by the 1-element auto-wrap).
    static constexpr int kUnlimited = -1;

    ArrayData() = default;

    /// An empty container that already knows its element type (may flow typed).
    explicit ArrayData(QtNodes::NodeDataType elementType, int maxItems = kUnlimited)
        : m_elementType(std::move(elementType))
        , m_maxItems(normalizeMaxItems(maxItems))
    {
        rebuildType();
    }

    /// A container pre-filled with items. The element type is taken from
    /// elementType (preferred) or, if its id is empty, from the first non-null
    /// item. Overflow beyond maxItems drops the oldest items (bounded).
    ArrayData(QtNodes::NodeDataType elementType,
              QVector<ArrayItem> items,
              int maxItems = kUnlimited)
        : m_elementType(std::move(elementType))
        , m_maxItems(normalizeMaxItems(maxItems))
    {
        if (m_elementType.id.isEmpty()) {
            for (const auto &it : items) {
                if (it.data) {
                    m_elementType = it.data->type();
                    break;
                }
            }
        }
        enforceLimit(items);
        m_items = std::move(items);
        rebuildType();
    }

    ArrayData(const ArrayData &) = delete;
    ArrayData &operator=(const ArrayData &) = delete;

    QtNodes::NodeDataType type() const override { return m_type; }

    /// Element type carried by this container (id may be empty when untyped).
    const QtNodes::NodeDataType &elementType() const { return m_elementType; }
    /// Deterministic element type id for graph/validation checks.
    QString elementTypeId() const { return m_elementType.id; }

    /// Items in arrival order (oldest first). Never copied.
    const QVector<ArrayItem> &items() const { return m_items; }

    bool isEmpty() const { return m_items.isEmpty(); }
    int count() const { return m_items.size(); }
    /// Maximum number of elements this block may hold (kUnlimited when unset).
    int maxItems() const { return m_maxItems; }

    qint64 firstTimestampMs() const { return m_items.isEmpty() ? -1 : m_items.first().timestampMs; }
    qint64 lastTimestampMs() const { return m_items.isEmpty() ? -1 : m_items.last().timestampMs; }

    /// Deterministic container type id for a given element type id.
    static QString typeIdFor(const QString &elementTypeId)
    {
        return QStringLiteral("array:%1").arg(elementTypeId);
    }

    /// Deterministic container NodeDataType for a given element type.
    static QtNodes::NodeDataType typeFor(const QtNodes::NodeDataType &elementType)
    {
        if (elementType.id.isEmpty())
            return {}; // untyped container: element type latches on first item
        const QString name = elementType.name.isEmpty() ? elementType.id : elementType.name;
        return {typeIdFor(elementType.id), QStringLiteral("Array<%1>").arg(name)};
    }

    /// True when @p type is a container type produced by this class.
    static bool isArrayType(const QtNodes::NodeDataType &t) { return isArrayTypeId(t.id); }
    static bool isArrayTypeId(const QString &id)
    {
        return id.startsWith(QStringLiteral("array:"));
    }

    /// Element type id carried by an array type id ("array:x" -> "x"). Empty if
    /// not an array type id.
    static QString elementTypeIdFromArrayTypeId(const QString &arrayTypeId)
    {
        const QString prefix = QStringLiteral("array:");
        if (!arrayTypeId.startsWith(prefix))
            return {};
        return arrayTypeId.mid(prefix.size());
    }

    /// Build a 1-element container wrapping @p data (auto-wrap). The element
    /// type is taken from the data; returns nullptr for a null data.
    static std::shared_ptr<ArrayData> wrap(const std::shared_ptr<QtNodes::NodeData> &data,
                                           qint64 timestampMs = 0)
    {
        if (!data)
            return nullptr;
        QVector<ArrayItem> items;
        items.push_back(ArrayItem{data, timestampMs});
        return std::make_shared<ArrayData>(data->type(), std::move(items), 1);
    }

private:
    static int normalizeMaxItems(int maxItems)
    {
        return maxItems <= 0 ? kUnlimited : maxItems;
    }

    void enforceLimit(QVector<ArrayItem> &items) const
    {
        if (m_maxItems == kUnlimited)
            return;
        while (items.size() > m_maxItems)
            items.removeFirst();
    }

    void rebuildType()
    {
        if (!m_elementType.id.isEmpty())
            m_type = typeFor(m_elementType);
    }

    QtNodes::NodeDataType m_elementType;
    QtNodes::NodeDataType m_type; // "array:<element>" / "Array<...>"
    QVector<ArrayItem> m_items;
    int m_maxItems = kUnlimited;
};
