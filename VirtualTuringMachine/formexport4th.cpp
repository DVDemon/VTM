#include "formexport4th.h"
#include "ui_formexport4th.h"
#include "vmtproject.h"
#include <qfiledialog.h>
#include <qscreen.h>
#include <QClipboard>
#include <QBoxLayout>
#include <QEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTextDocument>
#include <QTimer>
#include "vmttheme.h"
#include "vmticons.h"

namespace {

constexpr int kCompactBreakpoint = 600;
constexpr int kExpandedBreakpoint = 840;

void setStyleIfChanged(QWidget *widget, const QString &styleSheet)
{
    if (widget && widget->styleSheet() != styleSheet) {
        widget->setStyleSheet(styleSheet);
    }
}

} // namespace

FormExport4th::FormExport4th(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormExport4th),
    _export(nullptr),
    _previewExpanded(false),
    _infoExpanded(false),
    _copyReady(false),
    _themeRefreshPending(false)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    VmtTheme::polishWidgetTree(this);
    ui->_copy->setVisible(false);

    connect(ui->_previewToggle, &QPushButton::clicked, this, [this]() {
        setPreviewExpanded(!_previewExpanded);
    });
    connect(ui->_infoToggle, &QPushButton::clicked, this, [this]() {
        setInfoExpanded(!_infoExpanded);
    });

    ui->rootLayout->setStretch(0, 0);
    ui->rootLayout->setStretch(1, 1);

    _done = false;
    _output = "";
    _information = "";

    VmtTheme::applyThemedWidgets(this);
    applyTheme();
    setInfoExpanded(false);
    setPreviewExpanded(false);
    updateResponsiveLayout();
}

void FormExport4th::applyTheme()
{
    setStyleIfChanged(this, QStringLiteral(
        "QWidget#FormExport4th { background-color: %1; color: %2; }"
        "QWidget#settingsPane, QWidget#settingsContent, QWidget#previewBody,"
        " QWidget#infoBody { background: transparent; border: none; }"
        "QScrollArea#settingsScroll { background: transparent; border: none; }"
        "QLabel#settingsTitle { color: %2; font-size: %3px; font-weight: 500;"
        " background: transparent; border: none; }"
        "QLabel#settingsSubtitle { color: %4; font-size: 14px;"
        " background: transparent; border: none; }"
        "QLabel#formatTitle, QLabel#previewTitle, QLabel#infoTitle { color: %2; font-size: 16px;"
        " font-weight: 500; background: transparent; border: none; }"
        "QLabel#label_2, QLabel#label_3, QLabel#label_4, QLabel#label_5, QLabel#label_6"
        " { color: %2; font-size: 13px; font-weight: 500; background: transparent; border: none; }"
        "QLabel#helperDelimiter, QLabel#helperLeft, QLabel#helperRight, QLabel#helperStop,"
        " QLabel#helperQuotes, QLabel#formatHelper { color: %4; font-size: 12px;"
        " background: transparent; border: none; }"
        "QLabel#information { background-color: %5; color: %4; border: 1px solid %6;"
        " border-radius: 12px; padding: 12px; font-size: 13px; }")
        .arg(VmtTheme::colorName(VmtTheme::background()),
             VmtTheme::colorName(VmtTheme::onSurface()))
        .arg(VmtTheme::fontPixels(VmtTheme::TypeStyle::HeadlineSmall))
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()))
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerLowest()),
             VmtTheme::colorName(VmtTheme::outlineVariant())));

    setStyleIfChanged(ui->formatCard, VmtTheme::cardStyle());
    setStyleIfChanged(ui->infoCard, VmtTheme::cardStyle());
    setStyleIfChanged(ui->previewCard, VmtTheme::cardStyle());

    const QString fieldStyle = VmtTheme::inputStyle() + QStringLiteral(
        "QLineEdit { min-height: 28px; font-family: \"%1\"; font-size: 15px; }")
        .arg(VmtTheme::monoFontFamily());
    const QList<QLineEdit *> fields = {
        ui->_delimiter, ui->_left, ui->_right, ui->_stop, ui->_quotes
    };
    for (QLineEdit *field : fields) {
        setStyleIfChanged(field, fieldStyle);
    }

    setStyleIfChanged(ui->_text, VmtTheme::codeSurfaceStyle());
    QFont monoFont(VmtTheme::monoFontFamily());
    monoFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::BodyMedium));
    ui->_text->document()->setDefaultFont(monoFont);

    setStyleIfChanged(ui->_export, VmtTheme::primaryButtonStyle());
    setStyleIfChanged(ui->_copy, VmtTheme::tonalButtonStyle());
    setStyleIfChanged(ui->_previewToggle, VmtTheme::textButtonStyle());
    setStyleIfChanged(ui->_infoToggle, VmtTheme::textButtonStyle());

    ui->_export->setIcon(VmtIcons::themedIcon(QStringLiteral("upload_file"), VmtTheme::onPrimary()));
    ui->_copy->setIcon(VmtIcons::themedIcon(QStringLiteral("content_copy"),
                                            VmtTheme::onSecondaryContainer()));
    ui->_infoToggle->setIcon(VmtIcons::themedIcon(QStringLiteral("info"), VmtTheme::primary()));
    ui->_export->setIconSize(QSize(20, 20));
    ui->_copy->setIconSize(QSize(18, 18));
    ui->_infoToggle->setIconSize(QSize(18, 18));

    ui->_previewToggle->setText(_previewExpanded ? tr("Hide preview") : tr("Show preview"));
    ui->_infoToggle->setText(_infoExpanded ? tr("Hide") : tr("Show"));
}

