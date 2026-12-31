#include "formnewmachine.h"
#include "ui_formnewmachine.h"
#include "uistateeditormachine.h"
#include "uistatenewmachine.h"
#include "vmtproject.h"
#include <QDebug>
#include "vmttheme.h"
#include "vmticons.h"
#include "vmtdialog.h"
#include <QAbstractItemView>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QColor mixed(const QColor& base, const QColor& overlay, qreal amount)
{
    const qreal keep = 1.0 - qBound<qreal>(0.0, amount, 1.0);
    return QColor::fromRgbF(base.redF() * keep + overlay.redF() * amount,
                            base.greenF() * keep + overlay.greenF() * amount,
                            base.blueF() * keep + overlay.blueF() * amount);
}

QString colorText(const QColor& color)
{
    return VmtTheme::colorName(color);
}

QString labelCss(const QColor& color, int pixelSize, int weight)
{
    return QStringLiteral("QLabel { color: %1; background-color: transparent; font-size: %2px; font-weight: %3; }")
        .arg(colorText(color)).arg(pixelSize).arg(weight);
}

QLabel* makeLabel(const QString& text, const QColor& color, int pixelSize, int weight,
                  bool wordWrap, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setWordWrap(wordWrap);
    label->setTextFormat(Qt::PlainText);
    label->setStyleSheet(labelCss(color, pixelSize, weight));
    return label;
}

QLabel* makeBadge(const QString& iconName, const QColor& background, const QColor& foreground,
                  int size, QWidget* parent)
{
    auto* badge = new QLabel(parent);
    badge->setObjectName("iconBadge");
    badge->setFixedSize(size, size);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(VmtIcons::themedPixmap(iconName, foreground, qMax(16, size * 5 / 10)));
    badge->setStyleSheet(QStringLiteral("QLabel#iconBadge { background-color: %1; border: none; border-radius: %2px; }")
                             .arg(colorText(background)).arg(size / 2));
    badge->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    return badge;
}

QString focusedPrimaryCss()
{
    return VmtTheme::primaryButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 8px 22px; }"
                         "QPushButton:disabled { background-color: %2; color: %3; }")
              .arg(colorText(VmtTheme::onPrimary()),
                   colorText(mixed(VmtTheme::surface(), VmtTheme::onSurface(), 0.12)),
                   colorText(mixed(VmtTheme::onSurface(), VmtTheme::surface(), 0.38)));
}

QString destructiveButtonCss()
{
    return QStringLiteral(
               "QPushButton { background-color: transparent; color: %1; border: 1px solid %1;"
               " border-radius: 20px; padding: 10px 22px; font-weight: 500; }"
               "QPushButton:hover { background-color: %2; }"
               "QPushButton:pressed { background-color: %3; }"
               "QPushButton:focus { border: 2px solid %1; padding: 9px 21px; }")
        .arg(colorText(VmtTheme::error()),
             VmtTheme::rgbaName(VmtTheme::error(), 0.08),
             VmtTheme::rgbaName(VmtTheme::error(), 0.14));
}

QString sheetCss(bool compact)
{
    return QStringLiteral("QFrame#machineSheet { background-color: %1; color: %2; border: 1px solid %3; border-radius: %4px; }")
        .arg(colorText(VmtTheme::surfaceContainerHigh()), colorText(VmtTheme::onSurface()),
             colorText(VmtTheme::outlineVariant()))
        .arg(compact ? 20 : 28);
}

QString machineListCss()
{
    return QStringLiteral("QListView { background-color: %1; border: 1px solid %2; border-radius: 16px; padding: 6px; outline: none; }")
        .arg(colorText(VmtTheme::surfaceContainerLow()), colorText(VmtTheme::outlineVariant()));
}

QString countBadgeCss()
{
    return QStringLiteral("QLabel { background-color: %1; color: %2; border-radius: 13px; padding: 3px 10px; font-size: 12px; font-weight: 600; }")
        .arg(colorText(VmtTheme::secondaryContainer()), colorText(VmtTheme::onSecondaryContainer()));
}

