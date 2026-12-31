#include "vmticons.h"

#include "formeditormachine.h"
#include "vmttheme.h"

#include <QFile>
#include <QFont>
#include <QHash>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>
#include <QToolButton>
#include <QWidget>

#include <vector>

namespace {

QString pathOrEmpty(const char* path)
{
    return path ? QString::fromUtf8(path) : QString();
}

QString svgResource(const QString& name)
{
    if (name.startsWith(QLatin1String(":/"))) {
        return name;
    }
    return QStringLiteral(":/icons/%1.svg").arg(name);
}

QPixmap renderSvg(const QString& iconName, const QColor& color, int logicalSize, qreal dpr)
{
    const QString path = svgResource(iconName);
    if (!QFile::exists(path)) {
        return QPixmap();
    }
    QSvgRenderer renderer(path);
    if (!renderer.isValid()) {
        return QPixmap();
    }

    const int pixels = qMax(1, qRound(logicalSize * dpr));
    QPixmap pixmap(pixels, pixels);
    pixmap.fill(Qt::transparent);
    pixmap.setDevicePixelRatio(dpr);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const QRectF target(0.0, 0.0, logicalSize, logicalSize);
    renderer.render(&painter, target);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(target, color);
    painter.end();
    return pixmap;
}

QPixmap renderLambdaGlyph(const QColor& color, int logicalSize, qreal dpr)
{
    const int pixels = qMax(1, qRound(logicalSize * dpr));
    QPixmap pixmap(pixels, pixels);
    pixmap.fill(Qt::transparent);
    pixmap.setDevicePixelRatio(dpr);

    QFont font(VmtTheme::fontFamily());
    font.setWeight(QFont::DemiBold);
    font.setPixelSize(qMax(1, qRound(logicalSize * 0.86)));
    font.setStyleStrategy(QFont::PreferAntialias);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(QRectF(0.0, 0.0, logicalSize, logicalSize),
                     Qt::AlignCenter, QStringLiteral("λ"));
    painter.end();
    return pixmap;
}

QPixmap renderIcon(const QString& iconName, const QColor& color, int logicalSize, qreal dpr)
{
    if (iconName == QLatin1String("lambda")) {
        return renderLambdaGlyph(color, logicalSize, dpr);
    }
    return renderSvg(iconName, color, logicalSize, dpr);
}

const QHash<QString, QString>& buttonIconNames()
{
    static const QHash<QString, QString> map = {
        {QStringLiteral("button_back"), QStringLiteral("undo")},
        {QStringLiteral("button_debug_back"), QStringLiteral("undo")},
        {QStringLiteral("button_ok"), QStringLiteral("check")},
        {QStringLiteral("button_cancel"), QStringLiteral("close")},
        {QStringLiteral("button_4th"), QStringLiteral("code")},
        {QStringLiteral("button_exercise"), QStringLiteral("school")},
        {QStringLiteral("button_new_machine"), QStringLiteral("add_box")},
        {QStringLiteral("button_open_machine"), QStringLiteral("folder_open")},
        {QStringLiteral("button_save"), QStringLiteral("save")},
        {QStringLiteral("button_export"), QStringLiteral("upload_file")},
        {QStringLiteral("button_export_plantuml"), QStringLiteral("notes")},
        {QStringLiteral("button_run"), QStringLiteral("play_arrow")},
        {QStringLiteral("button_configure"), QStringLiteral("tune")},
        {QStringLiteral("button_debug_run"), QStringLiteral("play_arrow")},
        {QStringLiteral("button_debug_pause"), QStringLiteral("pause")},
        {QStringLiteral("button_debug_stop"), QStringLiteral("stop")},
        {QStringLiteral("button_debug_over"), QStringLiteral("skip_next")},
        {QStringLiteral("button_debug_step"), QStringLiteral("step_into")},
        {QStringLiteral("button_new"), QStringLiteral("add")},
        {QStringLiteral("button_open"), QStringLiteral("folder_open")},
        {QStringLiteral("toolButton"), QStringLiteral("school")},
        {QStringLiteral("button_create"), QStringLiteral("check")},
        {QStringLiteral("button_ok_2"), QStringLiteral("check")},
        {QStringLiteral("button_delete_2"), QStringLiteral("delete")},
        {QStringLiteral("button_project_location"), QStringLiteral("folder_open")},
        {QStringLiteral("_export"), QStringLiteral("upload_file")},
        {QStringLiteral("_copy"), QStringLiteral("content_copy")},
        {QStringLiteral("_ok"), QStringLiteral("play_arrow")},
        {QStringLiteral("_open"), QStringLiteral("folder_open")},
        {QStringLiteral("button_left_page"), QStringLiteral("first_page")},
        {QStringLiteral("button_left"), QStringLiteral("chevron_left")},
        {QStringLiteral("button_right"), QStringLiteral("chevron_right")},
        {QStringLiteral("button_right_page"), QStringLiteral("last_page")},
        {QStringLiteral("tool_pointer"), QStringLiteral("arrow_selector_tool")},
        {QStringLiteral("tool_link"), QStringLiteral("link")},
        {QStringLiteral("tool_translate"), QStringLiteral("pan_tool")},
        {QStringLiteral("tool_trash"), QStringLiteral("delete")},
        {QStringLiteral("tool_machine_start"), QStringLiteral("play_circle")},
        {QStringLiteral("tool_machine_finish"), QStringLiteral("stop_circle")},
        {QStringLiteral("tool_machine_left"), QStringLiteral("west")},
        {QStringLiteral("tool_machine_right"), QStringLiteral("east")},
        {QStringLiteral("tool_machine_left_word"), QStringLiteral("keyboard_double_arrow_left")},
        {QStringLiteral("tool_machine_right_word"), QStringLiteral("keyboard_double_arrow_right")},
        {QStringLiteral("tool_machine_lambda"), QStringLiteral("lambda")},
        {QStringLiteral("tool_machine_copy"), QStringLiteral("content_copy")},
        {QStringLiteral("tool_complex"), QStringLiteral("account_tree")},
        {QStringLiteral("button_zoom_fit"), QStringLiteral("fit_screen")},
    };
    return map;
}

} // namespace

