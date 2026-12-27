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

#include "EmptyHint.h"

#include <QAbstractItemView>
#include <QEvent>

EmptyHint::EmptyHint(QAbstractItemView* view, const QString& title, const QString& detail) : QLabel(view->viewport()), m_view(view)
{
    setObjectName("emptyHint");
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAlignment(Qt::AlignCenter);
    setWordWrap(true);
    setTextFormat(Qt::RichText);
    setText(QStringLiteral("<p style='font-size:17px; font-weight:700; margin-bottom:4px'>%1</p><p>%2</p>")
                .arg(title.toHtmlEscaped(), detail.toHtmlEscaped()));
    view->viewport()->installEventFilter(this);
    if (auto* model = view->model()) {
        connect(model, &QAbstractItemModel::rowsInserted, this, &EmptyHint::refresh);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &EmptyHint::refresh);
        connect(model, &QAbstractItemModel::modelReset, this, &EmptyHint::refresh);
        connect(model, &QAbstractItemModel::layoutChanged, this, &EmptyHint::refresh);
    }
    refresh();
}

bool EmptyHint::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
        refresh();
    }
    return QLabel::eventFilter(watched, event);
}

void EmptyHint::refresh()
{
    const auto* model = m_view->model();
    setGeometry(m_view->viewport()->rect().adjusted(24, 24, -24, -24));
    setVisible(!model || model->rowCount(m_view->rootIndex()) == 0);
}
