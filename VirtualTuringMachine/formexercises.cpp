#include "formexercises.h"
#include "ui_formexercises.h"
#include "uistateexercises.h"
#include <QStandardItem>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QAbstractItemView>
#include "vmttheme.h"
#include "vmticons.h"
#include "configuration.h"
#include "VMTJsonSerializer.h"
#include "uistatenewproject.h"
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QScreen>
#include <QApplication>
#include <QEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QTextDocument>

namespace {

constexpr int kCompactBreakpoint = 600;
constexpr int kExpandedBreakpoint = 840;
constexpr int kCompletedRole = Qt::UserRole + 1;
constexpr int kIndexRole = Qt::UserRole + 2;

int breakpointForWidth(int width)
{
    if (width < kCompactBreakpoint) {
        return 0;
    }
    return width < kExpandedBreakpoint ? 1 : 2;
}

void setStyleIfChanged(QWidget *widget, const QString &styleSheet)
{
    if (widget && widget->styleSheet() != styleSheet) {
        widget->setStyleSheet(styleSheet);
    }
}

/** Draws an exercise row: number badge, title and a completion status pill. */
class ExerciseItemDelegate : public QStyledItemDelegate
{
public:
    explicit ExerciseItemDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent) {}

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        Q_UNUSED(option);
        Q_UNUSED(index);
        return QSize(200, 72);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        // Let the list style paint the row background (hover/selection), then
        // draw the Material row content on top.
        opt.text.clear();
        opt.icon = QIcon();
        QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

        const bool selected = option.state & QStyle::State_Selected;
        const int number = index.data(kIndexRole).toInt();
        const bool completed = index.data(kCompletedRole).toBool();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        const QRect row = option.rect.adjusted(10, 6, -10, -6);

        const int badgeSize = 44;
        const QRect badgeRect(row.left(), row.center().y() - badgeSize / 2,
                              badgeSize, badgeSize);
        painter->setPen(Qt::NoPen);
        painter->setBrush(selected ? VmtTheme::primary() : VmtTheme::primaryContainer());
        painter->drawRoundedRect(QRectF(badgeRect), 14, 14);

        QFont numberFont(VmtTheme::fontFamily());
        numberFont.setPixelSize(15);
        numberFont.setWeight(QFont::DemiBold);
        painter->setFont(numberFont);
        painter->setPen(selected ? VmtTheme::onPrimary() : VmtTheme::onPrimaryContainer());
        painter->drawText(badgeRect, Qt::AlignCenter,
                          QStringLiteral("%1").arg(number, 2, 10, QLatin1Char('0')));

        const int textLeft = badgeRect.right() + 12;
        const QRect textRect(textLeft, row.top(),
                             qMax(0, row.right() - textLeft), row.height());

        QFont titleFont(VmtTheme::fontFamily());
        titleFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::TitleMedium));
        titleFont.setWeight(QFont::DemiBold);
        painter->setFont(titleFont);
        painter->setPen(selected ? VmtTheme::onSecondaryContainer() : VmtTheme::onSurface());
        const QFontMetrics titleMetrics(titleFont);
        const QRect titleRect(textRect.left(), textRect.top(), textRect.width(), 24);
        painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignVCenter,
                          titleMetrics.elidedText(index.data(Qt::DisplayRole).toString(),
                                                  Qt::ElideRight, titleRect.width()));

        const QString status = completed ? tr("Completed") : tr("Not started");
        QFont statusFont(VmtTheme::fontFamily());
        statusFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::LabelSmall) + 1);
        statusFont.setWeight(QFont::DemiBold);
        const QFontMetrics statusMetrics(statusFont);
        const int pillHeight = 24;
        const int pillWidth = qMin(textRect.width(),
                                   statusMetrics.horizontalAdvance(status) + 16);
        const QRect pillRect(textRect.left(), titleRect.bottom() + 2,
                             qMax(0, pillWidth), pillHeight);

        QColor pillBackground;
        QColor pillForeground;
        if (completed) {
            pillBackground = VmtTheme::successContainer();
            pillForeground = VmtTheme::onSuccessContainer();
        } else if (selected) {
            pillBackground = VmtTheme::primaryContainer();
            pillForeground = VmtTheme::onPrimaryContainer();
        } else {
            pillBackground = VmtTheme::surfaceContainerHigh();
            pillForeground = VmtTheme::onSurfaceVariant();
        }
        painter->setPen(Qt::NoPen);
        painter->setBrush(pillBackground);
        painter->drawRoundedRect(QRectF(pillRect), 12, 12);
        painter->setFont(statusFont);
        painter->setPen(pillForeground);
        painter->drawText(pillRect.adjusted(8, 0, -8, 0), Qt::AlignCenter,
                          statusMetrics.elidedText(status, Qt::ElideRight,
                                                   qMax(0, pillRect.width() - 16)));

        if (option.state & QStyle::State_HasFocus) {
            QPen focusPen(selected ? VmtTheme::onSecondaryContainer() : VmtTheme::primary());
            focusPen.setWidth(2);
            painter->setPen(focusPen);
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(QRectF(option.rect).adjusted(2, 2, -2, -2), 12, 12);
        }
        painter->restore();
    }
};

} // namespace