QString VmtIcons::pick(const char* lightSurfacePath, const char* darkSurfacePath)
{
    return VmtTheme::isDarkMode() ? pathOrEmpty(darkSurfacePath) : pathOrEmpty(lightSurfacePath);
}

QIcon VmtIcons::iconForSurface(const char* lightSurfacePath, const char* darkSurfacePath)
{
    return QIcon(pick(lightSurfacePath, darkSurfacePath));
}

QPixmap VmtIcons::pixmapForSurface(const char* lightSurfacePath, const char* darkSurfacePath)
{
    return QPixmap(pick(lightSurfacePath, darkSurfacePath));
}

QString VmtIcons::toolbarChromePath(const char* path)
{
    return pathOrEmpty(path);
}

QPixmap VmtIcons::themedPixmap(const QString& iconName, const QColor& color, int size)
{
    return renderIcon(iconName, color, size, 2.0);
}

QIcon VmtIcons::themedIcon(const QString& iconName, const QColor& color)
{
    QIcon icon;
    const int sizes[] = {16, 20, 24, 32, 40, 48, 64};
    QColor disabledColor = color;
    disabledColor.setAlphaF(0.38);
    for (int size : sizes) {
        for (qreal dpr : {1.0, 2.0, 3.0}) {
            const QPixmap pixmap = renderIcon(iconName, color, size, dpr);
            if (!pixmap.isNull()) {
                icon.addPixmap(pixmap, QIcon::Normal, QIcon::Off);
                icon.addPixmap(pixmap, QIcon::Active, QIcon::Off);
                icon.addPixmap(pixmap, QIcon::Normal, QIcon::On);
                icon.addPixmap(pixmap, QIcon::Active, QIcon::On);
            }
            const QPixmap disabled = renderIcon(iconName, disabledColor, size, dpr);
            if (!disabled.isNull()) {
                icon.addPixmap(disabled, QIcon::Disabled, QIcon::Off);
                icon.addPixmap(disabled, QIcon::Disabled, QIcon::On);
            }
        }
    }
    return icon;
}

QString VmtIcons::iconNameForMachine(ImageType type)
{
    switch (type) {
    case MACHINE_LAMBDA: return QStringLiteral("lambda");
    case MACHINE_START: return QStringLiteral("play_circle");
    case MACHINE_FINISH: return QStringLiteral("stop_circle");
    case MACHINE_LEFT: return QStringLiteral("west");
    case MACHINE_RIGHT: return QStringLiteral("east");
    case MACHINE_LEFT_WORD: return QStringLiteral("keyboard_double_arrow_left");
    case MACHINE_RIGHT_WORD: return QStringLiteral("keyboard_double_arrow_right");
    case MACHINE_COPY: return QStringLiteral("content_copy");
    case CANCEL: return QStringLiteral("cancel");
    case MACHINE_COMPLEX: return QStringLiteral("account_tree");
    case LINK: return QStringLiteral("link");
    case NAVIGATION_CIRCLE: return QStringLiteral("explore");
    default: return QString();
    }
}

QString VmtIcons::machinePath(ImageType type)
{
    const QString name = iconNameForMachine(type);
    return name.isEmpty() ? QString() : svgResource(name);
}

