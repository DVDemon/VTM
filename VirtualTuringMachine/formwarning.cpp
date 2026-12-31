#include "formwarning.h"
#include "ui_formwarning.h"
#include "vmttheme.h"
#include "vmticons.h"

#include <QEvent>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>

namespace {

void setStyleIfChanged(QWidget *widget, const QString &styleSheet)
{
    if (widget && widget->styleSheet() != styleSheet) {
        widget->setStyleSheet(styleSheet);
    }
}

} // namespace

FormWarning::FormWarning(StateController *controller,QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormWarning),
    _controller(controller),
    _themeRefreshPending(false)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);

    VmtTheme::polishWidgetTree(this);
    VmtTheme::applyThemedWidgets(this);
    applyTheme();
    updateResponsiveLayout();
}

FormWarning::~FormWarning()
{
    delete ui;
}

void FormWarning::applyTheme()
{
    setStyleIfChanged(this, QStringLiteral(
        "QWidget#FormWarning { background-color: %1; }"
        "QFrame#warningCard { background-color: %2; color: %3;"
        " border: 1px solid %4; border-radius: %5px; }"
        "QLabel#label { color: %3; font-size: %6px; font-weight: 500;"
        " background: transparent; border: none; }"
        "QLabel#label_body { color: %7; font-size: %8px;"
        " background: transparent; border: none; }"
        "QLabel#label_2 { background-color: %9; color: %10;"
        " border: none; border-radius: 24px; }")
        .arg(VmtTheme::rgbaName(VmtTheme::scrim(), 0.42),
             VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()))
        .arg(VmtTheme::radiusExtraLarge())
        .arg(VmtTheme::fontPixels(VmtTheme::TypeStyle::HeadlineSmall))
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()))
        .arg(VmtTheme::fontPixels(VmtTheme::TypeStyle::BodyLarge))
        .arg(VmtTheme::colorName(VmtTheme::errorContainer()),
             VmtTheme::colorName(VmtTheme::onErrorContainer())));

    ui->label_2->setPixmap(
        VmtIcons::themedPixmap(QStringLiteral("warning"), VmtTheme::onErrorContainer(), 28));

    setStyleIfChanged(ui->button_ok, VmtTheme::dangerButtonStyle());
    setStyleIfChanged(ui->button_cancel, VmtTheme::outlinedButtonStyle());
    ui->button_ok->setIcon(VmtIcons::themedIcon(QStringLiteral("check"), VmtTheme::onError()));
    ui->button_cancel->setIcon(VmtIcons::themedIcon(QStringLiteral("close"), VmtTheme::primary()));
    ui->button_ok->setIconSize(QSize(20, 20));
    ui->button_cancel->setIconSize(QSize(20, 20));
}

void FormWarning::updateResponsiveLayout()
{
    const bool compact = width() < 600;
    const int margin = compact ? 16 : 24;
    ui->rootLayout->setContentsMargins(margin, margin, margin, margin);

    const int available = qMax(0, width() - 2 * margin);
    const int cardWidth = qMin(440, available);
    ui->warningCard->setMinimumWidth(cardWidth);
}

void FormWarning::scheduleThemeRefresh()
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

void FormWarning::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateResponsiveLayout();
}

void FormWarning::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // Default to the safe choice for a destructive confirmation.
    ui->button_cancel->setFocus(Qt::OtherFocusReason);
}

void FormWarning::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        event->accept();
        // The controller deletes this widget from the slot, so defer the call.
        QMetaObject::invokeMethod(this, "on_button_cancel_clicked", Qt::QueuedConnection);
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        event->accept();
        QMetaObject::invokeMethod(this, "on_button_ok_clicked", Qt::QueuedConnection);
        return;
    }
    QWidget::keyPressEvent(event);
}

bool FormWarning::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::ThemeChange) {
        scheduleThemeRefresh();
    }
    return result;
}

void FormWarning::on_button_ok_clicked()
{
    _controller->HideWarning(true);
}

void FormWarning::on_button_cancel_clicked()
{
   _controller->HideWarning(false);
}
