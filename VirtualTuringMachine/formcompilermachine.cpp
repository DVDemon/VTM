#include "formcompilermachine.h"
#include "ui_formcompilermachine.h"
#include "formeditorwidget.h"
#include "vmtproject.h"
#include "vmtactions/vmtactiontranslate.h"
#include "vmticons.h"
#include "vmttheme.h"

#include <QBrush>
#include <QEvent>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QListView>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSplitter>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>

namespace {

// Above this logical width the problems panel docks to the right instead of
// taking the bottom strip. It is slightly below the default 1200 px window so
// the default window already gets the side-panel layout after window margins.
constexpr int kVeryWideBreakpoint = 1120;

QString scopedCardStyle(const char* objectName)
{
    return QStringLiteral("QFrame#%1 { background-color: %2; border: 1px solid %3; border-radius: 16px; }")
        .arg(QString::fromLatin1(objectName),
             VmtTheme::colorName(VmtTheme::surfaceContainerLow()),
             VmtTheme::colorName(VmtTheme::outlineVariant()));
}

QString pillToggleStyle()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 18px; padding: 8px 14px; font-weight: 500; }"
               "QToolButton:hover { background-color: %4; }"
               "QToolButton:checked { background-color: %5; color: %6; border-color: %5; }")
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()),
             VmtTheme::colorName(VmtTheme::surfaceContainerHighest()),
             VmtTheme::colorName(VmtTheme::primaryContainer()),
             VmtTheme::colorName(VmtTheme::onPrimaryContainer()));
}

QString mutedLabelStyle()
{
    return QStringLiteral("QLabel { color: %1; font-size: 12px; background: transparent; }")
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
}

} // namespace

FormCompilerMachine::FormCompilerMachine(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormCompilerMachine)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);
    configureMaterialUi();

    ui->widget_editor->SetEnvironment(this);
    connect(ui->widget_editor, &FormEditorWidget::zoomChanged, this,
            [this](int zoom) {
                if (_controller) {
                    _controller->SyncZoom(zoom);
                }
            });

    _uiReady = true;
    applyTheme();
    updateProblemsState(false);
}

void FormCompilerMachine::configureMaterialUi()
{
    ui->splitter->setChildrenCollapsible(false);
    ui->splitter->setHandleWidth(8);
    ui->splitter->setOpaqueResize(true);

    ui->widget_editor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->list_errors->setIconSize(QSize(20, 20));
    ui->list_errors->setWordWrap(true);
    ui->list_errors->setResizeMode(QListView::Adjust);
    ui->list_errors->setTextElideMode(Qt::ElideNone);
    ui->list_errors->setSpacing(2);
    ui->list_errors->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    ui->problemsToggle->setToolTip(tr("Show or hide the problems panel"));
    ui->problemsToggle->setAccessibleName(tr("Toggle problems"));
    ui->problemsStack->setCurrentIndex(1);

    connect(ui->problemsToggle, &QToolButton::toggled,
            this, &FormCompilerMachine::onProblemsToggle);
}

FormCompilerMachine::Breakpoint FormCompilerMachine::breakpointForWidth(int logicalWidth)
{
    if (logicalWidth >= 840) {
        return Breakpoint::Expanded;
    }
    if (logicalWidth >= 600) {
        return Breakpoint::Medium;
    }
    return Breakpoint::Compact;
}