QPixmap VmtIcons::machinePixmap(ImageType type)
{
    const QString name = iconNameForMachine(type);
    if (name.isEmpty()) {
        return QPixmap();
    }
    const QColor color = type == CANCEL ? VmtTheme::error()
                       : type == NAVIGATION_CIRCLE ? VmtTheme::primary()
                       : VmtTheme::diagramLine();
    return themedPixmap(name, color, 96);
}

QIcon VmtIcons::machineIcon(ImageType type)
{
    const QString name = iconNameForMachine(type);
    if (name.isEmpty()) {
        return QIcon();
    }
    const QColor color = type == CANCEL ? VmtTheme::error()
                       : type == NAVIGATION_CIRCLE ? VmtTheme::primary()
                       : VmtTheme::diagramLine();
    return themedIcon(name, color);
}

QString VmtIcons::editorToolPath(const QString& objectName)
{
    const auto& map = buttonIconNames();
    const auto it = map.find(objectName);
    if (it == map.end()) {
        return QString();
    }
    return svgResource(it.value());
}

QPixmap VmtIcons::linkPixmap()
{
    return themedPixmap(QStringLiteral("link"), VmtTheme::diagramLine(), 96);
}

QPixmap VmtIcons::deletePixmap()
{
    return themedPixmap(QStringLiteral("delete"), VmtTheme::error(), 96);
}

QPixmap VmtIcons::handPixmap()
{
    return themedPixmap(QStringLiteral("pan_tool"), VmtTheme::primary(), 96);
}

QPixmap VmtIcons::lambdaPixmap()
{
    return machinePixmap(MACHINE_LAMBDA);
}

QPixmap VmtIcons::cancelPixmap()
{
    return themedPixmap(QStringLiteral("cancel"), VmtTheme::error(), 48);
}

QPixmap VmtIcons::okPixmap()
{
    return themedPixmap(QStringLiteral("check_circle"), VmtTheme::success(), 48);
}

void VmtIcons::loadMachineIcons(std::vector<QPixmap*>& out)
{
    for (QPixmap* pixmap : out) {
        delete pixmap;
    }
    out.clear();

    const ImageType types[] = {
        MACHINE_LAMBDA, MACHINE_START, MACHINE_FINISH, MACHINE_LEFT, MACHINE_RIGHT,
        MACHINE_LEFT_WORD, MACHINE_RIGHT_WORD, MACHINE_COPY, CANCEL, MACHINE_COMPLEX,
        LINK, NAVIGATION_CIRCLE,
    };
    for (ImageType type : types) {
        out.push_back(new QPixmap(machinePixmap(type)));
    }
}

QString VmtIcons::iconNameForButton(const QString& objectName)
{
    return buttonIconNames().value(objectName);
}

void VmtIcons::setButtonIcon(QToolButton* button, const QString& iconName, const QColor& color)
{
    if (!button || iconName.isEmpty()) {
        return;
    }
    const bool defaultColor = !color.isValid();
    const QColor normalColor = defaultColor ? VmtTheme::onSurfaceVariant() : color;
    const QColor checkedColor = defaultColor ? VmtTheme::onPrimaryContainer() : color;
    QColor disabledColor = normalColor;
    disabledColor.setAlphaF(0.38);

    QIcon icon;
    const int sizes[] = {16, 20, 24, 32, 40, 48, 64};
    for (int size : sizes) {
        for (qreal dpr : {1.0, 2.0, 3.0}) {
            const QPixmap pixmap = renderIcon(iconName, normalColor, size, dpr);
            if (!pixmap.isNull()) {
                icon.addPixmap(pixmap, QIcon::Normal, QIcon::Off);
                icon.addPixmap(pixmap, QIcon::Active, QIcon::Off);
            }
            const QPixmap checked = renderIcon(iconName, checkedColor, size, dpr);
            if (!checked.isNull()) {
                icon.addPixmap(checked, QIcon::Normal, QIcon::On);
                icon.addPixmap(checked, QIcon::Active, QIcon::On);
            }
            const QPixmap disabled = renderIcon(iconName, disabledColor, size, dpr);
            if (!disabled.isNull()) {
                icon.addPixmap(disabled, QIcon::Disabled, QIcon::Off);
                icon.addPixmap(disabled, QIcon::Disabled, QIcon::On);
            }
        }
    }
    button->setIcon(icon);
}

void VmtIcons::refreshInterfaceIcons(QWidget* root)
{
    if (!root) {
        return;
    }
    QList<QToolButton*> buttons = root->findChildren<QToolButton*>();
    if (auto* self = qobject_cast<QToolButton*>(root)) {
        buttons.prepend(self);
    }
    for (QToolButton* button : buttons) {
        const QString iconName = iconNameForButton(button->objectName());
        if (!iconName.isEmpty()) {
            setButtonIcon(button, iconName);
        }
    }
}
