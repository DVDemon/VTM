#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include "uistatemain.h"
#include "formwarning.h"
#include "clickablelabel.h"
#include "screentools.h"
#include "vmttheme.h"
#include "vmticons.h"
#include "vmtdialog.h"
#include "formeditorwidget.h"
#include "configuration.h"
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QResizeEvent>
#include <QEvent>
#include <QTimer>
#include <QIcon>
#include <QSlider>
#include <QVBoxLayout>
#include <QToolButton>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    _form_warning(nullptr)

{
    ui->setupUi(this);
    ui->widgetLabel->setStyleSheet(VmtTheme::headerChromeStyle());
    setMinimumSize(480, 360);
    resize(1200, 780);
    ui->frame_header->layout()->setContentsMargins(8, 4, 8, 4);
    ui->frame_header->layout()->setSpacing(2);
    ui->widgetLabel->layout()->setContentsMargins(4, 0, 4, 0);

   // QPalette pal(palette());

    // set black background
    //pal.setColor(QPalette::Background, QColor("#012C40"));
    //pal.setColor(QPalette::ButtonText,Qt::white);
    //ui->frame_header->setAutoFillBackground(true);
    //ui->frame_header->setPalette(pal);
    //ui->widgetLabel->setPalette(pal);

    //ui->frame_header->setStyleSheet("background-color:#01547a;");

    QObject::connect(ui->button_back, SIGNAL(clicked()),
                     this, SLOT(onBackClicked()));

    QHBoxLayout *layout = new QHBoxLayout;
    ui->widget_container->setLayout(layout);
    ui->widget_container->setStyleSheet(VmtTheme::contentAreaStyle());

    ui->button_back->setHidden(true);

    ScreenTools st;

    st.ResizeButton(ui->button_back);
    st.ResizeButton(ui->button_cancel);
    st.ResizeButton(ui->button_configure);
    st.ResizeButton(ui->button_debug_back);
    st.ResizeButton(ui->button_debug_over);
    st.ResizeButton(ui->button_debug_pause);
    st.ResizeButton(ui->button_debug_run);
    st.ResizeButton(ui->button_debug_step);
    st.ResizeButton(ui->button_debug_stop);
    st.ResizeButton(ui->button_export);
    st.ResizeButton(ui->button_export_plantuml);
    st.ResizeButton(ui->button_4th);
    st.ResizeButton(ui->button_new_machine);
    st.ResizeButton(ui->button_ok);
    st.ResizeButton(ui->button_open_machine);
    st.ResizeButton(ui->button_exercise);
    st.ResizeButton(ui->button_run);
    st.ResizeButton(ui->button_save);
    st.ResizeButton(ui->button_theme);

    ui->button_theme->setChecked(Configuration::GetInstance().IsDarkTheme());
    updateThemeButton();
    connect(ui->button_theme, &QToolButton::toggled,
            this, &MainWindow::on_button_theme_toggled);

    ui->slider_zoom->setMinimumWidth(0);
    ui->slider_zoom->setMaximumWidth(16);
    ui->label_2->setMinimumWidth(64);
    ui->label_2->setMaximumWidth(64);
    ui->label_2->setAlignment(Qt::AlignCenter);
    if (ui->frame->layout()) {
        ui->frame->layout()->removeWidget(ui->frame_zoom);
    }
    ui->frame_zoom->setParent(ui->frame);
    ui->frame_zoom->setFixedSize(88, 300);
    ui->frame_zoom->raise();
    ui->widget_container->installEventFilter(this);
    if (auto* zoomLayout = qobject_cast<QVBoxLayout*>(ui->frame_zoom->layout())) {
        zoomLayout->setContentsMargins(8, 8, 8, 8);
        zoomLayout->setSpacing(4);
        zoomLayout->setAlignment(ui->slider_zoom, Qt::AlignHCenter);
        zoomLayout->setAlignment(ui->label_2, Qt::AlignHCenter);
        auto* fitButton = new QToolButton(ui->frame_zoom);
        fitButton->setObjectName(QStringLiteral("button_zoom_fit"));
        fitButton->setText(tr("Fit all"));
        fitButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        fitButton->setIconSize(QSize(20, 20));
        fitButton->setToolTip(tr("Fit all (Вписать всё)"));
        fitButton->setAccessibleName(tr("Fit all"));
        fitButton->setCursor(Qt::PointingHandCursor);
        fitButton->setMinimumHeight(48);
        zoomLayout->addWidget(fitButton, 0, Qt::AlignHCenter);
        connect(fitButton, &QToolButton::clicked, this, [this]() {
            if (auto* editor = ui->widget_container->findChild<FormEditorWidget*>()) {
                const int zoom = editor->FitToView();
                ui->slider_zoom->setValue(zoom);
            }
            positionZoomOverlay();
        });
    }
    ui->label_2->setText(QStringLiteral("%1%").arg(ui->slider_zoom->value()));
    connect(ui->slider_zoom, &QSlider::valueChanged, this, [this](int value) {
        if (_state) {
            _state->OnZoomChanged(value);
        }
        ui->label_2->setText(QStringLiteral("%1%").arg(value));
    });
    setupMaterialChrome();

   // st.ResizeSlider(ui->slider_zoom);
   // st.ResizeFrame(ui->frame_zoom);

   //st.ResizeLabel(ui->label_2);

    this->ChangeState(std::shared_ptr<UIStateMainData>(new UIStateMainData()));
    VmtTheme::applyThemedWidgets(this);
    applyResponsiveVisibility();
    positionZoomOverlay();
    QTimer::singleShot(0, this, &MainWindow::positionZoomOverlay);
}