void FormExport4th::scheduleThemeRefresh()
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

bool FormExport4th::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::ThemeChange) {
        scheduleThemeRefresh();
    }
    return result;
}

void FormExport4th::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void FormExport4th::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateResponsiveLayout();
}

void FormExport4th::setPreviewExpanded(bool expanded)
{
    _previewExpanded = expanded;
    if (ui && ui->_previewToggle) {
        ui->_previewToggle->setText(expanded ? tr("Hide preview") : tr("Show preview"));
    }
    updateResponsiveLayout();
}

void FormExport4th::setInfoExpanded(bool expanded)
{
    _infoExpanded = expanded;
    if (!ui) {
        return;
    }
    ui->infoBody->setVisible(expanded);
    ui->_infoToggle->setText(expanded ? tr("Hide") : tr("Show"));
}

void FormExport4th::updateResponsiveLayout()
{
    if (!ui) {
        return;
    }
    const int breakpoint = width() < kCompactBreakpoint ? 0
                         : (width() < kExpandedBreakpoint ? 1 : 2);
    const bool compact = (breakpoint == 0);
    const bool expanded = (breakpoint == 2);

    const int margin = compact ? 16 : (breakpoint == 1 ? 20 : 24);
    ui->rootLayout->setContentsMargins(margin, margin, margin, margin);
    ui->rootLayout->setSpacing(compact ? 12 : (breakpoint == 1 ? 16 : 24));

    if (expanded) {
        ui->rootLayout->setDirection(QBoxLayout::LeftToRight);
        ui->settingsPane->setFixedWidth(380);
        ui->rootLayout->setStretch(0, 0);
        ui->rootLayout->setStretch(1, 1);
        ui->previewBody->setVisible(true);
        ui->_previewToggle->setVisible(false);
        ui->previewCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    } else if (breakpoint == 1) {
        ui->rootLayout->setDirection(QBoxLayout::TopToBottom);
        ui->settingsPane->setMinimumWidth(0);
        ui->settingsPane->setMaximumWidth(QWIDGETSIZE_MAX);
        ui->rootLayout->setStretch(0, 1);
        ui->rootLayout->setStretch(1, 1);
        ui->previewBody->setVisible(true);
        ui->_previewToggle->setVisible(false);
        ui->previewCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    } else {
        ui->rootLayout->setDirection(QBoxLayout::TopToBottom);
        ui->settingsPane->setMinimumWidth(0);
        ui->settingsPane->setMaximumWidth(QWIDGETSIZE_MAX);
        const bool previewOpen = _previewExpanded;
        ui->previewBody->setVisible(previewOpen);
        ui->_previewToggle->setVisible(true);
        ui->rootLayout->setStretch(0, 1);
        ui->rootLayout->setStretch(1, previewOpen ? 1 : 0);
        ui->previewCard->setSizePolicy(QSizePolicy::Expanding,
                                       previewOpen ? QSizePolicy::Expanding : QSizePolicy::Maximum);
    }

    ui->_copy->setVisible(_copyReady && ui->previewBody->isVisible());
}

