#include "formalphabit.h"
#include "ui_formalphabit.h"
#include <QDebug>
#include <QEvent>
#include <utility>
#include "interfaces/IVMTEnvironment.h"
#include "screentools.h"
#include "vmttheme.h"

FormAlphabit::FormAlphabit(IVMTAlphabitSource *alphabit_source,IVMTEnvironment *environment,QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormAlphabit),
    _alphabit_source(alphabit_source),
    _environment(environment)
{
    ui->setupUi(this);
    VmtTheme::polishWidgetTree(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    if (!_alphabit_source || !_alphabit_source->GetAlphabit()) {
        qDebug() << "FormAlphabit::FormAlphabit Oppps 2!";
        _uiReady = true;
        applyThemeStyles();
        return;
    }

    QString str = _alphabit_source->GetAlphabit()->ToString();

    _layout = new FlowLayout(4, 8, 8);
    ui->frame->setLayout(_layout);
    ui->frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    const QString style = VmtTheme::alphabetButtonStyle();

    const int count = qMin(static_cast<int>(str.size()), 256);
    for (int i = 0; i < count; ++i) {
        const QChar signChar = str.at(i);
        QToolButton *label = new QToolButton(ui->frame);
        label->setObjectName(QStringLiteral("alphabet_button_%1").arg(i));
        label->setProperty("sign", QString(signChar));
        label->setText(QString(signChar));
        label->setToolTip(tr("Toggle symbol \"%1\"").arg(signChar));
        label->setAccessibleName(tr("Symbol %1").arg(signChar));
        label->setCheckable(true);
        label->setFixedSize(44, 44);
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        label->setStyleSheet(style);
        label->setChecked(_alphabit_source->IsEnabled(str[i].toLatin1()));

        QObject::connect(label, SIGNAL(clicked()),
                          this, SLOT(onRefClicked()));
        _layout->addWidget(label);
        _buttons.append(label);
        if (_alphabit_source->IsSingleChar()) _group.addButton(label);
    }

    _uiReady = true;
    applyThemeStyles();
}

void FormAlphabit::applyThemeStyles()
{
    ui->label_helper->setStyleSheet(
        QStringLiteral("QLabel { color: %1; background: transparent; font-size: 12px; }")
            .arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant())));
    const QString style = VmtTheme::alphabetButtonStyle();
    for (QToolButton *button : std::as_const(_buttons)) {
        button->setStyleSheet(style);
    }
}

void FormAlphabit::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange && _uiReady && !_restyling) {
        _restyling = true;
        applyThemeStyles();
        _restyling = false;
    }
}

void FormAlphabit::onRefClicked(){
    QToolButton *button = qobject_cast<QToolButton*> (sender());
    if(button)
    {
        QVariant var = button->property("sign");
        QString  sign = var.toString();
        qDebug() << "Click";
        if(_alphabit_source && _environment && !sign.isEmpty())
        {
            if(ctrlPressed) {
                qDebug() << "Disable all exclude this";
                _alphabit_source->SetDisableAllExclude(sign[0].toLatin1(),_environment);
                _environment->Repaint(QRect());
            } else {
                _alphabit_source->SetEnable(sign[0].toLatin1(),button->isChecked(),_environment);
                _environment->Repaint(QRect());
            }
        }
    }
}


FormAlphabit::~FormAlphabit()
{
    delete ui;
}
