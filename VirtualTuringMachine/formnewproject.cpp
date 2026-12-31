#include "formnewproject.h"
#include "ui_formnewproject.h"
#include <QDebug>
#include <QTimer>
#include "uistatenewproject.h"
#include "uistatenewmachine.h"
#include <set>
#include <QFileDialog>
#include "configuration.h"
#include "vmtproject.h"
#include "vmttheme.h"
#include "vmticons.h"
#include "VMTJsonSerializer.h"
#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QShowEvent>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QColor mixed(const QColor& base, const QColor& overlay, qreal amount)
{
    const qreal keep = 1.0 - qBound<qreal>(0.0, amount, 1.0);
    return QColor::fromRgbF(base.redF() * keep + overlay.redF() * amount,
                            base.greenF() * keep + overlay.greenF() * amount,
                            base.blueF() * keep + overlay.blueF() * amount);
}

QString colorText(const QColor& color)
{
    return VmtTheme::colorName(color);
}

QString labelCss(const QColor& color, int pixelSize, int weight)
{
    return QStringLiteral("QLabel { color: %1; background-color: transparent; font-size: %2px; font-weight: %3; }")
        .arg(colorText(color)).arg(pixelSize).arg(weight);
}

QLabel* makeLabel(const QString& text, const QColor& color, int pixelSize, int weight,
                  bool wordWrap, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setWordWrap(wordWrap);
    label->setTextFormat(Qt::PlainText);
    label->setStyleSheet(labelCss(color, pixelSize, weight));
    return label;
}

QLabel* makeBadge(const QString& iconName, const QColor& background, const QColor& foreground,
                  int size, QWidget* parent)
{
    auto* badge = new QLabel(parent);
    badge->setObjectName("iconBadge");
    badge->setFixedSize(size, size);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(VmtIcons::themedPixmap(iconName, foreground, qMax(16, size * 5 / 10)));
    badge->setStyleSheet(QStringLiteral("QLabel#iconBadge { background-color: %1; border: none; border-radius: %2px; }")
                             .arg(colorText(background)).arg(size / 2));
    badge->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    return badge;
}

QString focusedPrimaryCss()
{
    return VmtTheme::primaryButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 8px 22px; }"
                         "QPushButton:disabled { background-color: %2; color: %3; }")
              .arg(colorText(VmtTheme::onPrimary()),
                   colorText(mixed(VmtTheme::surface(), VmtTheme::onSurface(), 0.12)),
                   colorText(mixed(VmtTheme::onSurface(), VmtTheme::surface(), 0.38)));
}

QString focusedOutlinedCss()
{
    return VmtTheme::outlinedButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 7px 21px; }")
              .arg(colorText(VmtTheme::primary()));
}

QString accentIconButtonCss()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; color: %2; border: 2px solid transparent; border-radius: 24px; padding: 10px; }"
               "QToolButton:hover { background-color: %3; }"
               "QToolButton:pressed { background-color: %4; }"
               "QToolButton:focus { border-color: %5; }"
               "QToolButton:disabled { background-color: %6; }")
        .arg(colorText(VmtTheme::primaryContainer()), colorText(VmtTheme::onPrimaryContainer()),
             colorText(mixed(VmtTheme::primaryContainer(), VmtTheme::onPrimaryContainer(), 0.08)),
             colorText(mixed(VmtTheme::primaryContainer(), VmtTheme::onPrimaryContainer(), 0.14)),
             colorText(VmtTheme::primary()),
             colorText(mixed(VmtTheme::surface(), VmtTheme::onSurface(), 0.12)));
}

QString symbolChipCss(bool blank)
{
    const QColor background = blank ? VmtTheme::secondaryContainer() : VmtTheme::surfaceContainerHigh();
    const QColor foreground = blank ? VmtTheme::onSecondaryContainer() : VmtTheme::onSurface();
    const QColor border = blank ? VmtTheme::secondaryContainer() : VmtTheme::outlineVariant();
    return QStringLiteral("QLabel { background-color: %1; color: %2; border: 1px solid %3; border-radius: 8px;"
                          " font-family: \"%4\"; font-size: 14px; font-weight: 500; }")
        .arg(colorText(background), colorText(foreground), colorText(border), VmtTheme::monoFontFamily());
}

