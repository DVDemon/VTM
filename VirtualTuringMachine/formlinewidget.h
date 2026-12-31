#ifndef FORMLINEWIDGET_H
#define FORMLINEWIDGET_H

#include <QWidget>
#include <QPaintEvent>
#include <QDebug>

#include <QBrush>
#include <QFont>
#include <QPen>
#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QPoint>
#include <QLineEdit>
#include <VMTLine.h>
#include <memory>

class QEvent;

namespace Ui {
class FormLineWidget;
}

/**
 * Material 3 tape surface.
 *
 * Keeps the classic 128-cell editing model (write, focus-follow, page
 * navigation) while adapting the number of visible cells to the logical
 * width. Cells never get narrower than 40 dp; the tape lives in a
 * horizontally scrollable, rounded surface.
 */
class FormLineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit FormLineWidget(QWidget *parent = 0);
    void SetLine(std::shared_ptr<VMTLine> line);
    void Repaint();
    void Left();
    void LeftPage();
    void Right();
    void RightPage();
    void SetTestMode();
    void applyTheme();
    /** Title/head/range header above the tape cells. On by default. */
    void setHeaderVisible(bool visible);
    /** Current machine head position (0 when no line is attached). */
    long MachinePosition() const;

    bool eventFilter(QObject* object, QEvent* event) override;
    ~FormLineWidget();
    void resizeEvent(QResizeEvent * event) Q_DECL_OVERRIDE;

protected:
    void changeEvent(QEvent *event) override;

signals:
    void headChanged();

private:
    Ui::FormLineWidget *ui;
    int       _count;
    long      _position;
    bool      _headerVisible = true;
    bool      _updatingCount = false;
    bool      _filling = false;
    bool      _uiReady = false;

    void FillLineEdit();
    void updateVisibleCount();
    void updateCellVisibility();
    void updateHeaderLabels();
    QLineEdit _line_edit[128];
    std::shared_ptr<VMTLine> _line;

    void RightShiftActiveLineEdit(int currentIndex);
    bool isShiftFromType = true; // Input from keyboard, not from Right, RightPage, etc.

private slots:
    void onEditChanged(QString text);

};

#endif // FORMLINEWIDGET_H
