#ifndef FORMNEWPROJECT_H
#define FORMNEWPROJECT_H

#include <QList>
#include <QPair>
#include <QWidget>
#include "formbase.h"

namespace Ui {
class FormNewProject;
}

class MainWindow;
class QEvent;
class ProjectChipFlow;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QResizeEvent;
class QShowEvent;
class QTextEdit;
class QToolButton;
class QVBoxLayout;

class FormNewProject : public QWidget, public FormBase
{
    Q_OBJECT

public:
    explicit FormNewProject(QWidget *parent = 0);
    ~FormNewProject();
    void BeforeChange(std::shared_ptr<UIStateData> state_data) override;
    void AfterUndo(std::shared_ptr<UIStateData> state_data) override;
    void Save();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private slots:
    void on_button_z2_clicked();

    void on_button_z3_clicked();

    void on_button_z4_clicked();

    void on_button_z10_clicked();

    void on_button_z16_clicked();

    void on_button_z80_clicked();

    void on_button_project_location_clicked();

    void on_text_alphabit_textChanged();

    void on_button_create_clicked();

    void on_save_json_clicked();

private:
    enum class WindowClass { Compact, Medium, Expanded };

    Ui::FormNewProject *ui;
    bool _uiBuilt = false;
    bool _rebuildPending = false;
    bool _rebuilding = false;
    WindowClass _windowClass = WindowClass::Compact;

    QWidget *_contentRoot = nullptr;
    QLabel *_titleLabel = nullptr;
    QLabel *_subtitleLabel = nullptr;
    QFrame *_card = nullptr;
    QVBoxLayout *_pageLayout = nullptr;
    QVBoxLayout *_cardLayout = nullptr;
    QWidget *_cardActions = nullptr;
    QHBoxLayout *_cardActionsLayout = nullptr;
    QFrame *_stickyBar = nullptr;
    QVBoxLayout *_stickyLayout = nullptr;
    QLineEdit *_nameEdit = nullptr;
    QLineEdit *_locationEdit = nullptr;
    QToolButton *_browseButton = nullptr;
    QTextEdit *_alphabetEdit = nullptr;
    QPushButton *_createButton = nullptr;
    QPushButton *_saveJsonButton = nullptr;
    QLabel *_nameFeedback = nullptr;
    QLabel *_locationFeedback = nullptr;
    QLabel *_alphabetFeedback = nullptr;
    QLabel *_previewCaption = nullptr;
    QLabel *_previewCount = nullptr;
    ProjectChipFlow *_presetFlow = nullptr;
    ProjectChipFlow *_previewFlow = nullptr;
    QList<QPair<QToolButton *, QString>> _presets;

    void buildUi();
    void rebuildUi();
    void scheduleUiRebuild();
    void applyResponsiveLayout();
    void applyWidgetStyling();
    void updatePreview();
    void setFeedback(QLabel *label, const QString &text, bool error);
    WindowClass windowClassForWidth(int width) const;
    void Check();
};

#endif // FORMNEWPROJECT_H
