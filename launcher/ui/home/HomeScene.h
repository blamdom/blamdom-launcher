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

#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QList>
#include <QPixmap>
#include <QTimer>
#include <QUrl>
#include <QVariantAnimation>
#include <QWidget>

class BaseInstance;
class QPushButton;

/*!
 * The top of the main window: the island from mine.blamdom.dev under a sky that follows the local time,
 * with the selected instance and its Play button on top. Fills the window while there are no instances.
 *
 * Plain QPainter on purpose, so it needs no GPU. It only animates while the window is active and no game runs.
 */
class HomeScene : public QWidget {
    Q_OBJECT

   public:
    explicit HomeScene(QWidget* parent = nullptr);

    //! nullptr = nothing selected. Safe to call again to refresh the same instance.
    void setInstance(BaseInstance* instance);
    //! No instances at all: show the welcome and take the whole area.
    void setWelcome(bool welcome);
    //! Empty text hides the button.
    void setUpdateText(const QString& text);
    void setAnimated(bool animated);
    //! Pause while a game is running, whatever instance is selected.
    void setGameRunning(bool running);

   signals:
    void playRequested();
    void stopRequested();
    void editRequested();
    void folderRequested();
    void updateRequested();
    void addRequested();
    void droppedURLs(QList<QUrl> urls);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

   private:
    void loadArt();
    void rebuild();
    void rebuildSky();
    void refreshText();
    void placeButtons();
    int buttonTop() const;
    void updateTimers();
    void tick();
    QRectF islandRect() const;
    QPointF onIsland(double x, double y) const;
    void paintStars(QPainter& p) const;
    void paintSmoke(QPainter& p) const;
    void paintFire(QPainter& p) const;
    void paintText(QPainter& p) const;
    double seconds() const { return m_clock.elapsed() / 1000.0; }

    QImage m_art;
    double m_artLight = -1;
    QPixmap m_sky;
    QPixmap m_island;
    int m_minute = -1;
    double m_light = 0;  // 0 night .. 1 day

    QTimer m_frame;
    QTimer m_minuteTimer;
    QElapsedTimer m_clock;
    QVariantAnimation m_intro;
    QVariantAnimation m_textIn;
    double m_introT = 0;
    double m_textT = 1;
    bool m_introStarted = false;

    bool m_animated = true;
    bool m_gameRunning = false;
    bool m_welcome = false;
    bool m_hasInstance = false;
    bool m_running = false;
    QString m_instanceId;
    QString m_eyebrow;
    QString m_title;
    QString m_detail;

    QPushButton* m_play;
    QPushButton* m_stop;
    QPushButton* m_edit;
    QPushButton* m_folder;
    QPushButton* m_update;
    QPushButton* m_add;
};
