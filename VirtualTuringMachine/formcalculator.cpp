#include "formcalculator.h"
#include "ui_formcalculator.h"
#include "screentools.h"
#include "vmticons.h"
#include "vmttheme.h"

#include <QEvent>
#include <QIcon>
#include <QPainter>
#include <QPen>
#include <QPixmap>

namespace {

QIcon themedMinusIcon(const QColor &color, int logicalSize = 24)
{
    const qreal dpr = 2.0;
    const int pixels = qMax(1, qRound(logicalSize * dpr));
    QPixmap pixmap(pixels, pixels);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(pen);
    const qreal center = logicalSize / 2.0;
    const qreal half = logicalSize * 0.29;
    painter.drawLine(QPointF(center - half, center), QPointF(center + half, center));
    painter.end();

    return QIcon(pixmap);
}

} // namespace

FormCalculator::FormCalculator(std::shared_ptr<IVMTMachine> machine, IVMTEnvironment * environment, QWidget * parent) :
	QWidget(parent),
	ui(new Ui::FormCalculator),
	_machine(machine),
	_environment(environment) {
	ui->setupUi(this);
	VmtTheme::polishWidgetTree(this);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

	ui->text_power->setAccessibleName(tr("Machine power"));
	ui->_minus->setAccessibleName(tr("Decrease power"));
	ui->_plus->setAccessibleName(tr("Increase power"));

	QString str;
	str = QString::number(_machine ? _machine->GetPower() : 1);
	ui->text_power->setText(str);
	ui->_minus->setEnabled(_machine && _machine->GetPower() > 1);

	_uiReady = true;
	applyThemeStyles();
	updateErrorState(false);
}

void FormCalculator::applyThemeStyles() {
	setStyleSheet(QStringLiteral(
		"QLineEdit#text_power { font-family: \"%1\"; font-size: 24px; font-weight: 600; }")
		.arg(VmtTheme::monoFontFamily()));

	const QString buttonStyle = QStringLiteral(
		"QToolButton { background-color: %1; color: %2; border: 1px solid %3;"
		" border-radius: 24px; padding: 11px; }"
		"QToolButton:hover { background-color: %4; }"
		"QToolButton:pressed { background-color: %5; color: %6; }"
		"QToolButton:disabled { background-color: %7; color: %8; border-color: %3; }")
		.arg(VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
			 VmtTheme::colorName(VmtTheme::onSurface()),
			 VmtTheme::colorName(VmtTheme::outlineVariant()),
			 VmtTheme::colorName(VmtTheme::surfaceContainerHighest()),
			 VmtTheme::colorName(VmtTheme::primaryContainer()),
			 VmtTheme::colorName(VmtTheme::onPrimaryContainer()),
			 VmtTheme::colorName(VmtTheme::surfaceContainer()),
			 VmtTheme::colorName(VmtTheme::outline()));
	ui->_minus->setStyleSheet(buttonStyle);
	ui->_plus->setStyleSheet(buttonStyle);

	const QColor iconColor = VmtTheme::onSurfaceVariant();
	ui->_plus->setIcon(VmtIcons::themedIcon(QStringLiteral("add"), iconColor));
	ui->_minus->setIcon(themedMinusIcon(iconColor));

	ui->label_helper->setStyleSheet(
		QStringLiteral("QLabel { color: %1; background: transparent; font-size: 12px; }")
			.arg(VmtTheme::colorName(VmtTheme::onSurfaceVariant())));
	ui->label_error->setStyleSheet(
		QStringLiteral("QLabel { color: %1; background: transparent; font-size: 12px; }")
			.arg(VmtTheme::colorName(VmtTheme::error())));
}

void FormCalculator::changeEvent(QEvent *event) {
	QWidget::changeEvent(event);
	if (event->type() == QEvent::StyleChange && _uiReady && !_restyling) {
		_restyling = true;
		applyThemeStyles();
		_restyling = false;
	}
}

void FormCalculator::updateErrorState(bool invalid) {
	ui->label_error->setVisible(invalid);
}

void FormCalculator::Check() {
	QString str = ui->text_power->text();
	bool invalid = false;
	if (str.length() < 1) {
		ui->text_power->setText(QStringLiteral("1"));
		updateErrorState(false);
		return;
	}

	QString sanitized;
	sanitized.reserve(str.size());
	for (int i = 0; i < str.length(); ++i) {
		const QChar ch = str.at(i);
		if (ch >= QLatin1Char('0') && ch <= QLatin1Char('9')) {
			sanitized.append(ch);
		} else {
			invalid = true;
		}
	}
	if (sanitized.isEmpty()) {
		sanitized = QStringLiteral("1");
	}
	if (sanitized != str) {
		ui->text_power->setText(sanitized);
	}
	updateErrorState(invalid);
}

FormCalculator::~FormCalculator() {
	delete ui;
}



void FormCalculator::on_text_power_textChanged(const QString &) {
	Check();

	QString str = ui->text_power->text();
	bool ok;
	int power = str.toInt(&ok);
	ui->_minus->setEnabled(ok && power > 1);
	if (ok && _machine) {
		_machine->SetPower(power);
		_machine->Update(_environment);
		QRect rect;
		if (_environment)  _environment->Repaint(rect);
		// VMTProject::GetInstance().GetUndoManager()->Remember(
		 //            std::shared_ptr<VMTUndoElementMachine>(new VMTUndoElementMachine()));
	}
}

void FormCalculator::on_button_plus_clicked() {


}

void FormCalculator::on_button_minus_clicked() {


}

void FormCalculator::on__plus_clicked() {
	QString str = ui->text_power->text();
	bool ok;
	int power = str.toInt(&ok);
	if (ok) {
		str = QString::number(power + 1);
		ui->text_power->setText(str);
	}
}

void FormCalculator::on__minus_clicked() {
	QString str = ui->text_power->text();
	bool ok;
	int power = str.toInt(&ok);
	if (ok) {
		if (power > 1) {
			str = QString::number(power - 1);
			ui->text_power->setText(str);
		}
	}
}
