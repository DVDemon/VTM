#include "formlinewidget.h"
#include "vmttheme.h"
#include "ui_formlinewidget.h"
#include "vmtproject.h"

#include <QEvent>
#include <QMargins>
#include <QScrollBar>
#include <QSizePolicy>

#include <algorithm>

namespace {
constexpr int kCellCount = 128;
constexpr int kMinCellWidth = 40; // logical dp
constexpr int kMinCellHeight = 48;
}

FormLineWidget::FormLineWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormLineWidget),
    _count(1),
    _position(0)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);

    ui->scrollContents->setAutoFillBackground(false);
    ui->scrollArea->viewport()->installEventFilter(this);
    ui->cellsLayout->setSpacing(6);
    ui->cellsLayout->setContentsMargins(8, 6, 8, 6);

    for (int i = 0; i < kCellCount; ++i) {
        QLineEdit& edit = _line_edit[i];
        edit.setHidden(true);
        edit.setAlignment(Qt::AlignCenter);
        edit.setMinimumSize(kMinCellWidth, kMinCellHeight);
        edit.setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        edit.setProperty("index", i);
        edit.setAccessibleName(tr("Tape cell %1").arg(i));
        QObject::connect(&edit, SIGNAL(textChanged(QString)),
                         this, SLOT(onEditChanged(QString)));
        edit.installEventFilter(this);
        ui->cellsLayout->addWidget(&edit);
    }

    updateCellVisibility();
    _uiReady = true;
    applyTheme();
    updateHeaderLabels();
}

FormLineWidget::~FormLineWidget()
{
    _uiReady = false;
    // The viewport can emit resize events while ui is being destroyed; stop
    // listening before the generated widgets start to go away.
    if (ui && ui->scrollArea && ui->scrollArea->viewport()) {
        ui->scrollArea->viewport()->removeEventFilter(this);
    }
    // The 128 editors are value members, so detach them from the widget tree
    // before ui deletes their container; otherwise Qt would delete members.
    for (int i = 0; i < kCellCount; ++i) {
        _line_edit[i].removeEventFilter(this);
        _line_edit[i].setParent(nullptr);
    }
    delete ui;
}

void FormLineWidget::setHeaderVisible(bool visible)
{
    _headerVisible = visible;
    ui->tapeHeader->setVisible(visible);
}

long FormLineWidget::MachinePosition() const
{
    return _line ? _line->GetMachinePosition() : 0;
}

void FormLineWidget::applyTheme()
{
    ui->titleLabel->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->headIndicator->setStyleSheet(
        QStringLiteral("QLabel#headIndicator { background-color: %1; color: %2;"
                       " border-radius: 8px; padding: 2px 8px; font-size: 12px;"
                       " font-weight: 500; }")
            .arg(VmtTheme::colorName(VmtTheme::primaryContainer()),
                 VmtTheme::colorName(VmtTheme::onPrimaryContainer())));
    ui->rangeLabel->setStyleSheet(
        QStringLiteral("QLabel { color: %1; font-size: 12px; background: transparent; }")
            .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant())));
    ui->frame->setStyleSheet(
        QStringLiteral("QFrame#frame { background-color: %1; border: 1px solid %2;"
                       " border-radius: 16px; }")
            .arg(VmtTheme::colorName(VmtTheme::surfaceContainerLow()),
                 VmtTheme::colorName(VmtTheme::outlineVariant())));
    ui->scrollArea->setStyleSheet(
        QStringLiteral("QScrollArea { background: transparent; border: none; }"
                       "QWidget#scrollContents { background: transparent; }"));

    if (_line) {
        FillLineEdit();
    } else {
        updateHeaderLabels();
    }
    if (!_line) {
        for (int i = 0; i < _count && i < kCellCount; ++i) {
            _line_edit[i].setStyleSheet(VmtTheme::lineEditTapeStyle(false));
        }
    }
}

void FormLineWidget::SetTestMode()
{
    for (int i = 0; i < kCellCount; ++i) {
        _line_edit[i].setEnabled(false);
    }
}

void FormLineWidget::SetLine(std::shared_ptr<VMTLine> line)
{
    _line = line;
    if (_line) {
        Repaint();
    } else {
        updateHeaderLabels();
    }
}

void FormLineWidget::Left()
{
    isShiftFromType = false;

    _position--;
    FillLineEdit();

    isShiftFromType = true;
}

void FormLineWidget::LeftPage()
{
    isShiftFromType = false;

    _position -= _count;
    FillLineEdit();

    isShiftFromType = true;
}

void FormLineWidget::Right()
{
    isShiftFromType = false;

    _position++;
    FillLineEdit();

    isShiftFromType = true;
}

void FormLineWidget::RightPage()
{
    isShiftFromType = false;

    _position += _count;
    FillLineEdit();

    isShiftFromType = true;
}

void FormLineWidget::Repaint()
{
    if (!_line) {
        return;
    }
    if (_count < 1) {
        _count = 1;
    }
    const long right = _position + _count;
    const long machine = _line->GetMachinePosition();
    if (machine < _position) {
        _position = machine;
    } else if (machine >= right) {
        _position = machine - _count + 1;
    }

    FillLineEdit();
}

void FormLineWidget::FillLineEdit()
{
    if (!_line) {
        updateHeaderLabels();
        return;
    }

    _filling = true;
    for (int i = 0; i < _count && i < kCellCount; ++i) {
        const long index = _position + i;
        _line_edit[i].setText(QString(QChar(_line->GetValueAt(index))));
        const bool head = _line->IsMachinePosition(index);
        _line_edit[i].setProperty("tapeHead", head);
        _line_edit[i].setStyleSheet(VmtTheme::lineEditTapeStyle(head));
    }
    _filling = false;

    updateHeaderLabels();
    emit headChanged();
}