FormExercises::FormExercises(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormExercises),
    _breakpoint(-1),
    _hasSelection(false),
    _compactShowDetail(false),
    _actionsCompact(false),
    _actionsBuilt(false),
    _language(0),
    _themeRefreshPending(false)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    ui->langSwitch->setAttribute(Qt::WA_StyledBackground, true);
    ui->actionsDivider->setAttribute(Qt::WA_StyledBackground, true);
    VmtTheme::polishWidgetTree(this);

    ui->_list->setModel(createModel());
    ui->_list->setItemDelegate(new ExerciseItemDelegate(ui->_list));
    ui->_list->setSelectionRectVisible(false);
    ui->_list->setUniformItemSizes(true);
    ui->_list->setMouseTracking(true);
    ui->_list->viewport()->setAttribute(Qt::WA_Hover, true);
    ui->_list->setIconSize(QSize(20, 20));

    QAbstractItemModel *model = ui->_list->model();
    const bool hasExercises = model && model->rowCount() > 0;
    ui->_list->setVisible(hasExercises);
    ui->listEmptyLabel->setVisible(!hasExercises);

    ui->_langEn->setChecked(true);

    connect(ui->_list->selectionModel(),
          SIGNAL(selectionChanged(QItemSelection,QItemSelection)),
          this, SLOT(OnSelectionChanged(QItemSelection)));
    connect(ui->_back, &QPushButton::clicked, this, &FormExercises::onBackClicked);
    connect(ui->_list, &QAbstractItemView::clicked, this, &FormExercises::onListActivated);
    connect(ui->_list, &QAbstractItemView::activated, this, &FormExercises::onListActivated);
    connect(ui->_langEn, &QToolButton::toggled, this, [this](bool checked) {
        if (checked) {
            setLanguage(0);
        }
    });
    connect(ui->_langRu, &QToolButton::toggled, this, [this](bool checked) {
        if (checked) {
            setLanguage(1);
        }
    });

    ui->rootLayout->setStretch(0, 0);
    ui->rootLayout->setStretch(1, 1);

    VmtTheme::applyThemedWidgets(this);
    applyTheme();

    ui->_text->setHtml("<H3>Please select exercise</H3>");
    ui->_text_ru->setHtml("<H3>Пожалуйста выберете упражнение</H3>");
    ui->_ok->setVisible(false);
    ui->_open->setVisible(false);

    updateDetailState();
    updateResponsiveLayout();
}

