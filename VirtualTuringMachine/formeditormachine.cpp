#include "formeditormachine.h"
#include "vmticons.h"
#include "ui_formeditormachine.h"
#include "formeditorwidget.h"
#include "uistateeditormachine.h"
#include "vmtproject.h"

#include "vmtactions/vmtactiontranslate.h"
#include "vmtactions/vmtactiondelete.h"
#include "vmtactions/vmtactionpointer.h"
#include "vmtactions/vmtactionmachine.h"
#include "vmtactions/vmtactionlink.h"
#include "vmtactions/vmtactioncreateandconnect.h"
#include "vmtmachines/VMTMachineStub.h"
#include "vmtmachines/VMTComplexMachine.h"
#include "formactionhint.h"
#include "formalphabit.h"
#include <QAbstractButton>
#include <QEvent>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QImageWriter>
#include <QLabel>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>
#include <chrono>
#include <utility>
#include "screentools.h"
#include "vmttheme.h"
#include "vmtdialog.h"
#include "vmtexportplantuml/vmtexportplantuml.h"
#include <QFile>
#include <QMessageBox>
#include <QScreen>

FormEditorMachine::FormEditorMachine(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormEditorMachine),
    _form_alphabit(nullptr),
    _form_calculator(nullptr),
    _form_complex_machines(nullptr),
    _form_action_hint(nullptr)
{
    qDebug() << "FormEditorMachine::Constructor";
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);


    QString machine_name = VMTProject::GetInstance().GetCurrentMachineName();

    ui->widget_editor->SetEnvironment(this);
    connect(ui->widget_editor, &FormEditorWidget::zoomChanged, this,
            [this](int zoom) {
                if (_controller) {
                    _controller->SyncZoom(zoom);
                }
            });
   //*




    ui->widget_editor->SetComplexMachine(VMTProject::GetInstance().GetMachine(machine_name));


    /*/
    std::shared_ptr<IVMTMachine> left_word = VMTMachineStub::CreateMachineByID(IVMTMachine::MachineType::MT_COPY,VMTProject::GetInstance().GetMachine(machine_name));
    std::shared_ptr<IVMTMachine> complex_stub = left_word->CreateComplexMachine(this);
    std::shared_ptr<VMTComplexMachine> complex_machine= VMTProject::GetInstance().GetMachine(machine_name);
    complex_machine->SetInnerObject(std::dynamic_pointer_cast<VMTComplexMachine>(complex_stub)->GetInnerObject(),complex_machine);
    ui->widget_editor->SetComplexMachine(complex_machine);

    //*/
    ui->widget_editor->GetComplexMachine()->DeselectAll();

    buildToolPalette();
    setupToolMetadata();
    setupInspector();

    // The button group is owned by the shared_ptr; parenting it to the form
    // avoids a double delete when the UI is torn down.
    _tools_group = std::shared_ptr<QButtonGroup>(new QButtonGroup(this));
    _tools_group->addButton(ui->tool_link);
    _tools_group->addButton(ui->tool_machine_copy);
    _tools_group->addButton(ui->tool_machine_finish);
    _tools_group->addButton(ui->tool_machine_lambda);
    _tools_group->addButton(ui->tool_machine_left);
    _tools_group->addButton(ui->tool_machine_left_word);
    _tools_group->addButton(ui->tool_machine_right);
    _tools_group->addButton(ui->tool_machine_right_word);
    _tools_group->addButton(ui->tool_machine_start);
    _tools_group->addButton(ui->tool_pointer);
    _tools_group->addButton(ui->tool_translate);
    _tools_group->addButton(ui->tool_trash);
    _tools_group->addButton(ui->tool_complex);
    _tools_group->setExclusive(true);

    ui->_navi->setCheckable(true);
    ui->_navi->setChecked(false);

    ui->splitter->setStretchFactor(0, 0);
    ui->splitter->setStretchFactor(1, 1);
    ui->splitter->setStretchFactor(2, 0);
    ui->splitter->setCollapsible(0, false);
    ui->splitter->setCollapsible(1, false);
    ui->splitter->setCollapsible(2, false);
    ui->splitter->setOpaqueResize(true);

    _inspectorRequested = false;
    ui->properties_frame->setVisible(false);

    _uiReady = true;
    applyBreakpoint(breakpointForWidth(width()));
    VmtTheme::applyThemedWidgets(this);
}

// ---------------------------------------------------------------------------
// Adaptive Material 3 shell
// ---------------------------------------------------------------------------

FormEditorMachine::Breakpoint FormEditorMachine::breakpointForWidth(int widthValue)
{
    if (widthValue >= 840) {
        return Breakpoint::Expanded;
    }
    if (widthValue >= 600) {
        return Breakpoint::Medium;
    }
    return Breakpoint::Compact;
}

