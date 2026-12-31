#include "formdebugermachine.h"
#include "vmticons.h"
#include "ui_formdebugermachine.h"
#include "formeditorwidget.h"
#include "vmtproject.h"
#include "vmtactions/vmtactiontranslate.h"
#include "screentools.h"
#include "vmttheme.h"
#include "configuration.h"

#include <QBrush>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListView>
#include <QMessageBox>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QToolButton>

namespace {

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
               "QToolButton:checked { background-color: %5; color: %6; border-color: %5; }"
               "QToolButton:disabled { color: %7; }")
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()),
             VmtTheme::colorName(VmtTheme::surfaceContainerHighest()),
             VmtTheme::colorName(VmtTheme::primaryContainer()),
             VmtTheme::colorName(VmtTheme::onPrimaryContainer()),
             VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
}

QString mutedLabelStyle()
{
    return QStringLiteral("QLabel { color: %1; font-size: 12px; background: transparent; }")
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
}

QString emptyLabelStyle()
{
    return QStringLiteral("QLabel { color: %1; font-size: 13px; background: transparent; }")
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
}

} // namespace

FormDebugerMachine::FormDebugerMachine(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormDebugerMachine),
    _current_test(0),
    _debugger(VMTProject::GetInstance().GetAlphabit(),VMTProject::GetInstance().GetCurrentMachine()),
    _model(nullptr)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);

    configureMaterialUi();

    ui->widget_line->SetLine(_debugger.GetLine());
    ui->widget_editor->SetEnvironment(this);
    connect(ui->widget_editor, &FormEditorWidget::zoomChanged, this,
            [this](int zoom) {
                if (_controller) {
                    _controller->SyncZoom(zoom);
                }
            });
    ui->widget_editor->SetComplexMachine( _debugger.GetComplexMachine());
    ui->widget_editor->GetComplexMachine()->DeselectAll();

    _stop = false;

    _testsActive = VMTProject::GetInstance().IsTestMode();
    if(_testsActive){
        ui->widget_line->SetTestMode();
        _model = createModel();
        ui->_test_list->setModel(_model);
        const bool hasTests = _model && _model->rowCount() > 0;
        ui->_test_list->setVisible(hasTests);
        ui->testsEmpty->setVisible(!hasTests);
    }else {
        ui->_tests_frame->setVisible(false);
        ui->testsColumn->setVisible(false);
    }
    updateTestsHeader();

    ScreenTools st;

    st.ResizeButton(ui->button_left);
    st.ResizeButton(ui->button_left_page);
    st.ResizeButton(ui->button_right);
    st.ResizeButton(ui->button_right_page);

    _uiReady = true;
    applyTheme();
    updateAdaptiveLayout();
    updateTapeHead();
}

FormDebugerMachine::Breakpoint FormDebugerMachine::breakpointForWidth(int logicalWidth)
{
    if (logicalWidth >= 840) {
        return Breakpoint::Expanded;
    }
    if (logicalWidth >= 600) {
        return Breakpoint::Medium;
    }
    return Breakpoint::Compact;
}

void FormDebugerMachine::configureMaterialUi()
{
    ui->widget_line->setHeaderVisible(false);
    ui->widget_editor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->testsToggle->setIconSize(QSize(18, 18));
    ui->testsToggle->setCheckable(true);
    ui->testsToggle->setChecked(false);
    ui->testsToggle->setToolTip(tr("Show or hide the test sheet"));
    ui->testsToggle->setAccessibleName(tr("Toggle tests"));
    ui->_test_list->setIconSize(QSize(22, 22));
    ui->testsEmpty->setAlignment(Qt::AlignCenter);
    ui->testsEmpty->setWordWrap(true);

    const struct {
        QToolButton* button;
        const char* icon;
        const char* tooltip;
    } navButtons[] = {
        { ui->button_left_page, "first_page", "First page of the tape" },
        { ui->button_left, "chevron_left", "Move head left" },
        { ui->button_right, "chevron_right", "Move head right" },
        { ui->button_right_page, "last_page", "Next page of the tape" },
    };
    for (const auto& entry : navButtons) {
        entry.button->setIconSize(QSize(24, 24));
        entry.button->setToolTip(tr(entry.tooltip));
        entry.button->setAccessibleName(tr(entry.tooltip));
        entry.button->setCursor(Qt::PointingHandCursor);
    }

    connect(ui->testsToggle, &QToolButton::toggled,
            this, &FormDebugerMachine::onTestsToggle);
    connect(ui->widget_line, &FormLineWidget::headChanged,
            this, [this]() { updateTapeHead(); });
    ui->editorColumn->installEventFilter(this);
}