/** Paints a machine row: icon, name and a "Current" pill for the active machine. */
class MachineRowDelegate : public QStyledItemDelegate
{
public:
    explicit MachineRowDelegate(QObject* parent = nullptr) : QStyledItemDelegate(parent) {}

    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        Q_UNUSED(option);
        Q_UNUSED(index);
        return QSize(220, 56);
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const QRect rowRect = option.rect.adjusted(4, 3, -4, -3);
        const bool selected = (option.state & QStyle::State_Selected) != 0;
        const bool hovered = (option.state & QStyle::State_MouseOver) != 0;

        QColor background;
        if (selected)
            background = VmtTheme::secondaryContainer();
        else if (hovered)
            background = mixed(VmtTheme::surfaceContainerLow(), VmtTheme::onSurface(), 0.08);
        if (background.isValid()) {
            QPainterPath path;
            path.addRoundedRect(rowRect, 12, 12);
            painter->fillPath(path, background);
        }

        const QColor textColor = selected ? VmtTheme::onSecondaryContainer() : VmtTheme::onSurface();
        const QColor iconColor = selected ? VmtTheme::onSecondaryContainer() : VmtTheme::onSurfaceVariant();
        const int iconSize = 22;
        const QPixmap iconPixmap = VmtIcons::themedPixmap(QStringLiteral("account_tree"), iconColor, iconSize);
        const QRect iconRect(rowRect.left() + 14, rowRect.center().y() - iconSize / 2 + 1, iconSize, iconSize);
        painter->drawPixmap(iconRect, iconPixmap);

        const QString name = index.data(Qt::DisplayRole).toString();
        const bool current = !name.isEmpty() && name == VMTProject::GetInstance().GetCurrentMachineName();

        int rightPadding = 14;
        if (current) {
            QFont chipFont(VmtTheme::fontFamily());
            chipFont.setPixelSize(11);
            chipFont.setWeight(QFont::DemiBold);
            const QFontMetrics chipMetrics(chipFont);
            const QString chipText = tr("Current");
            const int chipWidth = chipMetrics.horizontalAdvance(chipText) + 20;
            const int chipHeight = 24;
            const QRect chipRect(rowRect.right() - 14 - chipWidth, rowRect.center().y() - chipHeight / 2 + 1,
                                 chipWidth, chipHeight);
            QPainterPath chipPath;
            chipPath.addRoundedRect(chipRect, 12, 12);
            painter->fillPath(chipPath, VmtTheme::tertiaryContainer());
            QFont chipTextFont = chipFont;
            chipTextFont.setWeight(QFont::DemiBold);
            painter->setFont(chipTextFont);
            painter->setPen(VmtTheme::onTertiaryContainer());
            painter->drawText(chipRect, Qt::AlignCenter, chipText);
            rightPadding = 14 + chipWidth + 10;
        }

        QFont nameFont(VmtTheme::fontFamily());
        nameFont.setPixelSize(14);
        nameFont.setWeight(selected ? QFont::DemiBold : QFont::Medium);
        painter->setFont(nameFont);
        painter->setPen(textColor);
        const int textLeft = rowRect.left() + 14 + iconSize + 12;
        const QRect textRect(textLeft, rowRect.top(), qMax(0, rowRect.right() - rightPadding - textLeft + 1),
                             rowRect.height());
        const QString shown = QFontMetrics(nameFont).elidedText(name, Qt::ElideRight, textRect.width());
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, shown);

        painter->restore();
    }
};

} // namespace

FormNewMachine::FormNewMachine(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormNewMachine)
{
    ui->setupUi(this);
    rebuildUi();
}

void FormNewMachine::rebuildUi()
{
    const bool firstBuild = (_nameEdit == nullptr);
    const QString keptName = firstBuild ? VMTProject::GetInstance().GetCurrentMachineName() : _nameEdit->text();

    _rebuilding = true;
    if (QLayout *oldLayout = layout()) {
        QWidget holder;
        holder.setLayout(oldLayout);
    }
    const QList<QWidget*> children = findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children)
        delete child;
    _uiBuilt = false;
    _windowClass = WindowClass::Compact;
    _nameEdit = nullptr;
    _machineList = nullptr;

    buildUi();
    FillList();

    QMetaObject::connectSlotsByName(this);
    _nameEdit->setText(keptName);

    VmtTheme::applyThemedWidgets(this);
    applyWidgetStyling();
    Check();
    applyResponsiveLayout();
    _rebuilding = false;
}

