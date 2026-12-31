#include "vmttheme.h"

#include "formeditorwidget.h"
#include "formlinewidget.h"
#include "vmticons.h"

#include <QApplication>
#include <QComboBox>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QToolButton>
#include <QWidget>

#include <algorithm>

namespace {

struct Palette {
    QColor primary;
    QColor onPrimary;
    QColor primaryContainer;
    QColor onPrimaryContainer;
    QColor secondary;
    QColor onSecondary;
    QColor secondaryContainer;
    QColor onSecondaryContainer;
    QColor tertiary;
    QColor onTertiary;
    QColor tertiaryContainer;
    QColor onTertiaryContainer;
    QColor error;
    QColor onError;
    QColor errorContainer;
    QColor onErrorContainer;
    QColor success;
    QColor onSuccess;
    QColor successContainer;
    QColor onSuccessContainer;
    QColor warning;
    QColor warningContainer;
    QColor onWarningContainer;
    QColor surface;
    QColor onSurface;
    QColor surfaceVariant;
    QColor onSurfaceVariant;
    QColor surfaceDim;
    QColor surfaceBright;
    QColor surfaceContainerLowest;
    QColor surfaceContainerLow;
    QColor surfaceContainer;
    QColor surfaceContainerHigh;
    QColor surfaceContainerHighest;
    QColor inverseSurface;
    QColor onInverseSurface;
    QColor inversePrimary;
    QColor outline;
    QColor outlineVariant;

