#include "uicanvas.h"
#include "vmticons.h"
#include "vmttheme.h"

#include <QTransform>
#include <QFontMetricsF>
#include <QPolygonF>
#include <QtMath>

#include <cmath>

//#define STEP 20
//#define FONT_SIZE 18


UICanvas::UICanvas(QBrush background,QPen net,[[maybe_unused]] QPen foreground,QSize size,size_t font_size):
    _brush_background(background),
    _pen_net(net),
    _pen_foreground(QPen(VmtTheme::diagramLine(), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)),
    _pen_selected(QPen(VmtTheme::diagramLineSelected(), 2.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)),
    _pen_error(QPen(VmtTheme::error(), 2.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)),
    _painter(nullptr),
    _fill_normal(QBrush(VmtTheme::machineFill())),
    _fill_selected(VmtTheme::machineFillSelected()),
    _animation(0)
{
    _font_size = font_size;
    _net = size;
    _font = QFont(VmtTheme::monoFontFamily());
    _font.setPixelSize(14);
    _font.setWeight(QFont::Medium);


    for(int i=0;i<10;i++){
        QVector<qreal> dashes;
        _animation_pen[i].setWidthF(1.5);
        _animation_pen[i].setDashOffset(i);
        _animation_pen[i].setCapStyle(Qt::RoundCap);
        _animation_pen[i].setJoinStyle(Qt::RoundJoin);

        dashes << 4 << 4;

        _animation_pen[i].setStyle(Qt::CustomDashLine);
        _animation_pen[i].setDashPattern(dashes);

    }

    applyThemeColors();
}

void UICanvas::reloadMachineIcons()
{
    VmtIcons::loadMachineIcons(_images);
}

