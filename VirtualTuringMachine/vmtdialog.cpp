#include "vmtdialog.h"

#include "vmticons.h"
#include "vmttheme.h"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QString standardButtonText(QMessageBox::StandardButton button)
{
    switch (button) {
    case QMessageBox::Ok: return QObject::tr("OK");
    case QMessageBox::Yes: return QObject::tr("Yes");
    case QMessageBox::No: return QObject::tr("No");
    case QMessageBox::Cancel: return QObject::tr("Cancel");
    case QMessageBox::Close: return QObject::tr("Close");
    case QMessageBox::Save: return QObject::tr("Save");
    case QMessageBox::Discard: return QObject::tr("Discard");
    default: return QObject::tr("OK");
    }
}

bool isAffirmative(QMessageBox::StandardButton button)
{
    return button == QMessageBox::Ok || button == QMessageBox::Yes
           || button == QMessageBox::Save;
}

} // namespace

QMessageBox::StandardButton VmtDialog::question(
    QWidget* parent, const QString& title, const QString& text,
    QMessageBox::StandardButtons buttons, QMessageBox::StandardButton defaultButton)
{
    const bool destructive = text.contains(QStringLiteral("delete"), Qt::CaseInsensitive)
                             || text.contains(QStringLiteral("unsaved"), Qt::CaseInsensitive);
    return exec(parent, title, text, buttons, defaultButton,
                QStringLiteral("help"), destructive);
}

QMessageBox::StandardButton VmtDialog::warning(
    QWidget* parent, const QString& title, const QString& text,
    QMessageBox::StandardButtons buttons, QMessageBox::StandardButton defaultButton)
{
    return exec(parent, title, text, buttons, defaultButton,
                QStringLiteral("warning"), false);
}

QMessageBox::StandardButton VmtDialog::information(
    QWidget* parent, const QString& title, const QString& text,
    QMessageBox::StandardButtons buttons, QMessageBox::StandardButton defaultButton)
{
    return exec(parent, title, text, buttons, defaultButton,
                QStringLiteral("info"), false);
}

QMessageBox::StandardButton VmtDialog::exec(
    QWidget* parent, const QString& title, const QString& text,
    QMessageBox::StandardButtons buttons, QMessageBox::StandardButton defaultButton,
    const QString& iconName, bool destructive)
{
    if (buttons == QMessageBox::NoButton) {
        buttons = QMessageBox::Ok;
    }

    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setModal(true);
    dialog.setWindowFlags(dialog.windowFlags() & ~Qt::WindowContextHelpButtonHint);
    dialog.setMinimumWidth(360);
    dialog.setMaximumWidth(480);
    dialog.setStyleSheet(QStringLiteral(
                             "QDialog { background-color: %1; }"
                             "QFrame#materialDialogCard { background-color: %2; border: 1px solid %3; border-radius: 28px; }"
                             "QLabel { background: transparent; color: %4; }"
                             "QLabel#materialDialogBody { color: %5; }")
                             .arg(VmtTheme::colorName(VmtTheme::surface()),
                                  VmtTheme::colorName(VmtTheme::surfaceContainerHigh()),
                                  VmtTheme::colorName(VmtTheme::outlineVariant()),
                                  VmtTheme::colorName(VmtTheme::onSurface()),
                                  VmtTheme::colorName(VmtTheme::onSurfaceVariant())));

    auto* outer = new QVBoxLayout(&dialog);
    outer->setContentsMargins(12, 12, 12, 12);
    auto* card = new QFrame(&dialog);
    card->setObjectName(QStringLiteral("materialDialogCard"));
    outer->addWidget(card);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 24, 24, 20);
    layout->setSpacing(12);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(16);
    auto* iconLabel = new QLabel(card);
    iconLabel->setFixedSize(48, 48);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(VmtIcons::themedPixmap(iconName, VmtTheme::primary(), 32));
    iconLabel->setStyleSheet(QStringLiteral(
                                 "QLabel { background-color: %1; border-radius: 24px; }")
                                 .arg(VmtTheme::colorName(VmtTheme::primaryContainer())));
    header->addWidget(iconLabel, 0, Qt::AlignTop);

    auto* texts = new QVBoxLayout();
    texts->setContentsMargins(0, 0, 0, 0);
    texts->setSpacing(6);
    auto* heading = new QLabel(destructive ? QObject::tr("Confirm action")
                                           : QObject::tr("Please confirm"),
                                card);
    QFont headingFont(VmtTheme::fontFamily());
    headingFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::TitleLarge));
    headingFont.setWeight(QFont::Medium);
    heading->setFont(headingFont);
    heading->setWordWrap(true);
    texts->addWidget(heading);
    auto* body = new QLabel(text, card);
    body->setObjectName(QStringLiteral("materialDialogBody"));
    body->setWordWrap(true);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont bodyFont(VmtTheme::fontFamily());
    bodyFont.setPixelSize(VmtTheme::fontPixels(VmtTheme::TypeStyle::BodyLarge));
    body->setFont(bodyFont);
    texts->addWidget(body);
    header->addLayout(texts, 1);
    layout->addLayout(header);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->setContentsMargins(0, 8, 0, 0);
    buttonRow->setSpacing(8);
    buttonRow->addStretch(1);

    QMessageBox::StandardButton result = QMessageBox::NoButton;
    QPushButton* defaultWidget = nullptr;
    for (QMessageBox::StandardButton button : {QMessageBox::Ok, QMessageBox::Yes,
                                               QMessageBox::No, QMessageBox::Cancel,
                                               QMessageBox::Save, QMessageBox::Discard}) {
        if (!(buttons & button)) {
            continue;
        }
        auto* push = new QPushButton(standardButtonText(button), card);
        push->setMinimumHeight(40);
        push->setCursor(Qt::PointingHandCursor);
        if (isAffirmative(button)) {
            push->setStyleSheet(destructive ? VmtTheme::dangerButtonStyle()
                                            : VmtTheme::primaryButtonStyle());
            if (defaultButton == QMessageBox::NoButton || defaultButton == button) {
                defaultWidget = push;
            }
        } else {
            push->setStyleSheet(VmtTheme::textButtonStyle());
        }
        QObject::connect(push, &QPushButton::clicked, &dialog, [&dialog, &result, button]() {
            result = button;
            dialog.accept();
        });
        buttonRow->addWidget(push);
        if (defaultButton == button) {
            push->setDefault(true);
            push->setFocus();
        }
    }
    layout->addLayout(buttonRow);

    if (defaultWidget && defaultButton == QMessageBox::NoButton) {
        defaultWidget->setDefault(true);
        defaultWidget->setFocus();
    } else if (defaultButton == QMessageBox::NoButton) {
        // Destructive confirmations default to the safe choice.
        for (QPushButton* button : card->findChildren<QPushButton*>()) {
            if (button->text() == QObject::tr("No") || button->text() == QObject::tr("Cancel")) {
                button->setDefault(true);
                button->setFocus();
                break;
            }
        }
    }

    dialog.exec();
    return result;
}