void MainWindow::setupMaterialChrome()
{
    struct Entry {
        QToolButton* button;
        const char* tooltip;
    };
    const Entry entries[] = {
        {ui->button_back, "Back / undo"},
        {ui->button_debug_back, "Back to editor"},
        {ui->button_ok, "Confirm"},
        {ui->button_cancel, "Cancel"},
        {ui->button_4th, "Export to 4th"},
        {ui->button_exercise, "Exercises"},
        {ui->button_new_machine, "New machine"},
        {ui->button_open_machine, "Open machine"},
        {ui->button_save, "Save project"},
        {ui->button_export, "Export project"},
        {ui->button_export_plantuml, "Export PlantUML"},
        {ui->button_run, "Run and check"},
        {ui->button_configure, "Machine settings"},
        {ui->button_theme, "Toggle theme"},
        {ui->button_debug_run, "Continue"},
        {ui->button_debug_pause, "Pause"},
        {ui->button_debug_stop, "Stop"},
        {ui->button_debug_over, "Step over"},
        {ui->button_debug_step, "Step"},
    };
    for (const Entry& entry : entries) {
        QToolButton* button = entry.button;
        if (!button) {
            continue;
        }
        button->setProperty("m3chrome", true);
        button->setProperty("stateVisible", !button->isHidden());
        button->setToolTip(tr(entry.tooltip));
        button->setAccessibleName(tr(entry.tooltip));
        _chrome_actions.append(button);
    }

    ui->button_run->setText(tr("Run"));
    ui->button_run->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    ui->button_run->setProperty("primary", true);
    ui->button_run->setMinimumWidth(88);

    _overflow_button = new QToolButton(ui->frame_header);
    _overflow_button->setObjectName(QStringLiteral("button_overflow"));
    _overflow_button->setProperty("m3chrome", true);
    _overflow_button->setProperty("overflow", true);
    _overflow_button->setToolTip(tr("More actions"));
    _overflow_button->setAccessibleName(tr("More actions"));
    _overflow_button->setIcon(VmtIcons::themedIcon(QStringLiteral("more_vert"),
                                                   VmtTheme::onSurfaceVariant()));
    _overflow_button->setIconSize(QSize(24, 24));
    _overflow_button->setMinimumSize(40, 40);
    _overflow_button->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(_overflow_button);
    connect(menu, &QMenu::aboutToShow, this, &MainWindow::rebuildOverflowMenu);
    _overflow_button->setMenu(menu);
    ui->frame_header->layout()->addWidget(_overflow_button);
    _overflow_button->setVisible(false);

    // Keep the theme switch at the far right, after the contextual debug
    // transport controls, so Run/Step never overlap it.
    if (auto* headerLayout = qobject_cast<QHBoxLayout*>(ui->frame_header->layout())) {
        headerLayout->removeWidget(ui->button_theme);
        const int overflowIndex = headerLayout->indexOf(_overflow_button);
        headerLayout->insertWidget(overflowIndex >= 0 ? overflowIndex : headerLayout->count(),
                                   ui->button_theme);
    }
}

void MainWindow::setActionAvailable(QToolButton* button, bool available)
{
    if (!button) {
        return;
    }
    button->setProperty("stateVisible", available);
    applyResponsiveVisibility();
}

