#ifndef FORMCOMPILERMACHINE_H
#define FORMCOMPILERMACHINE_H

#include <QWidget>
#include "formbase.h"

#include <vector>
#include "vmterrormachine.h"
#include "vmterrortransition.h"
#include "interfaces/IVMTEnvironment.h"
#include "interfaces/IVMTActionController.h"

class QEvent;
class QListWidgetItem;
class QResizeEvent;
class QShowEvent;

namespace Ui {
class FormCompilerMachine;
}

class FormCompilerMachine : public QWidget , public FormBase, public IVMTEnvironment, public IVMTActionController
{
    Q_OBJECT

public:
    explicit FormCompilerMachine(QWidget *parent = 0);
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    void OnLoaded() override;
    void ChangeZoom(int zoom);
    /** Re-apply Material 3 token colors/fonts after a theme switch. */
    void applyTheme();

    bool HasErrors();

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
    //IVMTActionController
    void SetAction(std::shared_ptr<IVMTAction> action) override;
    void EnableAnimation(bool enable) override;

    ~FormCompilerMachine();

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void on_list_errors_currentRowChanged(int currentRow);
    void onProblemsToggle(bool checked);

private:
    enum class Breakpoint { Compact, Medium, Expanded };

    Ui::FormCompilerMachine *ui;
    std::vector<VMTError*> _errors;

    void ClearErrors();
    void Check();
    void CheckStart(std::shared_ptr<VMTComplexMachine> p_Machine);
    void CheckFinish(std::shared_ptr<VMTComplexMachine> p_Machine);
    void CheckConnection(std::shared_ptr<VMTComplexMachine> p_Machine);
    void CheckAllCases(std::shared_ptr<VMTComplexMachine> p_Machine);
    void CheckDublicate(std::shared_ptr<VMTComplexMachine> p_Machine);

    // Adaptive Material layout state
    Breakpoint _breakpoint = Breakpoint::Expanded;
    bool _problemsOpen = false;
    bool _uiReady = false;
    bool _applyingTheme = false;
    bool _firstShowHandled = false;
    int _layoutKey = -1;

    void configureMaterialUi();
    void styleProblemItem(QListWidgetItem *item) const;
    void updateProblemsState(bool autoReveal);
    void updateAdaptiveLayout(bool resetSizes);
    void applySplitterSizes(bool horizontal, bool expanded);
    static Breakpoint breakpointForWidth(int logicalWidth);
};

#endif // FORMCOMPILERMACHINE_H