void FormCompilerMachine::applyTheme()
{
    if (!_uiReady || _applyingTheme) {
        return;
    }
    _applyingTheme = true;

    ui->editorCard->setStyleSheet(scopedCardStyle("editorCard"));
    ui->problemsPanel->setStyleSheet(scopedCardStyle("problemsPanel"));
    ui->list_errors->setStyleSheet(VmtTheme::listSurfaceStyle());

    ui->editorTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->problemsTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->problemsCount->setStyleSheet(mutedLabelStyle());
    ui->emptyTitle->setStyleSheet(
        QStringLiteral("QLabel { color: %1; font-size: 16px; font-weight: 500; background: transparent; }")
            .arg(VmtTheme::colorName(VmtTheme::onSurface())));
    ui->emptyHint->setStyleSheet(
        QStringLiteral("QLabel { color: %1; font-size: 13px; background: transparent; }")
            .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant())));
    ui->emptyIcon->setPixmap(VmtIcons::themedPixmap(QStringLiteral("check_circle"),
                                                    VmtTheme::success(), 40));

    ui->problemsToggle->setStyleSheet(pillToggleStyle());
    const bool hasErrors = !_errors.empty();
    ui->problemsToggle->setIcon(VmtIcons::themedIcon(hasErrors ? QStringLiteral("error")
                                                                : QStringLiteral("check_circle"),
                                                     hasErrors ? VmtTheme::error()
                                                               : VmtTheme::success()));

    for (int row = 0; row < ui->list_errors->count(); ++row) {
        styleProblemItem(ui->list_errors->item(row));
    }

    ui->widget_editor->applyTheme();

    _applyingTheme = false;
}

void FormCompilerMachine::styleProblemItem(QListWidgetItem *item) const
{
    if (!item) {
        return;
    }
    item->setIcon(VmtIcons::themedIcon(QStringLiteral("error"), VmtTheme::error()));
    item->setForeground(QBrush(VmtTheme::error()));
    if (item->toolTip().isEmpty()) {
        item->setToolTip(item->text());
    }
}

void FormCompilerMachine::updateProblemsState(bool autoReveal)
{
    if (!_uiReady) {
        return;
    }
    const int count = static_cast<int>(_errors.size());
    const bool hasErrors = count > 0;
    if (count == 0) {
        ui->problemsCount->setText(tr("No problems"));
        ui->problemsToggle->setText(tr("Problems"));
    } else if (count == 1) {
        ui->problemsCount->setText(tr("1 problem"));
        ui->problemsToggle->setText(tr("Problems (1)"));
    } else {
        ui->problemsCount->setText(tr("%1 problems").arg(count));
        ui->problemsToggle->setText(tr("Problems (%1)").arg(count));
    }
    ui->problemsStack->setCurrentIndex(hasErrors ? 0 : 1);
    ui->problemsToggle->setIcon(VmtIcons::themedIcon(hasErrors ? QStringLiteral("error")
                                                                : QStringLiteral("check_circle"),
                                                     hasErrors ? VmtTheme::error()
                                                               : VmtTheme::success()));

    if (autoReveal) {
        const Breakpoint bp = breakpointForWidth(width());
        if (bp != Breakpoint::Expanded) {
            _problemsOpen = hasErrors;
        }
    }
    updateAdaptiveLayout(true);
}

void FormCompilerMachine::updateAdaptiveLayout(bool resetSizes)
{
    if (!_uiReady) {
        return;
    }

    const int logicalWidth = width();
    const Breakpoint bp = breakpointForWidth(logicalWidth);
    _breakpoint = bp;
    const bool expanded = (bp == Breakpoint::Expanded);
    const bool compact = (bp == Breakpoint::Compact);
    const bool horizontal = expanded && logicalWidth >= kVeryWideBreakpoint;

    const int side = compact ? 8 : (expanded ? 16 : 12);
    const int vertical = compact ? 8 : (expanded ? 12 : 10);
    ui->rootLayout->setContentsMargins(side, vertical, side, vertical);
    ui->rootLayout->setSpacing(compact ? 8 : 10);
    ui->widget_editor->setMinimumHeight(compact ? 90 : 120);

    ui->problemsToggle->setVisible(!expanded);
    {
        const QSignalBlocker blocker(ui->problemsToggle);
        ui->problemsToggle->setChecked(_problemsOpen);
    }

    const bool panelVisible = expanded || _problemsOpen;
    ui->problemsPanel->setVisible(panelVisible);

    const Qt::Orientation orientation = horizontal ? Qt::Horizontal : Qt::Vertical;
    if (ui->splitter->orientation() != orientation) {
        ui->splitter->setOrientation(orientation);
    }
    ui->splitter->setStretchFactor(0, 1);
    ui->splitter->setStretchFactor(1, 0);
    ui->problemsPanel->setMinimumWidth(horizontal ? 280 : 0);
    ui->problemsPanel->setMaximumWidth(horizontal ? 380 : QWIDGETSIZE_MAX);
    ui->problemsPanel->setMinimumHeight(horizontal ? 0 : 96);
    ui->problemsPanel->setMaximumHeight(QWIDGETSIZE_MAX);

    const int key = static_cast<int>(bp) * 100 + (horizontal ? 10 : 0) + (panelVisible ? 1 : 0);
    if (resetSizes || key != _layoutKey) {
        _layoutKey = key;
        applySplitterSizes(horizontal, expanded);
    }
}