QString moreChipCss()
{
    return QStringLiteral("QLabel { background-color: %1; color: %2; border: 1px solid %3; border-radius: 8px;"
                          " font-size: 12px; font-weight: 500; }")
        .arg(colorText(VmtTheme::surfaceContainer()), colorText(VmtTheme::onSurfaceVariant()),
             colorText(VmtTheme::outlineVariant()));
}

} // namespace

/**
 * A lightweight wrapping container for chips. Unlike a QLayout it recomputes
 * its own height whenever its width changes, which keeps wrapped chips fully
 * visible inside the scroll area without relying on heightForWidth propagation.
 */
class ProjectChipFlow : public QWidget
{
public:
    explicit ProjectChipFlow(QWidget* parent = nullptr) : QWidget(parent)
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(0);
    }

    void setChips(const QList<QWidget*>& chips)
    {
        for (QWidget* old : m_chips) {
            if (!old)
                continue;
            old->hide();
            old->setParent(nullptr);
            old->deleteLater();
        }
        m_chips = chips;
        for (QWidget* chip : m_chips) {
            if (!chip)
                continue;
            chip->setParent(this);
            chip->ensurePolished();
            chip->show();
        }
        relayout();
        updateGeometry();
    }

    void relayout()
    {
        if (m_relayouting)
            return;
        m_relayouting = true;
        const int gap = 8;
        const int available = qMax(1, width());
        int x = 0;
        int y = 0;
        int rowHeight = 0;
        bool empty = true;
        for (QWidget* chip : m_chips) {
            if (!chip)
                continue;
            empty = false;
            chip->ensurePolished();
            QSize hint = chip->sizeHint();
            hint.setWidth(qMax(hint.width(), chip->minimumWidth()));
            hint.setHeight(qMax(hint.height(), chip->minimumHeight()));
            if (x > 0 && x + hint.width() > available) {
                x = 0;
                y += rowHeight + gap;
                rowHeight = 0;
            }
            chip->setGeometry(x, y, hint.width(), hint.height());
            x += hint.width() + gap;
            rowHeight = qMax(rowHeight, hint.height());
        }
        const int total = empty ? 0 : y + rowHeight;
        if (total != m_height) {
            m_height = total;
            setFixedHeight(total);
        }
        m_relayouting = false;
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QWidget::resizeEvent(event);
        relayout();
    }

    void showEvent(QShowEvent* event) override
    {
        QWidget::showEvent(event);
        relayout();
    }

    void changeEvent(QEvent* event) override
    {
        QWidget::changeEvent(event);
        if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
            relayout();
    }

private:
    QList<QWidget*> m_chips;
    int m_height = 0;
    bool m_relayouting = false;
};

FormNewProject::FormNewProject(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormNewProject)
{
    qDebug() << "Form New project construcor";
    ui->setupUi(this);
    rebuildUi();
}

void FormNewProject::rebuildUi()
{
    const bool firstBuild = (_nameEdit == nullptr);
    const QString keptName = firstBuild ? VMTProject::GetInstance().GetName() : _nameEdit->text();
    const QString keptLocation = firstBuild ? VMTProject::GetInstance().GetLocation() : _locationEdit->text();
    const QString keptAlphabet = firstBuild ? VMTProject::GetInstance().GetAlphabit()->ToString()
                                            : _alphabetEdit->toPlainText();

    _rebuilding = true;
    if (QLayout *oldLayout = layout()) {
        QWidget holder;
        holder.setLayout(oldLayout);
    }
    const QList<QWidget*> children = findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children)
        delete child;
    _uiBuilt = false;
    _windowClass = WindowClass::Compact;
    _presets.clear();
    _nameEdit = nullptr;
    _locationEdit = nullptr;
    _alphabetEdit = nullptr;

    buildUi();

    if (VMTProject::GetInstance().GetExercise()) {
        _alphabetEdit->setEnabled(false);
        _nameEdit->setEnabled(false);
        for (const auto& preset : _presets)
            preset.first->setEnabled(false);
    }

    connect(_nameEdit, &QLineEdit::textChanged, this, [this](const QString&) { Check(); });
    connect(_locationEdit, &QLineEdit::textChanged, this, [this](const QString&) { Check(); });
    connect(_saveJsonButton, &QPushButton::clicked, this, &FormNewProject::on_save_json_clicked);

    // Widgets are built in code, so the on_<object>_<signal> slots are wired
    // once the complete tree exists.
    QMetaObject::connectSlotsByName(this);

    _locationEdit->setText(keptLocation);
    _nameEdit->setText(keptName);
    _alphabetEdit->setText(keptAlphabet);

    VmtTheme::applyThemedWidgets(this);
    applyWidgetStyling();
    Check();
    applyResponsiveLayout();
    _rebuilding = false;
}

