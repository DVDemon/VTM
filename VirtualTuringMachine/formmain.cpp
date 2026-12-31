#include "formmain.h"
#include "ui_formmain.h"
#include <QDebug>
#include <QEvent>
#include <QFileDialog>
#include <QTimer>
#include "configuration.h"
#include "vmtproject.h"
#include <QApplication>
#include <QScreen>
#include "vmttheme.h"
#include "vmticons.h"
#include "VMTJsonSerializer.h"
#include "uistateexercises.h"
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include "uistatenewproject.h"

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

/** Transparent hero artwork stretched to the full width of its card. */
class HeroArtwork final : public QWidget
{
public:
    explicit HeroArtwork(const QPixmap& artwork, QWidget* parent)
        : QWidget(parent), _artwork(artwork)
    {
        setObjectName(QStringLiteral("homeHeroIllustration"));
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAutoFillBackground(false);
        setStyleSheet(QStringLiteral("background: transparent; border: none;"));
        QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
        setMinimumHeight(96);
    }

    QSize sizeHint() const override { return QSize(560, 220); }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int widthValue) const override
    {
        if (_artwork.isNull() || _artwork.width() <= 0)
            return 0;
        return qMax(48, qRound(widthValue * qreal(_artwork.height()) / _artwork.width()));
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (_artwork.isNull())
            return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const QSizeF scaled = QSizeF(_artwork.size()).scaled(size(), Qt::KeepAspectRatio);
        const QRectF target((width() - scaled.width()) / 2.0,
                            (height() - scaled.height()) / 2.0,
                            scaled.width(), scaled.height());
        painter.drawPixmap(target, _artwork, QRectF(_artwork.rect()));
    }

private:
    QPixmap _artwork;
};

QString focusedPrimaryCss()
{
    return VmtTheme::primaryButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 8px 22px; }"
                         "QPushButton:disabled { background-color: %2; color: %3; }")
              .arg(colorText(VmtTheme::onPrimary()),
                   colorText(mixed(VmtTheme::surface(), VmtTheme::onSurface(), 0.12)),
                   colorText(mixed(VmtTheme::onSurface(), VmtTheme::surface(), 0.38)));
}

QString focusedTonalCss()
{
    return VmtTheme::tonalButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 8px 22px; }")
              .arg(colorText(VmtTheme::primary()));
}

QString focusedOutlinedCss()
{
    return VmtTheme::outlinedButtonStyle()
        + QStringLiteral("QPushButton:focus { border: 2px solid %1; padding: 7px 21px; }")
              .arg(colorText(VmtTheme::primary()));
}

QString heroCardCss()
{
    return QStringLiteral("QFrame#homeHeroCard { background-color: %1; color: %2; border: none; border-radius: %3px; }")
        .arg(colorText(VmtTheme::primaryContainer()), colorText(VmtTheme::onPrimaryContainer()))
        .arg(VmtTheme::radiusExtraLarge());
}

QString logoButtonCss()
{
    return QStringLiteral(
               "QToolButton { background-color: %1; border: 2px solid transparent; border-radius: 28px; padding: 8px; }"
               "QToolButton:hover { background-color: %2; }"
               "QToolButton:pressed { background-color: %3; }"
               "QToolButton:focus { border-color: %4; }")
        .arg(colorText(VmtTheme::primaryContainer()),
             colorText(mixed(VmtTheme::primaryContainer(), VmtTheme::onPrimaryContainer(), 0.08)),
             colorText(mixed(VmtTheme::primaryContainer(), VmtTheme::onPrimaryContainer(), 0.14)),
             colorText(VmtTheme::primary()));
}

/** Single-line text that elides in the middle when the card gets narrow. */
class ElidedLabel : public QLabel
{
public:
    ElidedLabel(const QString& text, const QColor& color, int pixelSize, int weight, QWidget* parent)
        : QLabel(text, parent), m_color(color)
    {
        QFont f(VmtTheme::fontFamily());
        f.setPixelSize(pixelSize);
        f.setWeight(weight >= 700 ? QFont::Bold
                    : weight >= 600 ? QFont::DemiBold
                    : weight >= 500 ? QFont::Medium : QFont::Normal);
        setFont(f);
        setTextFormat(Qt::PlainText);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        setMinimumWidth(0);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    QSize sizeHint() const override { return QSize(0, fontMetrics().height() + 2); }
    QSize minimumSizeHint() const override { return QSize(0, fontMetrics().height() + 2); }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setFont(font());
        painter.setPen(m_color);
        const QString shown = fontMetrics().elidedText(text(), Qt::ElideMiddle, qMax(0, width()));
        painter.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter, shown);
    }