void FormExercises::applyTheme()
{
    setStyleIfChanged(this, QStringLiteral(
        "QWidget#FormExercises { background-color: %1; color: %2; }"
        "QWidget#placeholderPage, QWidget#enPage, QWidget#ruPage, QWidget#detailTopBar"
        " { background-color: transparent; border: none; }"
        "QLabel#listTitle, QLabel#detailTitle { color: %2; font-size: %3px; font-weight: 500;"
        " background: transparent; border: none; }"
        "QLabel#listSubtitle, QLabel#placeholderBody { color: %4; font-size: 14px;"
        " background: transparent; border: none; }"
        "QLabel#listEmptyLabel { color: %4; font-size: 14px;"
        " background: transparent; border: none; }"
        "QLabel#_placeholderTitle { color: %2; font-size: 20px; font-weight: 500;"
        " background: transparent; border: none; }"
        "QLabel#_placeholderIcon { background: transparent; border: none; }"
        "QWidget#langSwitch { background-color: %5; border: 1px solid %6; border-radius: 20px; }"
        "QToolButton#_langEn, QToolButton#_langRu { background-color: transparent; color: %4;"
        " border: none; border-radius: 16px; padding: 8px 14px; font-weight: 600;"
        " min-width: 20px; min-height: 22px; }"
        "QToolButton#_langEn:hover, QToolButton#_langRu:hover { background-color: %7; color: %2; }"
        "QToolButton#_langEn:checked, QToolButton#_langRu:checked { background-color: %8; color: %9; }"
        "QWidget#actionsDivider { background-color: %6; border: none; }")
        .arg(VmtTheme::colorName(VmtTheme::background()),
             VmtTheme::colorName(VmtTheme::onSurface()))
        .arg(VmtTheme::fontPixels(VmtTheme::TypeStyle::HeadlineSmall))
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()))
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::outlineVariant()),
             VmtTheme::colorName(VmtTheme::surfaceContainerHighest()),
             VmtTheme::colorName(VmtTheme::primaryContainer()),
             VmtTheme::colorName(VmtTheme::onPrimaryContainer())));

    setStyleIfChanged(ui->listPane, VmtTheme::cardStyle());
    setStyleIfChanged(ui->detailPane, VmtTheme::cardStyle());
    setStyleIfChanged(ui->_list, VmtTheme::listSurfaceStyle());
    // QStackedWidget and QTextEdit derive from QFrame, so the ancestor card
    // stylesheet would otherwise draw card borders around them as well.
    setStyleIfChanged(ui->_contentStack,
                      QStringLiteral("QStackedWidget { background: transparent; border: none;"
                                     " border-radius: 0; }"));

    const QString readerStyle = QStringLiteral(
        "QTextEdit { background-color: %1; color: %2; border: 1px solid %3; border-radius: 12px;"
        " padding: 18px 20px; font-size: 15px; selection-background-color: %4;"
        " selection-color: %5; }")
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerLowest()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()),
             VmtTheme::colorName(VmtTheme::primary()),
             VmtTheme::colorName(VmtTheme::onPrimary()));
    setStyleIfChanged(ui->_text, readerStyle);
    setStyleIfChanged(ui->_text_ru, readerStyle);

    QFont readerFont(VmtTheme::fontFamily());
    readerFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::BodyLarge));
    ui->_text->document()->setDefaultFont(readerFont);
    ui->_text_ru->document()->setDefaultFont(readerFont);

    setStyleIfChanged(ui->_back, VmtTheme::textButtonStyle());
    setStyleIfChanged(ui->_ok, VmtTheme::primaryButtonStyle());
    setStyleIfChanged(ui->_open, VmtTheme::outlinedButtonStyle());

    ui->_back->setIcon(VmtIcons::themedIcon(QStringLiteral("chevron_left"), VmtTheme::primary()));
    ui->_ok->setIcon(VmtIcons::themedIcon(QStringLiteral("play_arrow"), VmtTheme::onPrimary()));
    ui->_open->setIcon(VmtIcons::themedIcon(QStringLiteral("folder_open"), VmtTheme::primary()));
    ui->_back->setIconSize(QSize(20, 20));
    ui->_ok->setIconSize(QSize(20, 20));
    ui->_open->setIconSize(QSize(20, 20));

    ui->_placeholderIcon->setPixmap(
        VmtIcons::themedPixmap(QStringLiteral("school"), VmtTheme::primary(), 72));

    if (ui->_list->viewport()) {
        ui->_list->viewport()->update();
    }
    updateDetailState();
}

void FormExercises::scheduleThemeRefresh()
{
    if (_themeRefreshPending) {
        return;
    }
    _themeRefreshPending = true;
    QTimer::singleShot(0, this, [this]() {
        _themeRefreshPending = false;
        applyTheme();
    });
}

bool FormExercises::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::ThemeChange) {
        scheduleThemeRefresh();
    }
    return result;
}

void FormExercises::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void FormExercises::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateResponsiveLayout();
}

void FormExercises::updateResponsiveLayout()
{
    const int breakpoint = breakpointForWidth(width());
    const bool wasCompact = (_breakpoint == 0);
    const bool breakpointChanged = (breakpoint != _breakpoint);
    _breakpoint = breakpoint;
    const bool compact = (breakpoint == 0);

    // Entering compact mode from a two-pane layout keeps the detail open when
    // an exercise was already selected, otherwise the list is shown first.
    if (compact && !wasCompact) {
        _compactShowDetail = _hasSelection;
    }

    if (compact) {
        ui->listPane->setMinimumWidth(0);
        ui->listPane->setMaximumWidth(QWIDGETSIZE_MAX);
        ui->listPane->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    } else {
        ui->listPane->setFixedWidth(breakpoint == 1 ? 272 : 320);
    }

    const int margin = compact ? 16 : (breakpoint == 1 ? 20 : 24);
    ui->rootLayout->setContentsMargins(margin, margin, margin, margin);
    ui->rootLayout->setSpacing(compact ? 0 : (breakpoint == 1 ? 16 : 24));

    const int detailMargin = breakpoint == 2 ? 24 : 16;
    ui->detailPaneLayout->setContentsMargins(detailMargin, detailMargin, detailMargin, detailMargin);

    ui->detailTopBar->setVisible(compact);

    const bool showList = compact ? !(_compactShowDetail && _hasSelection) : true;
    const bool showDetail = compact ? (_compactShowDetail && _hasSelection) : true;
    ui->listPane->setVisible(showList);
    ui->detailPane->setVisible(showDetail);

    if (!_actionsBuilt || _actionsCompact != compact) {
        updateActionsLayout(compact);
        _actionsBuilt = true;
        _actionsCompact = compact;
    }

    Q_UNUSED(breakpointChanged);
}