void FormNewProject::scheduleUiRebuild()
{
    if (_rebuildPending)
        return;
    _rebuildPending = true;
    QTimer::singleShot(0, this, [this]() {
        _rebuildPending = false;
        if (_uiBuilt)
            rebuildUi();
    });
}

void FormNewProject::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (!_uiBuilt || _rebuilding)
        return;
    switch (event->type()) {
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::StyleChange:
    case QEvent::ThemeChange:
        // Theme colors are resolved into style sheets at build time; rebuild
        // this screen with fresh tokens when light/dark mode changes.
        scheduleUiRebuild();
        break;
    default:
        break;
    }
}

void FormNewProject::buildUi()
{
    setMinimumWidth(360);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("newProjectScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("QScrollArea { background-color: transparent; border: none; }"));
    root->addWidget(scroll, 1);

    auto* host = new QWidget(scroll);
    host->setObjectName("newProjectContent");
    host->setStyleSheet(QStringLiteral("#newProjectContent { background-color: %1; } QLabel { background-color: transparent; }")
                            .arg(colorText(VmtTheme::background())));
    scroll->setWidget(host);

    auto* centering = new QHBoxLayout(host);
    centering->setContentsMargins(0, 0, 0, 0);
    centering->setSpacing(0);
    _contentRoot = new QWidget(host);
    _contentRoot->setObjectName("newProjectContentRoot");
    _contentRoot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    centering->addStretch(1);
    centering->addWidget(_contentRoot, 100);
    centering->addStretch(1);

    _pageLayout = new QVBoxLayout(_contentRoot);
    _pageLayout->setContentsMargins(24, 24, 24, 24);
    _pageLayout->setSpacing(20);

    auto* heading = new QVBoxLayout();
    heading->setContentsMargins(0, 0, 0, 0);
    heading->setSpacing(6);
    _titleLabel = makeLabel(tr("New project"), VmtTheme::onSurface(), 30, 700, true, _contentRoot);
    _subtitleLabel = makeLabel(tr("Name the project, choose where it lives and define the alphabet your machines will read."),
                               VmtTheme::onSurfaceVariant(), 14, 400, true, _contentRoot);
    heading->addWidget(_titleLabel);
    heading->addWidget(_subtitleLabel);
    _pageLayout->addLayout(heading);

    _card = new QFrame(_contentRoot);
    _card->setObjectName("newProjectCard");
    _card->setStyleSheet(VmtTheme::cardStyle() + QStringLiteral(" QLabel { background-color: transparent; }"));
    _card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    _cardLayout = new QVBoxLayout(_card);
    _cardLayout->setContentsMargins(28, 28, 28, 28);
    _cardLayout->setSpacing(8);

    auto addSectionHeader = [this](const QString& title, const QString& icon) {
        auto* row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(12);
        row->addWidget(makeBadge(icon, VmtTheme::secondaryContainer(), VmtTheme::onSecondaryContainer(), 36, _card),
                       0, Qt::AlignVCenter);
        auto* label = new QLabel(title, _card);
        label->setStyleSheet(VmtTheme::sectionTitleStyle());
        row->addWidget(label, 1, Qt::AlignVCenter);
        _cardLayout->addLayout(row);
    };

    auto addFieldLabel = [this](const QString& text) {
        auto* label = new QLabel(text, _card);
        label->setStyleSheet(labelCss(VmtTheme::onSurface(), 13, 500));
        _cardLayout->addWidget(label);
    };

    // ---- Project section -------------------------------------------------------
    addSectionHeader(tr("Project"), QStringLiteral("notes"));
    _cardLayout->addSpacing(8);

    addFieldLabel(tr("Project name"));
    _nameEdit = new QLineEdit(_card);
    _nameEdit->setObjectName("text_project_name");
    _nameEdit->setPlaceholderText(tr("MyProject"));
    _nameEdit->setClearButtonEnabled(true);
    _nameEdit->setMinimumHeight(48);
    _nameEdit->setAccessibleName(tr("Project name"));
    _nameEdit->addAction(VmtIcons::themedIcon(QStringLiteral("notes"), VmtTheme::onSurfaceVariant()),
                         QLineEdit::LeadingPosition);
    _cardLayout->addWidget(_nameEdit);
    _nameFeedback = makeLabel(QString(), VmtTheme::onSurfaceVariant(), 12, 400, true, _card);
    _cardLayout->addWidget(_nameFeedback);

    _cardLayout->addSpacing(10);
    addFieldLabel(tr("Location"));
    auto* locationRow = new QHBoxLayout();
    locationRow->setContentsMargins(0, 0, 0, 0);
    locationRow->setSpacing(10);
    _locationEdit = new QLineEdit(_card);
    _locationEdit->setObjectName("text_project_location");
    _locationEdit->setPlaceholderText(tr("Choose a folder…"));
    _locationEdit->setClearButtonEnabled(true);
    _locationEdit->setMinimumHeight(48);
    _locationEdit->setAccessibleName(tr("Project location"));
    _locationEdit->addAction(VmtIcons::themedIcon(QStringLiteral("folder"), VmtTheme::onSurfaceVariant()),
                             QLineEdit::LeadingPosition);
    locationRow->addWidget(_locationEdit, 1);

    _browseButton = new QToolButton(_card);
    _browseButton->setObjectName("button_project_location");
    _browseButton->setIconSize(QSize(22, 22));
    _browseButton->setFixedSize(48, 48);
    _browseButton->setCursor(Qt::PointingHandCursor);
    _browseButton->setToolTip(tr("Choose the project folder"));
    _browseButton->setAccessibleName(tr("Choose project folder"));
    _browseButton->setStyleSheet(accentIconButtonCss());
    locationRow->addWidget(_browseButton, 0, Qt::AlignVCenter);
    _cardLayout->addLayout(locationRow);
    _locationFeedback = makeLabel(QString(), VmtTheme::onSurfaceVariant(), 12, 400, true, _card);
    _cardLayout->addWidget(_locationFeedback);

    _cardLayout->addSpacing(14);
    auto* divider = new QWidget(_card);
    divider->setObjectName("newProjectDivider");
    divider->setFixedHeight(1);
    divider->setStyleSheet(QStringLiteral("QWidget#newProjectDivider { background-color: %1; border: none; }")
                               .arg(colorText(VmtTheme::outlineVariant())));
    _cardLayout->addWidget(divider);
    _cardLayout->addSpacing(14);

    // ---- Alphabet section ------------------------------------------------------
    addSectionHeader(tr("Alphabet"), QStringLiteral("functions"));
    _cardLayout->addSpacing(2);
    _cardLayout->addWidget(makeLabel(tr("Pick a preset or type your own symbols below. Duplicate symbols are removed automatically."),
                                     VmtTheme::onSurfaceVariant(), 13, 400, true, _card));
    _cardLayout->addSpacing(4);

    _presetFlow = new ProjectChipFlow(_card);
    _presetFlow->setObjectName("alphabetPresets");
    _cardLayout->addWidget(_presetFlow);

    struct PresetDef {
        const char* name;
        QString symbols;
        QString label;
        QString tip;
    };
    const QList<PresetDef> definitions = {
        {"button_z2", QStringLiteral(" 01"), tr("Binary · 01"), tr("Alphabet: space, 0, 1")},
        {"button_z3", QStringLiteral(" 012"), tr("Ternary · 012"), tr("Alphabet: space, 0, 1, 2")},
        {"button_z4", QStringLiteral(" 01234567"), tr("Octal · 0–7"), tr("Alphabet: space, 0–7")},
        {"button_z10", QStringLiteral(" 0123456789"), tr("Decimal · 0–9"), tr("Alphabet: space, 0–9")},
        {"button_z16", QStringLiteral(" 0123456789ABCDEF"), tr("Hex · 0–F"), tr("Alphabet: space, 0–9, A–F")},
        {"button_z80",
         QStringLiteral(" 0123456789-+=_~abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()/\\"),
         tr("Full · 80 symbols"), tr("Alphabet of 80 symbols: digits, Latin letters and punctuation")},
    };
    QList<QWidget*> presetWidgets;
    for (const PresetDef& def : definitions) {
        auto* chip = new QToolButton(_presetFlow);
        chip->setObjectName(QString::fromLatin1(def.name));
        chip->setText(def.label);
        chip->setToolTip(def.tip);
        chip->setToolButtonStyle(Qt::ToolButtonTextOnly);
        chip->setCheckable(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setMinimumHeight(44);
        chip->setAccessibleName(def.label);
        _presets.append(qMakePair(chip, def.symbols));
        presetWidgets.append(chip);
    }
    _presetFlow->setChips(presetWidgets);

    _cardLayout->addSpacing(14);
    auto* previewHeader = new QHBoxLayout();
    previewHeader->setContentsMargins(0, 0, 0, 0);
    previewHeader->setSpacing(8);
    _previewCaption = new QLabel(tr("Preview"), _card);
    _previewCaption->setStyleSheet(labelCss(VmtTheme::onSurface(), 13, 500));
    previewHeader->addWidget(_previewCaption, 0, Qt::AlignVCenter);
    previewHeader->addStretch(1);
    _previewCount = new QLabel(QString(), _card);
    _previewCount->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), 12, 500));
    previewHeader->addWidget(_previewCount, 0, Qt::AlignVCenter);
    _cardLayout->addLayout(previewHeader);

    _previewFlow = new ProjectChipFlow(_card);
    _previewFlow->setObjectName("alphabetPreview");
    _cardLayout->addWidget(_previewFlow);

    _cardLayout->addSpacing(14);
    addFieldLabel(tr("Alphabet symbols"));
    _alphabetEdit = new QTextEdit(_card);
    _alphabetEdit->setObjectName("text_alphabit");
    _alphabetEdit->setAcceptRichText(false);
    _alphabetEdit->setPlaceholderText(tr("For example:  01 (a leading space is the blank symbol)"));
    _alphabetEdit->setTabChangesFocus(true);
    _alphabetEdit->setMinimumHeight(96);
    _alphabetEdit->setMaximumHeight(160);
    _alphabetEdit->setAccessibleName(tr("Alphabet symbols"));
    _cardLayout->addWidget(_alphabetEdit);
    _alphabetFeedback = makeLabel(QString(), VmtTheme::onSurfaceVariant(), 12, 400, true, _card);
    _cardLayout->addWidget(_alphabetFeedback);

    // ---- Actions ---------------------------------------------------------------
    _createButton = new QPushButton(this);
    _createButton->setObjectName("button_create");
    _createButton->setText(tr("Create project"));
    _createButton->setIconSize(QSize(20, 20));
    _createButton->setMinimumHeight(48);
    _createButton->setCursor(Qt::PointingHandCursor);
    _createButton->setToolTip(tr("Continue to machine setup"));
    _createButton->setStyleSheet(focusedPrimaryCss());
    _createButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    _saveJsonButton = new QPushButton(this);
    _saveJsonButton->setObjectName("save_json_button");
    _saveJsonButton->setText(tr("Save as JSON…"));
    _saveJsonButton->setIconSize(QSize(20, 20));
    _saveJsonButton->setMinimumHeight(48);
    _saveJsonButton->setCursor(Qt::PointingHandCursor);
    _saveJsonButton->setToolTip(tr("Save the project as a .vmt.json file"));
    _saveJsonButton->setStyleSheet(focusedOutlinedCss());
    _saveJsonButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    _cardLayout->addSpacing(16);
    _cardActions = new QWidget(_card);
    _cardActions->setObjectName("newProjectCardActions");
    _cardActionsLayout = new QHBoxLayout(_cardActions);
    _cardActionsLayout->setContentsMargins(0, 0, 0, 0);
    _cardActionsLayout->setSpacing(12);
    _cardLayout->addWidget(_cardActions);

    _pageLayout->addWidget(_card);
    _pageLayout->addStretch(1);

    _stickyBar = new QFrame(this);
    _stickyBar->setObjectName("newProjectSticky");
    _stickyBar->setStyleSheet(QStringLiteral("QFrame#newProjectSticky { background-color: %1; border: none; border-top: 1px solid %2; }")
                                  .arg(colorText(VmtTheme::surfaceContainerLow()), colorText(VmtTheme::outlineVariant())));
    _stickyLayout = new QVBoxLayout(_stickyBar);
    _stickyLayout->setContentsMargins(16, 12, 16, 12);
    _stickyLayout->setSpacing(10);
    root->addWidget(_stickyBar);

    _uiBuilt = true;
}