    QColor canvasWorkspace;
    QColor diagramBackground;
    QColor diagramGrid;
    QColor diagramLine;
    QColor diagramLineSelected;
    QColor machineFill;
    QColor machineFillSelected;
    QColor diagramNodeBorder;
    QColor diagramNodeBorderSelected;
};

const Palette kLightPalette = {
    QColor("#415F91"), QColor("#FFFFFF"), QColor("#D6E3FF"), QColor("#284777"),
    QColor("#565F71"), QColor("#FFFFFF"), QColor("#DAE2F9"), QColor("#3E4759"),
    QColor("#705575"), QColor("#FFFFFF"), QColor("#FAD8FD"), QColor("#573E5C"),
    QColor("#BA1A1A"), QColor("#FFFFFF"), QColor("#FFDAD6"), QColor("#93000A"),
    QColor("#146C2E"), QColor("#FFFFFF"), QColor("#A6F4B8"), QColor("#00210B"),
    QColor("#7A5900"), QColor("#FFDF9E"), QColor("#261A00"),
    QColor("#F9F9FF"), QColor("#191C20"), QColor("#E0E2EC"), QColor("#44474E"),
    QColor("#D9D9E0"), QColor("#F9F9FF"),
    QColor("#FFFFFF"), QColor("#F3F3FA"), QColor("#EDEDF4"), QColor("#E7E8EE"),
    QColor("#E1E2E8"), QColor("#2E3036"), QColor("#F0F0F7"), QColor("#AAC7FF"),
    QColor("#74777F"), QColor("#C4C6D0"),
    QColor("#F3F3FA"), QColor("#F7F8FC"), QColor("#D5D8E1"), QColor("#44474E"),
    QColor("#415F91"), QColor("#FFFFFF"), QColor("#D6E3FF"), QColor("#74777F"),
    QColor("#415F91"),
};

const Palette kDarkPalette = {
    QColor("#AAC7FF"), QColor("#0A305F"), QColor("#284777"), QColor("#D6E3FF"),
    QColor("#BEC6DC"), QColor("#283141"), QColor("#3E4759"), QColor("#DAE2F9"),
    QColor("#DDBCE0"), QColor("#3F2844"), QColor("#573E5C"), QColor("#FAD8FD"),
    QColor("#FFB4AB"), QColor("#690005"), QColor("#93000A"), QColor("#FFDAD6"),
    QColor("#6DD58C"), QColor("#00391A"), QColor("#0F5223"), QColor("#A6F4B8"),
    QColor("#F5BF48"), QColor("#5C4200"), QColor("#FFDF9E"),
    QColor("#111318"), QColor("#E2E2E9"), QColor("#44474E"), QColor("#C4C6D0"),
    QColor("#111318"), QColor("#37393E"),
    QColor("#0C0E13"), QColor("#191C20"), QColor("#1D2024"), QColor("#282A2F"),
    QColor("#33353A"), QColor("#E2E2E9"), QColor("#2E3036"), QColor("#415F91"),
    QColor("#8E9099"), QColor("#44474E"),
    QColor("#191C20"), QColor("#111318"), QColor("#33353A"), QColor("#C4C6D0"),
    QColor("#AAC7FF"), QColor("#1D2024"), QColor("#284777"), QColor("#8E9099"),
    QColor("#AAC7FF"),
};

Palette gPalette = kLightPalette;
QColor gDiagramNodeFillSelected = kLightPalette.primaryContainer;
QColor gScrim(0, 0, 0);
bool gDarkMode = false;
bool gFontsLoaded = false;

QColor blendColors(const QColor& base, const QColor& overlay, qreal amount)
{
    const qreal keep = 1.0 - std::clamp(amount, 0.0, 1.0);
    return QColor::fromRgbF(base.redF() * keep + overlay.redF() * amount,
                            base.greenF() * keep + overlay.greenF() * amount,
                            base.blueF() * keep + overlay.blueF() * amount,
                            1.0);
}

bool isLegacyStyleSheet(const QString& styleSheet)
{
    return styleSheet.contains("#012C40", Qt::CaseInsensitive)
           || styleSheet.contains("#01547a", Qt::CaseInsensitive)
           || styleSheet.contains("rgb(232,143,12)", Qt::CaseInsensitive)
           || styleSheet.contains("rgb(232, 143, 12)", Qt::CaseInsensitive)
           || styleSheet.contains("background-color:gray", Qt::CaseInsensitive)
           || styleSheet.contains("color:darkgray", Qt::CaseInsensitive)
           || styleSheet.contains("rgb(80, 80, 80)", Qt::CaseInsensitive);
}

bool shouldClearWidgetStyle(const QString& styleSheet)
{
    if (styleSheet.isEmpty()) {
        return false;
    }
    if (isLegacyStyleSheet(styleSheet)) {
        return true;
    }
    return styleSheet.contains(QStringLiteral("background:white"), Qt::CaseInsensitive)
           || styleSheet.contains(QStringLiteral("background-color:white"), Qt::CaseInsensitive)
           || styleSheet.contains(QStringLiteral("background-color: white"), Qt::CaseInsensitive)
           || styleSheet.contains(QStringLiteral("background: white"), Qt::CaseInsensitive);
}

void applyThemedWidget(QWidget* widget)
{
    if (!widget) {
        return;
    }

    if (shouldClearWidgetStyle(widget->styleSheet())) {
        widget->setStyleSheet(QString());
    }

    if (auto* lineEdit = qobject_cast<QLineEdit*>(widget)) {
        lineEdit->setStyleSheet(VmtTheme::inputStyle());
    } else if (auto* textEdit = qobject_cast<QTextEdit*>(widget)) {
        const QString name = textEdit->objectName();
        if (name == QLatin1String("_text") || name == QLatin1String("_text_ru")) {
            textEdit->setStyleSheet(VmtTheme::accentPanelStyle());
        } else {
            textEdit->setStyleSheet(VmtTheme::inputStyle());
        }
    } else if (auto* plain = qobject_cast<QPlainTextEdit*>(widget)) {
        plain->setStyleSheet(VmtTheme::inputStyle());
    } else if (auto* combo = qobject_cast<QComboBox*>(widget)) {
        combo->setStyleSheet(VmtTheme::inputStyle());
    } else if (auto* spin = qobject_cast<QSpinBox*>(widget)) {
        spin->setStyleSheet(VmtTheme::inputStyle());
    } else if (auto* list = qobject_cast<QListWidget*>(widget)) {
        list->setStyleSheet(VmtTheme::listSurfaceStyle());
    } else if (auto* tool = qobject_cast<QToolButton*>(widget)) {
        if (tool->objectName().startsWith(QLatin1String("button_z"))) {
            tool->setStyleSheet(VmtTheme::chipStyle());
        } else if (widget->parentWidget()
                   && QLatin1String(widget->parentWidget()->metaObject()->className())
                          == QLatin1String("FormAlphabit")) {
            tool->setStyleSheet(VmtTheme::alphabetButtonStyle());
        }
    }

    for (QObject* child : widget->children()) {
        if (auto* childWidget = qobject_cast<QWidget*>(child)) {
            applyThemedWidget(childWidget);
        }
    }
}

void polishWidgetTreeImpl(QWidget* root)
{
    if (!root) {
        return;
    }

    if (shouldClearWidgetStyle(root->styleSheet())) {
        root->setStyleSheet(QString());
    }

    for (QObject* child : root->children()) {
        if (auto* widget = qobject_cast<QWidget*>(child)) {
            polishWidgetTreeImpl(widget);
        }
    }
}

} // namespace