private:
    QColor m_color;
};

} // namespace

FormMain::FormMain(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormMain)
{
    ui->setupUi(this);
    rebuildUi();
    VMTProject::GetInstance().GetMachines().clear();
}

void FormMain::rebuildUi()
{
    _rebuilding = true;
    if (QLayout *oldLayout = layout()) {
        // Detach and dispose of the previous layout before its widgets go away.
        QWidget holder;
        holder.setLayout(oldLayout);
    }
    const QList<QWidget*> children = findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (QWidget *child : children)
        delete child;
    _uiBuilt = false;
    _windowClass = WindowClass::Compact;

    buildUi();

    // The widgets are created programmatically, so wire the on_<object>_<signal>
    // slots only now that they all exist.
    QMetaObject::connectSlotsByName(this);
    applyResponsiveLayout();
    VmtTheme::applyThemedWidgets(this);
    applyButtonIcons();
    reloadRecentProjects();
    _rebuilding = false;
}

void FormMain::reloadRecentProjects()
{
    if (!_recentList)
        return;
    _recentList->clear();
    const auto &recent = Configuration::GetInstance().GetRecentProjects();
    for (const QString &name : recent)
        addItem(_recentList, QStringLiteral("folder_open"), name, 1);
    updateRecentEmptyState();
}

void FormMain::updateRecentEmptyState()
{
    if (!_recentList || !_recentCount)
        return;
    const int count = _recentList->count();
    const bool hasRecent = count > 0;
    _recentCount->setText(QString::number(count));
    if (_recentSubtitle)
        _recentSubtitle->setVisible(hasRecent);
    _recentList->setVisible(hasRecent);
    if (_emptyState)
        _emptyState->setVisible(!hasRecent);
}

void FormMain::scheduleUiRebuild()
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

void FormMain::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (!_uiBuilt || _rebuilding)
        return;
    switch (event->type()) {
    case QEvent::PaletteChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::StyleChange:
    case QEvent::ThemeChange:
        // VmtTheme colors are resolved once into widget style sheets, so a
        // runtime light/dark switch rebuilds this small screen with fresh tokens.
        scheduleUiRebuild();
        break;
    default:
        break;
    }
}

