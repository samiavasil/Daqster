#include "ArrayCollectorWidget.h"

#include <QtCore/QSignalBlocker>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>

namespace {
struct TypeEntry { const char *id; const char *name; };
constexpr TypeEntry kElementTypes[] = {
    {"", "Auto (first element)"},
    {"video-frame", "Video Frame"},
    {"image", "Image"},
    {"sample", "Sampled"},
    {"text", "Text"},
    {"embedding", "Embedding"},
};
} // namespace

ArrayCollectorWidget::ArrayCollectorWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(6);

    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem(tr("Sliding"), 0);
    m_modeCombo->addItem(tr("Chunk"), 1);
    m_modeCombo->addItem(tr("Interval"), 2);
    layout->addWidget(m_modeCombo);

    m_sizeSpin = new QSpinBox(this);
    m_sizeSpin->setRange(1, 64);
    m_sizeSpin->setPrefix(tr("Size = "));
    layout->addWidget(m_sizeSpin);

    m_intervalSpin = new QSpinBox(this);
    m_intervalSpin->setRange(1, 60000);
    m_intervalSpin->setPrefix(tr("Interval = "));
    m_intervalSpin->setSuffix(tr(" ms"));
    layout->addWidget(m_intervalSpin);

    m_typeCombo = new QComboBox(this);
    for (const auto &entry : kElementTypes)
        m_typeCombo->addItem(tr(entry.name), QString::fromLatin1(entry.id));
    layout->addWidget(m_typeCombo);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ArrayCollectorWidget::modeChanged);
    connect(m_sizeSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ArrayCollectorWidget::sizeChanged);
    connect(m_intervalSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &ArrayCollectorWidget::intervalMsChanged);
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                if (index < 0)
                    return;
                const QString id = m_typeCombo->itemData(index).toString();
                Q_EMIT elementTypeChanged(id, m_typeCombo->itemText(index));
            });
}

void ArrayCollectorWidget::setParams(int mode, int size, int intervalMs,
                                     QString elementTypeId, QString elementTypeName)
{
    const QSignalBlocker blockMode(m_modeCombo);
    m_modeCombo->setCurrentIndex(mode);

    const QSignalBlocker blockSize(m_sizeSpin);
    m_sizeSpin->setValue(size);

    const QSignalBlocker blockInterval(m_intervalSpin);
    m_intervalSpin->setValue(intervalMs);
    m_intervalSpin->setVisible(mode == 2);

    const QSignalBlocker blockType(m_typeCombo);
    const int index = m_typeCombo->findData(elementTypeId);
    if (index >= 0) {
        m_typeCombo->setCurrentIndex(index);
    } else {
        // Persisted custom type: show it as an extra item so it is not lost.
        m_typeCombo->addItem(elementTypeName.isEmpty() ? elementTypeId : elementTypeName,
                             elementTypeId);
        m_typeCombo->setCurrentIndex(m_typeCombo->count() - 1);
    }
}