void FormCompilerMachine::applySplitterSizes(bool horizontal, bool expanded)
{
    const int total = horizontal ? ui->splitter->width() : ui->splitter->height();
    if (total <= 0) {
        return;
    }

    int editorSize = 0;
    int panelSize = 0;
    if (horizontal) {
        panelSize = qBound(280, total / 3, 380);
        if (panelSize > total - 260) {
            panelSize = qMax(220, total - 260);
        }
        editorSize = qMax(180, total - panelSize);
    } else {
        if (expanded) {
            panelSize = qBound(200, total / 3, 260);
        } else {
            panelSize = qBound(140, (total * 2) / 5, 220);
        }
        panelSize = qMin(panelSize, qMax(90, total - 130));
        editorSize = qMax(90, total - panelSize);
    }
    ui->splitter->setSizes(QList<int>() << editorSize << panelSize);
}

void FormCompilerMachine::onProblemsToggle(bool checked)
{
    _problemsOpen = checked;
    updateAdaptiveLayout(true);
}

void FormCompilerMachine::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (_uiReady &&
        (event->type() == QEvent::PaletteChange ||
         event->type() == QEvent::ApplicationPaletteChange ||
         event->type() == QEvent::StyleChange)) {
        applyTheme();
    }
}

void FormCompilerMachine::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateAdaptiveLayout(false);
}

void FormCompilerMachine::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!_firstShowHandled) {
        _firstShowHandled = true;
        QTimer::singleShot(0, this, [this]() { updateAdaptiveLayout(true); });
    }
}

void FormCompilerMachine::BeforeChange(std::shared_ptr<UIStateData>){
    qDebug() << "Clear errors";
    ClearErrors();
}

void FormCompilerMachine::ClearErrors(){
    for(auto cm: VMTProject::GetInstance().GetMachines()){
        for(std::shared_ptr<IVMTMachine> m: cm->GetMachineCollection()){
            m->SetError(false);
        }
        for(const std::weak_ptr<IVMTTransition> &t: cm->GetOutgoingTransitions()){
            if(auto t_ptr = t.lock()){
                t_ptr->SetError(false);
            }
        }
    }
}

void FormCompilerMachine::AfterUndo(std::shared_ptr<UIStateData>) {

}

void FormCompilerMachine::ChangeZoom(int zoom){
    ui->widget_editor->SetZoom(zoom);
}

void FormCompilerMachine::EnableActionHint([[maybe_unused]] const QString &hint,[[maybe_unused]] QPixmap& img) {};
void FormCompilerMachine::DisableActionHint(){};
void FormCompilerMachine::DisableAlphabit(){}
void FormCompilerMachine::DisableCalculator() {}
void FormCompilerMachine::EnableAlphabit([[maybe_unused]] IVMTAlphabitSource*,const QString& ,[[maybe_unused]] QPixmap & ){}
void FormCompilerMachine::EnableCalculator([[maybe_unused]] std::shared_ptr<IVMTMachine> ){}
void FormCompilerMachine::EnableAnimation([[maybe_unused]] bool enable){};