void MainWindow::applyResponsiveVisibility()
{
    const int windowWidth = width();
    const bool compact = windowWidth < 600;
    const bool medium = windowWidth < 840;
    auto isSecondary = [](const QString& name) {
        return name == QLatin1String("button_4th")
               || name == QLatin1String("button_export_plantuml")
               || name == QLatin1String("button_exercise")
               || name == QLatin1String("button_new_machine")
               || name == QLatin1String("button_open_machine")
               || name == QLatin1String("button_save")
               || name == QLatin1String("button_export")
               || name == QLatin1String("button_configure");
    };
    auto isLowPriority = [](const QString& name) {
        return name == QLatin1String("button_4th")
               || name == QLatin1String("button_export_plantuml")
               || name == QLatin1String("button_exercise")
               || name == QLatin1String("button_new_machine")
               || name == QLatin1String("button_configure");
    };

    bool hasOverflow = false;
    for (QToolButton* button : _chrome_actions) {
        const bool available = button->property("stateVisible").toBool();
        const bool toOverflow = available
            && ((compact && isSecondary(button->objectName()))
                || (medium && isLowPriority(button->objectName())));
        button->setVisible(available && !toOverflow);
        hasOverflow = hasOverflow || toOverflow;
    }
    if (_overflow_button) {
        _overflow_button->setVisible(hasOverflow);
    }
}

void MainWindow::rebuildOverflowMenu()
{
    if (!_overflow_button || !_overflow_button->menu()) {
        return;
    }
    QMenu* menu = _overflow_button->menu();
    menu->clear();
    for (QToolButton* button : _chrome_actions) {
        if (!button->property("stateVisible").toBool() || button->isVisible()) {
            continue;
        }
        const QString label = button->toolTip().isEmpty() ? button->text() : button->toolTip();
        QAction* action = menu->addAction(button->icon(), label);
        action->setEnabled(button->isEnabled());
        connect(action, &QAction::triggered, button, [button]() { button->click(); });
    }
    if (menu->isEmpty()) {
        QAction* action = menu->addAction(tr("No actions available"));
        action->setEnabled(false);
    }
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    applyResponsiveVisibility();
    positionZoomOverlay();
    QTimer::singleShot(0, this, &MainWindow::positionZoomOverlay);
}