void FormMain::buildUi()
{
    setMinimumWidth(360);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("scrollArea");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumWidth(0);
    scroll->setStyleSheet(QStringLiteral("QScrollArea { background-color: transparent; border: none; }"));
    root->addWidget(scroll, 1);

    auto* host = new QWidget(scroll);
    host->setObjectName("homeContent");
    host->setStyleSheet(QStringLiteral("#homeContent { background-color: %1; } QLabel { background-color: transparent; }")
                            .arg(colorText(VmtTheme::background())));
    scroll->setWidget(host);

    auto* centering = new QHBoxLayout(host);
    centering->setContentsMargins(0, 0, 0, 0);
    centering->setSpacing(0);
    _contentRoot = new QWidget(host);
    _contentRoot->setObjectName("homeContentRoot");
    _contentRoot->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    centering->addStretch(1);
    centering->addWidget(_contentRoot, 100);
    centering->addStretch(1);

    _rootLayout = new QVBoxLayout(_contentRoot);
    _rootLayout->setContentsMargins(0, 0, 0, 0);
    _rootLayout->setSpacing(20);

    _bodyGrid = new QGridLayout();
    _bodyGrid->setContentsMargins(0, 0, 0, 0);
    _bodyGrid->setHorizontalSpacing(28);
    _bodyGrid->setVerticalSpacing(24);
    _rootLayout->addLayout(_bodyGrid);

    // ---- Hero / actions column -------------------------------------------------
    _heroColumn = new QWidget(_contentRoot);
    _heroColumn->setObjectName("homeHeroColumn");
    _heroColumn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto* heroColumnLayout = new QVBoxLayout(_heroColumn);
    heroColumnLayout->setContentsMargins(0, 0, 0, 0);
    heroColumnLayout->setSpacing(20);

    auto* brandRow = new QHBoxLayout();
    brandRow->setContentsMargins(0, 0, 0, 0);
    brandRow->setSpacing(14);

    _logoButton = new QToolButton(_heroColumn);
    _logoButton->setObjectName("toolButton_2");
    _logoButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    _logoButton->setIconSize(QSize(28, 28));
    _logoButton->setFixedSize(56, 56);
    _logoButton->setCursor(Qt::PointingHandCursor);
    _logoButton->setFocusPolicy(Qt::StrongFocus);
    _logoButton->setToolTip(tr("Moscow Aviation Institute — open the website"));
    _logoButton->setAccessibleName(tr("Moscow Aviation Institute"));
    _logoButton->setStyleSheet(logoButtonCss());
    brandRow->addWidget(_logoButton, 0, Qt::AlignVCenter);

    auto* brandText = new QVBoxLayout();
    brandText->setContentsMargins(0, 0, 0, 0);
    brandText->setSpacing(1);
    brandText->addWidget(makeLabel(tr("Turing Machine Studio"), VmtTheme::onSurface(), 17, 600, false, _heroColumn));
    brandText->addWidget(makeLabel(tr("Moscow Aviation Institute"), VmtTheme::onSurfaceVariant(), 12, 400, false, _heroColumn));
    brandRow->addLayout(brandText, 1);
    heroColumnLayout->addLayout(brandRow);

    _heroCard = new QFrame(_heroColumn);
    _heroCard->setObjectName("homeHeroCard");
    _heroCard->setStyleSheet(heroCardCss());
    _heroLayout = new QVBoxLayout(_heroCard);
    _heroLayout->setContentsMargins(28, 28, 28, 28);
    _heroLayout->setSpacing(12);

    _heroEyebrow = makeLabel(tr("VIRTUAL TURING MACHINE"), VmtTheme::onPrimaryContainer(),
                             VmtTheme::fontPixels(VmtTheme::TypeStyle::LabelSmall), 600, true, _heroCard);
    _heroLayout->addWidget(_heroEyebrow);

    _heroTitle = makeLabel(tr("Design, run and trace Turing machines."), VmtTheme::onPrimaryContainer(), 32, 700, true, _heroCard);
    _heroLayout->addWidget(_heroTitle);

    _heroSubtitle = makeLabel(tr("Compose multi-tape machines from simple building blocks, watch every state on the canvas and inspect each tape cell as your machine runs."),
                              mixed(VmtTheme::onPrimaryContainer(), VmtTheme::primaryContainer(), 0.16), 14, 400, true, _heroCard);
    _heroLayout->addWidget(_heroSubtitle);

    // Generated with the sd-studio MCP tool generate_schematic_qwen and
    // post-processed to a transparent PNG. The dark variant is selected at
    // rebuild time, so a runtime theme switch swaps it.
    QPixmap heroArtwork(VmtTheme::isDarkMode()
                            ? QStringLiteral(":/illustrations/hero_turing_qwen_dark.png")
                            : QStringLiteral(":/illustrations/hero_turing_qwen.png"));
    if (!heroArtwork.isNull()) {
        auto* heroIllustration = new HeroArtwork(heroArtwork, _heroCard);
        _heroLayout->addWidget(heroIllustration);
    }
    heroColumnLayout->addWidget(_heroCard);

    auto* actions = new QWidget(_heroColumn);
    actions->setObjectName("homeActions");
    auto* actionsLayout = new QVBoxLayout(actions);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->setSpacing(12);

    _newButton = new QPushButton(_heroColumn);
    _newButton->setObjectName("button_new");
    _newButton->setText(tr("New project"));
    _newButton->setIconSize(QSize(20, 20));
    _newButton->setMinimumHeight(52);
    _newButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _newButton->setCursor(Qt::PointingHandCursor);
    _newButton->setToolTip(tr("Create a new Turing machine project"));
    _newButton->setStyleSheet(focusedPrimaryCss());
    actionsLayout->addWidget(_newButton);

    _openButton = new QPushButton(_heroColumn);
    _openButton->setObjectName("button_open");
    _openButton->setText(tr("Open project"));
    _openButton->setIconSize(QSize(20, 20));
    _openButton->setMinimumHeight(52);
    _openButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _openButton->setCursor(Qt::PointingHandCursor);
    _openButton->setToolTip(tr("Open an existing project file"));
    _openButton->setStyleSheet(focusedTonalCss());
    actionsLayout->addWidget(_openButton);

    _exerciseButton = new QPushButton(_heroColumn);
    _exerciseButton->setObjectName("toolButton");
    _exerciseButton->setText(tr("Exercises"));
    _exerciseButton->setIconSize(QSize(20, 20));
    _exerciseButton->setMinimumHeight(52);
    _exerciseButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    _exerciseButton->setCursor(Qt::PointingHandCursor);
    _exerciseButton->setToolTip(tr("Open the exercise mode"));
    _exerciseButton->setStyleSheet(focusedOutlinedCss());
    actionsLayout->addWidget(_exerciseButton);

    heroColumnLayout->addWidget(actions);
    heroColumnLayout->addStretch(1);

    // ---- Recent projects card --------------------------------------------------
    _recentCard = new QFrame(_contentRoot);
    _recentCard->setObjectName("homeRecentCard");
    _recentCard->setStyleSheet(VmtTheme::cardStyle() + QStringLiteral(" QLabel { background-color: transparent; }"));
    _recentCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    _recentLayout = new QVBoxLayout(_recentCard);
    _recentLayout->setContentsMargins(24, 24, 24, 24);
    _recentLayout->setSpacing(8);

    auto* recentHeader = new QHBoxLayout();
    recentHeader->setContentsMargins(0, 0, 0, 0);
    recentHeader->setSpacing(12);
    recentHeader->addWidget(makeBadge(QStringLiteral("folder_open"), VmtTheme::primaryContainer(),
                                      VmtTheme::onPrimaryContainer(), 40, _recentCard), 0, Qt::AlignVCenter);
    _recentTitle = new QLabel(tr("Recent projects"), _recentCard);
    _recentTitle->setObjectName("label");
    _recentTitle->setStyleSheet(VmtTheme::sectionTitleStyle());
    recentHeader->addWidget(_recentTitle, 1, Qt::AlignVCenter);

    _recentCount = new QLabel(QStringLiteral("0"), _recentCard);
    _recentCount->setObjectName("recentCountBadge");
    _recentCount->setAlignment(Qt::AlignCenter);
    _recentCount->setMinimumWidth(30);
    _recentCount->setStyleSheet(QStringLiteral("QLabel#recentCountBadge { background-color: %1; color: %2; border-radius: 13px; padding: 3px 10px; font-size: 12px; font-weight: 600; }")
                                    .arg(colorText(VmtTheme::secondaryContainer()), colorText(VmtTheme::onSecondaryContainer())));
    recentHeader->addWidget(_recentCount, 0, Qt::AlignVCenter);
    _recentLayout->addLayout(recentHeader);

    _recentSubtitle = makeLabel(tr("Open a recent project to continue where you left off."),
                                VmtTheme::onSurfaceVariant(), 13, 400, true, _recentCard);
    _recentLayout->addWidget(_recentSubtitle);
    _recentLayout->addSpacing(4);

    _recentList = new QListWidget(_recentCard);
    _recentList->setObjectName("listWidget");
    _recentList->setFrameShape(QFrame::NoFrame);
    _recentList->setMouseTracking(true);
    _recentList->setAttribute(Qt::WA_Hover, true);
    _recentList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _recentList->setMinimumHeight(180);
    _recentList->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    _recentList->setTextElideMode(Qt::ElideMiddle);
    _recentList->setFocusPolicy(Qt::StrongFocus);
    _recentList->setAccessibleName(tr("Recent projects"));
    _recentLayout->addWidget(_recentList, 1);

    _emptyState = new QWidget(_recentCard);
    _emptyState->setObjectName("recentEmptyState");
    auto* emptyLayout = new QVBoxLayout(_emptyState);
    emptyLayout->setContentsMargins(8, 24, 8, 24);
    emptyLayout->setSpacing(10);
    emptyLayout->addWidget(makeBadge(QStringLiteral("folder_open"), VmtTheme::primaryContainer(),
                                     VmtTheme::onPrimaryContainer(), 72, _emptyState), 0, Qt::AlignHCenter);
    emptyLayout->addWidget(makeLabel(tr("No recent projects yet"), VmtTheme::onSurface(), 17, 600, true, _emptyState),
                           0, Qt::AlignHCenter);
    auto* emptyBody = makeLabel(tr("Open an existing project or create a new one — projects you open will show up here for quick access."),
                                VmtTheme::onSurfaceVariant(), 13, 400, true, _emptyState);
    emptyBody->setAlignment(Qt::AlignHCenter);
    emptyBody->setMaximumWidth(360);
    emptyLayout->addWidget(emptyBody, 0, Qt::AlignHCenter);
    emptyLayout->addSpacing(4);

    auto* emptyCreate = new QPushButton(tr("Create a new project"), _emptyState);
    emptyCreate->setObjectName("emptyCreateButton");
    emptyCreate->setIcon(VmtIcons::themedIcon(QStringLiteral("add"), VmtTheme::onSecondaryContainer()));
    emptyCreate->setIconSize(QSize(20, 20));
    emptyCreate->setMinimumHeight(48);
    emptyCreate->setCursor(Qt::PointingHandCursor);
    emptyCreate->setStyleSheet(focusedTonalCss());
    connect(emptyCreate, &QPushButton::clicked, this, [this]() {
        if (_newButton)
            _newButton->click();
    });
    emptyLayout->addWidget(emptyCreate, 0, Qt::AlignHCenter);
    _recentLayout->addWidget(_emptyState, 1);

    // ---- Footer hint -----------------------------------------------------------
    auto* footer = new QHBoxLayout();
    footer->setContentsMargins(4, 0, 4, 0);
    footer->setSpacing(8);
    auto* footerIcon = new QLabel(_contentRoot);
    footerIcon->setPixmap(VmtIcons::themedPixmap(QStringLiteral("info"), VmtTheme::onSurfaceVariant(), 16));
    footerIcon->setFixedSize(18, 18);
    footerIcon->setStyleSheet(QStringLiteral("background-color: transparent;"));
    footer->addWidget(footerIcon, 0, Qt::AlignTop);
    footer->addWidget(makeLabel(tr("Projects are stored on this computer as .jdtp or .vmt.json files."),
                                VmtTheme::onSurfaceVariant(), 12, 400, true, _contentRoot), 1);
    _rootLayout->addLayout(footer);

    _uiBuilt = true;
}