void FormEditorMachine::buildToolPalette()
{
    struct SectionSpec {
        const char *frameName;
        const char *captionName;
        QString caption;
        QStringList tools;
    };

    const QList<SectionSpec> specs = {
        { "tools_pointer_frame", "tool_caption_pointer", tr("View"),
          QStringList() << QStringLiteral("tool_pointer") << QStringLiteral("tool_translate") },
        { "tools_create_frame", "tool_caption_create", tr("Create"),
          QStringList() << QStringLiteral("tool_machine_start") << QStringLiteral("tool_machine_lambda")
                        << QStringLiteral("tool_machine_finish") << QStringLiteral("tool_machine_left")
                        << QStringLiteral("tool_machine_right") << QStringLiteral("tool_machine_left_word")
                        << QStringLiteral("tool_machine_right_word") << QStringLiteral("tool_machine_copy") },
        { "frame_navi", "tool_caption_connect", tr("Link"),
          QStringList() << QStringLiteral("tool_link") << QStringLiteral("tool_complex")
                        << QStringLiteral("_navi") },
        { "tools_delete_frame", "tool_caption_delete", tr("Delete"),
          QStringList() << QStringLiteral("tool_trash") },
    };

    for (const SectionSpec &spec : specs) {
        ToolSection section;
        section.frame = new QFrame(ui->palette_content);
        section.frame->setObjectName(QString::fromLatin1(spec.frameName));
        section.frame->setFrameShape(QFrame::NoFrame);
        section.frame->setFrameShadow(QFrame::Plain);
        section.frame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        QVBoxLayout *sectionLayout = new QVBoxLayout(section.frame);
        sectionLayout->setContentsMargins(0, 0, 0, 0);
        sectionLayout->setSpacing(4);

        section.caption = new QLabel(spec.caption.toUpper(), section.frame);
        section.caption->setObjectName(QString::fromLatin1(spec.captionName));
        section.caption->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        section.grid = new QGridLayout();
        section.grid->setContentsMargins(0, 0, 0, 0);
        section.grid->setHorizontalSpacing(4);
        section.grid->setVerticalSpacing(4);

        sectionLayout->addWidget(section.caption);
        sectionLayout->addLayout(section.grid);

        for (const QString &name : spec.tools) {
            if (QToolButton *button = ui->palette_content->findChild<QToolButton*>(name)) {
                section.buttons.append(button);
            }
        }

        _toolSections.append(section);
        ui->palette_layout->addWidget(section.frame);
    }
    ui->palette_layout->addStretch(1);

    for (int i = 0; i + 1 < _toolSections.size(); ++i) {
        QFrame *separator = new QFrame(ui->compact_tools_host);
        separator->setObjectName(QStringLiteral("compact_tool_separator_%1").arg(i));
        separator->setFrameShape(QFrame::NoFrame);
        separator->setFrameShadow(QFrame::Plain);
        separator->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        separator->setFixedSize(1, 28);
        separator->hide();
        _compactSeparators.append(separator);
    }
}

void FormEditorMachine::setupToolMetadata()
{
    auto addMeta = [this](QToolButton *button, const QString &title, const QString &description) {
        if (!button) {
            return;
        }
        button->setToolTip(QStringLiteral("%1 — %2").arg(title, description));
        button->setAccessibleName(title);
        button->setAccessibleDescription(description);
        button->setStatusTip(description);
        _toolMetadata.insert(button->objectName(), qMakePair(title, description));
        connect(button, &QToolButton::clicked, this, [this, button]() {
            updateStatusForButton(button);
        });
    };

    addMeta(ui->tool_pointer, tr("Pointer"),
            tr("Select, move and edit machines on the diagram. Right-drag the canvas to pan; use the mouse wheel to zoom."));
    addMeta(ui->tool_translate, tr("Pan"),
            tr("Drag the canvas. Double-click the tool to center the diagram."));
    addMeta(ui->tool_machine_start, tr("Start"),
            tr("Place a start machine."));
    addMeta(ui->tool_machine_lambda, tr("Write"),
            tr("Place a machine that writes a symbol."));
    addMeta(ui->tool_machine_finish, tr("Finish"),
            tr("Place a finish machine."));
    addMeta(ui->tool_machine_left, tr("Move left"),
            tr("Place a machine that moves the head one cell left."));
    addMeta(ui->tool_machine_right, tr("Move right"),
            tr("Place a machine that moves the head one cell right."));
    addMeta(ui->tool_machine_left_word, tr("Move left to word"),
            tr("Place a machine that moves the head left to the next word boundary."));
    addMeta(ui->tool_machine_right_word, tr("Move right to word"),
            tr("Place a machine that moves the head right to the next word boundary."));
    addMeta(ui->tool_machine_copy, tr("Copy"),
            tr("Place a copy machine."));
    addMeta(ui->tool_link, tr("Link"),
            tr("Connect two machines with a transition."));
    addMeta(ui->tool_complex, tr("Sub-machines"),
            tr("Insert an existing sub-machine into the diagram."));
    addMeta(ui->_navi, tr("Explore mode"),
            tr("Turn explore mode on or off. When on, the canvas follows the selected machine."));
    addMeta(ui->tool_trash, tr("Delete"),
            tr("Delete a machine or transition from the diagram."));

    ui->label_status->setText(tr("Select a tool to edit the diagram."));
}

