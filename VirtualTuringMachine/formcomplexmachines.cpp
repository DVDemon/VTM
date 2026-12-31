#include "formcomplexmachines.h"
#include "ui_formcomplexmachines.h"

#include "vmtproject.h"
#include <QEvent>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include "interfaces/IVMTAction.h"
#include "interfaces/IVMTActionController.h"
#include "vmtactions/vmtactionmachine.h"
#include "interfaces/IVMTMachine.h"
#include "vmticons.h"
#include "vmttheme.h"

namespace {
constexpr int kCardIconSize = 28;
constexpr int kChevronSize = 20;
constexpr int kEmptyIconSize = 40;
}

FormComplexMachines::FormComplexMachines(IVMTActionController *controller, QWidget *parent,bool navi) :
    QWidget(parent),
    ui(new Ui::FormComplexMachines),
    _controller(controller),
    _navi(navi)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);
    qDebug() << "FormComplexMachines::Begin Ctr";

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QVBoxLayout *layout = new QVBoxLayout(ui->_frame);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    // Parent the group to this widget: the shared_ptr owns the group and the
    // widget owns the buttons, so neither is deleted twice.
    _tools_group = std::shared_ptr<QButtonGroup>(new QButtonGroup(this));
    _tools_group->setExclusive(true);

    int cardCount = 0;
    for (auto &m : VMTProject::GetInstance().GetMachines()) {
        const QString machineName = QString(m->GetName());

        QPushButton *button = new QPushButton(ui->_frame);
        button->setObjectName(QStringLiteral("complex_machine_card"));
        button->setCheckable(true);
        button->setProperty("machine", machineName);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        button->setMinimumHeight(56);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(tr("Insert sub-machine \"%1\"").arg(machineName));
        button->setAccessibleName(machineName);

        QHBoxLayout *pLayout = new QHBoxLayout(button);
        pLayout->setContentsMargins(12, 8, 12, 8);
        pLayout->setSpacing(12);

        QLabel *iconLabel = new QLabel(button);
        iconLabel->setObjectName(QStringLiteral("complex_machine_icon"));
        iconLabel->setFixedSize(kCardIconSize, kCardIconSize);
        iconLabel->setScaledContents(false);
        iconLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        QLabel *pTextLabel = new QLabel(machineName, button);
        pTextLabel->setObjectName(QStringLiteral("complex_machine_name"));
        pTextLabel->setWordWrap(true);
        pTextLabel->setTextInteractionFlags(Qt::NoTextInteraction);
        pTextLabel->setMouseTracking(false);
        pTextLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        pTextLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        QLabel *chevronLabel = new QLabel(button);
        chevronLabel->setObjectName(QStringLiteral("complex_machine_chevron"));
        chevronLabel->setFixedSize(kChevronSize, kChevronSize);
        chevronLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        pLayout->addWidget(iconLabel);
        pLayout->addWidget(pTextLabel, 1);
        pLayout->addWidget(chevronLabel);

        button->setLayout(pLayout);
        QObject::connect(button, SIGNAL(clicked()),
                          this, SLOT(on_complex_machine_clicked()));
        _tools_group->addButton(button);
        layout->addWidget(button);
        ++cardCount;
    }

    if (cardCount == 0) {
        QFrame *emptyFrame = new QFrame(ui->_frame);
        emptyFrame->setObjectName(QStringLiteral("complex_empty_state"));
        emptyFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        QVBoxLayout *emptyLayout = new QVBoxLayout(emptyFrame);
        emptyLayout->setContentsMargins(20, 24, 20, 24);
        emptyLayout->setSpacing(8);

        QLabel *emptyIcon = new QLabel(emptyFrame);
        emptyIcon->setObjectName(QStringLiteral("complex_empty_icon"));
        emptyIcon->setAlignment(Qt::AlignCenter);
        emptyIcon->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        QLabel *emptyTitle = new QLabel(tr("No sub-machines yet"), emptyFrame);
        emptyTitle->setObjectName(QStringLiteral("complex_empty_title"));
        emptyTitle->setAlignment(Qt::AlignCenter);
        emptyTitle->setWordWrap(true);

        QLabel *emptyDescription = new QLabel(
            tr("Create another machine in this project, then return here to insert it as a sub-machine."),
            emptyFrame);
        emptyDescription->setObjectName(QStringLiteral("complex_empty_description"));
        emptyDescription->setAlignment(Qt::AlignCenter);
        emptyDescription->setWordWrap(true);

        emptyLayout->addWidget(emptyIcon);
        emptyLayout->addWidget(emptyTitle);
        emptyLayout->addWidget(emptyDescription);
        layout->addWidget(emptyFrame);
    }

    layout->addStretch(1);

    _uiReady = true;
    applyThemeStyles();
    qDebug() << "FormComplexMachines::End Ctr";
}