FormMain::WindowClass FormMain::windowClassForWidth(int width) const
{
    if (width < 600)
        return WindowClass::Compact;
    if (width < 840)
        return WindowClass::Medium;
    return WindowClass::Expanded;
}

void FormMain::applyResponsiveLayout()
{
    if (!_uiBuilt)
        return;

    const WindowClass wc = windowClassForWidth(width());
    const bool expanded = wc == WindowClass::Expanded;
    const bool compact = wc == WindowClass::Compact;
    const int margin = expanded ? 40 : (wc == WindowClass::Medium ? 24 : 16);

    _rootLayout->setContentsMargins(margin, margin, margin, margin);
    _rootLayout->setSpacing(expanded ? 24 : 20);
    _bodyGrid->setHorizontalSpacing(expanded ? 32 : 24);
    _bodyGrid->setVerticalSpacing(20);

    _bodyGrid->removeWidget(_heroColumn);
    _bodyGrid->removeWidget(_recentCard);
    if (expanded) {
        _contentRoot->setMaximumWidth(1180);
        _bodyGrid->addWidget(_heroColumn, 0, 0);
        _bodyGrid->addWidget(_recentCard, 0, 1);
        _bodyGrid->setColumnStretch(0, 5);
        _bodyGrid->setColumnStretch(1, 4);
        _heroColumn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        _recentCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        _recentLayout->setContentsMargins(28, 28, 28, 28);
    } else {
        _contentRoot->setMaximumWidth(wc == WindowClass::Medium ? 680 : 560);
        _bodyGrid->addWidget(_heroColumn, 0, 0);
        _bodyGrid->addWidget(_recentCard, 1, 0);
        _bodyGrid->setColumnStretch(0, 1);
        _bodyGrid->setColumnStretch(1, 0);
        _heroColumn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        _recentCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        _recentLayout->setContentsMargins(compact ? 20 : 24, compact ? 20 : 24, compact ? 20 : 24, compact ? 20 : 24);
    }

    const int heroPadding = expanded ? 36 : (wc == WindowClass::Medium ? 28 : 20);
    _heroLayout->setContentsMargins(heroPadding, heroPadding, heroPadding, heroPadding);
    _heroLayout->setSpacing(expanded ? 14 : 12);

    const int titleSize = expanded ? 38 : (wc == WindowClass::Medium ? 31 : 27);
    _heroTitle->setStyleSheet(labelCss(VmtTheme::onPrimaryContainer(), titleSize, 700));
    _heroSubtitle->setStyleSheet(labelCss(mixed(VmtTheme::onPrimaryContainer(), VmtTheme::primaryContainer(), 0.16),
                                          compact ? 13 : 14, 400));
    _heroEyebrow->setStyleSheet(labelCss(VmtTheme::onPrimaryContainer(),
                                         VmtTheme::fontPixels(VmtTheme::TypeStyle::LabelSmall), 600));
    _recentTitle->setStyleSheet(VmtTheme::sectionTitleStyle());

    _windowClass = wc;
}

