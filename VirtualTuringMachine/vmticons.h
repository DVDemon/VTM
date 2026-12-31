#ifndef VMTICONS_H
#define VMTICONS_H

#include <QColor>
#include <QString>

#include "uicanvas.h"

class QIcon;
class QPixmap;
class QToolButton;
class QWidget;

/** Material Symbols based, theme-aware icon provider. */
class VmtIcons
{
public:
    /** Legacy helpers kept for source compatibility (old raster assets). */
    static QString pick(const char* lightSurfacePath, const char* darkSurfacePath);
    static QIcon iconForSurface(const char* lightSurfacePath, const char* darkSurfacePath);
    static QPixmap pixmapForSurface(const char* lightSurfacePath, const char* darkSurfacePath);
    static QString toolbarChromePath(const char* path);

    /** Render one of the bundled Material Symbols SVGs in the given color. */
    static QPixmap themedPixmap(const QString& iconName, const QColor& color, int size);
    static QIcon themedIcon(const QString& iconName, const QColor& color);

    static QString machinePath(ImageType type);
    static QPixmap machinePixmap(ImageType type);
    static QIcon machineIcon(ImageType type);

    static QString editorToolPath(const QString& objectName);

    static QPixmap linkPixmap();
    static QPixmap deletePixmap();
    static QPixmap handPixmap();
    static QPixmap lambdaPixmap();
    static QPixmap cancelPixmap();
    static QPixmap okPixmap();

    static void loadMachineIcons(std::vector<QPixmap*>& out);
    static void refreshInterfaceIcons(QWidget* root);

    /** Apply a named vector icon to a button, using the current theme colors. */
    static void setButtonIcon(QToolButton* button, const QString& iconName,
                              const QColor& color = QColor());
    static QString iconNameForButton(const QString& objectName);
    static QString iconNameForMachine(ImageType type);
};

#endif // VMTICONS_H
