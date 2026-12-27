// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include <QApplication>
#include <QDebug>
#include <QPainter>
#include <QTextLayout>
#include <QTextOption>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "InstanceView.h"
#include "ui/home/InstanceSummary.h"

// Blamdom fork: instances are cards, icon on the left, name and facts on the right.
namespace {
constexpr int kIcon = 48;
constexpr int kPadding = 12;
constexpr int kGap = 12;

QFont nameFont(const QStyleOptionViewItem& option)
{
    QFont font = option.font;
    font.setBold(true);
    return font;
}

QColor blend(const QColor& a, const QColor& b, qreal t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

QRect textArea(const QRect& card, Qt::LayoutDirection direction)
{
    return QStyle::visualRect(direction, card, card.adjusted(kPadding + kIcon + kGap, kPadding, -kPadding, -kPadding));
}
}  // namespace

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    const bool enabled = opt.state & QStyle::State_Enabled;
    const bool selected = opt.state & QStyle::State_Selected;
    const auto* view = qobject_cast<const InstanceView*>(opt.widget);
    const qreal hover = view ? view->hoverAmount(index) : 0;
    const auto group = enabled ? QPalette::Active : QPalette::Disabled;
    const QColor accent = QApplication::palette().color(QPalette::Active, QPalette::Highlight);  // the list's own is a muted row color
    const QColor text = opt.palette.color(group, QPalette::Text);
    const QColor surface = opt.palette.color(QPalette::Active, QPalette::Button);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QColor fill = blend(surface, text, 0.05 * hover);
    QColor border = blend(surface, text, 0.08 + 0.12 * hover);
    if (selected) {
        fill = blend(fill, accent, 0.10);
        border = accent;
    }
    painter->setPen(QPen(border, selected ? 2 : 1));
    painter->setBrush(fill);
    painter->drawRoundedRect(QRectF(opt.rect).adjusted(1, 1, -1, -1), 12, 12);

    const QRect iconSlot(opt.rect.left() + kPadding, opt.rect.center().y() - kIcon / 2 + 1, kIcon, kIcon);
    const QRect iconRect = QStyle::visualRect(opt.direction, opt.rect, iconSlot);
    opt.icon.paint(painter, iconRect, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);

    const auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());
    QString badge;
    QString facts;
    QColor factsColor = blend(surface, text, 0.62);
    if (instance) {
        facts = InstanceSummary::version(instance);
        if (instance->isRunning()) {
            badge = "status-running";
            facts = tr("Running");
            factsColor = opt.palette.color(QPalette::Active, QPalette::Link);
        } else if (instance->hasCrashed() || instance->hasVersionBroken()) {
            badge = "status-bad";
        }
    }

    // name (up to two lines) and facts, centered as one block
    const QRect area = textArea(opt.rect, opt.direction);
    const QFont bold = nameFont(opt);
    const QFontMetrics boldMetrics(bold);
    const QFontMetrics metrics(opt.font);
    const QString name = index.data().toString();
    QStringList lines;
    QTextLayout layout(name, bold);
    QTextOption wrap;
    wrap.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(wrap);
    layout.beginLayout();
    for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(area.width());
        if (lines.size() == 1) {
            lines << boldMetrics.elidedText(name.mid(line.textStart()), Qt::ElideRight, area.width());
            break;
        }
        lines << name.mid(line.textStart(), line.textLength()).trimmed();
    }
    layout.endLayout();

    const Qt::Alignment align = QStyle::visualAlignment(opt.direction, Qt::AlignLeft | Qt::AlignVCenter);
    const int total = static_cast<int>(lines.size()) * boldMetrics.height() + (facts.isEmpty() ? 0 : metrics.height() + 2);
    int y = area.top() + (area.height() - total) / 2;
    painter->setFont(bold);
    painter->setPen(text);
    for (const auto& line : lines) {
        painter->drawText(QRect(area.left(), y, area.width(), boldMetrics.height()), align, line);
        y += boldMetrics.height();
    }
    if (!facts.isEmpty()) {
        painter->setFont(opt.font);
        painter->setPen(factsColor);
        painter->drawText(QRect(area.left(), y + 2, area.width(), metrics.height()), align,
                          metrics.elidedText(facts, Qt::ElideRight, area.width()));
    }

    if (!badge.isEmpty()) {
        QIcon::fromTheme(badge).paint(painter, QRect(iconRect.right() - 15, iconRect.bottom() - 15, 20, 20));
    }
    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const int text = QFontMetrics(nameFont(opt)).height() * 2 + QFontMetrics(opt.font).height() + 2;
    // the view decides the width
    return { 220, qMax(kIcon, text) + kPadding * 2 };
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    editor->setGeometry(textArea(option.rect, option.direction).adjusted(-6, -4, 4, 4));
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
