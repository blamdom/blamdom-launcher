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

#include <QRegularExpression>
#include <QString>
#include <QStringList>

/**
 * Blamdom fork: mitigation for the Minecraft 26.3+ startup crash on NVIDIA setups
 * (upstream Prism Launcher issue #6073: "Minecraft 26.3 Snapshot 10+ crashes with
 * OpenGL in Prism Launcher but works with the official launcher").
 *
 * Root cause: since 26.3 Snapshot 10 the game's startup resource reload overflows
 * the JVM's default stack shadow on Windows. The official launcher passes
 * `-XX:StackShadowPages=32` by default; the launcher did not, and instances whose
 * cached version metadata predates the upstream meta fix still crash on launch
 * (crash log: "Excessive GC time and more stack shadow pages needed").
 *
 * Upstream fixed it via the version metadata, which only helps newly created or
 * refreshed instances. We add the flag at launch time whenever it is missing, so
 * installs with stale metadata are fixed without touching user files.
 *
 * Pure and header-only on purpose: CI exercises it in the catalog selftest.
 */
namespace Blamdom::NvidiaJvmFix {

inline constexpr const char* kStackShadowArg = "-XX:StackShadowPages=32";

/**
 * True when `mcVersion` is a year-versioned Minecraft (26.x era) at 26.3 or newer
 * and none of `jvmArgs` already sets -XX:StackShadowPages. Old-style versions
 * ("1.20.1", ...) never qualify; anything unparseable is left alone.
 */
inline bool needsStackShadowPages(const QString& mcVersion, const QStringList& jvmArgs)
{
    static const QRegularExpression kVersionRx(QStringLiteral("^(\\d+)(?:\\.(\\d+))?"));
    const auto match = kVersionRx.match(mcVersion);
    if (!match.hasMatch()) {
        return false;
    }
    const int major = match.captured(1).toInt();
    const int minor = match.captured(2).isEmpty() ? -1 : match.captured(2).toInt();
    if (major < 26 || (major == 26 && minor < 3)) {
        return false;
    }
    for (const auto& arg : jvmArgs) {
        if (arg.startsWith(QStringLiteral("-XX:StackShadowPages"))) {
            return false;  // metadata or the user already sets it — never override
        }
    }
    return true;
}

}  // namespace Blamdom::NvidiaJvmFix