void FormMain::applyButtonIcons()
{
    if (_newButton)
        _newButton->setIcon(VmtIcons::themedIcon(QStringLiteral("add"), VmtTheme::onPrimary()));
    if (_openButton)
        _openButton->setIcon(VmtIcons::themedIcon(QStringLiteral("folder_open"), VmtTheme::onSecondaryContainer()));
    if (_exerciseButton)
        _exerciseButton->setIcon(VmtIcons::themedIcon(QStringLiteral("school"), VmtTheme::onPrimary()));
    if (_logoButton)
        _logoButton->setIcon(VmtIcons::themedIcon(QStringLiteral("account_tree"), VmtTheme::onPrimaryContainer()));
}

void FormMain::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (_uiBuilt && windowClassForWidth(event->size().width()) != _windowClass)
        applyResponsiveLayout();
}

void FormMain::BeforeChange(std::shared_ptr<UIStateData>){

}

void FormMain::AfterUndo(std::shared_ptr<UIStateData>) {

}

void FormMain::addItem(QListWidget *listWidget, QString iconPath, QString text,int data)
{
    if (!listWidget)
        return;

    const QString iconName = iconPath.startsWith(QLatin1String(":/")) ? QStringLiteral("folder_open") : iconPath;

    QListWidgetItem *item = new QListWidgetItem(text);
    item->setData(Qt::UserRole, data);
    item->setToolTip(text);
    item->setIcon(VmtIcons::themedIcon(iconName, VmtTheme::onSurfaceVariant()));
    item->setSizeHint(QSize(0, 68));
    listWidget->addItem(item);

    // The item text stays the full path (the open logic relies on item->text()),
    // while the visible row is a custom two-line tile with icon and path.
    auto* row = new QWidget(listWidget);
    row->setObjectName("recentRow");
    row->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    row->setStyleSheet(QStringLiteral("#recentRow { background-color: transparent; }"));
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(14);

    auto* badge = new QLabel(row);
    badge->setObjectName("recentRowIcon");
    badge->setFixedSize(40, 40);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(VmtIcons::themedPixmap(iconName, VmtTheme::onPrimaryContainer(), 20));
    badge->setStyleSheet(QStringLiteral("QLabel#recentRowIcon { background-color: %1; border-radius: 20px; }")
                             .arg(colorText(VmtTheme::primaryContainer())));
    layout->addWidget(badge, 0, Qt::AlignVCenter);

    auto* textColumn = new QVBoxLayout();
    textColumn->setContentsMargins(0, 0, 0, 0);
    textColumn->setSpacing(1);
    QFileInfo info(text);
    const QString displayName = info.fileName().isEmpty() ? text : info.fileName();
    textColumn->addWidget(new ElidedLabel(displayName, VmtTheme::onSurface(), 14, 600, row));
    textColumn->addWidget(new ElidedLabel(text, VmtTheme::onSurfaceVariant(), 12, 400, row));
    layout->addLayout(textColumn, 1);

    auto* openGlyph = new QLabel(row);
    openGlyph->setPixmap(VmtIcons::themedPixmap(QStringLiteral("chevron_right"), VmtTheme::onSurfaceVariant(), 20));
    openGlyph->setFixedSize(24, 24);
    openGlyph->setStyleSheet(QStringLiteral("background-color: transparent;"));
    layout->addWidget(openGlyph, 0, Qt::AlignVCenter);

    listWidget->setItemWidget(item, row);
}