void FormEditorMachine::setupInspector()
{
    if (QToolButton *closeButton = ui->button_inspector_close) {
        closeButton->setAccessibleName(tr("Hide inspector"));
        connect(closeButton, &QToolButton::clicked, this, [this]() {
            setInspectorVisible(false);
        });
    }
    ui->label_title->setStyleSheet(VmtTheme::sectionTitleStyle());
}

void FormEditorMachine::arrangeToolButtons()
{
    if (_breakpoint == Breakpoint::Compact) {
        for (int s = 0; s < _toolSections.size(); ++s) {
            const ToolSection &section = _toolSections.at(s);
            section.frame->hide();
            for (QToolButton *button : section.buttons) {
                ui->compact_tools_layout->addWidget(button, 0, Qt::AlignVCenter);
                button->show();
            }
            if (s < _compactSeparators.size()) {
                QFrame *separator = _compactSeparators.at(s);
                separator->show();
                ui->compact_tools_layout->addWidget(separator, 0, Qt::AlignVCenter);
            }
        }
        return;
    }

    for (QFrame *separator : std::as_const(_compactSeparators)) {
        ui->compact_tools_layout->removeWidget(separator);
        separator->hide();
    }

    const int columns = (_breakpoint == Breakpoint::Expanded) ? 2 : 1;
    for (const ToolSection &section : std::as_const(_toolSections)) {
        section.frame->show();
        for (int i = 0; i < section.buttons.size(); ++i) {
            QToolButton *button = section.buttons.at(i);
            section.grid->addWidget(button, i / columns, i % columns,
                                    Qt::AlignLeft | Qt::AlignTop);
            button->show();
        }
    }
}

void FormEditorMachine::applyBreakpoint(Breakpoint breakpoint)
{
    _breakpoint = breakpoint;
    _breakpointApplied = true;

    const bool compact = (breakpoint == Breakpoint::Compact);
    const int railWidth = (breakpoint == Breakpoint::Expanded) ? 120
                         : (breakpoint == Breakpoint::Medium ? 64 : 0);

    if (compact) {
        ui->tool_frame->hide();
        ui->tool_frame->setMinimumWidth(0);
        ui->tool_frame->setMaximumWidth(QWIDGETSIZE_MAX);
    } else {
        ui->tool_frame->setFixedWidth(railWidth);
        ui->tool_frame->show();
    }
    ui->compact_tool_bar->setVisible(compact);

    arrangeToolButtons();

    const bool overlay = (breakpoint != Breakpoint::Expanded);
    if (overlay) {
        // Reparenting out of the splitter removes the inspector from its
        // layout; QSplitter has no removeWidget() API.
        const int inspectorIndex = ui->splitter->indexOf(ui->properties_frame);
        if (inspectorIndex >= 0) {
            const QList<int> currentSizes = ui->splitter->sizes();
            if (inspectorIndex < currentSizes.size()
                && currentSizes.at(inspectorIndex) >= 240) {
                _inspectorPreferredWidth =
                    qBound(240, currentSizes.at(inspectorIndex), 360);
            }
        }
        if (ui->properties_frame->parentWidget() != this) {
            ui->properties_frame->setParent(this);
        }
        ui->properties_frame->setMinimumWidth(0);
        ui->properties_frame->setMaximumWidth(QWIDGETSIZE_MAX);
        ui->properties_frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    } else {
        if (ui->splitter->indexOf(ui->properties_frame) < 0) {
            if (ui->properties_frame->parentWidget() != ui->splitter) {
                ui->properties_frame->setParent(ui->splitter);
            }
            ui->splitter->addWidget(ui->properties_frame);
        }
        ui->properties_frame->setMinimumWidth(240);
        ui->properties_frame->setMaximumWidth(480);
        ui->properties_frame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    }

    if (QToolButton *closeButton = ui->button_inspector_close) {
        closeButton->setVisible(overlay);
    }
    ui->properties_frame->setVisible(_inspectorRequested);

    if (overlay) {
        updateInspectorGeometry();
    } else {
        resetSplitterSizes();
    }
    applyThemeStyles();
}