UICanvas& FormCompilerMachine::GetGraphics(){
    return  ui->widget_editor->GetCanvas();
}

std::weak_ptr<VMTComplexMachine> FormCompilerMachine::GetMachine(){
    return std::weak_ptr<VMTComplexMachine>(ui->widget_editor->GetComplexMachine());
}

void FormCompilerMachine::Repaint([[maybe_unused]] const QRect& rect){
    ui->widget_editor->update();
}

void FormCompilerMachine::MoveInScreen(QPoint &&shift){
    ui->widget_editor->GetCanvas().MoveInScreen(shift);
}

void FormCompilerMachine::Move(QPoint &&shift){
    ui->widget_editor->GetCanvas().Move(shift);
}

void FormCompilerMachine::SetMachine(std::shared_ptr<VMTComplexMachine> machine){
    ui->widget_editor->SetComplexMachine(machine);
}
void FormCompilerMachine::OnLoaded(){
    Check();
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionTranslate(this)));
}

void FormCompilerMachine::SetAction(std::shared_ptr<IVMTAction> action){
 if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Cancel(this);
 ui->widget_editor->GetAction() = action;
 if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Enable(this);
}

bool FormCompilerMachine::HasErrors(){
    return !_errors.empty();
}

void FormCompilerMachine::Check(){
    std::vector<std::shared_ptr<VMTComplexMachine>>   to_go;

    for(auto m: VMTProject::GetInstance().GetMachines())
        to_go.push_back(m);

    while(to_go.size()>0){
        std::shared_ptr<VMTComplexMachine> complex_machine = to_go.at(0);

        CheckStart(complex_machine);
        CheckFinish(complex_machine);
        CheckConnection(complex_machine);
        CheckAllCases(complex_machine);
        CheckDublicate(complex_machine);
        to_go.erase(to_go.begin());
    }

    for(VMTError* err: _errors){
        ui->list_errors->addItem(err->GetMessage());
        styleProblemItem(ui->list_errors->item(ui->list_errors->count() - 1));
    }

    if(_errors.size()>0) {
        ui->list_errors->item(0)->setSelected(true);
        on_list_errors_currentRowChanged(0);
    }

    updateProblemsState(true);
}


void FormCompilerMachine::CheckStart(std::shared_ptr<VMTComplexMachine> complex_machine){
    int count=0;

    for(std::shared_ptr<IVMTMachine> m: complex_machine->GetMachineCollection()){
        if(m->GetID()==IVMTMachine::MachineType::MT_START){
            count ++;
        }
    }

    if(count==0) _errors.push_back(new VMTError(complex_machine,QString("No start machine found in %1").arg(complex_machine->GetName())));
    if(count>1) _errors.push_back(new VMTError(complex_machine,QString("Oney one start machine should be in %1, now=%2").arg(complex_machine->GetName(),QString::number(count))));
}

void FormCompilerMachine::CheckFinish(std::shared_ptr<VMTComplexMachine> complex_machine){
    int count=0;

    for(std::shared_ptr<IVMTMachine> m: complex_machine->GetMachineCollection()){
        if(m->GetID()==IVMTMachine::MachineType::MT_FINISH){
            count ++;
        }
    }

    if(count==0) this->_errors.push_back(new VMTError(complex_machine,QString("No finish machine found in %1").arg(complex_machine->GetName())));
}