void FormNewProject::applyWidgetStyling()
{
    // Icons are assigned after VmtTheme::applyThemedWidgets so the glyph colors
    // match the surface each button sits on.
    if (_createButton)
        _createButton->setIcon(VmtIcons::themedIcon(QStringLiteral("check"), VmtTheme::onPrimary()));
    if (_saveJsonButton)
        _saveJsonButton->setIcon(VmtIcons::themedIcon(QStringLiteral("save"), VmtTheme::primary()));
    if (_browseButton)
        VmtIcons::setButtonIcon(_browseButton, QStringLiteral("folder_open"), VmtTheme::onPrimaryContainer());

    if (_alphabetEdit) {
        QFont mono(VmtTheme::monoFontFamily());
        mono.setStyleHint(QFont::Monospace);
        mono.setPixelSize(15);
        _alphabetEdit->setFont(mono);
    }
}

FormNewProject::WindowClass FormNewProject::windowClassForWidth(int width) const
{
    if (width < 600)
        return WindowClass::Compact;
    if (width < 840)
        return WindowClass::Medium;
    return WindowClass::Expanded;
}

void FormNewProject::applyResponsiveLayout()
{
    if (!_uiBuilt)
        return;

    const WindowClass wc = windowClassForWidth(width());
    const bool compact = wc == WindowClass::Compact;
    const int margin = compact ? 16 : (wc == WindowClass::Medium ? 28 : 36);
    const int cardPadding = compact ? 20 : 28;

    _pageLayout->setContentsMargins(margin, margin, margin, margin);
    _pageLayout->setSpacing(compact ? 16 : 20);
    _cardLayout->setContentsMargins(cardPadding, cardPadding, cardPadding, cardPadding);
    _contentRoot->setMaximumWidth(760);
    _titleLabel->setStyleSheet(labelCss(VmtTheme::onSurface(), compact ? 26 : (wc == WindowClass::Medium ? 30 : 34), 700));
    _subtitleLabel->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), compact ? 13 : 14, 400));

    // Single set of action buttons: inside the card on Medium/Expanded,
    // pinned to the bottom bar on Compact.
    _stickyLayout->removeWidget(_createButton);
    _stickyLayout->removeWidget(_saveJsonButton);
    _cardActionsLayout->removeWidget(_saveJsonButton);
    _cardActionsLayout->removeWidget(_createButton);

    if (compact) {
        _cardActions->setVisible(false);
        _stickyBar->setVisible(true);
        _stickyLayout->addWidget(_createButton);
        _stickyLayout->addWidget(_saveJsonButton);
    } else {
        _stickyBar->setVisible(false);
        _cardActions->setVisible(true);
        _cardActionsLayout->addWidget(_saveJsonButton, 1);
        _cardActionsLayout->addWidget(_createButton, 2);
    }
    _createButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _saveJsonButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    // Reparenting through a layout can leave a widget hidden; make sure both
    // actions are visible in whichever container now owns them.
    _createButton->show();
    _saveJsonButton->show();

    _windowClass = wc;

    if (_presetFlow)
        _presetFlow->relayout();
    if (_previewFlow)
        _previewFlow->relayout();
}

