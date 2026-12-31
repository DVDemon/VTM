#include "formactionhint.h"
#include "ui_formactionhint.h"
#include "vmttheme.h"
#include "vmticons.h"

#include <QEvent>

namespace {

void setStyleIfChanged(QWidget *widget, const QString &styleSheet)
{
    if (widget && widget->styleSheet() != styleSheet) {
        widget->setStyleSheet(styleSheet);
    }
}

} // namespace

FormActionHint::FormActionHint(const QString &txt,QPixmap& img,QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormActionHint),
    _usesPlaceholderIcon(img.isNull())
{
    ui->setupUi(this);

    // The hint is a non-interactive overlay: it must never steal focus or block
    // the canvas underneath it.
    setAttribute(Qt::WA_StyledBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setFocusPolicy(Qt::NoFocus);

    VmtTheme::polishWidgetTree(this);

    ui->label_text->setText(txt);
    if (_usesPlaceholderIcon) {
        ui->label_img->setPixmap(
            VmtIcons::themedPixmap(QStringLiteral("lightbulb"), VmtTheme::primary(), 40));
    } else {
        const qreal dpr = img.devicePixelRatio() > 0.0 ? img.devicePixelRatio() : 1.0;
        QPixmap scaled = img.scaled(QSize(qRound(40 * dpr), qRound(40 * dpr)),
                                    Qt::KeepAspectRatio, Qt::SmoothTransformation);
        scaled.setDevicePixelRatio(dpr);
        ui->label_img->setPixmap(scaled);
    }
    ui->label_img->setText(QString());

    applyTheme();
}

FormActionHint::~FormActionHint()
{
    delete ui;
}

void FormActionHint::applyTheme()
{
    const QString styleSheet = QStringLiteral(
        "QWidget#FormActionHint {"
        " background-color: %1; color: %2; border: 1px solid %3; border-radius: %4px; }"
        "QLabel#label_title { color: %2; font-size: 14px; font-weight: 600;"
        " background: transparent; border: none; }"
        "QLabel#label_text { color: %5; font-size: 13px;"
        " background: transparent; border: none; }"
        "QLabel#label_img { background: transparent; border: none; }")
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()))
        .arg(VmtTheme::radiusMedium())
        .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
    setStyleIfChanged(this, styleSheet);

    if (_usesPlaceholderIcon) {
        ui->label_img->setPixmap(
            VmtIcons::themedPixmap(QStringLiteral("lightbulb"), VmtTheme::primary(), 40));
    }
}

bool FormActionHint::event(QEvent *event)
{
    const bool result = QWidget::event(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::StyleChange
        || event->type() == QEvent::ThemeChange) {
        applyTheme();
    }
    return result;
}
