#ifndef SCREENTOOLS_H
#define SCREENTOOLS_H

#include <QObject>
#include <QToolButton>
#include <QSlider>
#include <QFrame>
#include <QSize>
#include <QLabel>
#include <QPushButton>

/** Logical dp-based metrics. No physical DPI scaling: Qt handles devicePixelRatio. */
class ScreenTools : public QObject
{
    Q_OBJECT
private:
    QSize size;
    QSize size2;
    QSize image;
    QSize net;
    size_t _font_size;
public:
    ScreenTools();
    void ResizeButton(QToolButton *btn);
    void ResizeButtonBig(QToolButton *btn);
    void ResizeButton(QPushButton *btn);
    void ResizePropertyPanel(QFrame *frame);
    const QSize& GetImageSize();
    const QSize& GetCellSize();
    const QSize& GetBigButtonSize();
    size_t GetFontSize();
};

#endif // SCREENTOOLS_H
