#ifndef VMTTHEME_H
#define VMTTHEME_H

#include <QColor>
#include <QString>

class QApplication;
class QWidget;

/** Material 3 (Material You) design tokens and styles for VTM. */
class VmtTheme
{
public:
    enum class TypeStyle {
        DisplayLarge,
        HeadlineSmall,
        TitleLarge,
        TitleMedium,
        BodyLarge,
        BodyMedium,
        LabelLarge,
        LabelMedium,
        LabelSmall,
    };

    // --- Material 3 color roles ---
    static const QColor& primary();
    static const QColor& onPrimary();
    static const QColor& primaryContainer();
    static const QColor& onPrimaryContainer();
    static const QColor& secondary();
    static const QColor& onSecondary();
    static const QColor& secondaryContainer();
    static const QColor& onSecondaryContainer();
    static const QColor& tertiary();
    static const QColor& onTertiary();
    static const QColor& tertiaryContainer();
    static const QColor& onTertiaryContainer();
    static const QColor& error();
    static const QColor& onError();
    static const QColor& errorContainer();
    static const QColor& onErrorContainer();
    static const QColor& success();
    static const QColor& onSuccess();
    static const QColor& successContainer();
    static const QColor& onSuccessContainer();
    static const QColor& warning();
    static const QColor& warningContainer();
    static const QColor& onWarningContainer();

    static const QColor& background();
    static const QColor& onBackground();
    static const QColor& surface();
    static const QColor& onSurface();
    static const QColor& surfaceVariant();
    static const QColor& onSurfaceVariant();
    static const QColor& onSurfaceSecondary();
    static const QColor& surfaceDim();
    static const QColor& surfaceBright();
    static const QColor& surfaceContainerLowest();
    static const QColor& surfaceContainerLow();
    static const QColor& surfaceContainer();
    static const QColor& surfaceContainerHigh();
    static const QColor& surfaceContainerHighest();
    static const QColor& inverseSurface();
    static const QColor& onInverseSurface();
    static const QColor& inversePrimary();
    static const QColor& outline();
    static const QColor& outlineVariant();
    static const QColor& divider();
    static const QColor& scrim();

    // --- Legacy role aliases used by older widgets ---
    static const QColor& primaryDark();
    static const QColor& primaryLight();
    static const QColor& selectionBackground();
    static const QColor& onSelection();

    // --- Diagram canvas roles ---
    static const QColor& canvasWorkspace();
    static const QColor& diagramBackground();
    static const QColor& diagramGrid();
    static const QColor& diagramLine();
    static const QColor& diagramLineSelected();
    static const QColor& machineFill();
    static const QColor& machineFillSelected();
    static const QColor& diagramNodeFillSelected();
    static const QColor& diagramNodeBorder();
    static const QColor& diagramNodeBorderSelected();

    // --- Shape, spacing and typography tokens ---
    static constexpr int spacing(int step) { return step; }
    static constexpr int radiusExtraSmall() { return 4; }
    static constexpr int radiusSmall() { return 8; }
    static constexpr int radiusMedium() { return 12; }
    static constexpr int radiusLarge() { return 16; }
    static constexpr int radiusExtraLarge() { return 28; }
    static constexpr int touchTarget() { return 48; }
    static int fontPixels(TypeStyle style);
    static QString fontFamily();
    static QString monoFontFamily();
    static void ensureFontsLoaded();

    // --- Theme state ---
    static bool isDarkMode();
    static void setDarkMode(bool dark, QApplication* app = nullptr);
    static void applyApplication(QApplication* app);
    static void polishWidgetTree(QWidget* root);
    /** Clear hard-coded UI colors and apply themed inputs, lists, canvas, tape. */
    static void applyThemedWidgets(QWidget* root);
    /** Re-apply diagram colors on all FormEditorWidget instances under root. */
    static void refreshDiagramViews(QWidget* root);
    static void applyIconToolBar(QWidget* toolbarRoot);
    /** Re-apply toolbar chrome on all known toolbar frames under root. */
    static void applyIconToolBarsInTree(QWidget* root);

    // --- Stylesheet builders ---
    static QString applicationStyleSheet();
    static QString headerChromeStyle();
    static QString contentAreaStyle();
    static QString breadcrumbLinkStyle();
    static QString breadcrumbCurrentStyle();
    static QString toolButtonStyle();
    static QString iconToolButtonStyle();
    static QString toolbarToolButtonStyle();
    static QString alphabetButtonStyle();
    static QString inputStyle();
    static QString surfaceToolButtonStyle();
    static QString lineEditTapeStyle(bool machineHead);
    static QString primaryButtonStyle();
    static QString tonalButtonStyle();
    static QString outlinedButtonStyle();
    static QString textButtonStyle();
    static QString dangerButtonStyle();
    static QString cardStyle();
    static QString chipStyle();
    static QString selectedChipStyle();
    static QString sectionTitleStyle();
    static QString accentPanelStyle();
    static QString panelSurfaceStyle();
    static QString listSurfaceStyle();
    static QString codeSurfaceStyle();
    static QString dialogStyle();
    static QString navigationRailStyle();
    static QString errorTextStyle();

    static QString colorName(const QColor& color);
    static QString rgbaName(const QColor& color, qreal alpha);
};

#endif // VMTTHEME_H