void FormEditorMachine::applyThemeStyles()
{
    const QString surfaceLow = VmtTheme::colorName(VmtTheme::surfaceContainerLow());
    const QString surfaceHigh = VmtTheme::colorName(VmtTheme::surfaceContainerHigh());
    const QString outlineVariant = VmtTheme::colorName(VmtTheme::outlineVariant());
    const QString onSurfaceVariant = VmtTheme::colorName(VmtTheme::onSurfaceVariant());

    ui->tool_frame->setStyleSheet(
        QStringLiteral("QFrame#tool_frame { background-color: %1; border: none;"
                       " border-right: 1px solid %2; border-radius: 0; }")
            .arg(surfaceLow, outlineVariant));
    ui->compact_tool_bar->setStyleSheet(
        QStringLiteral("QFrame#compact_tool_bar { background-color: %1; border: none;"
                       " border-top: 1px solid %2; border-radius: 0; }")
            .arg(surfaceLow, outlineVariant));
    ui->label_status->setStyleSheet(
        QStringLiteral("QLabel { color: %1; background: transparent; font-size: 12px;"
                       " padding: 4px 8px; }")
            .arg(onSurfaceVariant));
    ui->label_title->setStyleSheet(VmtTheme::sectionTitleStyle());
    ui->frame_5->setStyleSheet(
        QStringLiteral("QFrame#frame_5 { background-color: %1; border: 1px solid %2;"
                       " border-radius: 16px; }")
            .arg(surfaceHigh, outlineVariant));

    const QString captionStyle =
        QStringLiteral("QLabel { color: %1; background: transparent; font-size: 11px;"
                       " font-weight: 600; padding: 0px 2px; }")
            .arg(onSurfaceVariant);
    for (const ToolSection &section : std::as_const(_toolSections)) {
        section.caption->setStyleSheet(captionStyle);
        VmtTheme::applyIconToolBar(section.frame);
    }
    for (QFrame *separator : std::as_const(_compactSeparators)) {
        separator->setStyleSheet(
            QStringLiteral("QFrame { background-color: %1; border: none; }").arg(outlineVariant));
    }
    VmtTheme::applyIconToolBar(ui->compact_tool_bar);

    if (QToolButton *closeButton = ui->button_inspector_close) {
        closeButton->setStyleSheet(VmtTheme::iconToolButtonStyle());
        VmtIcons::setButtonIcon(closeButton, QStringLiteral("close"));
    }

    QString panelCss;
    if (_breakpoint == Breakpoint::Compact) {
        panelCss = QStringLiteral(
            "QFrame#properties_frame { background-color: %1; border: none;"
            " border-top: 1px solid %2; border-top-left-radius: 24px;"
            " border-top-right-radius: 24px; }").arg(surfaceLow, outlineVariant);
    } else if (_breakpoint == Breakpoint::Medium) {
        panelCss = QStringLiteral(
            "QFrame#properties_frame { background-color: %1; border: none;"
            " border-left: 1px solid %2; border-top-left-radius: 24px;"
            " border-bottom-left-radius: 24px; }").arg(surfaceLow, outlineVariant);
    } else {
        panelCss = QStringLiteral(
            "QFrame#properties_frame { background-color: %1; border: none;"
            " border-left: 1px solid %2; }").arg(surfaceLow, outlineVariant);
    }
    ui->properties_frame->setStyleSheet(panelCss);
}

void FormEditorMachine::updateInspectorGeometry()
{
    if (_breakpoint == Breakpoint::Expanded || !_inspectorRequested) {
        return;
    }
    if (ui->properties_frame->parentWidget() != this) {
        return;
    }

    if (_breakpoint == Breakpoint::Medium) {
        const int panelWidth = qBound(280, width() * 42 / 100, 400);
        ui->properties_frame->setGeometry(width() - panelWidth, 0, panelWidth, height());
    } else {
        int wanted = ui->properties_frame->heightForWidth(width());
        if (wanted <= 0) {
            wanted = ui->properties_frame->sizeHint().height();
        }
        const int maxHeight = qMax(1, height() - 24);
        const int minHeight = qMin(260, maxHeight);
        const int panelHeight = qBound(minHeight, qMax(wanted, minHeight), maxHeight);
        ui->properties_frame->setGeometry(0, height() - panelHeight, width(), panelHeight);
    }
    ui->properties_frame->raise();
}

void FormEditorMachine::resetSplitterSizes()
{
    const int total = qMax(width(), 320);
    const int railWidth = (_breakpoint == Breakpoint::Expanded) ? 120
                         : (_breakpoint == Breakpoint::Medium ? 64 : 0);
    const bool hasInspector = ui->splitter->indexOf(ui->properties_frame) >= 0;

    int inspectorWidth = 0;
    if (hasInspector && _inspectorRequested) {
        const int available = qMax(240, total - railWidth - 128);
        inspectorWidth = qBound(240, _inspectorPreferredWidth, qMin(360, available));
    }
    const int canvasWidth = qMax(128, total - railWidth - inspectorWidth);

    QList<int> sizes;
    sizes << railWidth << canvasWidth;
    if (hasInspector) {
        sizes << inspectorWidth;
    }
    ui->splitter->setSizes(sizes);
}