void FormNewMachine::scheduleUiRebuild()
{
    if (_rebuildPending)
        return;
    _rebuildPending = true;
    QTimer::singleShot(0, this, [this]() {
        _rebuildPending = false;
        if (_uiBuilt)
            rebuildUi();
    });
}

void FormNewMachine::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (!_uiBuilt || _rebuilding)
        return;
    switch (event->type()) {
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::StyleChange:
    case QEvent::ThemeChange:
        // Token colors are baked into style sheets while the sheet is built;
        // rebuild it so a runtime light/dark switch gets the new palette.
        scheduleUiRebuild();
        break;
    default:
        break;
    }
}

void FormNewMachine::buildUi()
{
    setMinimumWidth(360);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("machineScrollArea");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea { background-color: transparent; border: none; }"));
    root->addWidget(scroll, 1);

    auto* host = new QWidget(scroll);
    host->setObjectName("machineHost");
    host->setStyleSheet(QStringLiteral("#machineHost { background-color: %1; } QLabel { background-color: transparent; }")
                            .arg(colorText(VmtTheme::background())));
    scroll->setWidget(host);

    _hostLayout = new QVBoxLayout(host);
    _hostLayout->setContentsMargins(32, 32, 32, 32);
    _hostLayout->setSpacing(0);

    auto* centerRow = new QHBoxLayout();
    centerRow->setContentsMargins(0, 0, 0, 0);
    centerRow->setSpacing(0);

    _sheet = new QFrame(host);
    _sheet->setObjectName("machineSheet");
    _sheet->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    _sheet->setMaximumWidth(560);
    _sheet->setStyleSheet(sheetCss(false));
    _sheetLayout = new QVBoxLayout(_sheet);
    _sheetLayout->setContentsMargins(32, 32, 32, 32);
    _sheetLayout->setSpacing(8);

    // ---- Header ----------------------------------------------------------------
    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(14);
    header->addWidget(makeBadge(QStringLiteral("account_tree"), VmtTheme::secondaryContainer(),
                                VmtTheme::onSecondaryContainer(), 48, _sheet), 0, Qt::AlignTop);
    auto* titleColumn = new QVBoxLayout();
    titleColumn->setContentsMargins(0, 0, 0, 0);
    titleColumn->setSpacing(2);
    _titleLabel = makeLabel(tr("New machine"), VmtTheme::onSurface(), 26, 700, true, _sheet);
    _subtitleLabel = makeLabel(tr("Create a Turing machine or open one that already belongs to this project."),
                               VmtTheme::onSurfaceVariant(), 13, 400, true, _sheet);
    titleColumn->addWidget(_titleLabel);
    titleColumn->addWidget(_subtitleLabel);
    header->addLayout(titleColumn, 1);
    _sheetLayout->addLayout(header);
    _sheetLayout->addSpacing(14);

    // ---- Machine name ----------------------------------------------------------
    _nameFieldLabel = new QLabel(tr("Machine name"), _sheet);
    _nameFieldLabel->setStyleSheet(labelCss(VmtTheme::onSurface(), 13, 500));
    _sheetLayout->addWidget(_nameFieldLabel);
    _nameEdit = new QLineEdit(_sheet);
    _nameEdit->setObjectName("text_machine_name");
    _nameEdit->setPlaceholderText(tr("Main machine"));
    _nameEdit->setClearButtonEnabled(true);
    _nameEdit->setMinimumHeight(48);
    _nameEdit->setAccessibleName(tr("Machine name"));
    _sheetLayout->addWidget(_nameEdit);
    _nameFeedback = makeLabel(QString(), VmtTheme::onSurfaceVariant(), 12, 400, true, _sheet);
    _sheetLayout->addWidget(_nameFeedback);
    _sheetLayout->addSpacing(14);

    // ---- Existing machines -----------------------------------------------------
    auto* listHeader = new QHBoxLayout();
    listHeader->setContentsMargins(0, 0, 0, 0);
    listHeader->setSpacing(10);
    _listCaption = new QLabel(tr("Existing machines"), _sheet);
    _listCaption->setStyleSheet(VmtTheme::sectionTitleStyle());
    listHeader->addWidget(_listCaption, 0, Qt::AlignVCenter);
    listHeader->addStretch(1);
    _listCount = new QLabel(QStringLiteral("0"), _sheet);
    _listCount->setObjectName("machineCountBadge");
    _listCount->setAlignment(Qt::AlignCenter);
    _listCount->setMinimumWidth(30);
    _listCount->setStyleSheet(countBadgeCss());
    listHeader->addWidget(_listCount, 0, Qt::AlignVCenter);
    _sheetLayout->addLayout(listHeader);
    _sheetLayout->addSpacing(4);

    _machineList = new QListView(_sheet);
    _machineList->setObjectName("list_machines");
    _machineList->setSelectionMode(QAbstractItemView::SingleSelection);
    _machineList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _machineList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _machineList->setMouseTracking(true);
    _machineList->viewport()->setAttribute(Qt::WA_Hover, true);
    _machineList->setMinimumHeight(200);
    _machineList->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    _machineList->setItemDelegate(new MachineRowDelegate(_machineList));
    _machineList->setStyleSheet(machineListCss());
    _machineList->setAccessibleName(tr("Existing machines"));
    _sheetLayout->addWidget(_machineList, 1);

    _listEmpty = makeLabel(tr("No machines yet.\nThe first machine you create will appear here."),
                           VmtTheme::onSurfaceVariant(), 13, 400, true, _sheet);
    _listEmpty->setAlignment(Qt::AlignCenter);
    _listEmpty->setMinimumHeight(120);
    _sheetLayout->addWidget(_listEmpty, 1);
    _sheetLayout->addSpacing(18);

    // ---- Actions ---------------------------------------------------------------
    _deleteButton = new QPushButton(_sheet);
    _deleteButton->setObjectName("button_delete_2");
    _deleteButton->setText(tr("Delete machine"));
    _deleteButton->setMinimumHeight(48);
    _deleteButton->setCursor(Qt::PointingHandCursor);
    _deleteButton->setIconSize(QSize(20, 20));
    _deleteButton->setStyleSheet(destructiveButtonCss());
    _deleteButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _deleteButton->setToolTip(tr("Delete the selected machine from the project"));

    _okButton = new QPushButton(_sheet);
    _okButton->setObjectName("button_ok_2");
    _okButton->setMinimumHeight(48);
    _okButton->setCursor(Qt::PointingHandCursor);
    _okButton->setIconSize(QSize(20, 20));
    _okButton->setStyleSheet(focusedPrimaryCss());
    _okButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    _actionsGrid = new QGridLayout();
    _actionsGrid->setContentsMargins(0, 0, 0, 0);
    _actionsGrid->setHorizontalSpacing(12);
    _actionsGrid->setVerticalSpacing(10);
    _sheetLayout->addLayout(_actionsGrid);

    centerRow->addStretch(1);
    centerRow->addWidget(_sheet, 100);
    centerRow->addStretch(1);
    _hostLayout->addStretch(1);
    _hostLayout->addLayout(centerRow);
    _hostLayout->addStretch(1);

    _uiBuilt = true;
}

