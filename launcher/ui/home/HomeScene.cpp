// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Blamdom Launcher
 *  Copyright (C) 2026 Blamdom
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "HomeScene.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QLinearGradient>
#include <QMimeData>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QTime>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "BaseInstance.h"
#include "InstanceSummary.h"

namespace {
// Printed by tools/render_launcher_art.sh in the site repo. Fractions of the 2000x760 render.
constexpr double kArtW = 2000;
constexpr double kArtH = 760;
constexpr double kBlock = 0.0258;  // one block, as a fraction of the height
constexpr QPointF kFire{ 0.6479, 0.5713 };
constexpr QPointF kChimney{ 0.56, 0.2343 };
constexpr std::array<QPointF, 12> kLamps{ { { 0.874, 0.6626 },
                                            { 0.406, 0.5446 },
                                            { 0.4822, 0.5546 },
                                            { 0.6275, 0.4926 },
                                            { 0.5041, 0.5003 },
                                            { 0.5186, 0.5075 },
                                            { 0.5968, 0.5348 },
                                            { 0.6872, 0.5743 },
                                            { 0.5584, 0.4441 },
                                            { 0.5838, 0.4464 },
                                            { 0.739, 0.354 },
                                            { 0.8426, 0.36 } } };
constexpr std::array<QPointF, 4> kScreen{ { { 0.7518, 0.416 }, { 0.8272, 0.4218 }, { 0.8251, 0.5177 }, { 0.7506, 0.5098 } } };
constexpr QPoint kScreenMaskAt{ 1499, 314 };

constexpr int kPad = 32;
constexpr int kFrameMs = 50;

double fract(double v)
{
    return v - std::floor(v);
}
//! Stable pseudo-random 0..1 for particle and star n.
double noise(int n, int salt)
{
    return fract(std::sin(n * 127.1 + salt * 311.7) * 43758.5453);
}
QColor mix(const QColor& a, const QColor& b, double t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

struct Sky {
    double hour;
    QColor top;
    QColor bottom;
    double light;  // how much of the sunlit render to mix in; past ~0.7 its warm haze turns the forest brown
};
//! Sky through the day; anything between two rows is blended.
const std::array<Sky, 9>& skies()
{
    static const std::array<Sky, 9> table{ { { 0, "#071014", "#12303a", 0 },
                                             { 5, "#0a1820", "#1d3f49", 0 },
                                             { 6.5, "#28434f", "#d69670", 0.7 },
                                             { 9, "#2f6f7d", "#9ccfc6", 0.62 },
                                             { 16.5, "#2f6f7d", "#a8cfbd", 0.62 },
                                             { 18.5, "#273c4c", "#d4835c", 0.6 },
                                             { 20, "#0e1f29", "#3d4a55", 0.12 },
                                             { 21, "#071014", "#12303a", 0 },
                                             { 24, "#071014", "#12303a", 0 } } };
    return table;
}
Sky skyNow()
{
    bool forced = false;
    double hour = qEnvironmentVariable("BLAMDOM_SCENE_HOUR").toDouble(&forced);  // for checking the look
    if (!forced) {
        hour = QTime::currentTime().msecsSinceStartOfDay() / 3600000.0;
    }
    hour = std::clamp(hour, 0.0, 23.99);
    const auto& table = skies();
    for (size_t i = 1; i < table.size(); ++i) {
        if (hour < table[i].hour) {
            const auto& a = table[i - 1];
            const auto& b = table[i];
            const double t = (hour - a.hour) / (b.hour - a.hour);
            return { hour, mix(a.top, b.top, t), mix(a.bottom, b.bottom, t), a.light + (b.light - a.light) * t };
        }
    }
    return table.back();
}

void glow(QPainter& p, const QPointF& at, double radius, QColor color, double alpha)
{
    QRadialGradient g(at, radius);
    color.setAlphaF(static_cast<float>(std::clamp(alpha, 0.0, 1.0)));
    g.setColorAt(0, color);
    color.setAlphaF(static_cast<float>(std::clamp(alpha * 0.3, 0.0, 1.0)));
    g.setColorAt(0.4, color);
    color.setAlphaF(0);
    g.setColorAt(1, color);
    p.fillRect(QRectF(at.x() - radius, at.y() - radius, radius * 2, radius * 2), g);
}

QFont titleFont(int px)
{
    QFont font(QStringList{ "Gabarito", "Figtree" });
    font.setPixelSize(px);
    font.setWeight(QFont::Bold);
    return font;
}
}  // namespace

HomeScene::HomeScene(QWidget* parent) : QWidget(parent)
{
    setObjectName("homeScene");
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAcceptDrops(true);

    auto button = [this](const QString& text, const char* kind, auto signal) {
        auto* b = new QPushButton(text, this);
        b->setProperty("home", kind);
        b->setCursor(Qt::PointingHandCursor);
        b->setAutoDefault(false);
        b->hide();
        connect(b, &QPushButton::clicked, this, signal);
        return b;
    };
    m_play = button(tr("Play"), "primary", &HomeScene::playRequested);
    m_add = button(tr("Add instance"), "primary", &HomeScene::addRequested);
    m_update = button({}, "update", &HomeScene::updateRequested);
    m_stop = button(tr("Stop"), "ghost", &HomeScene::stopRequested);
    m_edit = button(tr("Edit"), "ghost", &HomeScene::editRequested);
    m_folder = button(tr("Folder"), "ghost", &HomeScene::folderRequested);

    m_frame.setInterval(kFrameMs);
    connect(&m_frame, &QTimer::timeout, this, &HomeScene::tick);
    m_minuteTimer.setInterval(5000);
    connect(&m_minuteTimer, &QTimer::timeout, this, [this] {
        if (QTime::currentTime().minute() != m_minute) {
            rebuild();
            refreshText();
        }
    });

    m_intro.setStartValue(0.0);
    m_intro.setEndValue(1.0);
    m_intro.setDuration(900);
    m_intro.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_intro, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_introT = v.toDouble();
        update();
    });
    m_textIn.setStartValue(0.0);
    m_textIn.setEndValue(1.0);
    m_textIn.setDuration(240);
    m_textIn.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_textIn, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_textT = v.toDouble();
        update();
    });

    m_clock.start();
    refreshText();
}

