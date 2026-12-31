#ifndef FORMDEBUGERMACHINE_H
#define FORMDEBUGERMACHINE_H

#include <QWidget>
#include <QTimer>
#include "formbase.h"
#include "vmtdebuger.h"
#include "interfaces/IVMTEnvironment.h"
#include "interfaces/IVMTActionController.h"

#include <QAbstractItemModel>
#include <QItemSelection>
#include <QStandardItemModel>

class QEvent;
class QResizeEvent;
class QToolButton;

namespace Ui {
class FormDebugerMachine;
}

class FormDebugerMachine : public QWidget , public FormBase, public IVMTEnvironment, public IVMTActionController
{
    Q_OBJECT

public:
    explicit FormDebugerMachine(QWidget *parent = 0);
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    void OnLoaded() override;
    void ChangeZoom(int zoom);
    void Step();
    void Run();
    void Stop();
    void StartExercise();
    /** Re-apply Material 3 token colors/fonts after a theme switch. */
    void applyTheme();

    // IVMTEnvironment
    void EnableActionHint(const QString &hint,QPixmap& img) override;
    void DisableActionHint() override;
    void DisableAlphabit() override;
    void DisableCalculator() override;
    void EnableAlphabit(IVMTAlphabitSource* p_Alphabit,const QString& msg,QPixmap &img) override;
    void EnableCalculator(std::shared_ptr<IVMTMachine> machine) override;
    UICanvas& GetGraphics() override;
    std::weak_ptr<VMTComplexMachine> GetMachine() override;
    void Repaint(const QRect& rect) override;
    void MoveInScreen(QPoint &&shift) override;
    void Move(QPoint &&shift) override;
    void SetMachine(std::shared_ptr<VMTComplexMachine> machine) override;
    void EnableAnimation(bool enable) override;

    //IVMTActionController
    void SetAction(std::shared_ptr<IVMTAction> action) override;

    ~FormDebugerMachine();

public slots:
        void RunTimer();

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void on_button_left_page_clicked();
    void on_button_left_clicked();
    void on_button_right_clicked();
    void on_button_right_page_clicked();
    void onTestsToggle(bool checked);

private:
    enum class Breakpoint { Compact, Medium, Expanded };

    Ui::FormDebugerMachine *ui;
    bool _stop;
    QTimer _timer;

    int _current_test;
    VMTDebuger _debugger;
    QStandardItemModel *_model;
    QStandardItemModel *createModel();
    void PrepareTest();
    void CheckTest();

    // Adaptive Material layout state
    Breakpoint _breakpoint = Breakpoint::Expanded;
    bool _testsActive = false;
    bool _testsOpen = false;
    bool _uiReady = false;
    bool _applyingTheme = false;

    void configureMaterialUi();
    void updateAdaptiveLayout();
    void positionTestsOverlay();
    void updateTestsHeader();
    void updateTapeHead();
    static Breakpoint breakpointForWidth(int logicalWidth);
};

#endif // FORMDEBUGERMACHINE_H