void FormLineWidget::updateHeaderLabels()
{
    if (_line) {
        ui->headIndicator->setText(tr("Head · cell %1").arg(_line->GetMachinePosition()));
        if (_count > 0) {
            ui->rangeLabel->setText(tr("Cells %1–%2").arg(_position).arg(_position + _count - 1));
        } else {
            ui->rangeLabel->clear();
        }
    } else {
        ui->headIndicator->setText(tr("Head —"));
        ui->rangeLabel->clear();
    }
}

void FormLineWidget::updateVisibleCount()
{
    if (_updatingCount) {
        return;
    }
    _updatingCount = true;

    int available = ui->scrollArea->viewport()->width();
    if (available <= 0) {
        // Before the first layout pass: estimate from the widget width using
        // the same margins as the tape surface (frame 6 + content 8 + border 1).
        available = std::max(0, width() - 2 * (6 + 8 + 1));
    }
    const int spacing = ui->cellsLayout->spacing();
    const QMargins margins = ui->cellsLayout->contentsMargins();
    const int horizontalMargins = margins.left() + margins.right();
    const int pitch = kMinCellWidth + spacing;

    int cells = available > 0 ? (available - horizontalMargins + spacing) / pitch : 1;
    // Never let the layout overflow the viewport (which would flash a scrollbar
    // and change the viewport width again).
    while (cells > 1 && cells * kMinCellWidth + (cells - 1) * spacing + horizontalMargins > available) {
        --cells;
    }
    cells = std::clamp(cells, 1, kCellCount);

    const bool changed = cells != _count;
    _count = cells;
    if (changed) {
        updateCellVisibility();
        if (_line) {
            FillLineEdit();
        } else {
            updateHeaderLabels();
        }
    }

    _updatingCount = false;
}

void FormLineWidget::updateCellVisibility()
{
    for (int i = 0; i < kCellCount; ++i) {
        _line_edit[i].setVisible(i < _count);
    }
    ui->cellsLayout->invalidate();
}

bool FormLineWidget::eventFilter(QObject* object, QEvent* event)
{
    if (object == ui->scrollArea->viewport() && event->type() == QEvent::Resize) {
        updateVisibleCount();
        return false;
    }

    if (event->type() == QEvent::MouseButtonRelease) {
        int index = -1;
        for (int i = 0; i < kCellCount; ++i) {
            if (&_line_edit[i] == object) {
                index = i;
                break;
            }
        }
        if (index >= 0 && _line) {
            _line->SetMachinePosition(_position + index);
            // VMTProject::GetInstance().GetUndoManager()->Remember(_line->SetMachinePosition(_position+index));
            FillLineEdit();
            return false; // lets the event continue to the edit
        }
    }
    return QWidget::eventFilter(object, event);
}

void FormLineWidget::onEditChanged(QString text)
{
    QLineEdit *line = qobject_cast<QLineEdit*>(sender());
    if (!line || !_line || !_line->GetAlphabit()) {
        return;
    }

    const QVariant var = line->property("index");
    const int index = var.toInt();
    if (index < 0 || index >= kCellCount) {
        return;
    }

    if (text.length() > 1) {
        const QString old(QChar(_line->GetValueAt(index + _position)));
        if (text.indexOf(old) == 0) {
            if (_line->GetAlphabit()->IsSign(text[1].toLatin1()))
                _line_edit[index].setText(QString(text[1]));
            else
                _line_edit[index].setText(QString(QChar(_line->GetValueAt(_position + index))));
        } else {
            if (_line->GetAlphabit()->IsSign(text[0].toLatin1()))
                _line_edit[index].setText(QString(text[0]));
            else
                _line_edit[index].setText(QString(QChar(_line->GetValueAt(_position + index))));
        }
    } else if (text.length() == 0) {
        if (_line->GetAlphabit())
            _line_edit[index].setText(QString(QChar(_line->GetAlphabit()->GetLambda())));
    } else {
        if (_line->GetAlphabit()->IsSign(text[0].toLatin1())) {
            _line->SetValueAt(_position + index, text[0].toLatin1());
            // VMTProject::GetInstance().GetUndoManager()->Remember(_line->SetValueAt(_position+index,text[0].toLatin1()));
        } else {
            _line_edit[index].setText(QString(QChar(_line->GetValueAt(_position + index))));
        }

        // Keep the head indicator in sync with the edited cell.
        if (!_filling) {
            updateHeaderLabels();
            emit headChanged();
        }

        std::shared_ptr<VMTAlphabit> alphabit = _line->GetAlphabit();
        if (alphabit->IsSign(text[0].toLatin1()) &&
            !alphabit->IsLambda(text[0].toLatin1()) &&
            isShiftFromType &&
            !_filling &&
            _line_edit[index].hasFocus()) {
            qDebug() << "shifting right after keyboard input, text = " << text;
            RightShiftActiveLineEdit(index);
        }
    }
}

void FormLineWidget::RightShiftActiveLineEdit(int currentIndex)
{
    _line->ShiftRight();
    Repaint();

    int target = static_cast<int>(_line->GetMachinePosition() - _position);
    if (target < 0 || target >= _count) {
        target = std::clamp(currentIndex + 1, 0, std::max(0, _count - 1));
    }
    _line_edit[target].setFocus();
}

void FormLineWidget::resizeEvent(QResizeEvent * event)
{
    QWidget::resizeEvent(event);
    updateVisibleCount();
}

void FormLineWidget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (_uiReady &&
        (event->type() == QEvent::PaletteChange ||
         event->type() == QEvent::ApplicationPaletteChange ||
         event->type() == QEvent::StyleChange)) {
        applyTheme();
    }
}