void FormEditorMachine::setInspectorVisible(bool visible)
{
    const bool wasVisible = _inspectorRequested;
    _inspectorRequested = visible;
    if (!ui->properties_frame) {
        return;
    }

    if (visible) {
        ui->properties_frame->show();
        if (_breakpoint == Breakpoint::Expanded) {
            if (!wasVisible) {
                resetSplitterSizes();
            }
        } else {
            updateInspectorGeometry();
            ui->properties_frame->raise();
        }
    } else {
        ui->properties_frame->hide();
        if (_breakpoint == Breakpoint::Expanded) {
            resetSplitterSizes();
        }
    }
}

void FormEditorMachine::updateStatusForButton(QToolButton *button)
{
    if (!button) {
        return;
    }
    const auto it = _toolMetadata.constFind(button->objectName());
    if (it == _toolMetadata.constEnd()) {
        return;
    }
    QString title = it.value().first;
    QString description = it.value().second;
    if (button == ui->_navi) {
        title = tr("Explore mode");
        description = button->isChecked()
            ? tr("On — the canvas follows the selected machine.")
            : tr("Off — the canvas stays where you leave it.");
    }
    ui->label_status->setText(QStringLiteral("%1 — %2").arg(title, description));
}

void FormEditorMachine::updateStatusFromState()
{
    if (!ui->label_status) {
        return;
    }
    if (_form_complex_machines) {
        ui->label_status->setText(
            tr("Sub-machines — choose a sub-machine to place it on the diagram."));
        return;
    }
    if (_tools_group) {
        if (QToolButton *checked = qobject_cast<QToolButton*>(_tools_group->checkedButton())) {
            updateStatusForButton(checked);
            return;
        }
    }
    if (ui->_navi->isChecked()) {
        updateStatusForButton(ui->_navi);
        return;
    }
    ui->label_status->setText(tr("Select a tool to edit the diagram."));
}

void FormEditorMachine::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (!_uiReady) {
        return;
    }
    const Breakpoint next = breakpointForWidth(event->size().width());
    if (!_breakpointApplied || next != _breakpoint) {
        applyBreakpoint(next);
    } else if (_breakpoint != Breakpoint::Expanded) {
        updateInspectorGeometry();
    }
}

void FormEditorMachine::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (!_uiReady || _restyling || event->type() != QEvent::StyleChange) {
        return;
    }
    _restyling = true;
    applyThemeStyles();
    _restyling = false;
}


void FormEditorMachine::Run(){
    VMTProject::GetInstance().SetTestMode(false);
    _controller->ChangeState(
                std::shared_ptr<UIStateCompilerMachineData>(new UIStateCompilerMachineData()));
}
void FormEditorMachine::Exercise(){
    VMTProject::GetInstance().SetTestMode(true);
    _controller->ChangeState(
                std::shared_ptr<UIStateCompilerMachineData>(new UIStateCompilerMachineData()));
}

void FormEditorMachine::Undo(){
    if(auto ptr = GetMachine().lock()){
        if(VMTProject::GetInstance().GetUndoManager()->Recall(this))
        {
            QString machine_name = VMTProject::GetInstance().GetCurrentMachineName();
            ui->widget_editor->SetComplexMachine(VMTProject::GetInstance().GetMachine(machine_name));
            if(ui->widget_editor->GetAction()){
                ui->widget_editor->GetAction()->Cancel(this);
                ui->widget_editor->GetAction().reset();
                if( _tools_group->checkedButton()){
                    _tools_group->setExclusive(false);
                    _tools_group->checkedButton()->setChecked(false);
                    _tools_group->setExclusive(true);
                }
            }
            this->Repaint(QRect());
        }
    }

}

void FormEditorMachine::OnKeyPressed(QKeyEvent* event){
 if(event->key() == Qt::Key_Escape){
   this->SetAction(std::shared_ptr<IVMTAction>(new VMTActionPointer(this,ui->_navi->isChecked())));
 } else if(event->key() == Qt::Key_Space){
     if(!_action_space){
      _action_space = ui->widget_editor->GetAction();
      SetAction(std::shared_ptr<IVMTAction>(new VMTActionTranslate(this)));
     }
 }
}

void FormEditorMachine::OnKeyReleased(QKeyEvent* event){
    if(event->key() == Qt::Key_Space){
         if(_action_space){
          SetAction(std::shared_ptr<IVMTAction>(_action_space));
          _action_space = nullptr;
         }
     }
}