void FormNewMachine::applyWidgetStyling()
{
    if (_deleteButton)
        _deleteButton->setIcon(VmtIcons::themedIcon(QStringLiteral("delete"), VmtTheme::error()));
    if (_machineList)
        _machineList->setStyleSheet(machineListCss());
}

FormNewMachine::WindowClass FormNewMachine::windowClassForWidth(int width) const
{
    if (width < 600)
        return WindowClass::Compact;
    if (width < 840)
        return WindowClass::Medium;
    return WindowClass::Expanded;
}

void FormNewMachine::applyResponsiveLayout()
{
    if (!_uiBuilt)
        return;

    const WindowClass wc = windowClassForWidth(width());
    const bool compact = wc == WindowClass::Compact;
    const int outer = compact ? 8 : (wc == WindowClass::Medium ? 24 : 40);

    _hostLayout->setContentsMargins(outer, outer, outer, outer);
    _sheet->setMaximumWidth(compact ? QWIDGETSIZE_MAX : 560);
    _sheet->setStyleSheet(sheetCss(compact));
    const int padding = compact ? 20 : 32;
    _sheetLayout->setContentsMargins(padding, padding, padding, padding);
    _sheetLayout->setSpacing(compact ? 6 : 8);
    _titleLabel->setStyleSheet(labelCss(VmtTheme::onSurface(), compact ? 22 : 26, 700));

    _actionsGrid->removeWidget(_okButton);
    _actionsGrid->removeWidget(_deleteButton);
    if (compact) {
        _actionsGrid->addWidget(_okButton, 0, 0);
        _actionsGrid->addWidget(_deleteButton, 1, 0);
        _actionsGrid->setColumnStretch(0, 1);
        _actionsGrid->setColumnStretch(1, 0);
    } else {
        _actionsGrid->addWidget(_deleteButton, 0, 0, Qt::AlignLeft | Qt::AlignVCenter);
        _actionsGrid->addWidget(_okButton, 0, 1, Qt::AlignRight | Qt::AlignVCenter);
        _actionsGrid->setColumnStretch(0, 1);
        _actionsGrid->setColumnStretch(1, 0);
    }

    _windowClass = wc;
}

