#ifndef ARRAYCOLLECTORNODE_H
#define ARRAYCOLLECTORNODE_H

#include "nodeditor_nodes_core_export.h"

#include "NodeDataTypes/ArrayData.h"

#include <QtNodes/NodeDelegateModel>

#include <QElapsedTimer>
#include <QJsonObject>
#include <QString>
#include <QVector>

#include <memory>

class QWidget;

/**
 * @brief Generic bounded collector: N elements of any type -> one Array<T>
 * (REQ-SW-PL-112).
 *
 * Unlike FrameWindowNode (which is the video-specific predecessor), this node
 * is element-type agnostic: when created without an explicit type it latches
 * the type of the FIRST element that arrives (`elementTypeId` /
 * `elementTypeName` can also be chosen explicitly and persisted), and the
 * output type is `array:<elementTypeId>` (ArrayData). The size `N` and the
 * overflow policy are node parameters, not type parameters, and are persisted
 * in the .flow file.
 *
 * Modes:
 *   - Sliding (default): keep the last N elements; publish once the buffer is
 *     full and on every new element afterwards (drop-oldest, bounded).
 *   - Chunk: collect N elements, publish once, clear the buffer.
 *   - Interval: publish at most once per `intervalMs` (first element publishes
 *     immediately, then the gate opens again after the interval); the buffer
 *     still slides and stays bounded.
 *
 * Zero-copy: items hold the same shared_ptr<NodeData> the source produced
 * together with their arrival timestamp (ArrayData::Item).
 *
 * Observability (IDEA-003): collectedCount(), emittedCount() and droppedCount()
 * expose how many elements arrived, how many Array<T> blocks were published and
 * how many oldest elements were overwritten. A slow consumer never blocks the
 * source and the buffer never grows beyond `size`.
 *
 * REQ-SW-PL-051: core model, no widgets; the GUI plugin owns any controls.
 */
class NODEDITOR_NODES_CORE_EXPORT ArrayCollectorNode : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    ArrayCollectorNode();
    ~ArrayCollectorNode() override;

    QString caption() const override { return QStringLiteral("Array Collector"); }

    bool captionVisible() const override { return true; }

    QString name() const override { return QStringLiteral("ArrayCollector"); }

    bool dataArrivalChangesGeometry() const override { return false; }
    bool dataArrivalChangesWidget() const override { return false; }

    QJsonObject save() const override;
    void load(QJsonObject const &p) override;

    unsigned int nPorts(QtNodes::PortType portType) const override;

    QtNodes::NodeDataType dataType(QtNodes::PortType portType,
                                   QtNodes::PortIndex portIndex) const override;

    std::shared_ptr<QtNodes::NodeData> outData(QtNodes::PortIndex port) override;

    void setInData(std::shared_ptr<QtNodes::NodeData> data,
                   QtNodes::PortIndex portIndex) override;

    QWidget *embeddedWidget() override { return nullptr; }

    enum class Mode { Sliding, Chunk, Interval };

    Mode mode() const { return m_mode; }
    int arraySize() const { return m_size; }
    int intervalMs() const { return m_intervalMs; }
    QString elementTypeId() const { return m_elementType.id; }
    QString elementTypeName() const { return m_elementType.name; }

    /// Elements accepted since construction (or since the counters were reset).
    int collectedCount() const { return m_collected; }
    /// Array<T> blocks published.
    int emittedCount() const { return m_emitted; }
    /// Elements overwritten/trimmed because the buffer reached `size`.
    int droppedCount() const { return m_dropped; }
    /// Elements currently held in the buffer.
    int bufferedCount() const { return m_items.size(); }

signals:
    /// A parameter changed (or load() restored one) — re-render the controls.
    void paramsChanged(int mode, int size, int intervalMs, QString elementTypeId,
                       QString elementTypeName);

public slots:
    /// Mode selector changed.
    void onModeChanged(int mode);
    /// "Size =" spin box changed (clamped to 1…64).
    void onSizeChanged(int size);
    /// "Interval ms =" spin box changed (clamped to 1…60000).
    void onIntervalMsChanged(int ms);
    /// Element type selector changed (e.g. "video-frame", "image", "sample",
    /// "text", "embedding"). The ports report this type; existing connections
    /// to a different type are the graph's responsibility.
    void onElementTypeChanged(const QString &id, const QString &name = QString());

private:
    /// Trims the buffer to the configured size (used after a size change).
    void trimToSize();
    /// True when the mode/state allows publishing the current buffer.
    bool shouldEmit() const;
    /// Publishes the current buffer as one ArrayData block.
    void emitArray();

    Mode m_mode = Mode::Sliding;
    int m_size = 4;
    int m_intervalMs = 1000;

    /// Element type carried by the input and by the ArrayData output.
    QtNodes::NodeDataType m_elementType;

    QVector<ArrayData::Item> m_items;
    std::shared_ptr<ArrayData> m_output;

    /// Monotonic arrival clock (started in the constructor).
    QElapsedTimer m_clock;
    /// Last emit time on m_clock, or -1 when nothing has been emitted yet.
    qint64 m_lastEmitMs = -1;

    int m_collected = 0;
    int m_emitted = 0;
    int m_dropped = 0;
};

#endif // ARRAYCOLLECTORNODE_H