const QColor& VmtTheme::primary() { return gPalette.primary; }
const QColor& VmtTheme::onPrimary() { return gPalette.onPrimary; }
const QColor& VmtTheme::primaryContainer() { return gPalette.primaryContainer; }
const QColor& VmtTheme::onPrimaryContainer() { return gPalette.onPrimaryContainer; }
const QColor& VmtTheme::secondary() { return gPalette.secondary; }
const QColor& VmtTheme::onSecondary() { return gPalette.onSecondary; }
const QColor& VmtTheme::secondaryContainer() { return gPalette.secondaryContainer; }
const QColor& VmtTheme::onSecondaryContainer() { return gPalette.onSecondaryContainer; }
const QColor& VmtTheme::tertiary() { return gPalette.tertiary; }
const QColor& VmtTheme::onTertiary() { return gPalette.onTertiary; }
const QColor& VmtTheme::tertiaryContainer() { return gPalette.tertiaryContainer; }
const QColor& VmtTheme::onTertiaryContainer() { return gPalette.onTertiaryContainer; }
const QColor& VmtTheme::error() { return gPalette.error; }
const QColor& VmtTheme::onError() { return gPalette.onError; }
const QColor& VmtTheme::errorContainer() { return gPalette.errorContainer; }
const QColor& VmtTheme::onErrorContainer() { return gPalette.onErrorContainer; }
const QColor& VmtTheme::success() { return gPalette.success; }
const QColor& VmtTheme::onSuccess() { return gPalette.onSuccess; }
const QColor& VmtTheme::successContainer() { return gPalette.successContainer; }
const QColor& VmtTheme::onSuccessContainer() { return gPalette.onSuccessContainer; }
const QColor& VmtTheme::warning() { return gPalette.warning; }
const QColor& VmtTheme::warningContainer() { return gPalette.warningContainer; }
const QColor& VmtTheme::onWarningContainer() { return gPalette.onWarningContainer; }
const QColor& VmtTheme::background() { return gPalette.surface; }
const QColor& VmtTheme::onBackground() { return gPalette.onSurface; }
const QColor& VmtTheme::surface() { return gPalette.surfaceContainerLowest; }
const QColor& VmtTheme::onSurface() { return gPalette.onSurface; }
const QColor& VmtTheme::surfaceVariant() { return gPalette.surfaceVariant; }
const QColor& VmtTheme::onSurfaceVariant() { return gPalette.onSurfaceVariant; }
const QColor& VmtTheme::onSurfaceSecondary() { return gPalette.onSurfaceVariant; }
const QColor& VmtTheme::surfaceDim() { return gPalette.surfaceDim; }
const QColor& VmtTheme::surfaceBright() { return gPalette.surfaceBright; }
const QColor& VmtTheme::surfaceContainerLowest() { return gPalette.surfaceContainerLowest; }
const QColor& VmtTheme::surfaceContainerLow() { return gPalette.surfaceContainerLow; }
const QColor& VmtTheme::surfaceContainer() { return gPalette.surfaceContainer; }
const QColor& VmtTheme::surfaceContainerHigh() { return gPalette.surfaceContainerHigh; }
const QColor& VmtTheme::surfaceContainerHighest() { return gPalette.surfaceContainerHighest; }
const QColor& VmtTheme::inverseSurface() { return gPalette.inverseSurface; }
const QColor& VmtTheme::onInverseSurface() { return gPalette.onInverseSurface; }
const QColor& VmtTheme::inversePrimary() { return gPalette.inversePrimary; }
const QColor& VmtTheme::outline() { return gPalette.outline; }
const QColor& VmtTheme::outlineVariant() { return gPalette.outlineVariant; }
const QColor& VmtTheme::divider() { return gPalette.outlineVariant; }
const QColor& VmtTheme::scrim() { return gScrim; }
const QColor& VmtTheme::primaryDark() { return gPalette.inverseSurface; }
const QColor& VmtTheme::primaryLight() { return gPalette.primaryContainer; }
const QColor& VmtTheme::selectionBackground() { return gPalette.secondaryContainer; }
const QColor& VmtTheme::onSelection() { return gPalette.onSecondaryContainer; }
const QColor& VmtTheme::canvasWorkspace() { return gPalette.canvasWorkspace; }
const QColor& VmtTheme::diagramBackground() { return gPalette.diagramBackground; }
const QColor& VmtTheme::diagramGrid() { return gPalette.diagramGrid; }
const QColor& VmtTheme::diagramLine() { return gPalette.diagramLine; }
const QColor& VmtTheme::diagramLineSelected() { return gPalette.diagramLineSelected; }
const QColor& VmtTheme::machineFill() { return gPalette.machineFill; }
const QColor& VmtTheme::machineFillSelected() { return gPalette.machineFillSelected; }
const QColor& VmtTheme::diagramNodeFillSelected() { return gDiagramNodeFillSelected; }
const QColor& VmtTheme::diagramNodeBorder() { return gPalette.diagramNodeBorder; }
const QColor& VmtTheme::diagramNodeBorderSelected() { return gPalette.diagramNodeBorderSelected; }

int VmtTheme::fontPixels(TypeStyle style)
{
    switch (style) {
    case TypeStyle::DisplayLarge: return 32;
    case TypeStyle::HeadlineSmall: return 24;
    case TypeStyle::TitleLarge: return 20;
    case TypeStyle::TitleMedium: return 16;
    case TypeStyle::BodyLarge: return 15;
    case TypeStyle::BodyMedium: return 13;
    case TypeStyle::LabelLarge: return 14;
    case TypeStyle::LabelMedium: return 12;
    case TypeStyle::LabelSmall: return 11;
    }
    return 14;
}