void FormEditorMachine::ExportMachine(){
    QFileDialog dlg;
    dlg.setWindowTitle("Export Turing Machine Image");
    dlg.setAcceptMode(QFileDialog::AcceptSave);
    //dlg.setLabelText(QFileDialog::LookIn,"OPEN");
    dlg.setFileMode(QFileDialog::AnyFile);
    dlg.setViewMode(QFileDialog::List);
    QStringList filters;
    filters <<"PNG (*.png)";
    dlg.setOption(QFileDialog::HideNameFilterDetails,false);
    dlg.setNameFilters(filters);
    dlg.resize(QApplication::primaryScreen()->availableSize());
    if(dlg.exec()==QDialog::Accepted)
    {
        //QString file = QFileDialog::getSaveFileName(this,"Export to PNG",VMTProject::GetInstance().GetLocation(),QString("png"));
        QStringList fileName=dlg.selectedFiles();
        if(fileName.length()>0)
        {
            QString file = fileName[0];
            if(file.length()>0){
                if(!ui->widget_editor->GetComplexMachine()) qDebug() << "WTF!";
                QRect rect = ui->widget_editor->GetComplexMachine()->GetBoundsWithChilds();


                rect.setLeft(rect.left()-20);
                rect.setTop(rect.top()-20);
                rect.setWidth(rect.width()+40);
                rect.setHeight(rect.height()+40);

                QImage image(QSize(rect.width(),rect.height()), QImage::Format_ARGB32);
                QPainter painter;
                painter.begin(&image); // Here is the error. See below
                   ScreenTools st;
                UICanvas canvas(QBrush(VmtTheme::diagramBackground()),
                                QPen(VmtTheme::diagramGrid(), 1, Qt::DotLine, Qt::RoundCap, Qt::RoundJoin),
                                QPen(VmtTheme::diagramLine()), st.GetCellSize(), st.GetFontSize());

                canvas.SetPainter(&painter);

                qDebug() << rect;
                QPoint p = rect.topLeft();
                p.setX(-p.x());
                p.setY(-p.y());
                canvas.MoveInScreen(p);


                //QRect area =   canvas.ToScreen(ui->widget_editor->GetComplexMachine()->GetBoundsWithChilds());
                //rect.setWidth(rect.width()-rect.left());
                //rect.setHeight(rect.height()-rect.top());

                rect.moveLeft(0);
                rect.moveTop(0);
                qDebug() << rect;
                ui->widget_editor->Paint(canvas,rect);
                painter.end();
                if(file.indexOf(".png")!=file.length()-4) file.append(".png");
                QImageWriter imageWriter(file,"png");


                if(!imageWriter.write( image ))
                {
                    QString msg;
                    msg.append("Error create file: " );
                    msg.append(imageWriter.errorString());
                    VmtDialog::question( nullptr,"VMT",msg,QMessageBox::Ok,QMessageBox::Ok);
                }

            }
        }
    }
}

void FormEditorMachine::ExportPlantUml()
{
    auto machine = ui->widget_editor->GetComplexMachine();
    if (!machine) {
        return;
    }

    QFileDialog dlg;
    dlg.setWindowTitle(tr("Export Turing Machine to PlantUML"));
    dlg.setAcceptMode(QFileDialog::AcceptSave);
    dlg.setFileMode(QFileDialog::AnyFile);
    dlg.setViewMode(QFileDialog::List);
    dlg.setNameFilters(QStringList() << tr("PlantUML (*.puml)") << tr("All files (*)"));
    dlg.setOption(QFileDialog::HideNameFilterDetails, false);
    dlg.resize(QApplication::primaryScreen()->availableSize());

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const QStringList fileNames = dlg.selectedFiles();
    if (fileNames.isEmpty()) {
        return;
    }

    QString filePath = fileNames.front();
    if (!filePath.endsWith(QStringLiteral(".puml"), Qt::CaseInsensitive)) {
        filePath.append(QStringLiteral(".puml"));
    }

    const QString content = VmtExportPlantUml::exportStateMachine(*machine);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        VmtDialog::warning(this,
                             tr("VMT"),
                             tr("Cannot write file: %1").arg(file.errorString()));
        return;
    }

    if (file.write(content.toUtf8()) < 0) {
        VmtDialog::warning(this,
                             tr("VMT"),
                             tr("Cannot write file: %1").arg(file.errorString()));
        return;
    }

    file.close();
}

void FormEditorMachine::BeforeChange(std::shared_ptr<UIStateData> state_data){
    UIStateEditorMachineData *data = dynamic_cast<UIStateEditorMachineData*>(state_data.get());
    if(data){
        //data->_machine = ui->widget_editor->GetComplexMachine();
    }
}

