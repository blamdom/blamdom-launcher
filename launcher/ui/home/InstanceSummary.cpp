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

#include "InstanceSummary.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

#include "BaseInstance.h"
#include "FileSystem.h"

namespace {
QString trs(const char* text)
{
    return QCoreApplication::translate("InstanceSummary", text);
}

QString readVersion(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    static const QHash<QString, QString> loaders{
        { "net.fabricmc.fabric-loader", "Fabric" }, { "org.quiltmc.quilt-loader", "Quilt" },     { "net.neoforged", "NeoForge" },
        { "net.minecraftforge", "Forge" },          { "com.mumfrey.liteloader", "LiteLoader" },
    };
    QString minecraft;
    QString loader;
    const auto components = QJsonDocument::fromJson(file.readAll()).object()["components"].toArray();
    for (const auto& value : components) {
        const auto component = value.toObject();
        const auto uid = component["uid"].toString();
        if (uid == QLatin1String("net.minecraft")) {
            minecraft = component["version"].toString();
        } else if (loaders.contains(uid) && !component["disabled"].toBool()) {
            loader = loaders.value(uid);
        }
    }
    if (minecraft.isEmpty() || loader.isEmpty()) {
        return minecraft;
    }
    return minecraft + QStringLiteral(" · ") + loader;
}
}  // namespace

QString InstanceSummary::version(const BaseInstance* instance)
{
    struct Entry {
        qint64 stamp = -1;
        QString text;
    };
    static QHash<QString, Entry> cache;

    const QString path = FS::PathCombine(instance->instanceRoot(), "mmc-pack.json");
    const QFileInfo info(path);
    const qint64 stamp = info.exists() ? info.lastModified().toMSecsSinceEpoch() : 0;
    auto& entry = cache[path];
    if (entry.stamp != stamp) {
        entry = { stamp, readVersion(path) };
    }
    return entry.text;
}

QString InstanceSummary::lastPlayed(const BaseInstance* instance)
{
    const qint64 last = instance->lastLaunch();
    if (last <= 0) {
        return trs("Not played yet");
    }
    const QDate date = QDateTime::fromMSecsSinceEpoch(last).date();
    const qint64 days = date.daysTo(QDate::currentDate());
    if (days <= 0) {
        return trs("Played today");
    }
    if (days == 1) {
        return trs("Played yesterday");
    }
    if (days < 14) {
        return trs("Played %1 days ago").arg(days);
    }
    return trs("Played %1").arg(QLocale().toString(date, QLocale::ShortFormat));
}
