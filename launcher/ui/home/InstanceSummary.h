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

#include <QString>

class BaseInstance;

//! Short facts about an instance for the home screen and the instance cards.
namespace InstanceSummary {
//! "1.20.1 · Fabric", read from mmc-pack.json without loading the whole component list. May be empty.
QString version(const BaseInstance* instance);
//! "Played yesterday", or "Not played yet".
QString lastPlayed(const BaseInstance* instance);
}  // namespace InstanceSummary