void FormEditorMachine::AfterUndo(std::shared_ptr<UIStateData> state_data) {
    UIStateEditorMachineData *data = dynamic_cast<UIStateEditorMachineData*>(state_data.get());
    if(data){
        //ui->widget_editor->GetComplexMachine() = data->_machine;
    }
}

FormEditorMachine::~FormEditorMachine()
{
    delete ui;
}

void FormEditorMachine::ChangeZoom(size_t zoom){
    ui->widget_editor->SetZoom(zoom);
}

void FormEditorMachine::keyPressEvent (QKeyEvent* event) {

if (event->key () == Qt::Key_Escape) {
         SetAction(std::shared_ptr<IVMTAction>(new VMTActionPointer(this,ui->_navi->isChecked())));
         ui->tool_pointer->setChecked(true);
        }


}

// IVMTEnvironment

void FormEditorMachine::DisableAlphabit(){
    if(_form_alphabit)
    {
        ui->properties->layout()->removeWidget(_form_alphabit);
        delete _form_alphabit;
        _form_alphabit = nullptr;
    }
    setInspectorVisible(false);
}

void FormEditorMachine::DisableCalculator(){
    if(_form_calculator)
    {
        ui->properties->layout()->removeWidget(_form_calculator);
        delete _form_calculator;
        _form_calculator = nullptr;
    }
    setInspectorVisible(false);
}


void FormEditorMachine::EnableAlphabit(IVMTAlphabitSource* alphabit,const QString& msg,QPixmap &img){
    ScreenTools st;
    if(_form_alphabit)
    {
        ui->properties->layout()->removeWidget(_form_alphabit);
        delete _form_alphabit;
        _form_alphabit = nullptr;
    }
    if(!ui->properties->layout()) ui->properties->setLayout(new QHBoxLayout());
    ui->properties->layout()->setContentsMargins(0,0,0,0);
    ui->properties->layout()->addWidget(_form_alphabit = new FormAlphabit(alphabit,this,ui->properties));
    ui->label_title->setText(msg);
    ui->label_image->setPixmap(img.scaled(st.GetImageSize(),Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->label_image->setText("");
    setInspectorVisible(true);
}

void FormEditorMachine::EnableCalculator(std::shared_ptr<IVMTMachine> machine){
    ScreenTools st;
    if(_form_calculator)
    {
        ui->properties->layout()->removeWidget(_form_calculator);
        delete _form_calculator;
        _form_calculator = nullptr;
    }
    if(!ui->properties->layout()) ui->properties->setLayout(new QHBoxLayout());
    ui->properties->layout()->setContentsMargins(0,0,0,0);
    ui->properties->layout()->addWidget(_form_calculator = new FormCalculator(machine,this,ui->properties));
    //ui->label_image->setPixmap(*GetGraphics().GetImage(machine->GetImageType()));
    ui->label_image->setPixmap(GetGraphics().GetImage(machine->GetImageType())->scaled(st.GetImageSize(),Qt::KeepAspectRatio, Qt::SmoothTransformation));

    ui->label_title->setText("Select machine power");
    setInspectorVisible(true);
}



UICanvas& FormEditorMachine::GetGraphics(){
    return  ui->widget_editor->GetCanvas();
}



std::weak_ptr<VMTComplexMachine> FormEditorMachine::GetMachine(){
    return std::weak_ptr<VMTComplexMachine>(ui->widget_editor->GetComplexMachine());
}

void FormEditorMachine::SetMachine(std::shared_ptr<VMTComplexMachine> machine){
    ui->widget_editor->SetComplexMachine(machine);
}

void FormEditorMachine::Repaint(const QRect& rect){
    ui->widget_editor->Repaint(rect);
}

void FormEditorMachine::RepaintThrottled(const QRect& rect)
{
    ui->widget_editor->RepaintThrottled(rect);
}

bool FormEditorMachine::deferTransitionRouting() const
{
    return _deferTransitionRouting;
}

void FormEditorMachine::setDeferTransitionRouting(bool defer)
{
    _deferTransitionRouting = defer;
}


void FormEditorMachine::MoveInScreen(QPoint &&shift){
    ui->widget_editor->GetCanvas().MoveInScreen(shift);
}

void FormEditorMachine::Move(QPoint &&shift){
    ui->widget_editor->GetCanvas().Move(shift);
}


void FormEditorMachine::SetAction(std::shared_ptr<IVMTAction> action){
    DisableFormComplexMachines();
    if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Cancel(this);
    ui->widget_editor->GetAction() = action;

    if(action){
        if(dynamic_cast<VMTActionLink*>(action.get())){
            ui->tool_link->setChecked(true);
        } else
            if(dynamic_cast<VMTActionPointer*>(action.get())){
                ui->tool_pointer->setChecked(true);
            } else
                if(dynamic_cast<VMTActionCreateAndConnect*>(action.get())){
                    ui->tool_pointer->setChecked(true);
                }


    }

    if(ui->widget_editor->GetAction()) ui->widget_editor->GetAction()->Enable(this);
    updateStatusFromState();
}

void FormEditorMachine::on_tool_pointer_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionPointer(this,ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_link_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionLink(this)));
}