void MainWindow::positionZoomOverlay()
{
    if (!ui || !ui->frame_zoom || !ui->frame) {
        return;
    }
    const int margin = 16;
    int right = ui->frame->width() - margin;
    int bottom = ui->frame->height() - margin;
    if (QWidget* canvas = ui->widget_container->findChild<FormEditorWidget*>()) {
        if (canvas->isVisible()) {
            const QPoint topLeft = canvas->mapTo(ui->frame, QPoint(0, 0));
            right = topLeft.x() + canvas->width() - margin;
            bottom = topLeft.y() + canvas->height() - margin;
        }
    }
    const int x = qMax(0, right - ui->frame_zoom->width());
    const int y = qMax(0, bottom - ui->frame_zoom->height());
    ui->frame_zoom->move(x, y);
    ui->frame_zoom->raise();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == ui->widget_container
        && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest
            || event->type() == QEvent::ChildAdded || event->type() == QEvent::Show)) {
        QTimer::singleShot(0, this, &MainWindow::positionZoomOverlay);
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::EnableExercise(bool enable) {
    setActionAvailable(ui->button_exercise, enable);
}

void MainWindow::EnableNewMachine(bool enable) {
    setActionAvailable(ui->button_new_machine, enable);
}

void MainWindow::EnableOpenMachine(bool enable) {
    setActionAvailable(ui->button_open_machine, enable);
}

void MainWindow::EnableSave(bool enable) {
    setActionAvailable(ui->button_save, enable);
}

void MainWindow::EnableExport(bool enable) {
    setActionAvailable(ui->button_export, enable);
}

void MainWindow::EnablePlantUmlExport(bool enable) {
    setActionAvailable(ui->button_export_plantuml, enable);
}

void MainWindow::EnableRun(bool enable) {
    setActionAvailable(ui->button_run, enable);
}

void MainWindow::EnableConfigure(bool enable) {
    setActionAvailable(ui->button_configure, enable);
}

void MainWindow::EnableDebugBack(bool enable){
    setActionAvailable(ui->button_debug_back, enable);
}

void MainWindow::EnableDebugOver(bool enable){
    setActionAvailable(ui->button_debug_over, enable);
}

void MainWindow::EnableDebugPause(bool enable){
    setActionAvailable(ui->button_debug_pause, enable);
}

void MainWindow::EnableDebugRun(bool enable){
    setActionAvailable(ui->button_debug_run, enable);
}

void MainWindow::EnableDebugStep(bool enable){
    setActionAvailable(ui->button_debug_step, enable);
}

void MainWindow::EnableDebugStop(bool enable){
    setActionAvailable(ui->button_debug_stop, enable);
}

void MainWindow::EnableOk(bool enable){
    setActionAvailable(ui->button_ok, enable);
}

void MainWindow::EnableCancel(bool enable){
    setActionAvailable(ui->button_cancel, enable);
}

void MainWindow::EnableZoom(bool enable){
    ui->slider_zoom->setHidden(!enable);
    ui->frame_zoom->setHidden(!enable);
}

void MainWindow::Enable4thExport(bool enable){
    setActionAvailable(ui->button_4th, enable);
}

#include <QMessageBox>
void MainWindow::closeEvent (QCloseEvent *event)
{
    QMessageBox::StandardButton resBtn = VmtDialog::question( this, "VMT",
                                                                "This will delete any unsaved project data. Are you sure?",
                                                                QMessageBox::No | QMessageBox::Yes,
                                                                QMessageBox::No);
    if (resBtn != QMessageBox::Yes) {
        event->ignore();
    } else {
        event->accept();
    }
}

void MainWindow::ShowWarning(std::shared_ptr<UIStateData>){

    if(!_form_warning){
        if(GetContainer()->layout()->count()>0)
        {
            //_form_warning_state = dynamic_cast<QWidget*>(GetContainer()->layout()->children().at(0));
            //_form_warning_state->setHidden(true);
            _form_warning = new FormWarning(this,GetContainer());
            GetContainer()->layout()->addWidget(_form_warning);
            GetContainer()->layout()->setContentsMargins(0,0,0,0);
        }
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event){
    if(event->key() == Qt::Key_Control) {
        qDebug() << "CTRL released";
        ctrlPressed = false;
    }
    if(_state){
        _state->OnKeyReleased(event);
    }
}

void MainWindow::keyPressEvent (QKeyEvent* event) {
    if(event->key() == Qt::Key_Control) {
        qDebug() << "CTRL pressed";
        ctrlPressed = true;
    }
    if (event->key () == Qt::Key_Back) {
        onBackClicked();
        event->accept ();
    } else
    if(_state){
        _state->OnKeyPressed(event);
    }
}

void MainWindow::HideWarning(bool undo){
    if(_form_warning){
        GetContainer()->layout()->removeWidget(_form_warning);
        delete _form_warning;
        _form_warning = nullptr;
        //_form_warning_state->setHidden(false);
        if(undo) UndoForce();
    }
}

void MainWindow::onBackClicked(){
    this->Undo();
}

void MainWindow::onRefClicked(){
    ClickableLabel *button = dynamic_cast<ClickableLabel*> (sender());
    if(button)
    {
        QVariant var = button->property("state");
        unsigned int number = var.toUInt();
        bool need_continue = true;
        while(need_continue&(this->undo.size()>number)) need_continue=this->Undo();
    }
}

void MainWindow::OnChanged(std::shared_ptr<UIState>     state,std::shared_ptr<UIStateData> new_state_data){

    qDebug() << "MainWindow::OnChanged";

    bool find;
    do{
        find = false;
        for(auto i=ui->widgetLabel->children().begin();
            (i!=ui->widgetLabel->children().end())&&(!find);i++){
            QObject *obj = *i;

            if(dynamic_cast<QPushButton*>(obj)) {
                find = true;
                ui->widgetLabel->layout()->removeWidget(dynamic_cast<QPushButton*>(obj));
                delete obj;
                obj = nullptr;
            }
            if(dynamic_cast<QLabel*>(obj)) {
                find = true;
                ui->widgetLabel->layout()->removeWidget(dynamic_cast<QLabel*>(obj));
                delete obj;
            }
        }
    }while(find);

    unsigned int count = 0;
    for(auto i: undo){
        QString name = i->GetName();
        name+="\\";
        ClickableLabel *label = new ClickableLabel(name,ui->widgetLabel);


        QFont font = label->font();
        font.setUnderline(true);
        //font.setBold(true);
        label->setProperty("state",count++);
        label->setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Minimum);
        label->setStyleSheet(VmtTheme::breadcrumbLinkStyle());
        label->connect(label, SIGNAL(clicked()),
                       this, SLOT(onRefClicked()));
        label->setFont(font);
        ui->widgetLabel->layout()->addWidget(label);
    }

    QLabel *label = new QLabel(new_state_data->GetName(),ui->widgetLabel);
    label->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Maximum);
    label->setStyleSheet(VmtTheme::breadcrumbCurrentStyle());
    ui->widgetLabel->layout()->addWidget(label);
    setActionAvailable(ui->button_back, !undo.empty());
    state->OnLoaded(new_state_data);
    VmtTheme::applyThemedWidgets(this);
    VmtTheme::applyIconToolBarsInTree(this);
    qDebug() << "MainWindow::OnLoaded done";

}