void FormExercises::updateActionsLayout(bool compact)
{
    while (QLayoutItem *item = ui->actionsLayout->takeAt(0)) {
        delete item;
    }
    for (int column = 0; column < 3; ++column) {
        ui->actionsLayout->setColumnStretch(column, 0);
    }

    if (compact) {
        ui->actionsLayout->addWidget(ui->_ok, 0, 0);
        ui->actionsLayout->addWidget(ui->_open, 1, 0);
        ui->_ok->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        ui->_open->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    } else {
        ui->actionsLayout->addItem(
            new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum), 0, 0);
        ui->actionsLayout->addWidget(ui->_open, 0, 1);
        ui->actionsLayout->addWidget(ui->_ok, 0, 2);
        ui->_ok->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        ui->_open->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    }
    ui->actionsLayout->setColumnStretch(0, 1);
}

void FormExercises::updateDetailState()
{
    ui->_ok->setVisible(_hasSelection);
    ui->_open->setVisible(_hasSelection);
    ui->actionsDivider->setVisible(_hasSelection);
    ui->_langEn->setVisible(_hasSelection);
    ui->_langRu->setVisible(_hasSelection);
    ui->_statusChip->setVisible(_hasSelection);

    if (!_hasSelection || !_exercise) {
        ui->_contentStack->setCurrentIndex(0);
        ui->_detailTitle->setText(tr("Exercise details"));
        return;
    }

    ui->_contentStack->setCurrentIndex(_language == 1 ? 2 : 1);
    ui->_detailTitle->setText(tr("Exercise %1").arg(_exercise->GetIndex()));

    const bool completed = _exercise->GetCompleted();
    ui->_statusChip->setText(completed ? tr("Completed") : tr("Not started"));
    ui->_statusChip->setStyleSheet(QStringLiteral(
        "QLabel { background-color: %1; color: %2; border-radius: 12px;"
        " padding: 4px 12px; font-size: %3px; font-weight: 600; }")
        .arg(completed ? VmtTheme::colorName(VmtTheme::successContainer())
                       : VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             completed ? VmtTheme::colorName(VmtTheme::onSuccessContainer())
                       : VmtTheme::colorName(VmtTheme::onSurfaceVariant()))
        .arg(VmtTheme::fontPixels(VmtTheme::TypeStyle::LabelMedium)));
}

void FormExercises::setLanguage(int language)
{
    _language = language;
    if (_hasSelection) {
        ui->_contentStack->setCurrentIndex(language == 1 ? 2 : 1);
    }
}

void FormExercises::onListActivated(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }
    // Re-open the detail when the already selected row is clicked again.
    _compactShowDetail = true;
    updateResponsiveLayout();
}

void FormExercises::onBackClicked()
{
    _compactShowDetail = false;
    updateResponsiveLayout();
    ui->_list->setFocus(Qt::OtherFocusReason);
}

void FormExercises::OnSelectionChanged(const QItemSelection& selection){
   if(selection.indexes().isEmpty()) {
       ui->_text->setHtml("<H3>Please select exercise</H3>");
       ui->_text_ru->setHtml("<H3>Пожалуйста выберете упражнение</H3>");
       _hasSelection = false;
       _compactShowDetail = false;
       updateDetailState();
       updateResponsiveLayout();
   } else {
       const int index = selection.indexes().first().row();
       int i=0;
       bool found = false;

       for(std::shared_ptr<Exercise> ex:Configuration::GetInstance().GetExercises()){
           if(i==index){
               _exercise = ex;
               _hasSelection = true;
               _compactShowDetail = true;
               ui->_detailTitle->setText(tr("Exercise %1").arg(ex->GetIndex()));
               ui->_text->setHtml(ex->GetTextEn());
               ui->_text_ru->setHtml(ex->GetTextRu());
               found = true;
               break;
           }
           i++;
       }

       if (!found) {
           _hasSelection = false;
           _compactShowDetail = false;
       }
       updateDetailState();
       updateResponsiveLayout();
   }
}