QString VmtTheme::fontFamily()
{
    return QStringLiteral("Roboto");
}

QString VmtTheme::monoFontFamily()
{
    return QStringLiteral("Roboto Mono");
}

void VmtTheme::ensureFontsLoaded()
{
    if (gFontsLoaded || !QGuiApplication::instance()) {
        return;
    }
    const QStringList fonts = {
        QStringLiteral(":/fonts/Roboto-Regular.ttf"),
        QStringLiteral(":/fonts/Roboto-Medium.ttf"),
        QStringLiteral(":/fonts/Roboto-Bold.ttf"),
        QStringLiteral(":/fonts/RobotoMono-Regular.ttf"),
        QStringLiteral(":/fonts/RobotoMono-Medium.ttf"),
        QStringLiteral(":/fonts/RobotoMono-Bold.ttf"),
    };
    for (const QString& path : fonts) {
        QFontDatabase::addApplicationFont(path);
    }
    gFontsLoaded = true;
}

QString VmtTheme::colorName(const QColor& color)
{
    return color.name(QColor::HexRgb);
}

QString VmtTheme::rgbaName(const QColor& color, qreal alpha)
{
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(qRound(alpha * 255.0));
}

QString VmtTheme::applicationStyleSheet()
{
    const QString surface = colorName(gPalette.surface);
    const QString surfaceLow = colorName(gPalette.surfaceContainerLow);
    const QString surfaceHigh = colorName(gPalette.surfaceContainerHigh);
    const QString surfaceHighest = colorName(gPalette.surfaceContainerHighest);
    const QString surfaceLowest = colorName(gPalette.surfaceContainerLowest);
    const QString onSurface = colorName(gPalette.onSurface);
    const QString onSurfaceVariant = colorName(gPalette.onSurfaceVariant);
    const QString primary = colorName(gPalette.primary);
    const QString onPrimary = colorName(gPalette.onPrimary);
    const QString primaryContainer = colorName(gPalette.primaryContainer);
    const QString onPrimaryContainer = colorName(gPalette.onPrimaryContainer);
    const QString secondaryContainer = colorName(gPalette.secondaryContainer);
    const QString onSecondaryContainer = colorName(gPalette.onSecondaryContainer);
    const QString outline = colorName(gPalette.outline);
    const QString outlineVariant = colorName(gPalette.outlineVariant);
    const QString error = colorName(gPalette.error);
    const QString onError = colorName(gPalette.onError);
    const QString inverseSurface = colorName(gPalette.inverseSurface);
    const QString onInverseSurface = colorName(gPalette.onInverseSurface);
    const QString hoverSurface = colorName(blendColors(gPalette.surfaceContainerLow,
                                                       gPalette.onSurface, 0.08));
    const QString pressedSurface = colorName(blendColors(gPalette.surfaceContainerLow,
                                                         gPalette.onSurface, 0.12));
    const QString hoverPrimary = colorName(blendColors(gPalette.primary,
                                                       gPalette.onPrimary, 0.08));
    const QString pressedPrimary = colorName(blendColors(gPalette.primary,
                                                         QColor(0, 0, 0), 0.16));
    const QString disabledBg = colorName(blendColors(gPalette.surfaceContainerLow,
                                                     gPalette.onSurface, 0.12));
    const QString disabledFg = colorName(blendColors(gPalette.surfaceContainerLow,
                                                     gPalette.onSurface, 0.38));
    const QString scrollHandle = colorName(blendColors(gPalette.surfaceContainerLow,
                                                       gPalette.onSurface, 0.28));

    QString css;
    auto rule = [&css](const QString& text) { css += text; };

    rule(QStringLiteral(
        "QWidget { font-family: \"%1\"; font-size: 14px; color: %2; background-color: transparent; }")
             .arg(fontFamily(), onSurface));
    rule(QStringLiteral("QMainWindow, QDialog { background-color: %1; }").arg(surface));
    rule(QStringLiteral("QFrame, QGroupBox { background-color: transparent; border: none; }"));
    rule(QStringLiteral("QLabel { background: transparent; color: %1; }").arg(onSurface));
    rule(QStringLiteral("QWidget#frame_header { background-color: %1; border-bottom: 1px solid %2; }")
             .arg(gPalette.surfaceContainer.name(), outlineVariant));
    rule(QStringLiteral("QWidget#frame_zoom { background-color: %1; border: 1px solid %2; border-radius: 16px; }")
             .arg(gPalette.surfaceContainerHigh.name(), outlineVariant));

    rule(QStringLiteral(
             "QLineEdit, QAbstractSpinBox, QComboBox, QTextEdit, QPlainTextEdit {"
             " background-color: %1; color: %2; border: 1px solid %3;"
             " border-radius: 8px; padding: 8px 12px;"
             " selection-background-color: %4; selection-color: %5;"
             "}")
             .arg(surfaceLowest, onSurface, outline, primary, onPrimary));
    rule(QStringLiteral(
             "QLineEdit:focus, QAbstractSpinBox:focus, QComboBox:focus, QTextEdit:focus, QPlainTextEdit:focus {"
             " border: 2px solid %1; padding: 7px 11px; }")
             .arg(primary));
    rule(QStringLiteral("QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled { color: %1; background-color: %2; }")
             .arg(disabledFg, disabledBg));
    rule(QStringLiteral("QComboBox::drop-down { border: none; width: 28px; }"));
    rule(QStringLiteral("QComboBox QAbstractItemView { background-color: %1; color: %2; border: 1px solid %3; selection-background-color: %4; selection-color: %5; }")
             .arg(gPalette.surfaceContainer.name(), onSurface, outlineVariant,
                  secondaryContainer, onSecondaryContainer));

    rule(QStringLiteral(
             "QPushButton {"
             " background-color: %1; color: %2; border: none; border-radius: 20px;"
             " padding: 10px 24px; font-weight: 500; min-height: 20px;"
             "}"
             "QPushButton:hover { background-color: %3; }"
             "QPushButton:pressed { background-color: %4; }"
             "QPushButton:disabled { background-color: %5; color: %6; }"
             "QPushButton:flat { background-color: transparent; color: %1; }")
             .arg(primary, onPrimary, hoverPrimary, pressedPrimary, disabledBg, disabledFg));
    rule(QStringLiteral(
             "QToolButton {"
             " background-color: transparent; color: %1; border: none;"
             " border-radius: 20px; padding: 8px; font-weight: 500;"
             "}"
             "QToolButton:hover { background-color: %2; color: %3; }"
             "QToolButton:pressed { background-color: %4; }"
             "QToolButton:checked { background-color: %5; color: %6; }"
             "QToolButton:disabled { color: %7; }")
             .arg(onSurfaceVariant, hoverSurface, onSurface, pressedSurface,
                  primaryContainer, onPrimaryContainer, disabledFg));
    rule(QStringLiteral(
             "QToolButton[primary=\"true\"] { background-color: %1; color: %2;"
             " border-radius: 20px; padding: 8px 16px; font-weight: 500; }"
             "QToolButton[primary=\"true\"]:hover { background-color: %3; color: %2; }"
             "QToolButton[primary=\"true\"]:pressed { background-color: %4; color: %2; }")
             .arg(primary, onPrimary, hoverPrimary, pressedPrimary));

    rule(QStringLiteral(
             "QListWidget, QListView, QTreeView, QTableView {"
             " background-color: %1; color: %2; border: 1px solid %3;"
             " border-radius: 12px; padding: 4px; outline: none;"
             " selection-background-color: %4; selection-color: %5;"
             "}"
             "QListWidget::item, QListView::item, QTreeView::item {"
             " padding: 8px; border-radius: 10px; min-height: 28px;"
             "}"
             "QListWidget::item:hover, QListView::item:hover, QTreeView::item:hover { background-color: %6; color: %2; }"
             "QListWidget::item:selected, QListView::item:selected, QTreeView::item:selected {"
             " background-color: %4; color: %5; }"
             "QHeaderView::section { background-color: %7; color: %8; border: none; padding: 8px; font-weight: 500; }")
             .arg(surfaceLow, onSurface, outlineVariant, secondaryContainer,
                  onSecondaryContainer, hoverSurface, gPalette.surfaceContainer.name(),
                  onSurfaceVariant));

    rule(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    rule(QStringLiteral(
             "QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }"
             "QScrollBar::handle:vertical { background: %1; border-radius: 4px; min-height: 32px; }"
             "QScrollBar::handle:vertical:hover { background: %2; }"
             "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
             "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
             "QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }"
             "QScrollBar::handle:horizontal { background: %1; border-radius: 4px; min-width: 32px; }"
             "QScrollBar::handle:horizontal:hover { background: %2; }"
             "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
             "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }")
             .arg(scrollHandle, outline));

    rule(QStringLiteral(
             "QSlider::groove:horizontal { height: 4px; background: %1; border-radius: 2px; }"
             "QSlider::sub-page:horizontal { background: %2; border-radius: 2px; }"
             "QSlider::handle:horizontal { background: %2; border: 2px solid %3; width: 16px; margin: -7px 0; border-radius: 10px; }"
             "QSlider::handle:horizontal:hover { background: %4; }")
             .arg(outlineVariant, primary, surface, hoverPrimary));

    rule(QStringLiteral(
             "QTabWidget::pane { border: none; background: transparent; }"
             "QTabBar::tab { background: transparent; color: %1; padding: 9px 16px;"
             " border: none; border-radius: 18px; margin: 2px; font-weight: 500; }"
             "QTabBar::tab:hover { background-color: %2; color: %3; }"
             "QTabBar::tab:selected { background-color: %4; color: %5; }")
             .arg(onSurfaceVariant, hoverSurface, onSurface, secondaryContainer,
                  onSecondaryContainer));

    rule(QStringLiteral(
             "QMenu { background-color: %1; color: %2; border: 1px solid %3;"
             " border-radius: 12px; padding: 8px; }"
             "QMenu::item { padding: 8px 24px 8px 12px; border-radius: 8px; }"
             "QMenu::item:selected { background-color: %4; color: %5; }"
             "QMenu::separator { height: 1px; background: %3; margin: 4px 8px; }")
             .arg(gPalette.surfaceContainer.name(), onSurface, outlineVariant,
                  secondaryContainer, onSecondaryContainer));
    rule(QStringLiteral("QToolTip { background-color: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 6px 8px; font-size: 12px; }")
             .arg(inverseSurface, onInverseSurface, outline));
    rule(QStringLiteral("QErrorMessage, QMessageBox { background-color: %1; }").arg(gPalette.surfaceContainerHigh.name()));
    rule(QStringLiteral("QLineEdit[tapeHead=\"true\"] { }"));
    rule(QStringLiteral("QLabel[role=\"error\"] { color: %1; }").arg(error));
    rule(QStringLiteral("QLabel[role=\"muted\"] { color: %1; }").arg(onSurfaceVariant));
    rule(QStringLiteral("QPushButton[danger=\"true\"] { background-color: %1; color: %2; }").arg(error, onError));
    rule(QStringLiteral("QWidget[danger=\"true\"] { }"));
    rule(QStringLiteral("QWidget#surface-high { background-color: %1; }").arg(surfaceHigh));
    rule(QStringLiteral("QWidget#surface-highest { background-color: %1; }").arg(surfaceHighest));
    return css;
}

QString VmtTheme::headerChromeStyle()
{
    return QStringLiteral("QWidget { background-color: %1; color: %2; }")
        .arg(colorName(gPalette.surfaceContainer), colorName(gPalette.onSurface));
}

QString VmtTheme::contentAreaStyle()
{
    return QStringLiteral("QWidget { background-color: %1; color: %2; }")
        .arg(colorName(gPalette.surface), colorName(gPalette.onSurface));
}

QString VmtTheme::breadcrumbLinkStyle()
{
    return QStringLiteral("QLabel { color: %1; background: transparent; font-weight: 500; }")
        .arg(colorName(gPalette.primary));
}

QString VmtTheme::breadcrumbCurrentStyle()
{
    return QStringLiteral("QLabel { color: %1; background: transparent; font-weight: 600; }")
        .arg(colorName(gPalette.onSurface));
}

QString VmtTheme::toolButtonStyle()
{
    return iconToolButtonStyle();
}

QString VmtTheme::iconToolButtonStyle()
{
    const QString hover = colorName(blendColors(gPalette.surfaceContainerLow,
                                                gPalette.onSurface, 0.08));
    const QString pressed = colorName(blendColors(gPalette.surfaceContainerLow,
                                                  gPalette.onSurface, 0.12));
    return QStringLiteral(
               "QToolButton { background-color: transparent; color: %1; border: none; border-radius: 20px; padding: 8px; }"
               "QToolButton:hover { background-color: %2; color: %3; }"
               "QToolButton:pressed { background-color: %4; }"
               "QToolButton:checked { background-color: %5; color: %6; }"
               "QToolButton:disabled { color: %7; }")
        .arg(colorName(gPalette.onSurfaceVariant), hover, colorName(gPalette.onSurface), pressed,
             colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer),
             colorName(blendColors(gPalette.surfaceContainerLow, gPalette.onSurface, 0.38)));
}

