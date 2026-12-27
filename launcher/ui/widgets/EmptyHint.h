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

#include <QLabel>

class QAbstractItemView;

//! A short "nothing here yet, do this" message in the middle of an empty list. Owned by the view.
class EmptyHint : public QLabel {
    Q_OBJECT

   public:
    //! Call after the view got its model.
    EmptyHint(QAbstractItemView* view, const QString& title, const QString& detail);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void refresh();

    QAbstractItemView* m_view;
};
