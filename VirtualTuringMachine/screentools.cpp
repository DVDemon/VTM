#include "screentools.h"

ScreenTools::ScreenTools()
    : size(24, 24), size2(28, 28), image(64, 64), net(32, 32), _font_size(14)
{
}

size_t ScreenTools::GetFontSize()
{
    return _font_size;
}

const QSize& ScreenTools::GetCellSize()
{
    return net;
}

const QSize& ScreenTools::GetBigButtonSize()
{
    return size2;
}

void ScreenTools::ResizeButtonBig(QToolButton *btn)
{
    if (!btn) return;
    btn->setIconSize(size2);
    btn->setMinimumSize(48, 48);
    btn->setMaximumHeight(56);
}

void ScreenTools::ResizeButton(QToolButton *btn)
{
    if (!btn) return;
    btn->setIconSize(size);
    btn->setMinimumSize(40, 40);
    btn->setMaximumHeight(44);
}

void ScreenTools::ResizeButton(QPushButton *btn)
{
    if (!btn) return;
    btn->setIconSize(size);
    btn->setMinimumHeight(40);
}

void ScreenTools::ResizePropertyPanel(QFrame *frame)
{
    if (!frame) return;
    frame->setMinimumWidth(280);
}

const QSize& ScreenTools::GetImageSize()
{
    return image;
}
