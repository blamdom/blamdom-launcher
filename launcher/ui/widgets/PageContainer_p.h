/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QApplication>
#include <QEvent>
#include <QListView>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedLayout>
#include <QStyledItemDelegate>

class BasePage;
const int pageIconSize = 20;

class PageViewDelegate : public QStyledItemDelegate {
   public:
    PageViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height(), 40));
        size.rwidth() += 34;
        return size;
    }

    // Blamdom fork: quiet rows with an ember marker on the open page
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        const bool selected = opt.state & QStyle::State_Selected;
        const bool hovered = opt.state & QStyle::State_MouseOver;
        const bool rtl = opt.direction == Qt::RightToLeft;
        const QColor text = opt.palette.color(QPalette::Active, QPalette::Text);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const QRectF row = QRectF(opt.rect).adjusted(8, 2, -8, -2);
        if (selected || hovered) {
            QColor fill = text;
            fill.setAlphaF(selected ? 0.10f : 0.05f);
            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawRoundedRect(row, 9, 9);
        }
        if (selected) {
            painter->setBrush(QApplication::palette().color(QPalette::Active, QPalette::Highlight));
            painter->drawRoundedRect(QRectF(rtl ? row.right() - 4 : row.left(), row.center().y() - 9, 4, 18), 2, 2);
        }
        QRect icon(opt.rect.left() + 20, opt.rect.center().y() - pageIconSize / 2 + 1, pageIconSize, pageIconSize);
        painter->setOpacity(selected || hovered ? 1.0 : 0.72);
        opt.icon.paint(painter, QStyle::visualRect(opt.direction, opt.rect, icon));
        QFont font = opt.font;
        font.setBold(selected);
        painter->setFont(font);
        painter->setPen(text);
        const QRect label = QStyle::visualRect(opt.direction, opt.rect, opt.rect.adjusted(20 + pageIconSize + 12, 0, -12, 0));
        painter->drawText(label, QStyle::visualAlignment(opt.direction, Qt::AlignLeft | Qt::AlignVCenter), opt.text);
        painter->restore();
    }
};

//! Blamdom fork: only as big as the page on show, so one tall page doesn't set the size of the whole window.
class PageStack : public QStackedLayout {
   public:
    QSize minimumSize() const override
    {
        auto* page = currentWidget();
        if (!page) {
            return {};
        }
        QSize size = page->minimumSizeHint().expandedTo(page->minimumSize());
        if (page->findChild<QScrollArea*>()) {
            size.setHeight(qMin(size.height(), 420));  // scrolls by itself, a second scroll bar would only confuse
        }
        return size;
    }
};

class PageModel : public QAbstractListModel {
   public:
    PageModel(QObject* parent = 0) : QAbstractListModel(parent)
    {
        QPixmap empty(pageIconSize, pageIconSize);
        empty.fill(Qt::transparent);
        m_emptyIcon = QIcon(empty);
    }
    virtual ~PageModel() {}

    int rowCount(const QModelIndex& parent = QModelIndex()) const { return parent.isValid() ? 0 : m_pages.size(); }
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const
    {
        switch (role) {
            case Qt::DisplayRole:
                return m_pages.at(index.row())->displayName();
            case Qt::DecorationRole: {
                QIcon icon = m_pages.at(index.row())->icon();
                if (icon.isNull())
                    icon = m_emptyIcon;
                // HACK: fixes icon stretching on windows. TODO: report Qt bug for this
                return QIcon(icon.pixmap(QSize(48, 48)));
            }
        }
        return QVariant();
    }

    void setPages(const QList<BasePage*>& pages)
    {
        beginResetModel();
        m_pages = pages;
        endResetModel();
    }
    const QList<BasePage*>& pages() const { return m_pages; }

    BasePage* findPageEntryById(QString id)
    {
        for (auto page : m_pages) {
            if (page->id() == id)
                return page;
        }
        return nullptr;
    }

    QList<BasePage*> m_pages;
    QIcon m_emptyIcon;
};

class PageView : public QListView {
   public:
    PageView(QWidget* parent = 0) : QListView(parent)
    {
        setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Expanding);
        setItemDelegate(new PageViewDelegate(this));
        setObjectName("pageList");
        setMouseTracking(true);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }

    virtual QSize sizeHint() const
    {
        int width = qMax(188, sizeHintForColumn(0) + frameWidth() * 2 + 5);
        if (verticalScrollBar()->isVisible())
            width += verticalScrollBar()->width();
        return QSize(width, 100);
    }

    virtual bool eventFilter(QObject* obj, QEvent* event)
    {
        if (obj == verticalScrollBar() && (event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateGeometry();
        return QListView::eventFilter(obj, event);
    }
};