void FormNewProject::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (_uiBuilt && windowClassForWidth(event->size().width()) != _windowClass)
        applyResponsiveLayout();
}

void FormNewProject::setFeedback(QLabel *label, const QString &text, bool error)
{
    if (!label)
        return;
    label->setText(text);
    if (error) {
        label->setStyleSheet(QStringLiteral("QLabel { color: %1; background-color: transparent; font-size: 12px; font-weight: 500; }")
                                 .arg(colorText(VmtTheme::error())));
    } else {
        label->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), 12, 400));
    }
}

void FormNewProject::updatePreview()
{
    if (!_previewFlow || !_alphabetEdit)
        return;

    const QString alphabet = _alphabetEdit->toPlainText();
    const int total = alphabet.size();
    const int limit = 40;

    QFont monoFont(VmtTheme::monoFontFamily());
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPixelSize(14);
    QFontMetrics monoMetrics(monoFont);
    QFont uiFont(VmtTheme::fontFamily());
    uiFont.setPixelSize(12);
    QFontMetrics uiMetrics(uiFont);

    QList<QWidget*> chips;
    int shown = 0;
    for (int i = 0; i < total && shown < limit; ++i) {
        const QChar c = alphabet.at(i);
        QString symbol;
        QString tooltip;
        bool blank = false;
        if (c == QLatin1Char(' ')) {
            symbol = QStringLiteral("␣");
            tooltip = tr("Space (blank symbol)");
            blank = true;
        } else if (c == QLatin1Char('\n')) {
            symbol = QStringLiteral("↵");
            tooltip = tr("Line break");
            blank = true;
        } else if (c == QLatin1Char('\t')) {
            symbol = QStringLiteral("⇥");
            tooltip = tr("Tab");
            blank = true;
        } else if (c.isSpace()) {
            symbol = QStringLiteral("␣");
            tooltip = tr("Whitespace");
            blank = true;
        } else {
            symbol = QString(c);
            tooltip = tr("Symbol “%1”").arg(c);
        }

        auto* chip = new QLabel(symbol);
        chip->setObjectName("alphabetPreviewChip");
        chip->setAlignment(Qt::AlignCenter);
        chip->setFixedSize(qMax(34, monoMetrics.horizontalAdvance(symbol) + 22), qMax(32, monoMetrics.height() + 12));
        chip->setStyleSheet(symbolChipCss(blank));
        chip->setToolTip(tooltip);
        chip->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        chips.append(chip);
        ++shown;
    }

    if (total > shown) {
        const QString text = tr("+%1 more").arg(total - shown);
        auto* more = new QLabel(text);
        more->setObjectName("alphabetPreviewOverflow");
        more->setAlignment(Qt::AlignCenter);
        more->setFixedSize(uiMetrics.horizontalAdvance(text) + 24, 32);
        more->setStyleSheet(moreChipCss());
        chips.append(more);
    }

    if (total == 0) {
        auto* hint = new QLabel(tr("Symbols you enter will appear here."));
        hint->setObjectName("alphabetPreviewHint");
        hint->setStyleSheet(labelCss(VmtTheme::onSurfaceVariant(), 13, 400));
        chips.append(hint);
    }

    _previewFlow->setChips(chips);
    _previewCount->setText(total == 1 ? tr("1 symbol") : tr("%1 symbols").arg(total));
}