QString VmtTheme::toolbarToolButtonStyle()
{
    return iconToolButtonStyle();
}

QString VmtTheme::inputStyle()
{
    return QStringLiteral(
               "QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {"
               " background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 8px; padding: 8px 12px;"
               " selection-background-color: %4; selection-color: %5; }"
               "QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {"
               " border: 2px solid %6; padding: 7px 11px; }")
        .arg(colorName(gPalette.surfaceContainerLowest), colorName(gPalette.onSurface),
             colorName(gPalette.outline), colorName(gPalette.primary),
             colorName(gPalette.onPrimary), colorName(gPalette.primary));
}

QString VmtTheme::surfaceToolButtonStyle()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 20px; padding: 8px 14px; }"
               "QToolButton:hover { background-color: %4; }"
               "QToolButton:checked { background-color: %5; color: %6; border-color: %5; }")
        .arg(colorName(gPalette.surfaceContainerLowest), colorName(gPalette.onSurface),
             colorName(gPalette.outline), colorName(gPalette.surfaceContainerHigh),
             colorName(gPalette.primary), colorName(gPalette.onPrimary));
}

QString VmtTheme::alphabetButtonStyle()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 12px; font-family: \"%4\"; font-size: 16px; font-weight: 500;"
               " min-width: 24px; min-height: 24px; padding: 6px; }"
               "QToolButton:hover { background-color: %5; }"
               "QToolButton:checked { background-color: %6; color: %7; border: 1px solid %6; }")
        .arg(colorName(gPalette.surfaceContainerHigh), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant), monoFontFamily(),
             colorName(gPalette.surfaceContainerHighest),
             colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer));
}

