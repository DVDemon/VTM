#include "formeditorwidget.h"
#include "ui_formeditorwidget.h"
#include <QDateTime>
#include "screentools.h"
#include "vmttheme.h"

FormEditorWidget::FormEditorWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormEditorWidget),
    _environment(nullptr),
    _canvas(QBrush(VmtTheme::diagramBackground()),
            QPen(VmtTheme::diagramGrid(), 1, Qt::DotLine, Qt::RoundCap, Qt::RoundJoin),
            QPen(VmtTheme::diagramLine(), 1, Qt::DotLine, Qt::RoundCap, Qt::RoundJoin),
            QSize(32, 32), 16)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(160, 160);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setContextMenuPolicy(Qt::NoContextMenu);
    applyTheme();
    this->setMouseTracking(true);

    ScreenTools st;
    _canvas.SetCellSize(st.GetCellSize());
    _canvas.SetFontSize(st.GetFontSize());

}

void FormEditorWidget::applyTheme()
{
    _canvas.applyThemeColors();
    setStyleSheet(QStringLiteral("FormEditorWidget { background-color: %1; }")
                      .arg(VmtTheme::colorName(VmtTheme::canvasWorkspace())));
    update();
}

void FormEditorWidget::EnableAnimation([[maybe_unused]] bool enable){
}

void FormEditorWidget::SetEnvironment(IVMTEnvironment *environment){
    _environment = environment;
}

void FormEditorWidget::SetComplexMachine(std::shared_ptr<VMTComplexMachine> m){
    _machine = m;
}

std::shared_ptr<VMTComplexMachine> FormEditorWidget::GetComplexMachine(){
   return _machine;
}

UICanvas& FormEditorWidget::GetCanvas(){
   return _canvas;
}

void FormEditorWidget::SetZoom(size_t zoom){
    // Keep the world point at the viewport center fixed while scaling.
    if (width() > 0 && height() > 0) {
        QPoint viewportCenter(width() / 2, height() / 2);
        const QPoint worldCenter = _canvas.FromScreen(viewportCenter);
        _canvas.SetZoom(zoom);
        _canvas.SetCenter(worldCenter, size());
    } else {
        _canvas.SetZoom(zoom);
    }
    update();

}

int FormEditorWidget::FitToView()
{
    if (!_machine || width() <= 0 || height() <= 0) {
        return static_cast<int>(_canvas.GetZoom());
    }
    const QRect bounds = _machine->GetBoundsWithChilds();
    if (bounds.width() <= 0 || bounds.height() <= 0) {
        return static_cast<int>(_canvas.GetZoom());
    }

    const int margin = 48;
    // Keep the right side clear for the floating zoom/fit palette.
    const int rightReserved = 112;
    const qreal availableWidth = qMax(32, width() - margin * 2 - rightReserved);
    const qreal availableHeight = qMax(32, height() - margin * 2);
    const qreal factor = qMin(availableWidth / bounds.width(),
                              availableHeight / bounds.height());
    const int zoom = qBound(10, qRound(factor * 100.0), 200);
    _canvas.SetZoom(static_cast<size_t>(zoom));
    _canvas.SetCenter(bounds.center(), size());
    _canvas.MoveInScreen(QPoint(-rightReserved / 2, 0));
    update();
    return zoom;
}

void FormEditorWidget::animate()
{
    _canvas.Animate();
    update();
}

void FormEditorWidget::mouseMoveEvent(QMouseEvent * event){
    if (_rightPanning) {
        if (!(event->buttons() & Qt::RightButton)) {
            _rightPanning = false;
            unsetCursor();
        } else {
            const QPoint position = event->pos();
            QPoint delta = position - _lastPanPos;
            _lastPanPos = position;
            if (!delta.isNull()) {
                _canvas.MoveInScreen(delta);
                update();
            }
            event->accept();
            return;
        }
    }
    if(_action) _action->OnMouseMoved(_environment,event->pos(),_canvas.FromScreen(event->pos()));
}

void FormEditorWidget::mousePressEvent(QMouseEvent * event){
    if (event->button() == Qt::RightButton) {
        _rightPanning = true;
        _lastPanPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    if(_action) _action->OnMousePressed(_environment,event->pos(),_canvas.FromScreen(event->pos()));
}

void FormEditorWidget::mouseReleaseEvent(QMouseEvent * event){
    if (event->button() == Qt::RightButton && _rightPanning) {
        _rightPanning = false;
        unsetCursor();
        event->accept();
        return;
    }
    if(_action) _action->OnMouseReleased(_environment,event->pos(),_canvas.FromScreen(event->pos()));
}

void FormEditorWidget::mouseDoubleClickEvent(QMouseEvent * event){
    if (event->button() == Qt::RightButton) {
        _rightPanning = true;
        _lastPanPos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    if (_action) {
        _action->OnMousePressed(_environment, event->pos(), _canvas.FromScreen(event->pos()));
    }
}

void FormEditorWidget::Center(){
    if(!_machine){
        update();
        return;
    }
    QRect rect = _canvas.ToScreen(_machine->GetBoundsWithChilds());

    _canvas.MoveInScreen(QPoint(-rect.topLeft().x(),-rect.topLeft().y()));
    this->repaint();
}

void FormEditorWidget::Paint(UICanvas& canvas,const QRect rect){
    canvas.Paint(*canvas.GetPainter(),rect,rect);
    const QRect worldRect = canvas.FromScreen(rect);
    if(_machine) _machine->PaintDiagram(canvas,worldRect);
}

void FormEditorWidget::Repaint(const QRect &real_rect){
    if(real_rect.isEmpty()){
            update();
    } else {
        QRect screen = _canvas.ToScreen(real_rect);
        const int margin = std::max(12, static_cast<int>(_canvas.GetStep()));
        screen = screen.marginsAdded(QMargins(margin, margin, margin, margin));
        update(screen);
    }

}

void FormEditorWidget::RepaintThrottled(const QRect &real_rect)
{
    if (!real_rect.isEmpty()) {
        Repaint(real_rect);
        return;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - _lastThrottledRepaintMs < 16) {
        return;
    }
    _lastThrottledRepaintMs = now;
    update();
}

void FormEditorWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter;
    painter.begin(this);
    QRect bounds;
    bounds.setSize(this->size());
    _canvas.Paint(painter,event->rect(),bounds);
    // Painter operates in widget (screen) coordinates; diagram culling must
    // use the corresponding world rectangle.
    const QRect worldRect = _canvas.FromScreen(event->rect());
    if(_machine) _machine->PaintDiagram(_canvas,worldRect);
    if(_action) _action->Paint(_canvas,worldRect);
    painter.end();
}

std::shared_ptr<IVMTAction> &FormEditorWidget::GetAction(){
    return _action;
}



FormEditorWidget::~FormEditorWidget()
{
    this->setMouseTracking(false);
    this->_action.reset();
    this->_machine.reset();
    delete ui;
}