void FormNewProject::Check()
{
    if (!_uiBuilt)
        return;

    const QString alphabet = _alphabetEdit->toPlainText();
    const QString name = _nameEdit->text().trimmed();
    const QString location = _locationEdit->text().trimmed();
    const bool nameOk = !name.isEmpty();
    const bool locationOk = !location.isEmpty();
    const bool alphabetOk = alphabet.size() >= 2;

    if (nameOk)
        setFeedback(_nameFeedback, tr("Shown in the window title and when the project is saved."), false);
    else
        setFeedback(_nameFeedback, tr("Enter a project name."), true);

    if (locationOk)
        setFeedback(_locationFeedback, tr("The folder where the project files will be stored."), false);
    else
        setFeedback(_locationFeedback, tr("Choose a folder for the project."), true);

    if (alphabetOk)
        setFeedback(_alphabetFeedback, tr("%1 symbols in the alphabet. Duplicates are removed automatically.").arg(alphabet.size()), false);
    else
        setFeedback(_alphabetFeedback, tr("Enter at least two symbols, for example 0 and 1."), true);

    // Inline validation replaces hiding the Create button: the button stays in
    // place and is enabled only when the form is valid.
    _createButton->setEnabled(nameOk && locationOk && alphabetOk);

    for (const auto& preset : _presets)
        preset.first->setChecked(alphabet == preset.second);

    updatePreview();
}