void FormNewMachine::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (_uiBuilt && windowClassForWidth(event->size().width()) != _windowClass)
        applyResponsiveLayout();
}

void FormNewMachine::FillList(){
    QStringList list;

    for(auto &m: VMTProject::GetInstance().GetMachines()){
        list << m->GetName();
    }
    _list_model.setStringList(list);

    if (_machineList) {
        _machineList->setModel(&_list_model);
        const bool empty = list.isEmpty();
        _listCount->setText(QString::number(list.size()));
        _machineList->setVisible(!empty);
        _listEmpty->setVisible(empty);
        _machineList->clearSelection();
        _machineList->viewport()->update();
    }
}

FormNewMachine::~FormNewMachine()
{
    delete ui;
}

void FormNewMachine::BeforeChange(std::shared_ptr<UIStateData> state_data){


    UIStateNewMachineData *data = dynamic_cast<UIStateNewMachineData*>(state_data.get());
    if(data){
//        qDebug() << "Selected machine:" << ui->text_machine_name->text();
        VMTProject::GetInstance().GetCurrentMachineName() = _nameEdit->text();

        if(!VMTProject::GetInstance().GetMachine(VMTProject::GetInstance().GetCurrentMachineName()))
        {
         VMTProject::GetInstance().GetMachines().push_back(
         std::shared_ptr<VMTComplexMachine>(
                        new VMTComplexMachine(VMTProject::GetInstance().GetCurrentMachineName(),
                                              VMTProject::GetInstance().GetAlphabit())));
 //        qDebug() << "Machine added:" << VMTProject::GetInstance().GetCurrentMachineName();
        } //else
 //           qDebug() << "Machine selected:" << VMTProject::GetInstance().GetCurrentMachineName();

    }


}

void FormNewMachine::AfterUndo(std::shared_ptr<UIStateData> state_data) {
    UIStateNewMachineData *data = dynamic_cast<UIStateNewMachineData*>(state_data.get());
    if(data){
      _nameEdit->setText(VMTProject::GetInstance().GetCurrentMachineName());
      Check();
    }
}

void FormNewMachine::OnLoaded(){
    if(VMTProject::GetInstance().GetMachines().size()==0){
        VMTProject::GetInstance().GetCurrentMachineName() ="";
        _nameEdit->setText("Main machine");
    } else
    if(VMTProject::GetInstance().GetCurrentMachineName().length()==0){
        if(VMTProject::GetInstance().GetMachines().size()>0){
           VMTProject::GetInstance().GetCurrentMachineName() = VMTProject::GetInstance().GetMachines()[0]->GetName();
            _nameEdit->setText(VMTProject::GetInstance().GetCurrentMachineName());
        } else {
            VMTProject::GetInstance().GetCurrentMachineName() ="";

        }
    } else {
        _nameEdit->setText(VMTProject::GetInstance().GetCurrentMachineName());
    }
    Check();

}