void FormExercises::BeforeChange(std::shared_ptr<UIStateData> state_data){


    UIStateExercisesData *data = dynamic_cast<UIStateExercisesData*>(state_data.get());
    if(data){
//        state_data->SetName(ui->text_project_name->text());

//        Save();
    }


}

QAbstractItemModel *FormExercises::createModel()
{
    QStandardItemModel *model = new QStandardItemModel(this);
    QList<QStandardItem *> listItem;


    for(std::shared_ptr<Exercise> ex : Configuration::GetInstance().GetExercises()){
        QStandardItem *item = new QStandardItem();
        const bool completed = ex->GetCompleted();

        item->setText(tr("Exercise %1").arg(ex->GetIndex()));
        item->setData(ex->GetIndex(), kIndexRole);
        item->setData(completed, kCompletedRole);
        item->setData(completed ? tr("Completed") : tr("Not started"), Qt::ToolTipRole);
        item->setIcon(completed
            ? VmtIcons::themedIcon(QStringLiteral("check_circle"), VmtTheme::success())
            : VmtIcons::themedIcon(QStringLiteral("play_circle"), VmtTheme::onSurfaceVariant()));
        item->setEditable(false);
        item->setDragEnabled(false);
        item->setDropEnabled(false);
        item->setSelectable(true);
        item->setCheckable(false);
        item->setRowCount(0);
        listItem << item;
    }
    model->appendColumn(listItem);

return model;

}

void FormExercises::AfterUndo(std::shared_ptr<UIStateData> state_data) {
    UIStateExercisesData *data = dynamic_cast<UIStateExercisesData*>(state_data.get());
    if(data){
 //       ui->text_project_name->setText(VMTProject::GetInstance().GetName());//data->name);
 //       ui->text_project_location->setText(VMTProject::GetInstance().GetLocation());//data->location);
 //       ui->text_alphabit->setText(VMTProject::GetInstance().GetAlphabit()->ToString());//data->alphabit);
 //       Check();
    }
}

FormExercises::~FormExercises()
{
    delete ui;
}

void FormExercises::on__ok_clicked()
{
    if( VMTProject::GetInstance().GetUndoManager())
        VMTProject::GetInstance().GetUndoManager()->Clear();
    VMTProject::GetInstance().GetName() = "Exercise "+QString::number(_exercise->GetIndex());;
    VMTProject::GetInstance().GetLocation() = Configuration::GetInstance().GetDefaultLocation();
    VMTProject::GetInstance().GetAlphabit()->ReplaceString(_exercise->GetAlphabit());
    VMTProject::GetInstance().SetExercise(_exercise);
    _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
}

bool FormExercises::OpenProject(QString &file){
    if (VMTJsonSerializer::isJsonPath(file)) {
        VMTJsonSerializer json(file);
        if (!json.deserialize(&VMTProject::GetInstance())) {
            return false;
        }
    } else {
        VMTSerializer serializer(file);
        serializer.Deserialize(&VMTProject::GetInstance());
    }
    VMTProject::GetInstance().GetUndoManager()->Clear();

    QFileInfo file_info(file);
    VMTProject::GetInstance().GetLocation() = file_info.absoluteDir().absolutePath();
    VMTProject::GetInstance().GetName() = file_info.baseName();

    return true;
}


void FormExercises::on__open_clicked()
{
    QFileDialog dlg;
    dlg.setWindowTitle("Open Virtual Machine Project");
    dlg.setAcceptMode(QFileDialog::AcceptOpen);
    dlg.setFileMode(QFileDialog::ExistingFile);
    dlg.setViewMode(QFileDialog::List);
    QStringList filters;
    filters <<"Any files (*)"
            <<"Turing machine files (*.jdtp)"
            <<"JSON projects (*.vmt.json *.json)";
    dlg.setOption(QFileDialog::HideNameFilterDetails,false);
    dlg.setNameFilters(filters);
    dlg.resize(QApplication::primaryScreen()->availableSize());
    if(dlg.exec()==QDialog::Accepted)
    {
        QStringList fileName=dlg.selectedFiles();

        if(fileName.length()>0){
            QString file = fileName[0];
            if(file.length()>0){
                if(OpenProject(file)){
                    if( VMTProject::GetInstance().GetUndoManager())
                        VMTProject::GetInstance().GetUndoManager()->Clear();
                    VMTProject::GetInstance().GetAlphabit()->ReplaceString(_exercise->GetAlphabit());
                    VMTProject::GetInstance().SetExercise(_exercise);
                    Configuration::GetInstance().AddRecentProject(file);
                    Configuration::GetInstance().Save();
                    _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
                }
            }
        }
    }
}
