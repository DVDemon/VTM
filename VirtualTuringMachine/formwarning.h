#ifndef FORMWARNING_H
#define FORMWARNING_H

#include <QWidget>
#include "statecontroller.h"

class QResizeEvent;
class QShowEvent;
class QKeyEvent;

namespace Ui {
class FormWarning;
}

class FormWarning : public QWidget
{
    Q_OBJECT

public:
    explicit FormWarning(StateController *controller,QWidget *parent = 0);
    ~FormWarning();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;

private slots:
    void on_button_ok_clicked();

    void on_button_cancel_clicked();

private:
    void applyTheme();
    void updateResponsiveLayout();
    void scheduleThemeRefresh();

    Ui::FormWarning *ui;
    StateController *_controller;
    bool _themeRefreshPending;
};

#endif // FORMWARNING_H