void HomeScene::setInstance(BaseInstance* instance)
{
    const QString id = instance ? instance->id() : QString();
    const bool changed = id != m_instanceId;
    m_instanceId = id;
    m_hasInstance = instance != nullptr;
    m_running = instance && instance->isRunning();
    if (instance) {
        m_title = instance->name();
        const QString version = InstanceSummary::version(instance);
        const QString played = m_running ? tr("Running now") : InstanceSummary::lastPlayed(instance);
        m_detail = version.isEmpty() ? played : version + QStringLiteral("   ·   ") + played;
        if (instance->hasCrashed() && !m_running) {
            m_detail += QStringLiteral("   ·   ") + tr("Crashed last time");
        }
        m_play->setEnabled(instance->canLaunch() && !m_running);
        m_edit->setEnabled(instance->canEdit());
    }
    m_play->setText(m_running ? tr("Running") : tr("Play"));
    refreshText();
    if (changed && isVisible() && m_animated) {
        m_textIn.stop();
        m_textIn.start();
    }
}

void HomeScene::setWelcome(bool welcome)
{
    m_welcome = welcome;
    refreshText();
}

void HomeScene::setUpdateText(const QString& text)
{
    m_update->setText(text);
    placeButtons();
}

void HomeScene::setAnimated(bool animated)
{
    m_animated = animated;
    updateTimers();
    update();
}

void HomeScene::setGameRunning(bool running)
{
    m_gameRunning = running;
    updateTimers();
}

void HomeScene::refreshText()
{
    const int hour = static_cast<int>(skyNow().hour);
    m_eyebrow = hour < 5 ? tr("Still up?") : hour < 12 ? tr("Good morning") : hour < 18 ? tr("Good afternoon") : tr("Good evening");
    if (m_welcome) {
        m_title = tr("Fire's lit.\nThe world's waiting.");
        m_detail = tr("Pick one of our packs, or start from scratch.");
    } else if (!m_hasInstance) {
        m_title = tr("Pick a world");
        m_detail = tr("Choose an instance below to play it.");
    }
    setAccessibleName(QString(m_title).replace('\n', ' ') + QStringLiteral(". ") + m_detail);
    placeButtons();
    update();
}

