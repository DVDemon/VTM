#ifndef FORMALPHABIT_H
#define FORMALPHABIT_H

#include <QWidget>
#include "interfaces/IVMTAlphabitSource.h"
#include "isCtrlPressed.h"
#include <vector>
#include <QList>
#include <QToolButton>
#include <QButtonGroup>
#include "flowlayout.h"
class IVMTEnvironment;
class QEvent;

namespace Ui {
class FormAlphabit;
}

class FormAlphabit : public QWidget
{
    Q_OBJECT

public:
    explicit FormAlphabit(IVMTAlphabitSource *alphabit_source,IVMTEnvironment *environment,QWidget *parent = 0);
    IVMTAlphabitSource* GetAlphabitSource() const { return _alphabit_source; }

    ~FormAlphabit();

protected:
    void changeEvent(QEvent *event) override;

private:
    Ui::FormAlphabit *ui;
    IVMTAlphabitSource *_alphabit_source;
    IVMTEnvironment *_environment;
    //std::vector<QPushButton*> _buttons;
    std::vector<QString> _names;
    FlowLayout *_layout = nullptr;
    QList<QToolButton*> _buttons;
    QButtonGroup _group;
    bool _uiReady = false;
    bool _restyling = false;

    void applyThemeStyles();
private slots:
    void onRefClicked();
};

#endif // FORMALPHABIT_H
