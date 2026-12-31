#ifndef FORMCOMPLEXMACHINES_H
#define FORMCOMPLEXMACHINES_H

#include <QWidget>
#include <QButtonGroup>
#include <memory>

class IVMTActionController;
class QEvent;


namespace Ui {
class FormComplexMachines;
}

class FormComplexMachines : public QWidget
{
    Q_OBJECT

public:
    explicit FormComplexMachines(IVMTActionController *controller, QWidget *parent,bool navi);
    ~FormComplexMachines();

protected:
    void changeEvent(QEvent *event) override;

private slots:
    void on_complex_machine_clicked();

private:
    Ui::FormComplexMachines *ui;
    std::shared_ptr<QButtonGroup> _tools_group;
    IVMTActionController *_controller;
    bool _navi;
    bool _uiReady = false;
    bool _restyling = false;

    void applyThemeStyles();
};

#endif // FORMCOMPLEXMACHINES_H