void HomeScene::placeButtons()
{
    const bool ready = m_hasInstance && !m_welcome;
    m_play->setVisible(ready);
    m_edit->setVisible(ready);
    m_folder->setVisible(ready);
    m_stop->setVisible(ready && m_running);
    m_update->setVisible(ready && !m_running && !m_update->text().isEmpty());
    m_add->setVisible(m_welcome);

    int x = kPad;
    const int y = buttonTop();
    for (auto* b : { m_play, m_add, m_update, m_stop, m_edit, m_folder }) {
        if (b->isHidden()) {
            continue;
        }
        b->ensurePolished();
        const int w = std::max(b->sizeHint().width(), b == m_play ? 128 : 0);
        if (x + w > width() - 8) {
            b->hide();  // very narrow window; the sidebar and context menu still have it
            continue;
        }
        b->setGeometry(x, y, w, 42);
        x += w + 10;
    }
}

int HomeScene::buttonTop() const
{
    return m_welcome ? std::max(230, height() * 42 / 100) : height() - 28 - 42;
}

void HomeScene::loadArt()
{
    if (!m_art.isNull() && std::abs(m_artLight - m_light) < 0.004) {
        return;
    }
    m_artLight = m_light;
    QImage art = QImage(":/blamdom/island-night.jpg").convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (art.isNull()) {
        return;
    }
    QPainter p(&art);
    if (m_light > 0) {
        p.setOpacity(m_light);
        p.drawImage(0, 0, QImage(":/blamdom/island-day.jpg"));
        p.setOpacity(1);
    }

    // The HoloScreen is a clock.
    const QImage mask(":/blamdom/screen-mask.png");
    QImage screen(mask.size(), QImage::Format_ARGB32_Premultiplied);
    screen.fill(QColor("#0b2027"));
    QPolygonF target;
    for (const auto& corner : kScreen) {
        target << QPointF(corner.x() * kArtW, corner.y() * kArtH) - kScreenMaskAt;
    }
    QTransform warp;
    if (QTransform::quadToQuad(QPolygonF({ { 0, 0 }, { 160, 0 }, { 160, 80 }, { 0, 80 } }), target, warp)) {
        QPainter sp(&screen);
        sp.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        sp.setTransform(warp);
        sp.setFont(titleFont(47));
        sp.setPen(QColor("#6ff2c0"));
        sp.drawText(QRectF(0, 0, 136, 80), Qt::AlignCenter,  // the banners cover the right edge
                     QTime::currentTime().toString("HH:mm"));
    }
    screen.setAlphaChannel(mask.convertToFormat(QImage::Format_Grayscale8));
    p.drawImage(kScreenMaskAt, screen);
    p.end();

    art.setAlphaChannel(QImage(":/blamdom/island-mask.png").convertToFormat(QImage::Format_Grayscale8));
    m_art = art.convertToFormat(QImage::Format_ARGB32_Premultiplied);
}

QRectF HomeScene::islandRect() const
{
    // Sized by height and kept to the right, so the text always has sky behind it.
    const double h = m_welcome ? std::min(height() * 0.86, width() * 0.44) : height() * 1.04;
    const double w = h * kArtW / kArtH;
    return { width() - w * 0.985, height() - h * 0.96, w, h };
}

QPointF HomeScene::onIsland(double x, double y) const
{
    const QRectF r = islandRect();
    return { r.x() + x * r.width(), r.y() + y * r.height() };
}

void HomeScene::rebuildSky()
{
    const double dpr = devicePixelRatioF();
    const Sky sky = skyNow();
    m_sky = QPixmap(size() * dpr);
    m_sky.setDevicePixelRatio(dpr);
    QPainter p(&m_sky);
    QLinearGradient g(0, 0, 0, height());
    g.setColorAt(0, sky.top);
    g.setColorAt(1, sky.bottom);
    p.fillRect(rect(), g);
}