void UICanvas::applyThemeColors()
{
    _brush_background = QBrush(VmtTheme::diagramBackground());
    _pen_net = QPen(VmtTheme::diagramGrid(), 1.0, Qt::DotLine, Qt::RoundCap, Qt::RoundJoin);
    QColor majorColor = VmtTheme::diagramGrid();
    majorColor = VmtTheme::isDarkMode() ? majorColor.lighter(118) : majorColor.darker(112);
    _pen_net_major = QPen(majorColor, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    _pen_foreground = QPen(VmtTheme::diagramLine(), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    _pen_selected = QPen(VmtTheme::diagramLineSelected(), 2.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    _pen_error = QPen(VmtTheme::error(), 2.25, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    _fill_normal = QBrush(VmtTheme::machineFill());
    _fill_selected = QBrush(VmtTheme::machineFillSelected());
    for (int i = 0; i < 10; ++i) {
        _animation_pen[i].setColor(VmtTheme::diagramLineSelected());
    }
    _font.setFamily(VmtTheme::monoFontFamily());
    reloadMachineIcons();
}

void UICanvas::SetFontSize(size_t font_size){
    _font_size = font_size;
}
void UICanvas::SetCellSize(QSize size){
    _net = size;
}
size_t UICanvas::GetStep(){
    return _net.width();
}

QPainter *UICanvas::GetPainter(){
    return _painter;
}

void  UICanvas::SetPainter(QPainter *painter){
    _painter = painter;
}



void   UICanvas::SnapToGris(QPoint &point){
    point.rx() = (point.x()/GetStep())*GetStep()+GetStep()/2;
    point.ry() = (point.y()/GetStep())*GetStep()+GetStep()/2;
}

void   UICanvas::Animate(){
    _animation = (_animation+1)%10;
}



double UICanvas::GetFactor(){
    size_t factor = (_state._zoom*100)/100;
    return (double)factor/100.0;
}

void UICanvas::SetCenter(QPoint point,QSize screen_size){
    double factor = GetFactor();
    _state._center.setX(-point.x()+screen_size.width()/(2*factor));
    _state._center.setY(-point.y()+screen_size.height()/(2*factor));
}

QPoint& UICanvas::GetCenter(){
    return _state._center;
}

QRect  UICanvas::ToScreen(const QRect& rect){
    QRect result;
    double factor = GetFactor();
    result.setLeft((rect.left()+_state._center.x())*factor);
    result.setTop((rect.top()+_state._center.y())*factor);
    result.setWidth(rect.width()*factor);
    result.setHeight(rect.height()*factor);
    return result;
}

QPoint UICanvas::ToScreen(QPoint point){
    double factor = GetFactor();
    return QPoint((point.rx()+_state._center.rx())*factor,
                  (point.ry()+_state._center.ry())*factor);
}
QPoint UICanvas::FromScreen(QPoint &shift){
    double factor = GetFactor();
    return QPoint(shift.rx()/factor-_state._center.rx(),shift.ry()/factor-_state._center.ry());
}

QPoint UICanvas::FromScreen(QPoint &&shift){
    double factor = GetFactor();
    return QPoint(shift.rx()/factor-_state._center.rx(),shift.ry()/factor-_state._center.ry());
}

QRect  UICanvas::FromScreen(const QRect& rect){
    QRect result;
    double factor = GetFactor();
    result.setLeft(rect.left()/factor-_state._center.x());
    result.setTop(rect.top()/factor-_state._center.y());
    result.setWidth(rect.width()/factor);
    result.setHeight(rect.height()/factor);
    return result;
}


void UICanvas::MoveInScreen(QPoint &shift){
    double factor = GetFactor();
    _state._center += QPoint(shift.rx()/factor,shift.ry()/factor);
}
void UICanvas::MoveInScreen(QPoint &&shift){
    double factor = GetFactor();
    _state._center += QPoint(shift.rx()/factor,shift.ry()/factor);
}

void UICanvas::SetInScreen(QPoint &&center){
    double factor = GetFactor();
    _state._center = QPoint(center.rx()/factor,center.ry()/factor);
}

void UICanvas::Move(QPoint &shift){
    _state._center += shift;
}
void UICanvas::Move(QPoint &&shift){
    _state._center += shift;
}


size_t UICanvas::GetZoom() const{
    return _state._zoom;
}

void         UICanvas::SetZoom(size_t zoom){
    if(zoom>0) _state._zoom = zoom;
}

void UICanvas::Paint(QPainter &painter,const QRect &rect,const QRect &bounds){
    std::lock_guard<std::mutex> guard(_mutex);
    _painter = &painter;
    PaintBackground(rect,bounds);
}

void UICanvas::PaintBackground(const QRect &rect,const QRect &bounds){
    if (_painter == nullptr) {
        return;
    }

    _painter->save();
    _painter->fillRect(rect, _brush_background);
    _painter->setRenderHint(QPainter::Antialiasing, false);

    const double factor = GetFactor();
    const double step = _net.width() * factor;
    if (step < 4.0) {
        _painter->restore();
        return;
    }

    auto drawGrid = [this, &rect, &bounds, factor](double spacing, const QPen& pen) {
        _painter->setPen(pen);
        const double originX = _state._center.x() * factor;
        const double originY = _state._center.y() * factor;
        double xOffset = std::fmod(originX, spacing);
        double yOffset = std::fmod(originY, spacing);
        if (xOffset < 0.0) xOffset += spacing;
        if (yOffset < 0.0) yOffset += spacing;
        for (double x = xOffset; x <= bounds.width(); x += spacing) {
            if (x >= rect.left() - 0.5 && x <= rect.right() + 0.5) {
                _painter->drawLine(QLineF(x, 0.0, x, bounds.height()));
            }
        }
        for (double y = yOffset; y <= bounds.height(); y += spacing) {
            if (y >= rect.top() - 0.5 && y <= rect.bottom() + 0.5) {
                _painter->drawLine(QLineF(0.0, y, bounds.width(), y));
            }
        }
    };

    if (factor >= 0.6) {
        drawGrid(step, _pen_net);
    }
    drawGrid(step * 4.0, _pen_net_major);
    _painter->restore();
}

void UICanvas::CalculateTextSize(const QString& text,QRect &rect){
    QFont font(_font);
    font.setFamily(VmtTheme::monoFontFamily());
    font.setPixelSize(qBound(11, static_cast<int>(_font_size), 18));
    font.setWeight(QFont::Medium);
    const QFontMetricsF metrics(font);
    rect.setWidth(qCeil(metrics.horizontalAdvance(text)) + 2);
    rect.setHeight(qCeil(metrics.height()) + 2);
}

void UICanvas::DrawButton(const QRect &rect){
    std::lock_guard<std::mutex> guard(_mutex);
    const QBrush fill_brush(VmtTheme::machineFill());
    const QPen fill_pen(VmtTheme::diagramNodeBorder());
//    static QPen pen_white(QColor(255,255,255));
//    static QPen pen_blue(QColor(1,84,122));
//    static QBrush fill_blue(QColor(1,84,122));
    double factor = GetFactor();

    QRect to_draw((_state._center.rx()+rect.left())*factor,
                  (_state._center.ry()+rect.top())*factor,
                  rect.width()*factor,rect.height()*factor);
    _painter->setPen(fill_pen);
    _painter->fillRect(to_draw,fill_brush);
    //_painter->setBrush(fill_blue);
    //_painter->drawRect(to_draw);
    //_painter->setPen(pen_blue);
    //_painter->drawEllipse(QRect(to_draw.right()-to_draw.height()/4,to_draw.top()+1,to_draw.height()/2,to_draw.height()-2));
    //_painter->fillRect(QRect(to_draw.left(),to_draw.top(),3,to_draw.height()),fill_blue);

}

void UICanvas::FillRect(const QRect &rect, bool selected){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    const QRectF toDraw((_state._center.rx() + rect.left()) * factor,
                        (_state._center.ry() + rect.top()) * factor,
                        rect.width() * factor, rect.height() * factor);
    const qreal radius = qMin(10.0 * factor, toDraw.height() / 2.0);

    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(QPen(selected ? VmtTheme::primary() : VmtTheme::outlineVariant(), 1.0));
    _painter->setBrush(selected ? QBrush(VmtTheme::primaryContainer())
                                : QBrush(VmtTheme::surfaceContainerHigh()));
    _painter->drawRoundedRect(toDraw, radius, radius);
    _painter->restore();
}

QPixmap*  UICanvas::GetImage(ImageType image_type){
    return _images[image_type];
}

void UICanvas::DrawImageScreen(ImageType image_type, const QRect &rect){
    std::lock_guard<std::mutex> guard(_mutex);
    _painter->save();
    _painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    _painter->drawPixmap(rect.left(), rect.top(), rect.width(), rect.height(),
                         *_images[image_type]);
    _painter->restore();
}

void UICanvas::DrawImage(ImageType image_type, const QRect &rect){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();

    _painter->save();
    _painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    _painter->drawPixmap(QRectF((_state._center.rx() + rect.left()) * factor,
                                (_state._center.ry() + rect.top()) * factor,
                                rect.width() * factor, rect.height() * factor),
                         *_images[image_type], QRectF(_images[image_type]->rect()));
    _painter->restore();
}

void UICanvas::DrawArrow([[maybe_unused]] const QPoint &start,const QPoint &end, [[maybe_unused]] bool selected,bool error){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    const QPen pen = error ? _pen_error : (selected ? _pen_selected : _pen_foreground);
    const QPointF endScreen((_state._center.x() + end.x()) * factor,
                            (_state._center.y() + end.y()) * factor);
    const QPointF startScreen((_state._center.x() + start.x()) * factor,
                              (_state._center.y() + start.y()) * factor);
    const QPointF direction = endScreen - startScreen;
    if (direction.manhattanLength() < 0.5) {
        return;
    }
    const qreal angle = std::atan2(direction.y(), direction.x());
    const QPointF dir(std::cos(angle), std::sin(angle));
    const QPointF normal(-dir.y(), dir.x());
    const QPointF base = endScreen - dir * 9.0;
    QPolygonF head;
    head << endScreen << base + normal * 4.5 << base - normal * 4.5;

    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(pen);
    _painter->setBrush(Qt::NoBrush);
    _painter->drawLine(QLineF(startScreen, base));
    _painter->setPen(Qt::NoPen);
    _painter->setBrush(pen.color());
    _painter->drawPolygon(head);
    _painter->restore();
}

void UICanvas::DrawLine(const QPoint &start,const QPoint &end, bool selected,bool error){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    const QPen pen = error ? _pen_error : (selected ? _pen_selected : _pen_foreground);
    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(pen);
    _painter->drawLine(QLineF((_state._center.x() + start.x()) * factor,
                              (_state._center.y() + start.y()) * factor,
                              (_state._center.x() + end.x()) * factor,
                              (_state._center.y() + end.y()) * factor));
    _painter->restore();
}

void UICanvas::DrawLineAnimation(const QPoint &start,const QPoint &end,[[maybe_unused]]  bool selected){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(_animation_pen[_animation]);
    _painter->drawLine(QLineF((_state._center.x() + start.x()) * factor,
                              (_state._center.y() + start.y()) * factor,
                              (_state._center.x() + end.x()) * factor,
                              (_state._center.y() + end.y()) * factor));
    _painter->restore();
}

namespace {

QTransform diagramToScreenTransform(const UICanvasState& state, double factor)
{
    QTransform transform;
    transform.scale(factor, factor);
    transform.translate(state._center.x(), state._center.y());
    return transform;
}

} // namespace

void UICanvas::DrawConnectorPath(const QPainterPath& diagramPath, bool selected, bool error, bool animated)
{
    if (diagramPath.isEmpty()) {
        return;
    }

    std::lock_guard<std::mutex> guard(_mutex);
    const double factor = GetFactor();
    const QPainterPath screenPath = diagramToScreenTransform(_state, factor).map(diagramPath);

    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    QPen pen = animated ? _animation_pen[_animation]
                        : (error ? _pen_error : (selected ? _pen_selected : _pen_foreground));

    if (error || selected) {
        QPen halo = pen;
        QColor haloColor = error ? VmtTheme::error() : VmtTheme::primary();
        haloColor.setAlphaF(0.20);
        halo.setColor(haloColor);
        halo.setWidthF(pen.widthF() + 6.0);
        halo.setStyle(Qt::SolidLine);
        _painter->strokePath(screenPath, halo);
    }
    _painter->strokePath(screenPath, pen);
    _painter->restore();
}

void UICanvas::DrawArrowForPath(const QPainterPath& diagramPath, bool selected, bool error)
{
    if (diagramPath.isEmpty()) {
        return;
    }

    std::lock_guard<std::mutex> guard(_mutex);
    const double factor = GetFactor();
    const QPainterPath screenPath = diagramToScreenTransform(_state, factor).map(diagramPath);
    const qreal approach = 0.94;
    const QPointF tip = screenPath.pointAtPercent(1.0);
    const QPointF base = screenPath.pointAtPercent(approach);
    const QPointF delta = tip - base;
    if (delta.manhattanLength() < 0.5) {
        return;
    }

    const qreal angleRad = std::atan2(delta.y(), delta.x());
    const qreal headLength = 9.0;
    const qreal headWidth = 4.5;
    const QPointF dir(std::cos(angleRad), std::sin(angleRad));
    const QPointF normal(-dir.y(), dir.x());
    const QPointF back = tip - dir * headLength;
    QPolygonF head;
    head << tip << back + normal * headWidth << back - normal * headWidth;

    const QColor color = error ? VmtTheme::error()
                       : (selected ? VmtTheme::diagramLineSelected() : VmtTheme::diagramLine());
    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(Qt::NoPen);
    _painter->setBrush(color);
    _painter->drawPolygon(head);
    _painter->restore();
}

void UICanvas::DrawRectAnimation(const QRect & rect,bool selected){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    const QRectF toDraw((_state._center.rx() + rect.left()) * factor,
                        (_state._center.ry() + rect.top()) * factor,
                        rect.width() * factor, rect.height() * factor);
    const qreal radius = qMin(12.0 * factor, qMin(toDraw.width(), toDraw.height()) * 0.32);

    QPen pen = _animation_pen[_animation];
    pen.setColor(selected ? VmtTheme::diagramLineSelected() : VmtTheme::diagramLine());

    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setPen(pen);
    _painter->setBrush(selected ? QBrush(VmtTheme::primaryContainer()) : Qt::NoBrush);
    _painter->drawRoundedRect(toDraw, radius, radius);
    _painter->restore();
}

void UICanvas::DrawRectScreen(const QRect & rect){
    std::lock_guard<std::mutex> guard(_mutex);
    _painter->setPen(_pen_selected);
    _painter->drawRect(rect);
}

void UICanvas::DrawRect(const QRect & rect,bool selected,bool error){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    const QRectF toDraw((_state._center.rx() + rect.left()) * factor,
                        (_state._center.ry() + rect.top()) * factor,
                        rect.width() * factor, rect.height() * factor);
    const qreal radius = qMin(12.0 * factor, qMin(toDraw.width(), toDraw.height()) * 0.32);
    const QColor fillColor = selected ? VmtTheme::primaryContainer()
                            : error ? VmtTheme::errorContainer()
                                    : VmtTheme::machineFill();
    const QPen pen = error ? _pen_error : (selected ? _pen_selected : _pen_foreground);

    _painter->save();
    _painter->setRenderHint(QPainter::Antialiasing, true);
    if (selected || error) {
        QColor haloColor = error ? VmtTheme::error() : VmtTheme::primary();
        haloColor.setAlphaF(0.18);
        _painter->setPen(QPen(haloColor, pen.widthF() + 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        _painter->setBrush(Qt::NoBrush);
        _painter->drawRoundedRect(toDraw.adjusted(-1.0, -1.0, 1.0, 1.0), radius + 1.0, radius + 1.0);
    }
    _painter->setPen(pen);
    _painter->setBrush(fillColor);
    _painter->drawRoundedRect(toDraw, radius, radius);
    _painter->restore();
}

void UICanvas::DrawText(const QString& text,const QPoint center,size_t size,bool selected){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();
    if (text.isEmpty()) {
        return;
    }

    QFont font = _font;
    font.setFamily(VmtTheme::monoFontFamily());
    const qreal desired = qBound(10.0, static_cast<qreal>(size) * factor * 0.72, 22.0);
    font.setPixelSize(qMax(1, qRound(desired)));
    font.setWeight(QFont::Medium);
    const QFontMetricsF metrics(font);

    const QPointF screenCenter((_state._center.x() + center.x()) * factor,
                               (_state._center.y() + center.y()) * factor);
    const qreal x = screenCenter.x() - metrics.horizontalAdvance(text) / 2.0;
    const qreal baseline = screenCenter.y() + metrics.ascent() - metrics.height() / 2.0;

    _painter->save();
    _painter->setRenderHint(QPainter::TextAntialiasing, true);
    _painter->setRenderHint(QPainter::Antialiasing, true);
    _painter->setFont(font);
    _painter->setPen(selected ? VmtTheme::onPrimaryContainer() : VmtTheme::diagramLine());
    _painter->drawText(QPointF(x, baseline), text);
    _painter->restore();
}
/*
void UICanvas::DrawText(const QString& text,const QRect &bounds,bool selected){
    std::lock_guard<std::mutex> guard(_mutex);
    double factor = GetFactor();

    if(selected) _painter->setPen(_pen_selected);
    else _painter->setPen(_pen_foreground);

    float _heightToFitIn = bounds.height()*factor;
    float oldFontSize=_font.pointSizeF();
    float newFontSize;
    // Loop
    for (int i=0 ; i<3 ; i++)
    {
        float oldHeight = _painter->fontMetrics().boundingRect('D').height();
        newFontSize = (_heightToFitIn / oldHeight) * oldFontSize;
        _font.setPointSizeF(newFontSize);
        _painter->setFont(_font);
        oldFontSize = newFontSize;
    }

    _font.setPointSizeF(newFontSize);
    _painter->setFont(_font);
    QRect fontRect = _painter->fontMetrics().boundingRect(text);


    QPoint point((_state._center.rx()+bounds.left()+bounds.width()/2-fontRect.width()/2)*factor,
                 (_state._center.ry()+bounds.bottom()-bounds.height()/2+fontRect.height()/2)*factor);
    _painter->drawText(point,text);
}*/

const UICanvasState& UICanvas::GetState(){
    return _state;
}

void UICanvas::SetState(const UICanvasState& other){
    _state = other;
}