QString VmtTheme::primaryButtonStyle()
{
    const QString hover = colorName(blendColors(gPalette.primary, gPalette.onPrimary, 0.08));
    const QString pressed = colorName(blendColors(gPalette.primary, QColor(0, 0, 0), 0.16));
    return QStringLiteral(
               "QPushButton { background-color: %1; color: %2; border: none; border-radius: 20px;"
               " padding: 10px 24px; font-weight: 500; }"
               "QPushButton:hover { background-color: %3; }"
               "QPushButton:pressed { background-color: %4; }")
        .arg(colorName(gPalette.primary), colorName(gPalette.onPrimary), hover, pressed);
}

QString VmtTheme::tonalButtonStyle()
{
    return QStringLiteral(
               "QPushButton, QToolButton { background-color: %1; color: %2; border: none; border-radius: 20px;"
               " padding: 10px 24px; font-weight: 500; }"
               "QPushButton:hover, QToolButton:hover { background-color: %3; }")
        .arg(colorName(gPalette.secondaryContainer), colorName(gPalette.onSecondaryContainer),
             colorName(blendColors(gPalette.secondaryContainer, gPalette.onSecondaryContainer, 0.08)));
}

QString VmtTheme::outlinedButtonStyle()
{
    return QStringLiteral(
               "QPushButton { background-color: transparent; color: %1; border: 1px solid %2;"
               " border-radius: 20px; padding: 9px 23px; font-weight: 500; }"
               "QPushButton:hover { background-color: %3; }")
        .arg(colorName(gPalette.primary), colorName(gPalette.outline),
             colorName(blendColors(gPalette.surfaceContainerLowest, gPalette.onSurface, 0.08)));
}