void FormDebugerMachine::applyTheme()
{
    if (!_uiReady || _applyingTheme) {
        return;
    }
    _applyingTheme = true;

    const QString card = scopedCardStyle("editorCard");
    ui->editorCard->setStyleSheet(card);
    ui->tapePanel->setStyleSheet(scopedCardStyle("tapePanel"));
    ui->_tests_frame->setStyleSheet(scopedCardStyle("_tests_frame"));
    ui->_test_list->setStyleSheet(VmtTheme::listSurfaceStyle());

    ui->testsToggle->setStyleSheet(pillToggleStyle());
    ui->testsToggle->setIcon(VmtIcons::themedIcon(QStringLiteral("playlist"),
                                                  VmtTheme::onSurfaceVariant()));

    ui->editorTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->testsTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->tapeTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->testsCount->setStyleSheet(mutedLabelStyle());
    ui->tapeHead->setStyleSheet(mutedLabelStyle());
    ui->testsEmpty->setStyleSheet(emptyLabelStyle());

    const QString navStyle = VmtTheme::iconToolButtonStyle();
    for (QToolButton* button : { ui->button_left_page, ui->button_left,
                                 ui->button_right, ui->button_right_page }) {
        button->setStyleSheet(navStyle);
    }
    VmtIcons::setButtonIcon(ui->button_left_page, QStringLiteral("first_page"));
    VmtIcons::setButtonIcon(ui->button_left, QStringLiteral("chevron_left"));
    VmtIcons::setButtonIcon(ui->button_right, QStringLiteral("chevron_right"));
    VmtIcons::setButtonIcon(ui->button_right_page, QStringLiteral("last_page"));

    // The vector result icons are tinted with the current success/error roles;
    // rebuild them so a light/dark switch is reflected immediately.
    if (_model) {
        for (int row = 0; row < _model->rowCount(); ++row) {
            QStandardItem* item = _model->item(row);
            if (!item) {
                continue;
            }
            const int status = item->data(Qt::UserRole + 1).toInt();
            if (status == 1) {
                item->setIcon(QIcon(VmtIcons::okPixmap()));
                item->setForeground(QBrush(VmtTheme::success()));
            } else if (status == 2) {
                item->setIcon(QIcon(VmtIcons::cancelPixmap()));
                item->setForeground(QBrush(VmtTheme::error()));
            }
        }
    }

    ui->widget_line->applyTheme();
    ui->widget_editor->applyTheme();

    _applyingTheme = false;
}

void FormDebugerMachine::updateAdaptiveLayout()
{
    if (!_uiReady) {
        return;
    }

    const int logicalWidth = width();
    const Breakpoint bp = breakpointForWidth(logicalWidth);
    _breakpoint = bp;
    const bool expanded = (bp == Breakpoint::Expanded);
    const bool compact = (bp == Breakpoint::Compact);

    const int side = compact ? 8 : (expanded ? 16 : 12);
    const int vertical = compact ? 8 : (expanded ? 12 : 10);
    ui->rootLayout->setContentsMargins(side, vertical, side, vertical);
    ui->rootLayout->setSpacing(compact ? 8 : 10);
    ui->bodyLayout->setSpacing(compact ? 8 : 12);
    ui->widget_editor->setMinimumHeight(compact ? 90 : 120);

    if (expanded) {
        if (ui->bodyLayout->indexOf(ui->testsColumn) < 0) {
            ui->bodyLayout->insertWidget(0, ui->testsColumn, 0);
        }
        ui->bodyLayout->setStretch(0, 0);
        ui->bodyLayout->setStretch(1, 1);
        ui->testsColumn->setMinimumWidth(220);
        ui->testsColumn->setMaximumWidth(280);
        ui->testsColumn->setVisible(_testsActive);
    } else {
        ui->bodyLayout->removeWidget(ui->testsColumn);
        ui->testsColumn->setMinimumWidth(0);
        ui->testsColumn->setMaximumWidth(QWIDGETSIZE_MAX);
        const bool overlayVisible = _testsActive && _testsOpen;
        ui->testsColumn->setVisible(overlayVisible);
        if (overlayVisible) {
            positionTestsOverlay();
        }
    }

    ui->testsToggle->setVisible(_testsActive && !expanded);
}

void FormDebugerMachine::positionTestsOverlay()
{
    if (_breakpoint == Breakpoint::Expanded || !ui->testsColumn || !ui->editorColumn) {
        return;
    }
    if (ui->testsColumn->parentWidget() == ui->left_panel) {
        ui->testsColumn->setGeometry(ui->editorColumn->geometry());
    }
    if (ui->testsColumn->isVisible()) {
        ui->testsColumn->raise();
    }
}