void FormNewProject::on_save_json_clicked()
{
    Save();
    QString path = VMTProject::GetInstance().GetLocation();
    path += QLatin1Char('/');
    path += VMTProject::GetInstance().GetName();
    if (!path.endsWith(QLatin1String(".json"), Qt::CaseInsensitive)) {
        path += QLatin1String(".vmt.json");
    }
    path = QFileDialog::getSaveFileName(
        this,
        tr("Save JSON project"),
        path,
        tr("JSON projects (*.vmt.json *.json)"));
    if (path.isEmpty()) return;
    VMTJsonSerializer json(path);
    if (json.serialize(&VMTProject::GetInstance())) {
        Configuration::GetInstance().AddRecentProject(path);
        Configuration::GetInstance().Save();
    }
}

void FormNewProject::Save(){
    VMTProject::GetInstance().GetName() = _nameEdit->text();
    VMTProject::GetInstance().GetLocation() = _locationEdit->text();
    VMTProject::GetInstance().GetAlphabit()->ReplaceString(_alphabetEdit->toPlainText());
    for(auto m: VMTProject::GetInstance().GetMachines()) m->ChangeAlphabit(VMTProject::GetInstance().GetAlphabit());
}

void FormNewProject::BeforeChange(std::shared_ptr<UIStateData> state_data){


    UIStateNewProjectData *data = dynamic_cast<UIStateNewProjectData*>(state_data.get());
    if(data){
        state_data->SetName(_nameEdit->text());

        Save();
    }


}