QWidget* MainWindow::GetContainer(){
    return ui->widget_container;
}

MainWindow::~MainWindow()
{
    _state.reset();
    delete ui;
}

void MainWindow::on_button_new_machine_clicked()
{
    QVariant var = ui->button_new_machine->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_open_machine_clicked()
{
    QVariant var = ui->button_open_machine->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_save_clicked()
{
    QVariant var = ui->button_save->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_export_clicked()
{
    QVariant var = ui->button_export->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_export_plantuml_clicked()
{
    QVariant var = ui->button_export_plantuml->property("name");
    const QString action = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_run_clicked()
{
    QVariant var = ui->button_run->property("name");
    QString  action  = var.toString();
    _state->Action(action);

}

void MainWindow::on_button_configure_clicked()
{
    QVariant var = ui->button_configure->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_ok_clicked()
{
    QVariant var = ui->button_ok->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_cancel_clicked()
{
    QVariant var = ui->button_cancel->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_slider_zoom_sliderMoved(int position)
{
    _state->OnZoomChanged(position);
}

int  MainWindow::GetZoom(){
    return ui->slider_zoom->sliderPosition();
}

void MainWindow::SyncZoom(int zoom)
{
    if (!ui || !ui->slider_zoom) {
        return;
    }
    const int bounded = qBound(ui->slider_zoom->minimum(), zoom, ui->slider_zoom->maximum());
    if (ui->slider_zoom->value() != bounded) {
        ui->slider_zoom->blockSignals(true);
        ui->slider_zoom->setValue(bounded);
        ui->slider_zoom->blockSignals(false);
    }
    ui->label_2->setText(QStringLiteral("%1%").arg(bounded));
}


void MainWindow::on_button_debug_back_clicked()
{
    QVariant var = ui->button_debug_back->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_debug_step_clicked()
{
    QVariant var = ui->button_debug_step->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_slider_zoom_sliderPressed()
{

    _state->OnZoomChanged(ui->slider_zoom->sliderPosition());
}

void MainWindow::on_button_4th_clicked()
{
    QVariant var = ui->button_4th->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_debug_run_clicked()
{
    QVariant var = ui->button_debug_run->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_debug_pause_clicked()
{
    QVariant var = ui->button_debug_pause->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_debug_stop_clicked()
{
    QVariant var = ui->button_debug_stop->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::on_button_exercise_clicked()
{
    QVariant var = ui->button_exercise->property("name");
    QString  action  = var.toString();
    _state->Action(action);
}

void MainWindow::updateThemeButton()
{
    const bool dark = VmtTheme::isDarkMode();
    ui->button_theme->blockSignals(true);
    ui->button_theme->setChecked(dark);
    ui->button_theme->blockSignals(false);
    ui->button_theme->setText(QString());
    ui->button_theme->setToolButtonStyle(Qt::ToolButtonIconOnly);
    ui->button_theme->setIconSize(QSize(24, 24));
    const QColor iconColor = dark ? VmtTheme::onPrimaryContainer()
                                  : VmtTheme::onSurfaceVariant();
    const QString iconName = dark ? QStringLiteral("light_mode")
                                  : QStringLiteral("dark_mode");
    QIcon sunMoonIcon;
    for (int size : {20, 24, 32}) {
        sunMoonIcon.addPixmap(VmtIcons::themedPixmap(iconName, iconColor, size));
    }
    ui->button_theme->setIcon(sunMoonIcon);
    ui->button_theme->setToolTip(dark ? tr("Switch to light theme")
                                      : tr("Switch to dark theme"));
    ui->button_theme->setAccessibleName(ui->button_theme->toolTip());
}

void MainWindow::applyTheme(bool dark)
{
    if (auto* app = qobject_cast<QApplication*>(QApplication::instance())) {
        VmtTheme::setDarkMode(dark, app);
    }
    ui->widget_container->setStyleSheet(VmtTheme::contentAreaStyle());
    ui->widgetLabel->setStyleSheet(VmtTheme::headerChromeStyle());
    VmtTheme::applyThemedWidgets(this);
    VmtTheme::applyIconToolBarsInTree(this);
    updateThemeButton();
}

void MainWindow::on_button_theme_toggled(bool checked)
{
    Configuration::GetInstance().SetDarkTheme(checked);
    Configuration::GetInstance().Save();
    applyTheme(checked);
}
