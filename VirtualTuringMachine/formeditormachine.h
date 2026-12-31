#ifndef FORMEDITORMACHINE_H
#define FORMEDITORMACHINE_H

#include <QWidget>
#include <QButtonGroup>
#include <QHash>
#include <QList>
#include <QPair>
#include <QString>
#include "formbase.h"
#include "interfaces/IVMTEnvironment.h"
#include "interfaces/IVMTActionController.h"
#include "formalphabit.h"
#include "formcalculator.h"
#include "formcomplexmachines.h"
#include "formactionhint.h"

class QFrame;
class QLabel;
class QGridLayout;
class QToolButton;
class QResizeEvent;
class QEvent;

namespace Ui {
class FormEditorMachine;
}

class FormEditorMachine : public QWidget, public FormBase , public IVMTEnvironment , public IVMTActionController
{
    Q_OBJECT

public:
    explicit FormEditorMachine(QWidget *parent = 0);
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    void ChangeZoom(size_t zoom);
    void ExportMachine();
    void ExportPlantUml();
    void Undo();
    void Exercise();
    void Run();


    void EnableFormComplexMachines();
    void DisableFormComplexMachines();

    void OnKeyPressed(QKeyEvent* event);
    void OnKeyReleased(QKeyEvent* event);

    ~FormEditorMachine();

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
    void RepaintThrottled(const QRect& rect) override;
    bool deferTransitionRouting() const override;
    void setDeferTransitionRouting(bool defer) override;
    void MoveInScreen(QPoint &&shift) override;
    void Move(QPoint &&shift) override;
    void SetMachine(std::shared_ptr<VMTComplexMachine> machine) override;
    void EnableAnimation(bool enable) override;
    void refreshInterfaceIcons();


    //IVMTActionController

    void SetAction(std::shared_ptr<IVMTAction> action) override;

protected:
    void keyPressEvent (QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private slots:
    void on_tool_pointer_clicked();

    void on_tool_link_clicked();

    void on_tool_translate_clicked();

    void on_tool_trash_clicked();

    void on_tool_machine_start_clicked();

    void on_tool_machine_lambda_clicked();

    void on_tool_machine_finish_clicked();

    void on_tool_machine_left_clicked();

    void on_tool_machine_right_clicked();

    void on_tool_machine_left_word_clicked();

    void on_tool_machine_right_word_clicked();

    void on_tool_machine_copy_clicked();



    void on_tool_complex_clicked();

    void on__navi_clicked();

private:
    enum class Breakpoint {
        Compact,
        Medium,
        Expanded,
    };

    struct ToolSection {
        QFrame *frame = nullptr;
        QLabel *caption = nullptr;
        QGridLayout *grid = nullptr;
        QList<QToolButton*> buttons;
    };

    static Breakpoint breakpointForWidth(int width);

    void buildToolPalette();
    void setupToolMetadata();
    void setupInspector();
    void arrangeToolButtons();
    void applyBreakpoint(Breakpoint breakpoint);
    void applyThemeStyles();
    void updateInspectorGeometry();
    void resetSplitterSizes();
    void setInspectorVisible(bool visible);
    void updateStatusForButton(QToolButton *button);
    void updateStatusFromState();

    Ui::FormEditorMachine *ui;
    std::shared_ptr<QButtonGroup> _tools_group;
    FormAlphabit* _form_alphabit;
    FormCalculator *_form_calculator;
    FormComplexMachines *_form_complex_machines;
    FormActionHint *_form_action_hint;
    std::shared_ptr<IVMTAction> _action_space;
    bool _deferTransitionRouting = false;

    QList<ToolSection> _toolSections;
    QList<QFrame*> _compactSeparators;
    QHash<QString, QPair<QString, QString>> _toolMetadata;
    Breakpoint _breakpoint = Breakpoint::Expanded;
    bool _breakpointApplied = false;
    bool _inspectorRequested = false;
    int _inspectorPreferredWidth = 340;
    bool _uiReady = false;
    bool _restyling = false;

};

#endif // FORMEDITORMACHINE_H
