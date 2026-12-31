#ifndef FORMEXERCISES_H
#define FORMEXERCISES_H

#include <QWidget>
#include <QAbstractItemModel>
#include <QItemSelection>

class QModelIndex;
class QResizeEvent;
class QShowEvent;

namespace Ui {
class FormExercises;
}

#include "formbase.h"
#include "exercise.h"

class FormExercises : public QWidget , public FormBase
{
    Q_OBJECT

public:
    explicit FormExercises(QWidget *parent = 0);
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    QAbstractItemModel *createModel();
    ~FormExercises();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    bool event(QEvent *event) override;

private slots:
    void OnSelectionChanged(const QItemSelection& selection);
    void on__ok_clicked();

    void on__open_clicked();

private:
    void applyTheme();
    void scheduleThemeRefresh();
    void updateResponsiveLayout();
    void updateDetailState();
    void updateActionsLayout(bool compact);
    void onBackClicked();
    void onListActivated(const QModelIndex &index);
    void setLanguage(int language);

    Ui::FormExercises *ui;
    std::shared_ptr<Exercise> _exercise;
    bool OpenProject(QString &file);

    int _breakpoint;            // 0 = compact, 1 = medium, 2 = expanded, -1 = not laid out yet
    bool _hasSelection;
    bool _compactShowDetail;
    bool _actionsCompact;
    bool _actionsBuilt;
    int _language;              // 0 = English, 1 = Russian
    bool _themeRefreshPending;
};

#endif // FORMEXERCISES_H