void FormCompilerMachine::CheckConnection(std::shared_ptr<VMTComplexMachine> complex_machine){
    for(std::shared_ptr<IVMTMachine> m: complex_machine->GetMachineCollection()){
        if(m->GetID()==IVMTMachine::MachineType::MT_START){
            if(m->GetIncomingTransitions().size()>0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("No incoming transition allowed for start machine in %1").arg(complex_machine->GetName()),m));
        } else {
            if(m->GetIncomingTransitions().size()==0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("No incoming transition found for %1 machine in %2").arg(m->GetName(),complex_machine->GetName()),m));

        }

        if(m->GetID()==IVMTMachine::MachineType::MT_FINISH){
            if(m->GetOutgoingTransitions().size()>0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("No outgoing transition allowed for finish machine in %1").arg(complex_machine->GetName()),m));
        } else {
            if(m->GetOutgoingTransitions().size()==0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("No outgoing transition found for %1 machine in %2").arg(m->GetName(),complex_machine->GetName()),m));

        }


    }
}

void FormCompilerMachine::CheckAllCases(std::shared_ptr<VMTComplexMachine> complex_machine){
    for(std::shared_ptr<IVMTMachine> m: complex_machine->GetMachineCollection()){
        if(m->GetID()!=IVMTMachine::MachineType::MT_FINISH){
            QString all_str=complex_machine->GetAlphabit()->ToString();

            for(std::weak_ptr<IVMTTransition> t: m->GetOutgoingTransitions()){
                if(auto t_ptr = t.lock()){
                    QString tr_str = t_ptr->GetConditions().GetAsString();
                    for(QChar c:tr_str){
                        for(int i=0;i<all_str.length();){
                            if(all_str[i]==c) all_str.remove(i,1);
                            else i++;
                        }
                    }
                }
            }

            if(all_str.length()>0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("No outgoing transition from %1 machine in %2 for signs '%3'").arg(m->GetName(),complex_machine->GetName(),all_str),m));
        }
    }


}

void FormCompilerMachine::CheckDublicate(std::shared_ptr<VMTComplexMachine> complex_machine){
    for(std::shared_ptr<IVMTMachine> m: complex_machine->GetMachineCollection()){

        if(m->GetID()!=IVMTMachine::MachineType::MT_FINISH){
            QString all_str;
            QString dublicate;
            for(std::weak_ptr<IVMTTransition> t: m->GetOutgoingTransitions()){
                if(auto t_ptr = t.lock()){
                    QString tr_str = t_ptr->GetConditions().GetAsString();
                    for(QChar c:tr_str){
                        if(all_str.indexOf(c)>=0){
                            dublicate.append(c);
                        } else all_str.append(c);
                    }
                }
            }

            if(dublicate.length()>0)
                _errors.push_back(new VMTErrorMachine(complex_machine,QString("More then one outgoing transition from %1 machine in %2 for signs '%3'").arg(m->GetName(),complex_machine->GetName(),dublicate),m));

        }
    }
}

FormCompilerMachine::~FormCompilerMachine()
{
    _uiReady = false;
    //ClearErrors();
    delete ui;
}



void FormCompilerMachine::on_list_errors_currentRowChanged(int currentRow)
{
    qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged";
    ClearErrors();

    if(currentRow>=0 && currentRow < static_cast<int>(_errors.size())){
        qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged::Select";

        VMTError* err= _errors[currentRow];
        ui->widget_editor->SetComplexMachine(err->GetMachine());
        qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged::Deselect";

        if(! ui->widget_editor->GetComplexMachine()) qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged::No complex machine";
        if(ui->widget_editor->GetComplexMachine()) {
            ui->widget_editor->GetComplexMachine()->DeselectAll();
        }

        qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged::Highlight";

        if(err->GetErrorMachine()){
            err->GetErrorMachine()->SetError(true);
            QPoint point = err->GetErrorMachine()->GetCenter();

            ui->widget_editor->GetCanvas().SetCenter(point,ui->widget_editor->size());
        } else
        if(err->GetErrorTransition()){
            err->GetErrorTransition()->SetError(true);
            QPoint point = err->GetErrorTransition()->GetBounds().center();

            ui->widget_editor->GetCanvas().SetCenter(point,ui->widget_editor->size());
        }
        qDebug() << "FormCompilerMachine::on_list_errors_currentRowChanged::done";
        ui->widget_editor->update();
    }
}