void HomeScene::rebuild()
{
    if (width() < 2 || height() < 2) {
        return;
    }
    const int minute = QTime::currentTime().minute();
    m_light = skyNow().light;
    if (minute != m_minute) {
        m_minute = minute;
        m_artLight = -1;
    }
    rebuildSky();
    loadArt();

    const double dpr = devicePixelRatioF();
    const QSize target = (islandRect().size() * dpr).toSize();
    m_island = QPixmap::fromImage(m_art.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    m_island.setDevicePixelRatio(dpr);
    if (m_light < 0.95 && !m_island.isNull()) {
        QPainter p(&m_island);
        const QRectF r = islandRect();
        for (const auto& lamp : kLamps) {
            glow(p, { lamp.x() * r.width(), lamp.y() * r.height() }, r.height() * 0.085, QColor("#ffc356"), 0.42 * (1 - m_light));
        }
    }
    update();
}

void HomeScene::resizeEvent(QResizeEvent*)
{
    rebuild();
    placeButtons();
}

void HomeScene::showEvent(QShowEvent*)
{
    if (!m_introStarted) {
        m_introStarted = true;
        if (m_animated) {
            m_intro.start();
        } else {
            m_introT = 1;
        }
    }
    updateTimers();
}

void HomeScene::hideEvent(QHideEvent*)
{
    updateTimers();
}

void HomeScene::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::ActivationChange) {
        updateTimers();
    }
    QWidget::changeEvent(event);
}

void HomeScene::updateTimers()
{
    const bool visible = isVisible() && !window()->isMinimized();
    const bool run = visible && m_animated && !m_gameRunning && isActiveWindow();
    if (run != m_frame.isActive()) {
        run ? m_frame.start() : m_frame.stop();
    }
    if (visible != m_minuteTimer.isActive()) {
        visible ? m_minuteTimer.start() : m_minuteTimer.stop();
    }
}

void HomeScene::tick()
{
    // Repaint only what moves.
    const double h = islandRect().height();
    const QPointF fire = onIsland(kFire.x(), kFire.y());
    const QPointF chimney = onIsland(kChimney.x(), kChimney.y());
    update(QRectF(fire.x() - h * 0.2, fire.y() - h * 0.22, h * 0.4, h * 0.42).toAlignedRect());
    update(QRectF(chimney.x() - h * 0.05, chimney.y() - h * 0.3, h * 0.24, h * 0.31).toAlignedRect());
    if (m_light < 0.5) {
        for (int i = 0; i < 70; i += 5) {
            const QPointF at(noise(i, 1) * width(), noise(i, 2) * height() * 0.7);
            update(QRectF(at.x() - 1, at.y() - 1, 5, 5).toAlignedRect());
        }
    }
}

void HomeScene::paintStars(QPainter& p) const
{
    const double strength = 1 - m_light * 2;
    if (strength <= 0) {
        return;
    }
    const double t = m_animated ? seconds() : 0;
    for (int i = 0; i < 70; ++i) {
        const double twinkle = i % 5 == 0 ? 0.55 + 0.45 * std::sin(t * (1 + noise(i, 5) * 1.6) + i) : 1;
        QColor c(noise(i, 3) > 0.85 ? "#ffd58a" : "#dff3ec");
        c.setAlphaF(static_cast<float>(strength * twinkle * (0.2 + 0.6 * noise(i, 4))));
        const double size = noise(i, 6) > 0.8 ? 2.5 : 1.5;
        p.fillRect(QRectF(noise(i, 1) * width(), noise(i, 2) * height() * 0.7, size, size), c);
    }
}

void HomeScene::paintSmoke(QPainter& p) const
{
    const double block = islandRect().height() * kBlock;
    const QPointF from = onIsland(kChimney.x(), kChimney.y());
    const double t = m_animated ? seconds() : 3;
    for (int i = 0; i < 7; ++i) {
        const double life = fract(t * 0.11 + i / 7.0);
        const double size = block * (0.55 + life * 0.8);
        QColor c = mix(QColor("#8fa8a0"), QColor("#ffffff"), m_light * 0.6);
        c.setAlphaF(static_cast<float>(0.4 * std::sin(life * std::numbers::pi)));
        const double sway = std::sin(life * 5 + i) * block * 0.4;
        p.fillRect(QRectF(from.x() + life * block * 4 + sway - size / 2, from.y() - life * block * 9.5 - size, size, size), c);
    }
}

