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

#include "IslandBanner.h"

#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

IslandBanner::IslandBanner(QWidget* parent) : QFrame(parent)
{
    // the scene is dark in every theme, so the text on it is always light
    QPalette light = palette();
    light.setColor(QPalette::WindowText, QColor("#f3f8f4"));
    light.setColor(QPalette::Text, QColor("#f3f8f4"));
    setPalette(light);
}

void IslandBanner::resizeEvent(QResizeEvent* event)
{
    QFrame::resizeEvent(event);
    if (width() < 2 || height() < 2) {
        return;
    }
    const double dpr = devicePixelRatioF();
    m_scene = QPixmap(size() * dpr);
    m_scene.setDevicePixelRatio(dpr);
    m_scene.fill(Qt::transparent);

    QPainter p(&m_scene);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath card;
    card.addRoundedRect(QRectF(rect()), 14, 14);
    p.setClipPath(card);
    QLinearGradient sky(0, 0, 0, height());
    sky.setColorAt(0, QColor("#0b1a20"));
    sky.setColorAt(1, QColor("#1d3f49"));
    p.fillRect(rect(), sky);

    QImage art = QImage(":/blamdom/island-night.jpg").convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (!art.isNull()) {
        art.setAlphaChannel(QImage(":/blamdom/island-mask.png").convertToFormat(QImage::Format_Grayscale8));
        // The island covers the right 70% of the render; let it take a bit over half of the card.
        const double w = width() * 0.8;
        const double h = w * art.height() / art.width();
        const QSize target = (QSizeF(w, h) * dpr).toSize();
        const QImage scaled = art.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        p.drawImage(QRectF(width() - w, height() > h ? height() - h : (height() - h) * 0.45, w, h), scaled);
    }
    QLinearGradient shade(0, 0, width() * 0.7, 0);
    shade.setColorAt(0, QColor(8, 18, 22, 215));
    shade.setColorAt(0.55, QColor(8, 18, 22, 165));
    shade.setColorAt(1, QColor(8, 18, 22, 0));
    p.fillRect(rect(), shade);
}

void IslandBanner::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.drawPixmap(0, 0, m_scene);
}