void FormEditorMachine::on_tool_translate_clicked()
{

    static std::chrono::high_resolution_clock::time_point  last = std::chrono::high_resolution_clock::now();
    std::chrono::high_resolution_clock::time_point ct = std::chrono::high_resolution_clock::now();

    if(std::chrono::duration_cast<std::chrono::milliseconds>(ct-last).count()>0)
        if(std::chrono::duration_cast<std::chrono::milliseconds>(ct-last).count()<1000)
        {
            ui->widget_editor->Center();
        }

    last = ct;

    SetAction(std::shared_ptr<IVMTAction>(new VMTActionTranslate(this)));
}

void FormEditorMachine::on_tool_trash_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionDelete(this)));
}

void FormEditorMachine::on_tool_machine_start_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_START,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_lambda_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_WRITE,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_finish_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_FINISH,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_left_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_LEFT,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_right_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_RIGHT,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_left_word_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_LEFT_WORD,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_right_word_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_RIGHT_WORD,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::on_tool_machine_copy_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(this,
                                                               VMTMachineStub::CreateMachineByID(
                                                                   IVMTMachine::MachineType::MT_COPY,
                                                                   this->GetMachine()),ui->_navi->isChecked())));
}

void FormEditorMachine::EnableActionHint(const QString &hint,QPixmap& img){
    ScreenTools st;
    ui->label_title->setText(hint);
    ui->label_image->setPixmap(img.scaled(st.GetImageSize(),Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->label_image->setText("");
    setInspectorVisible(true);
}

void FormEditorMachine::DisableActionHint(){
    setInspectorVisible(false);
}

void FormEditorMachine::refreshInterfaceIcons()
{
    ui->widget_editor->applyTheme();
    applyThemeStyles();
    VmtIcons::refreshInterfaceIcons(this);

    ScreenTools st;
    if (!ui->properties_frame->isHidden()) {
        if (_form_calculator) {
            const auto machine = _form_calculator->machine();
            if (machine) {
                ui->label_image->setPixmap(
                    GetGraphics().GetImage(machine->GetImageType())
                        ->scaled(st.GetImageSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        } else if (_form_alphabit) {
            if (QPixmap* image = _form_alphabit->GetAlphabitSource()->GetImage()) {
                ui->label_image->setPixmap(
                    image->scaled(st.GetImageSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            }
        } else if (_form_complex_machines) {
            const QPixmap img = VmtIcons::machinePixmap(MACHINE_COMPLEX);
            ui->label_image->setPixmap(
                img.scaled(st.GetImageSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }
}

void FormEditorMachine::EnableFormComplexMachines(){
    ScreenTools st;
    const QPixmap img = VmtIcons::machinePixmap(MACHINE_COMPLEX);
    if(_form_complex_machines)
    {
        ui->properties->layout()->removeWidget(_form_complex_machines);
        delete _form_complex_machines;
        _form_complex_machines = nullptr;
    }
    if(!ui->properties->layout()) ui->properties->setLayout(new QHBoxLayout());
    ui->properties->layout()->setContentsMargins(0,0,0,0);
    ui->properties->layout()->addWidget(_form_complex_machines = new FormComplexMachines(this,ui->properties,ui->_navi->isChecked()));

    ui->label_title->setText("Please select sub-machine name and click to diagram");
    ui->label_image->setPixmap(img.scaled(st.GetImageSize(),Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->label_image->setText("");

    setInspectorVisible(true);
    ui->label_status->setText(tr("Sub-machines — choose a sub-machine to place it on the diagram."));
}

void FormEditorMachine::DisableFormComplexMachines(){
    if(_form_complex_machines)
    {
        ui->properties->layout()->removeWidget(_form_complex_machines);
        delete _form_complex_machines;
        _form_complex_machines = nullptr;
    }
    setInspectorVisible(false);
}

void FormEditorMachine::EnableAnimation(bool enable){
    ui->widget_editor->EnableAnimation(enable);
}

void FormEditorMachine::on_tool_complex_clicked()
{
    SetAction(std::shared_ptr<IVMTAction>(new VMTActionTranslate(this)));
    EnableFormComplexMachines();
}

void FormEditorMachine::on__navi_clicked()
{
  SetAction(std::shared_ptr<IVMTAction>(new VMTActionPointer(this,ui->_navi->isChecked())));
  updateStatusForButton(ui->_navi);
}
