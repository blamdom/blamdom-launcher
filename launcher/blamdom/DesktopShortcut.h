#pragma once

class SettingsObject;

// Blamdom fork: the Windows build is a portable zip, not an installer, so nobody
// creates a Start Menu/desktop entry for it. The launcher does it itself on the
// first run: one .lnk on the user's Desktop pointing at the running exe.
// One-time — a marker setting is written either way, so a user who deletes the
// shortcut is not bugged again, and successful installs pay nothing per start.
namespace Blamdom {
void ensureDesktopShortcut(SettingsObject* settings);
}