void FormDebugerMachine::onTestsToggle(bool checked)
{
    _testsOpen = checked;
    updateAdaptiveLayout();
}

void FormDebugerMachine::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateAdaptiveLayout();
}

bool FormDebugerMachine::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->editorColumn &&
        (event->type() == QEvent::Resize || event->type() == QEvent::Move)) {
        if (_breakpoint != Breakpoint::Expanded && _testsActive && _testsOpen) {
            positionTestsOverlay();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FormDebugerMachine::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (_uiReady &&
        (event->type() == QEvent::PaletteChange ||
         event->type() == QEvent::ApplicationPaletteChange ||
         event->type() == QEvent::StyleChange)) {
        applyTheme();
    }
}

void FormDebugerMachine::updateTapeHead()
{
    ui->tapeHead->setText(tr("Head · cell %1").arg(ui->widget_line->MachinePosition()));
}

void FormDebugerMachine::updateTestsHeader()
{
    int total = 0;
    int passed = 0;
    int failed = 0;
    if (_model) {
        total = _model->rowCount();
        for (int row = 0; row < total; ++row) {
            const QStandardItem* item = _model->item(row);
            const int status = item ? item->data(Qt::UserRole + 1).toInt() : 0;
            if (status == 1) {
                ++passed;
            } else if (status == 2) {
                ++failed;
            }
        }
    }

    if (total == 0) {
        ui->testsCount->setText(tr("No tests"));
        ui->testsToggle->setText(tr("Tests"));
    } else if (failed > 0) {
        ui->testsCount->setText(tr("%1 / %2 passed · %3 failed").arg(passed).arg(total).arg(failed));
        ui->testsToggle->setText(tr("Tests %1/%2").arg(passed).arg(total));
    } else {
        ui->testsCount->setText(tr("%1 / %2 passed").arg(passed).arg(total));
        ui->testsToggle->setText(tr("Tests %1/%2").arg(passed).arg(total));
    }
}

QStandardItemModel *FormDebugerMachine::createModel()
{
    QStandardItemModel *model = new QStandardItemModel();
    QList<QStandardItem *> listItem;

    if(VMTProject::GetInstance().GetExercise()){
        int i=1;
        for([[maybe_unused]] auto &test : VMTProject::GetInstance().GetExercise()->GetTests()){
            QStandardItem *item = new QStandardItem();
            QString text("Test ");
            text+= QString::number(i++);
            item->setText(text);
            listItem << item;
        }
        model->appendColumn(listItem);
    }
    return model;
}

void FormDebugerMachine::BeforeChange(std::shared_ptr<UIStateData>){

}

void FormDebugerMachine::AfterUndo(std::shared_ptr<UIStateData>) {

}

void FormDebugerMachine::ChangeZoom(int zoom){
    ui->widget_editor->SetZoom(zoom);
}

void FormDebugerMachine::EnableActionHint([[maybe_unused]] const QString &hint,[[maybe_unused]] QPixmap& img) {};
void FormDebugerMachine::DisableActionHint(){};
void FormDebugerMachine::DisableAlphabit(){}
void FormDebugerMachine::DisableCalculator() {}
void FormDebugerMachine::EnableAlphabit([[maybe_unused]] IVMTAlphabitSource* ,[[maybe_unused]] const QString& ,QPixmap &){}
void FormDebugerMachine::EnableCalculator([[maybe_unused]] std::shared_ptr<IVMTMachine> ){}
void FormDebugerMachine::EnableAnimation([[maybe_unused]] bool enable){};

UICanvas& FormDebugerMachine::GetGraphics(){
    return  ui->widget_editor->GetCanvas();
}

std::weak_ptr<VMTComplexMachine> FormDebugerMachine::GetMachine(){
    return std::weak_ptr<VMTComplexMachine>(ui->widget_editor->GetComplexMachine());
}

void FormDebugerMachine::Repaint([[maybe_unused]] const QRect& rect){
    ui->widget_editor->update();
}

void FormDebugerMachine::MoveInScreen(QPoint &&shift){
    ui->widget_editor->GetCanvas().MoveInScreen(shift);
}

void FormDebugerMachine::Move(QPoint &&shift){
    ui->widget_editor->GetCanvas().Move(shift);
}

void FormDebugerMachine::SetMachine(std::shared_ptr<VMTComplexMachine> machine){
    ui->widget_editor->SetComplexMachine(machine);
    ui->widget_editor->update();
}

void FormDebugerMachine::OnLoaded(){
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionTranslate(this)));
}

