#ifndef FORMNEWMACHINE_H
#define FORMNEWMACHINE_H
#include "formbase.h"
#include <QWidget>
#include <QStringListModel>

namespace Ui {
class FormNewMachine;
}

class QEvent;
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QListView;
class QPushButton;
class QResizeEvent;
class QVBoxLayout;

class FormNewMachine : public QWidget, public FormBase
{
    Q_OBJECT

public:
    explicit FormNewMachine(QWidget *parent = 0);
    ~FormNewMachine();
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    void OnLoaded() override;
protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
private slots:
    void on_button_ok_clicked();

    void on_text_machine_name_textChanged(const QString &arg1);

    void on_list_machines_clicked(const QModelIndex &index);

    void on_button_delete_clicked();

    void on_text_machine_name_returnPressed();

    void on_button_ok_2_clicked();

    void on_button_delete_2_clicked();

private:
    enum class WindowClass { Compact, Medium, Expanded };

    QStringListModel _list_model;
    Ui::FormNewMachine *ui;
    bool _uiBuilt = false;
    bool _rebuildPending = false;
    bool _rebuilding = false;
    WindowClass _windowClass = WindowClass::Compact;

    QVBoxLayout *_hostLayout = nullptr;
    QFrame *_sheet = nullptr;
    QVBoxLayout *_sheetLayout = nullptr;
    QGridLayout *_actionsGrid = nullptr;
    QLabel *_titleLabel = nullptr;
    QLabel *_subtitleLabel = nullptr;
    QLabel *_nameFieldLabel = nullptr;
    QLabel *_nameFeedback = nullptr;
    QLabel *_listCaption = nullptr;
    QLabel *_listCount = nullptr;
    QLabel *_listEmpty = nullptr;
    QLineEdit *_nameEdit = nullptr;
    QListView *_machineList = nullptr;
    QPushButton *_okButton = nullptr;
    QPushButton *_deleteButton = nullptr;

    void buildUi();
    void rebuildUi();
    void scheduleUiRebuild();
    void applyResponsiveLayout();
    void applyWidgetStyling();
    WindowClass windowClassForWidth(int width) const;
    void FillList();
    void Check();
};

#endif // FORMNEWMACHINE_H