void FormNewMachine::on_button_ok_clicked()
{
    this->_controller->ChangeState(std::shared_ptr<UIStateEditorMachineData>(new UIStateEditorMachineData()));
}

void FormNewMachine::Check(){
    if (!_uiBuilt || !_nameEdit || !_okButton || !_deleteButton)
        return;

    QString name = _nameEdit->text();
    const bool empty = name.trimmed().isEmpty();
    std::shared_ptr<VMTComplexMachine> machine;
    if (!empty)
        machine = VMTProject::GetInstance().GetMachine(name);
    const bool exists = static_cast<bool>(machine);

    // Same visibility rules as before: no name -> no actions; unknown name ->
    // create; known name -> open + delete.
    _okButton->setVisible(!empty);
    _deleteButton->setVisible(exists);

    if (!empty) {
        _okButton->setText(exists ? tr("Open machine") : tr("Create machine"));
        _okButton->setIcon(VmtIcons::themedIcon(exists ? QStringLiteral("play_arrow") : QStringLiteral("add"),
                                                VmtTheme::onPrimary()));
    }

    if (empty) {
        _nameFeedback->setText(tr("Enter a machine name to create or open a machine."));
        _nameFeedback->setStyleSheet(QStringLiteral("QLabel { color: %1; background-color: transparent; font-size: 12px; font-weight: 500; }")
                                         .arg(colorText(VmtTheme::error())));
    } else if (exists) {
        _nameFeedback->setText(tr("“%1” already exists. Confirm to open it.").arg(name));
        _nameFeedback->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), 12, 400));
    } else {
        _nameFeedback->setText(tr("A new machine “%1” will be added to the project.").arg(name));
        _nameFeedback->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), 12, 400));
    }

    // Keep the list selection in sync with the typed name.
    if (_machineList) {
        const QModelIndexList matches = _list_model.match(_list_model.index(0, 0), Qt::DisplayRole, name, 1, Qt::MatchExactly);
        if (!matches.isEmpty())
            _machineList->setCurrentIndex(matches.first());
        else
            _machineList->clearSelection();
        _machineList->viewport()->update();
    }
}

void FormNewMachine::on_text_machine_name_textChanged(const QString &)
{
    Check();
}

void FormNewMachine::on_list_machines_clicked(const QModelIndex &index)
{
    _nameEdit->setText(index.data(Qt::DisplayRole ).toString());
    Check();
}

void FormNewMachine::on_button_delete_clicked()
{
    QMessageBox::StandardButton resBtn = VmtDialog::question( this, "VMT",
                                                                "This operation will delete selected complex machine. Are you sure?",
                                                                QMessageBox::No | QMessageBox::Yes,
                                                                QMessageBox::No);
    if (resBtn != QMessageBox::Yes) {

    } else {
        QString name(_nameEdit->text());
        VMTProject::GetInstance().GetUndoManager()->Clear();
        auto machine= VMTProject::GetInstance().GetMachine(name);

        if(machine){
            qDebug() << "Erace referencr to machine";
            for(auto cm:VMTProject::GetInstance().GetMachines()){
                qDebug() << "Inside:" << cm->GetName();
                cm->RemoveComplexMachine(machine);
            }
            qDebug() << "Erace machine from list";
            for(auto iterator = VMTProject::GetInstance().GetMachines().begin();iterator!=VMTProject::GetInstance().GetMachines().end();iterator++){
                if(machine==*iterator)
                {
                    VMTProject::GetInstance().GetMachines().erase(iterator);
                    _nameEdit->setText(QString(""));
                    machine.reset();
                    FillList();
                    Check();
                    qDebug() << "Erased";
                    return;
                }
            }
        }
    }

}

void FormNewMachine::on_text_machine_name_returnPressed()
{
    if (!_okButton || _okButton->isHidden() || !_okButton->isEnabled())
        return;
    _okButton->click();
}

void FormNewMachine::on_button_ok_2_clicked()
{
 on_button_ok_clicked();
}

void FormNewMachine::on_button_delete_2_clicked()
{
  on_button_delete_clicked();
}