void FormExport4th::BeforeChange([[maybe_unused]] std::shared_ptr<UIStateData> state_data){
}

void FormExport4th::AfterUndo([[maybe_unused]] std::shared_ptr<UIStateData> state_data) {
}

void FormExport4th::OnLoaded(){
    //ui->edit_location->setText(VMTProject::GetInstance().GetLocation());
    qDebug() << VMTProject::GetInstance().GetCurrentMachineName();

}

FormExport4th::~FormExport4th()
{
    delete _export;
    delete ui;
}

std::shared_ptr<VMTComplexMachine> FormExport4th::CreatePlainMachine(){
    std::vector<std::shared_ptr<VMTComplexMachine>> machines;

    for(auto m: VMTProject::GetInstance().GetMachines())
        machines.push_back(m->CreatePlainCopy(nullptr));

    for(auto &m: machines){
        for(auto &im: m->GetMachineCollection()){
          std::shared_ptr<VMTComplexMachine> mc = std::dynamic_pointer_cast<VMTComplexMachine>(im);
          if(mc){
              for(auto &mr:machines){
                  if(mr->GetMachineName()==mc->GetMachineName()){
                      mc->ReplaceMachine(mr.get());
                  }
              }
          }
        }
    }

    std::shared_ptr<VMTComplexMachine> result;
    for(auto &m: machines){
        if(m->GetMachineName()==VMTProject::GetInstance().GetCurrentMachine()->GetMachineName())
            result = m;
    }
    return result;
}

void FormExport4th::on__export_clicked()
{
    if(_export) return;
    ui->_export->setVisible(false);


    Clear();

    _done = false;
    _export = new VMTExport4th(CreatePlainMachine(),
                               ui->_delimiter->text(),
                               ui->_left->text(),
                               ui->_right->text(),
                               ui->_stop->text(),
                               ui->_quotes->text());
    _export->Export(this,nullptr);
    QTimer::singleShot(200, this, SLOT(OnTimer()));

}

void FormExport4th::OnTimer(){
    qDebug() << "OnTimer";
    if(!_done){
        QTimer::singleShot(200, this, SLOT(OnTimer()));
    } else {
        ui->_text->setText(_output);
        ui->information->setText(_information);
        _copyReady = true;
        ui->_copy->setVisible(true);
        if (!_information.trimmed().isEmpty()) {
            setInfoExpanded(true);
        }
        if (width() < kCompactBreakpoint && !_previewExpanded) {
            // Surface the finished output in compact mode without an extra tap.
            setPreviewExpanded(true);
        } else {
            updateResponsiveLayout();
        }
    }
}

void FormExport4th::Done(){
    _done = true;
}

void FormExport4th::Clear(){
    ui->_text->clear();
    _output = "";
    _information = "";
}
void FormExport4th::AppendText(const QString &text){
    //ui->_text->append(text);
    _output.append(text);
    _output.append("\r\n");

}

void FormExport4th::Information(const QString &text){
    //ui->information->setText(text);
    _information.append(text);
}

void FormExport4th::on__copy_clicked()
{
    QClipboard *clipboard = QApplication::clipboard();
    QString text = ui->_text->toPlainText();
    clipboard->setText(text);
    QMessageBox box;
    box.setText("Text copied into clipboard");
    box.exec();
}
