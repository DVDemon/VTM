#ifndef FORMMAIN_H
#define FORMMAIN_H

#include <QWidget>
#include <QListWidget>
#include "formbase.h"

namespace Ui {
class FormMain;
}

class MainWindow;
class QEvent;
class QFrame;
class QGridLayout;
class QLabel;
class QPushButton;
class QResizeEvent;
class QToolButton;
class QVBoxLayout;

class FormMain : public QWidget, public FormBase
{
    Q_OBJECT

public:
    explicit FormMain(QWidget *parent = 0);
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    ~FormMain();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    enum class WindowClass { Compact, Medium, Expanded };

    Ui::FormMain *ui;
    bool _uiBuilt = false;
    bool _rebuildPending = false;
    bool _rebuilding = false;
    WindowClass _windowClass = WindowClass::Compact;

    QWidget *_contentRoot = nullptr;
    QWidget *_heroColumn = nullptr;
    QFrame *_heroCard = nullptr;
    QVBoxLayout *_heroLayout = nullptr;
    QFrame *_recentCard = nullptr;
    QVBoxLayout *_recentLayout = nullptr;
    QGridLayout *_bodyGrid = nullptr;
    QVBoxLayout *_rootLayout = nullptr;
    QToolButton *_logoButton = nullptr;
    QPushButton *_newButton = nullptr;
    QPushButton *_openButton = nullptr;
    QPushButton *_exerciseButton = nullptr;
    QLabel *_heroEyebrow = nullptr;
    QLabel *_heroTitle = nullptr;
    QLabel *_heroSubtitle = nullptr;
    QLabel *_recentTitle = nullptr;
    QLabel *_recentSubtitle = nullptr;
    QLabel *_recentCount = nullptr;
    QListWidget *_recentList = nullptr;
    QWidget *_emptyState = nullptr;

    void buildUi();
    void rebuildUi();
    void scheduleUiRebuild();
    void reloadRecentProjects();
    void updateRecentEmptyState();
    void applyResponsiveLayout();
    void applyButtonIcons();
    WindowClass windowClassForWidth(int width) const;

    void addItem(QListWidget *listWidget, QString iconPath, QString text,int data);
    bool OpenProject(QString &file);
private slots:
    void on_button_new_clicked();
    void on_pushButton_clicked();
    void on_listWidget_itemSelectionChanged();
    void on_pushButton_Recent_clicked();
    void on_listWidget_doubleClicked(const QModelIndex &index);
    void on_listWidget_clicked(const QModelIndex &index);
    void on_button_open_clicked();
    void on_toolButton_clicked();
    void on_toolButton_2_triggered(QAction *arg1);
    void on_toolButton_2_clicked();
};

#endif // FORMMAIN_H
