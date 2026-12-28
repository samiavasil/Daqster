#include "ArrayCollectorNode.h"

#include <algorithm>

using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::PortIndex;
using QtNodes::PortType;

namespace {
constexpr int kMinSize = 1;
constexpr int kMaxSize = 64;
constexpr int kMinIntervalMs = 1;
constexpr int kMaxIntervalMs = 60000;

QString modeToString(ArrayCollectorNode::Mode mode)
{
    switch (mode) {
    case ArrayCollectorNode::Mode::Chunk:
        return QStringLiteral("chunk");
    case ArrayCollectorNode::Mode::Interval:
        return QStringLiteral("interval");
    case ArrayCollectorNode::Mode::Sliding:
    default:
        return QStringLiteral("sliding");
    }
}

ArrayCollectorNode::Mode modeFromString(const QString &mode)
{
    if (mode == QStringLiteral("chunk"))
        return ArrayCollectorNode::Mode::Chunk;
    if (mode == QStringLiteral("interval"))
        return ArrayCollectorNode::Mode::Interval;
    return ArrayCollectorNode::Mode::Sliding;
}
} // namespace

ArrayCollectorNode::ArrayCollectorNode()
{
    // Untyped by default: the element type latches on the first arriving
    // element (or is chosen explicitly via onElementTypeChanged()/load()).
    // Hardcoding a default would make the latch unreachable and force every
    // non-video flow to configure a type.
    m_clock.start();
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

ArrayCollectorNode::~ArrayCollectorNode() = default;

QJsonObject ArrayCollectorNode::save() const
{
    QJsonObject obj = QtNodes::NodeDelegateModel::save();
    obj[QStringLiteral("elementTypeId")] = m_elementType.id;
    obj[QStringLiteral("elementTypeName")] = m_elementType.name;
    obj[QStringLiteral("size")] = m_size;
    obj[QStringLiteral("mode")] = modeToString(m_mode);
    obj[QStringLiteral("intervalMs")] = m_intervalMs;
    return obj;
}

void ArrayCollectorNode::load(QJsonObject const &p)
{
    // An explicit (non-empty) elementTypeId configures the type; an empty
    // value (or a missing key on a freshly created node) leaves the node
    // untyped so the first arriving element latches the type (AC4).
    const QJsonValue storedId = p.value(QStringLiteral("elementTypeId"));
    if (storedId.isString() && !storedId.toString().isEmpty()) {
        const QString id = storedId.toString();
        const QString name = p.value(QStringLiteral("elementTypeName")).toString();
        m_elementType.id = id;
        m_elementType.name = name.isEmpty() ? id : name;
    } else if (storedId.isString()) {
        m_elementType = NodeDataType{};
        m_items.clear();
        m_output.reset();
    }

    m_mode = modeFromString(p.value(QStringLiteral("mode")).toString());
    m_size = std::max(kMinSize,
                      std::min(kMaxSize, p.value(QStringLiteral("size")).toInt(m_size)));
    m_intervalMs = std::max(kMinIntervalMs,
                            std::min(kMaxIntervalMs,
                                     p.value(QStringLiteral("intervalMs")).toInt(m_intervalMs)));
    m_lastEmitMs = -1;

    trimToSize();
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

unsigned int ArrayCollectorNode::nPorts(PortType portType) const
{
    switch (portType) {
    case PortType::In:
    case PortType::Out:
        return 1;
    default:
        return 0;
    }
}

NodeDataType ArrayCollectorNode::dataType(PortType portType, PortIndex portIndex) const
{
    Q_UNUSED(portIndex);
    if (portType == PortType::Out)
        return ArrayData::typeFor(m_elementType);
    return m_elementType;
}

std::shared_ptr<NodeData> ArrayCollectorNode::outData(PortIndex port)
{
    Q_UNUSED(port);
    return m_output;
}

void ArrayCollectorNode::setInData(std::shared_ptr<NodeData> data, PortIndex portIndex)
{
    Q_UNUSED(portIndex);

    if (!data) {
        // Null input clears the buffer: the old block is no longer valid.
        m_items.clear();
        m_output.reset();
        m_lastEmitMs = -1;
        Q_EMIT dataInvalidated(0);
        return;
    }

    // Latch the element type when the node was created untyped (e.g. a .flow
    // loaded without elementTypeId): the first element determines both the
    // input and the Array<T> output type.
    if (m_elementType.id.isEmpty()) {
        m_elementType = data->type();
        Q_EMIT requestNodeUpdate();
        Q_EMIT paramsChanged(static_cast<int>(m_mode),
                             m_size,
                             m_intervalMs,
                             m_elementType.id,
                             m_elementType.name);
    }

    if (data->type().id != m_elementType.id) {
        // Wrong element type: clear the buffer and invalidate, same as a null
        // input (the graph normally prevents such a connection).
        m_items.clear();
        m_output.reset();
        m_lastEmitMs = -1;
        Q_EMIT dataInvalidated(0);
        return;
    }

    ++m_collected;
    m_items.append(ArrayData::Item{data, m_clock.elapsed()});

    if (m_mode == Mode::Chunk) {
        // Collect exactly N elements, publish once, then start a fresh chunk.
        // While shorter than N we keep everything (no trimming yet).
        if (m_items.size() >= m_size) {
            emitArray();
            m_items.clear();
            m_lastEmitMs = -1;
        }
        return;
    }

    // Sliding / Interval: bounded sliding window (drop-oldest).
    trimToSize();

    if (!shouldEmit())
        return; // buffer updated silently — no emit for this element

    emitArray();
}

void ArrayCollectorNode::onModeChanged(int mode)
{
    switch (mode) {
    case static_cast<int>(Mode::Chunk):
        m_mode = Mode::Chunk;
        break;
    case static_cast<int>(Mode::Interval):
        m_mode = Mode::Interval;
        break;
    case static_cast<int>(Mode::Sliding):
    default:
        m_mode = Mode::Sliding;
        break;
    }
    m_lastEmitMs = -1; // a mode change re-arms the interval gate
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

void ArrayCollectorNode::onSizeChanged(int size)
{
    m_size = std::max(kMinSize, std::min(kMaxSize, size));
    trimToSize();
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

void ArrayCollectorNode::onIntervalMsChanged(int ms)
{
    m_intervalMs = std::max(kMinIntervalMs, std::min(kMaxIntervalMs, ms));
    m_lastEmitMs = -1;
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

void ArrayCollectorNode::onElementTypeChanged(const QString &id, const QString &name)
{
    // An empty id resets the node to untyped so the first arriving element
    // latches the element type (AC4).
    m_elementType.id = id;
    m_elementType.name = id.isEmpty() ? QString() : (name.isEmpty() ? id : name);

    // An element-type change invalidates the buffered elements of the old type.
    if (!m_items.isEmpty()) {
        m_dropped += m_items.size();
        m_items.clear();
    }
    m_output.reset();
    m_lastEmitMs = -1;

    Q_EMIT requestNodeUpdate();
    Q_EMIT paramsChanged(static_cast<int>(m_mode),
                         m_size,
                         m_intervalMs,
                         m_elementType.id,
                         m_elementType.name);
}

void ArrayCollectorNode::trimToSize()
{
    while (m_items.size() > m_size) {
        m_items.removeFirst();
        ++m_dropped;
    }
}

bool ArrayCollectorNode::shouldEmit() const
{
    switch (m_mode) {
    case Mode::Sliding:
        return m_items.size() >= m_size;
    case Mode::Interval:
        if (m_items.isEmpty())
            return false;
        return m_lastEmitMs < 0 || (m_clock.elapsed() - m_lastEmitMs) >= m_intervalMs;
    case Mode::Chunk:
        return m_items.size() >= m_size;
    }
    return false;
}

void ArrayCollectorNode::emitArray()
{
    // Zero-copy: the items hold the same shared_ptr objects the source
    // produced — the ArrayData block shares them, nothing is converted.
    // maxItems mirrors the collector's bounded capacity (AC1).
    m_output = std::make_shared<ArrayData>(m_elementType, m_items, m_size);
    m_lastEmitMs = m_clock.elapsed();
    ++m_emitted;
    Q_EMIT dataUpdated(0);
}