FormMain::~FormMain()
{
    qDebug() << "Delete FormMain";
    delete ui;
}

void FormMain::on_button_new_clicked()
{
    qDebug() << "Clear undo manager";
    if( VMTProject::GetInstance().GetUndoManager())
        VMTProject::GetInstance().GetUndoManager()->Clear();
    VMTProject::GetInstance().GetName() = "MyProject";
    VMTProject::GetInstance().GetLocation() = Configuration::GetInstance().GetDefaultLocation();
    QString alphabit("");
    VMTProject::GetInstance().GetAlphabit()->ReplaceString(alphabit);
    qDebug() << "Change state";
    _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
}

void FormMain::on_pushButton_clicked()
{

}

void FormMain::on_listWidget_itemSelectionChanged()
{

}

void FormMain::on_pushButton_Recent_clicked()
{
}

bool FormMain::OpenProject(QString &file){
    bool ok = false;
    if (VMTJsonSerializer::isJsonPath(file)) {
        VMTJsonSerializer json(file);
        ok = json.deserialize(&VMTProject::GetInstance());
    } else {
        VMTSerializer serializer(file);
        serializer.Deserialize(&VMTProject::GetInstance());
        ok = true;
    }
    if (!ok) return false;
    VMTProject::GetInstance().GetUndoManager()->Clear();

    QFileInfo file_info(file);
    VMTProject::GetInstance().GetLocation() = file_info.absoluteDir().absolutePath();
    VMTProject::GetInstance().GetName() = file_info.baseName();

    return true;
}

