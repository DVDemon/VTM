#ifndef FORMEDITORWIDGET_H
#define FORMEDITORWIDGET_H



#include <QWidget>
#include <QMouseEvent>
#include <QPoint>
#include <QRect>
#include <uicanvas.h>
#include "vmtmachines/VMTComplexMachine.h"
#include "interfaces/IVMTAction.h"
class IVMTEnvironment;

namespace Ui {
class FormEditorWidget;
}

class FormEditorWidget :
                public QWidget

{
    Q_OBJECT

public:
    explicit FormEditorWidget(QWidget *parent = 0);
    void SetZoom(size_t zoom);
    /** Zoom and center the viewport so the complete machine fits on screen. */
    int FitToView();
    void SetEnvironment(IVMTEnvironment *environment);
    UICanvas& GetCanvas();
    void SetComplexMachine(std::shared_ptr<VMTComplexMachine> m);
    std::shared_ptr<VMTComplexMachine> GetComplexMachine();
    std::shared_ptr<IVMTAction> &GetAction();
    void Paint(UICanvas& canvas,const QRect rect);
    void Repaint(const QRect &real_rect);
    void RepaintThrottled(const QRect &real_rect);
    void Center();
    void EnableAnimation(bool enable);
    void applyTheme();

    ~FormEditorWidget();

public slots:
    void animate();

signals:
    void zoomChanged(int zoom);

protected:
    QPoint& GetPaintAreaOffset();
    void wheelEvent(QWheelEvent * event) Q_DECL_OVERRIDE;
    bool event(QEvent * event) Q_DECL_OVERRIDE;
    void mouseMoveEvent(QMouseEvent * event) Q_DECL_OVERRIDE;
    void mousePressEvent(QMouseEvent * event) Q_DECL_OVERRIDE;
    void mouseReleaseEvent(QMouseEvent * event) Q_DECL_OVERRIDE;
    void mouseDoubleClickEvent(QMouseEvent * event) Q_DECL_OVERRIDE;
    void paintEvent(QPaintEvent *event) Q_DECL_OVERRIDE;

private:
    Ui::FormEditorWidget *ui;
    IVMTEnvironment *_environment;
    UICanvas _canvas;
    std::shared_ptr<IVMTAction>        _action;
    std::shared_ptr<VMTComplexMachine> _machine;
    qint64 _lastThrottledRepaintMs = 0;
    bool _rightPanning = false;
    QPoint _lastPanPos;
    int _wheelAccumulator = 0;
    void applyZoomAt(int zoom, const QPoint& anchor);
};

#endif // FORMEDITORWIDGET_H