QString VmtTheme::textButtonStyle()
{
    return QStringLiteral(
               "QPushButton { background-color: transparent; color: %1; border: none;"
               " border-radius: 20px; padding: 10px 16px; font-weight: 500; }"
               "QPushButton:hover { background-color: %2; }")
        .arg(colorName(gPalette.primary),
             colorName(blendColors(gPalette.surfaceContainerLowest, gPalette.primary, 0.08)));
}

QString VmtTheme::dangerButtonStyle()
{
    return QStringLiteral(
               "QPushButton { background-color: %1; color: %2; border: none; border-radius: 20px;"
               " padding: 10px 24px; font-weight: 500; }"
               "QPushButton:hover { background-color: %3; }")
        .arg(colorName(gPalette.error), colorName(gPalette.onError),
             colorName(blendColors(gPalette.error, gPalette.onError, 0.08)));
}

QString VmtTheme::cardStyle()
{
    return QStringLiteral(
               "QFrame { background-color: %1; color: %2; border: 1px solid %3; border-radius: 16px; }"
               "QLabel { background-color: transparent; border: none; border-radius: 0; padding: 0; }"
               "QScrollArea { background-color: transparent; border: none; border-radius: 0; }")
        .arg(colorName(gPalette.surfaceContainerLow), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant));
}

QString VmtTheme::chipStyle()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 12px; padding: 7px 12px; font-weight: 500; }"
               "QToolButton:hover { background-color: %4; }"
               "QToolButton:checked { background-color: %5; color: %6; border-color: %5; }")
        .arg(colorName(gPalette.surfaceContainerHigh), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant), colorName(gPalette.surfaceContainerHighest),
             colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer));
}

QString VmtTheme::selectedChipStyle()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 1px solid %1;"
               " border-radius: 12px; padding: 7px 12px; font-weight: 500; }")
        .arg(colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer));
}

QString VmtTheme::sectionTitleStyle()
{
    return QStringLiteral("QLabel { color: %1; font-size: 16px; font-weight: 500; background: transparent; }")
        .arg(colorName(gPalette.onSurface));
}

QString VmtTheme::accentPanelStyle()
{
    return QStringLiteral(
               "QTextEdit, QTextBrowser { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 12px; padding: 12px; }")
        .arg(colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer),
             colorName(gPalette.outlineVariant));
}

QString VmtTheme::lineEditTapeStyle(bool machineHead)
{
    if (machineHead) {
        return QStringLiteral(
                   "QLineEdit { background-color: %1; color: %2; border: 2px solid %3;"
                   " border-radius: 10px; font-family: \"%4\"; font-size: 18px; font-weight: 700;"
                   " padding: 4px; selection-background-color: %3; selection-color: %2; }")
            .arg(colorName(gPalette.primaryContainer), colorName(gPalette.onPrimaryContainer),
                 colorName(gPalette.primary), monoFontFamily());
    }
    return QStringLiteral(
               "QLineEdit { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 10px; font-family: \"%4\"; font-size: 18px; font-weight: 500;"
               " padding: 4px; selection-background-color: %5; selection-color: %6; }")
        .arg(colorName(gPalette.surfaceContainerLowest), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant), monoFontFamily(),
             colorName(gPalette.primary), colorName(gPalette.onPrimary));
}