void FormMain::on_listWidget_doubleClicked(const QModelIndex &index)
{
    int row = index.row();
    QListWidgetItem *item=_recentList->item(row);
    if(item){
        QString file = item->text();
        if(OpenProject(file))
            _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
    }
}

void FormMain::on_listWidget_clicked(const QModelIndex &index)
{
    int row = index.row();
    QListWidgetItem *item=_recentList->item(row);
    if(item){
        QString file = item->text();
        if(OpenProject(file))
            _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
    }
}

void FormMain::on_button_open_clicked()
{
    QFileDialog dlg;
    dlg.setWindowTitle("Open Virtual Machine Project");
    dlg.setAcceptMode(QFileDialog::AcceptOpen);
    dlg.setFileMode(QFileDialog::ExistingFile);
    dlg.setViewMode(QFileDialog::List);
    QStringList filters;
    filters <<"Any files (*)"
            <<"Turing machine files (*.jdtp)"
            <<"JSON projects (*.vmt.json *.json)";
    dlg.setOption(QFileDialog::HideNameFilterDetails,false);
    dlg.setNameFilters(filters);
    dlg.resize(QApplication::primaryScreen()->availableSize());
    if(dlg.exec()==QDialog::Accepted)
    {
        QStringList fileName=dlg.selectedFiles();

        if(fileName.length()>0){
            QString file = fileName[0];
            if(file.length()>0){
                if(OpenProject(file)){
                    if( VMTProject::GetInstance().GetUndoManager())
                        VMTProject::GetInstance().GetUndoManager()->Clear();
                    Configuration::GetInstance().AddRecentProject(file);
                    Configuration::GetInstance().Save();
                    _controller->ChangeState(std::shared_ptr<UIStateNewProjectData>(new UIStateNewProjectData()));
                }
            }
        }
    }
}

void FormMain::on_toolButton_clicked()
{
    if( VMTProject::GetInstance().GetUndoManager())
        VMTProject::GetInstance().GetUndoManager()->Clear();
    VMTProject::GetInstance().GetName() = "MyExercise";
    VMTProject::GetInstance().GetLocation() = Configuration::GetInstance().GetDefaultLocation();
    QString alphabit("");
    VMTProject::GetInstance().GetAlphabit()->ReplaceString(alphabit);
    _controller->ChangeState(std::make_shared<UIStateExercisesData>());

}

void FormMain::on_toolButton_2_triggered([[maybe_unused]] QAction *arg1)
{

}

void FormMain::on_toolButton_2_clicked()
{
    QDesktopServices::openUrl(QUrl("https://mai.ru/"));
}