void FormNewProject::AfterUndo(std::shared_ptr<UIStateData> state_data) {
    UIStateNewProjectData *data = dynamic_cast<UIStateNewProjectData*>(state_data.get());
    if(data){
        _nameEdit->setText(VMTProject::GetInstance().GetName());//data->name);
        _locationEdit->setText(VMTProject::GetInstance().GetLocation());//data->location);
        _alphabetEdit->setText(VMTProject::GetInstance().GetAlphabit()->ToString());//data->alphabit);
        Check();
    }
}

FormNewProject::~FormNewProject(){
    delete ui;
}

void FormNewProject::on_button_z2_clicked()
{
    _alphabetEdit->setText(" 01");
}

void FormNewProject::on_button_z3_clicked()
{
    _alphabetEdit->setText(" 012");
}

void FormNewProject::on_button_z4_clicked()
{
    _alphabetEdit->setText(" 01234567");
}

void FormNewProject::on_button_z10_clicked()
{
    _alphabetEdit->setText(" 0123456789");
}

void FormNewProject::on_button_z16_clicked()
{
    _alphabetEdit->setText(" 0123456789ABCDEF");
}

void FormNewProject::on_button_z80_clicked()
{
    _alphabetEdit->setText(" 0123456789-+=_~abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()/\\");
}

void FormNewProject::on_button_project_location_clicked()
{
    QFileDialog dlg;
    dlg.setWindowTitle("Project place");
    dlg.setAcceptMode(QFileDialog::AcceptOpen);
    //dlg.setLabelText(QFileDialog::LookIn,"OPEN");
    dlg.setFileMode(QFileDialog::Directory);
    dlg.setViewMode(QFileDialog::List);
    dlg.resize(QApplication::primaryScreen()->availableSize());
    if(dlg.exec()==QDialog::Accepted)
    {
        //QString file = QFileDialog::getSaveFileName(this,"Export to PNG",VMTProject::GetInstance().GetLocation(),QString("png"));
        QStringList fileName=dlg.selectedFiles();

        //QString file =  QFileDialog::getExistingDirectory();
        if(fileName.length()>0){
            QString file = fileName[0];
            if(file.size()>0)
                _locationEdit->setText(file);
        }
    }

}



void FormNewProject::on_text_alphabit_textChanged()
{
    QString alphabit = _alphabetEdit->toPlainText();
    std::set<QChar> alphabit_set;
    bool changed = false;
    for(QChar a: alphabit) alphabit_set.insert(a);
    for(int i = 0; i < static_cast<int>(alphabit.size());){
        if(alphabit_set.find(alphabit[i])!=alphabit_set.end()){
            alphabit_set.erase(alphabit[i]);
            i++;
        } else {
            alphabit.remove(i,1);
            changed = true;
        }
    }

    if(changed) _alphabetEdit->setText(alphabit);
    Check();

}

void FormNewProject::on_button_create_clicked()
{
    this->_controller->ChangeState(std::shared_ptr<UIStateNewMachineData>(new UIStateNewMachineData()));
}