QString VmtTheme::panelSurfaceStyle()
{
    return QStringLiteral("QWidget { background-color: %1; color: %2; }")
        .arg(colorName(gPalette.surfaceContainerLow), colorName(gPalette.onSurface));
}

QString VmtTheme::listSurfaceStyle()
{
    return QStringLiteral(
               "QListWidget, QListView { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 12px; padding: 4px; outline: none;"
               " selection-background-color: %4; selection-color: %5; }"
               "QListWidget::item, QListView::item { padding: 8px; border-radius: 10px; min-height: 28px; }"
               "QListWidget::item:hover, QListView::item:hover { background-color: %6; }"
               "QListWidget::item:selected, QListView::item:selected { background-color: %4; color: %5; }")
        .arg(colorName(gPalette.surfaceContainerLow), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant), colorName(gPalette.secondaryContainer),
             colorName(gPalette.onSecondaryContainer),
             colorName(blendColors(gPalette.surfaceContainerLow, gPalette.onSurface, 0.08)));
}

QString VmtTheme::codeSurfaceStyle()
{
    return QStringLiteral(
               "QTextEdit, QPlainTextEdit { background-color: %1; color: %2; border: 1px solid %3;"
               " border-radius: 12px; padding: 12px; font-family: \"%4\"; font-size: 13px;"
               " selection-background-color: %5; selection-color: %6; }")
        .arg(colorName(gPalette.surfaceContainerLowest), colorName(gPalette.onSurface),
             colorName(gPalette.outlineVariant), monoFontFamily(),
             colorName(gPalette.primary), colorName(gPalette.onPrimary));
}

QString VmtTheme::dialogStyle()
{
    return QStringLiteral("QDialog, QWidget { background-color: %1; color: %2; }")
        .arg(colorName(gPalette.surfaceContainerHigh), colorName(gPalette.onSurface));
}

QString VmtTheme::navigationRailStyle()
{
    return QStringLiteral("QFrame { background-color: %1; border-right: 1px solid %2; border-radius: 0; }")
        .arg(colorName(gPalette.surfaceContainerLow), colorName(gPalette.outlineVariant));
}

QString VmtTheme::errorTextStyle()
{
    return QStringLiteral("QLabel { color: %1; background: transparent; }")
        .arg(colorName(gPalette.error));
}

void VmtTheme::applyIconToolBar(QWidget* toolbarRoot)
{
    if (!toolbarRoot) {
        return;
    }
    const QString buttonStyle = iconToolButtonStyle();
    const auto buttons = toolbarRoot->findChildren<QToolButton*>();
    for (QToolButton* button : buttons) {
        if (button->property("m3chrome").toBool()) {
            continue;
        }
        button->setStyleSheet(buttonStyle);
    }
}

void VmtTheme::applyIconToolBarsInTree(QWidget* root)
{
    if (!root) {
        return;
    }
    static const QStringList toolbarFrameNames = {
        QStringLiteral("frame_header"),
        QStringLiteral("tool_frame"),
        QStringLiteral("frame_navi"),
    };
    for (QWidget* widget : root->findChildren<QWidget*>()) {
        if (toolbarFrameNames.contains(widget->objectName())) {
            applyIconToolBar(widget);
        }
    }
}

bool VmtTheme::isDarkMode()
{
    return gDarkMode;
}

void VmtTheme::setDarkMode(bool dark, QApplication* app)
{
    gDarkMode = dark;
    gPalette = dark ? kDarkPalette : kLightPalette;
    gDiagramNodeFillSelected = gPalette.primaryContainer;
    if (app) {
        applyApplication(app);
    }
}

void VmtTheme::applyApplication(QApplication* app)
{
    if (!app) {
        return;
    }
    ensureFontsLoaded();
    QFont font(fontFamily());
    font.setPixelSize(fontPixels(TypeStyle::BodyMedium));
    app->setFont(font);
    app->setStyleSheet(applicationStyleSheet());
}

void VmtTheme::polishWidgetTree(QWidget* root)
{
    polishWidgetTreeImpl(root);
}

void VmtTheme::applyThemedWidgets(QWidget* root)
{
    if (!root) {
        return;
    }
    applyThemedWidget(root);
    refreshDiagramViews(root);
    VmtIcons::refreshInterfaceIcons(root);
    for (FormLineWidget* tape : root->findChildren<FormLineWidget*>()) {
        tape->applyTheme();
    }
}

void VmtTheme::refreshDiagramViews(QWidget* root)
{
    if (!root) {
        return;
    }
    for (FormEditorWidget* editor : root->findChildren<FormEditorWidget*>()) {
        editor->applyTheme();
    }
}