void FormDebugerMachine::SetAction(std::shared_ptr<IVMTAction> action){
    if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Cancel(this);
    ui->widget_editor->GetAction() = action;
    if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Enable(this);
}

FormDebugerMachine::~FormDebugerMachine()
{
    _uiReady = false;
    if (ui && ui->editorColumn) {
        ui->editorColumn->removeEventFilter(this);
    }
    delete ui;
}

void FormDebugerMachine::StartExercise(){
    _debugger.ToStart(this);
    _stop = false;
    _current_test = 0;
    PrepareTest();

}

void FormDebugerMachine::PrepareTest(){
    if(VMTProject::GetInstance().GetExercise()){
        std::shared_ptr<Exercise> ex = VMTProject::GetInstance().GetExercise();
        if(_current_test<static_cast<int>(ex->GetTests().size())){
            std::shared_ptr<Exercise> ex = VMTProject::GetInstance().GetExercise();
            auto test = ex->GetTests().at(_current_test);

            if (_model && _current_test < _model->rowCount()) {
                ui->_test_list->setCurrentIndex(_model->index(_current_test, 0));
            }
            updateTestsHeader();

            for(QChar &ch: test.first){
                _debugger.GetLine()->SetSignAtMachine(ch.toLatin1());
                _debugger.GetLine()->ShiftRight();
            }
            RunTimer();
        } else {
            ex->SetCompleted(true);
            Configuration::GetInstance().Save();
            QMessageBox box;
            box.setText("All tests passed");
            box.exec();
        }
    }
}

void FormDebugerMachine::CheckTest(){
    if(VMTProject::GetInstance().GetExercise()){
        std::shared_ptr<Exercise> ex = VMTProject::GetInstance().GetExercise();
        if(_current_test<static_cast<int>(ex->GetTests().size())){
            std::shared_ptr<Exercise> ex = VMTProject::GetInstance().GetExercise();
            auto test = ex->GetTests().at(_current_test);

            int length = test.second.length();
            for(int i=0;i<length;i++) _debugger.GetLine()->ShiftLeft();

            bool ok=true;
            for(QChar &ch: test.second){
                if(_debugger.GetLine()->GetValueAtMachine()!=ch.toLatin1()) ok=false;
                _debugger.GetLine()->ShiftRight();
            }
            if(ok) {
                QStandardItem* item = _model->item(_current_test);
                item->setIcon(QIcon(VmtIcons::okPixmap()));
                item->setData(1, Qt::UserRole + 1);
                item->setToolTip(tr("Passed"));
                item->setForeground(QBrush(VmtTheme::success()));
                _debugger.GetLine()->Clear();
                _current_test++;
                _debugger.ToStart(this);
                PrepareTest();
            } else  {
                QStandardItem* item = _model->item(_current_test);
                item->setIcon(QIcon(VmtIcons::cancelPixmap()));
                item->setData(2, Qt::UserRole + 1);
                item->setToolTip(tr("Failed"));
                item->setForeground(QBrush(VmtTheme::error()));

                QMessageBox box;
                box.setText("Test failed");
                box.exec();
            }
            updateTestsHeader();
        }
    }
}

void FormDebugerMachine::Run(){
    _controller->EnableDebugStep(false);
    _controller->EnableDebugRun(false);
    _controller->EnableDebugStop(true);
    _debugger.ToStart(this);
    _stop = false;
    RunTimer();
}

void FormDebugerMachine::RunTimer(){
    if((!_debugger.IsFinish())&&(!_stop)){
        Step();
        _timer.singleShot(50,this,SLOT(RunTimer()));
    } else{
        _stop=false;
        _controller->EnableDebugStep(true);
        _controller->EnableDebugRun(true);
        _controller->EnableDebugStop(false);
        //_debugger.ToStart(this);

        if(VMTProject::GetInstance().IsTestMode()){
            CheckTest();
        }
    }
}

void FormDebugerMachine::Stop(){
    _stop = true;
}

void FormDebugerMachine::Step(){
    _debugger.Step(this);
    ui->widget_line->Repaint();
}

void FormDebugerMachine::on_button_left_page_clicked()
{
    ui->widget_line->LeftPage();
}

void FormDebugerMachine::on_button_left_clicked()
{
    ui->widget_line->Left();
}

void FormDebugerMachine::on_button_right_clicked()
{
    ui->widget_line->Right();
}

void FormDebugerMachine::on_button_right_page_clicked()
{
    ui->widget_line->RightPage();
}