void FormComplexMachines::applyThemeStyles()
{
    const QPixmap cardIcon = VmtIcons::machinePixmap(MACHINE_COMPLEX);
    for (QLabel *label : ui->_frame->findChildren<QLabel*>(QStringLiteral("complex_machine_icon"))) {
        label->setPixmap(cardIcon.scaled(kCardIconSize, kCardIconSize,
                                         Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    const QPixmap chevron = VmtIcons::themedPixmap(QStringLiteral("chevron_right"),
                                                   VmtTheme::onSurfaceVariant(), kChevronSize);
    for (QLabel *label : ui->_frame->findChildren<QLabel*>(QStringLiteral("complex_machine_chevron"))) {
        label->setPixmap(chevron);
    }
    const QPixmap emptyIcon = VmtIcons::themedPixmap(QStringLiteral("account_tree"),
                                                     VmtTheme::onSurfaceVariant(), kEmptyIconSize);
    for (QLabel *label : ui->_frame->findChildren<QLabel*>(QStringLiteral("complex_empty_icon"))) {
        label->setPixmap(emptyIcon);
    }

    const QString css = QStringLiteral(
        "QPushButton#complex_machine_card {"
        " background-color: %1; color: %2; border: 1px solid %3; border-radius: 12px;"
        " padding: 0; text-align: left; }"
        "QPushButton#complex_machine_card:hover { background-color: %4; border-color: %5; }"
        "QPushButton#complex_machine_card:focus { border: 2px solid %5; }"
        "QPushButton#complex_machine_card:checked {"
        " background-color: %6; color: %7; border: 1px solid %8; }"
        "QPushButton#complex_machine_card QLabel { color: %2; background: transparent; }"
        "QPushButton#complex_machine_card:checked QLabel { color: %7; }"
        "QFrame#complex_empty_state {"
        " background-color: %9; border: 1px dashed %3; border-radius: 12px; }"
        "QFrame#complex_empty_state QLabel { color: %10; background: transparent; }"
        "QFrame#complex_empty_state QLabel#complex_empty_title {"
        " color: %2; font-size: 15px; font-weight: 500; }")
        .arg(VmtTheme::colorName(VmtTheme::surfaceContainerLow()),
             VmtTheme::colorName(VmtTheme::onSurface()),
             VmtTheme::colorName(VmtTheme::outlineVariant()),
             VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
             VmtTheme::colorName(VmtTheme::primary()),
             VmtTheme::colorName(VmtTheme::primaryContainer()),
             VmtTheme::colorName(VmtTheme::onPrimaryContainer()),
             VmtTheme::colorName(VmtTheme::primary()),
             VmtTheme::colorName(VmtTheme::surfaceContainerLow()),
             VmtTheme::colorName(VmtTheme::onSurfaceVariant()));
    ui->_frame->setStyleSheet(css);
}

void FormComplexMachines::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange && _uiReady && !_restyling) {
        _restyling = true;
        applyThemeStyles();
        _restyling = false;
    }
}

void FormComplexMachines::on_complex_machine_clicked(){
    QPushButton *button = dynamic_cast<QPushButton*> (sender());
    if(button)
    {
        QVariant var = button->property("machine");
        QString name = var.toString();
        auto machine = VMTProject::GetInstance().GetMachine(name);
        if(machine && _controller){
            _controller->SetAction(std::shared_ptr<IVMTAction>(new VMTActionMachine(_controller,machine,_navi)));

        }
    }
}

FormComplexMachines::~FormComplexMachines()
{
    delete ui;
}
