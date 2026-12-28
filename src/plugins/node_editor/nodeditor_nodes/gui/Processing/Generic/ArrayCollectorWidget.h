#pragma once

#include <QtWidgets/QWidget>

class QComboBox;
class QSpinBox;

/**
 * @brief GUI widget of the generic Array Collector node (REQ-SW-PL-112).
 *
 * Owns the mode selector, size/interval spin boxes and the element type
 * selector. The buffering logic stays in the core ArrayCollectorNode.
 */
class ArrayCollectorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ArrayCollectorWidget(QWidget *parent = nullptr);
    ~ArrayCollectorWidget() override = default;

public slots:
    /// Model -> widget: a parameter changed (or load() restored one).
    void setParams(int mode, int size, int intervalMs,
                   QString elementTypeId, QString elementTypeName);

signals:
    void modeChanged(int mode);
    void sizeChanged(int size);
    void intervalMsChanged(int ms);
    void elementTypeChanged(const QString &id, const QString &name);

private:
    QComboBox *m_modeCombo = nullptr;
    QSpinBox *m_sizeSpin = nullptr;
    QSpinBox *m_intervalSpin = nullptr;
    QComboBox *m_typeCombo = nullptr;
};