void HomeScene::paintFire(QPainter& p) const
{
    const double h = islandRect().height();
    const double block = h * kBlock;
    const QPointF at = onIsland(kFire.x(), kFire.y());
    const double t = m_animated ? seconds() : 1.2;
    const double flicker = 0.86 + 0.08 * std::sin(t * 9.1) + 0.06 * std::sin(t * 14.7 + 1);
    glow(p, { at.x(), at.y() - block * 0.5 }, h * 0.18, QColor("#ff9a2e"), flicker * (0.5 - 0.32 * m_light));

    static const std::array<QColor, 4> colors{ QColor("#fff0b8"), QColor("#ffc356"), QColor("#f5a524"), QColor("#d9541e") };
    for (int i = 0; i < 20; ++i) {
        const double life = fract(t * (0.75 + noise(i, 7) * 0.5) + noise(i, 8));
        const double size = block * (0.8 - life * 0.55);
        const double spread = (noise(i, 9) - 0.5) * block * 1.7 * (1 - life * 0.6);
        QColor c = colors[std::min<size_t>(3, static_cast<size_t>(life * 4))];
        c.setAlphaF(static_cast<float>(1 - life * life));
        p.fillRect(QRectF(at.x() + spread - size / 2, at.y() - life * block * 2.6 - size / 2, size, size), c);
    }
}

void HomeScene::paintText(QPainter& p) const
{
    // A soft shade on the left keeps the words readable at noon and over the trees.
    QLinearGradient shade(0, 0, width() * 0.62, 0);
    QColor dark("#081216");
    dark.setAlphaF(static_cast<float>(0.5 + 0.28 * m_light));
    shade.setColorAt(0, dark);
    dark.setAlphaF(static_cast<float>(0.34 + 0.2 * m_light));
    shade.setColorAt(0.5, dark);
    dark.setAlphaF(0);
    shade.setColorAt(1, dark);
    p.fillRect(rect(), shade);

    p.setOpacity(m_textT);
    p.translate(0, (1 - m_textT) * 10);
    const int textW = std::max(220, static_cast<int>(m_welcome ? width() - kPad * 2 : width() * 0.56));

    QFont small = font();
    small.setPixelSize(14);
    QFont eyebrow = small;
    eyebrow.setWeight(QFont::Bold);

    const QStringList lines = m_title.split('\n');
    int px = m_welcome ? std::clamp(width() / 18, 30, 52) : 36;
    // Long names step down before they get cut off.
    while (px > 24 && QFontMetrics(titleFont(px)).horizontalAdvance(lines.first()) > textW) {
        px -= 2;
    }
    const QFont big = titleFont(px);
    const QFontMetrics fm(big);
    int y = buttonTop() - 18 - 22;
    p.setFont(small);
    p.setPen(QColor("#c3d5cd"));
    p.drawText(QRect(kPad, y, textW, 22), Qt::AlignLeft | Qt::AlignVCenter, QFontMetrics(small).elidedText(m_detail, Qt::ElideRight, textW));
    p.setFont(big);
    p.setPen(QColor("#f3f8f4"));
    y -= 6;
    for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
        y -= fm.height();
        p.drawText(QRect(kPad, y, textW, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(*it, Qt::ElideRight, textW));
    }
    if (y > 34) {
        p.setFont(eyebrow);
        p.setPen(QColor("#ffc356"));
        p.drawText(QRect(kPad, y - 24, textW, 20), Qt::AlignLeft | Qt::AlignVCenter, m_eyebrow);
    }
    p.setOpacity(1);
    p.translate(0, -(1 - m_textT) * 10);
}

void HomeScene::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    if (m_sky.isNull()) {
        p.fillRect(rect(), QColor("#0a1418"));
        return;
    }
    p.drawPixmap(0, 0, m_sky);
    paintStars(p);

    const double rise = (1 - m_introT) * 46;
    p.save();
    p.setOpacity(m_introT);
    p.translate(0, rise);
    paintSmoke(p);
    p.drawPixmap(islandRect().topLeft(), m_island);
    paintFire(p);
    p.restore();

    paintText(p);
}

void HomeScene::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void HomeScene::dropEvent(QDropEvent* event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        emit droppedURLs(event->mimeData()->urls());
    }
}
