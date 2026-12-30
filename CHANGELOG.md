# Changelog

All user-facing changes to the Blamdom Launcher.

**Release rule:** every version gets an entry here *before* its tag is pushed —
CI copies the matching `## <version>` section into the GitHub release notes,
so a release without real notes means an entry was skipped.

## 0.2.3 — 2026-12-30

### Fixed

- **The Help menu tells the truth.** The wiki entry was labeled "Blamdom
  Wiki" but opened Prism Launcher's docs — it is now honestly labeled
  "Prism Launcher Wiki" (the docs still apply, since we are based on it).

## 0.2.2 — 2026-12-30

### Changed

- **Report a bug goes straight to the forms.** Help → "Report a Bug or
  Suggest a Feature" now opens our new-issue page directly (Bug Report and
  Suggestion forms), instead of the issue list. The forms ask for the
  launcher version, your OS, and the steps that led to the problem.

## 0.2.1 — 2026-12-30

### Fixed

- **CurseForge works.** Browsing, installing and updating CurseForge-hosted
  modpacks and mods failed with a "Network error — Flame::GetFiles" dialog,
  because our builds shipped without a CurseForge API key. Our own key is now
  built into the released installers. (Packs from the Blamdom section were
  never affected.)

### Windows

- **Desktop shortcut.** The first run now puts a "Blamdom Launcher" shortcut
  on your Desktop (we ship a portable zip, so there was no installer to do
  it). It happens once — delete it and we leave it deleted.

## 0.2.0 — 2026-12-27

The whole launcher has a new look, matching mine.blamdom.dev.

### New

- **A home screen.** The Blamdom island sits at the top of the launcher, under
  a sky that follows your local time, with a burning campfire and a HoloScreen
  that shows the real time. Your selected instance is right on it, with Play,
  Edit and Folder buttons, and Stop while the game runs.
- **Pack updates in one click.** When one of our packs has a newer version, an
  Update button appears next to Play. Worlds and settings stay as they are.
- **Instance cards** with the Minecraft version and mod loader, instead of
  small icons.
- **A rebuilt Blamdom page** in Add Instance: the pack up front, and a picture
  card for each of our mods.
- **A proper sign-in screen** on first launch. With no instances yet, Add
  Instance opens on our packs.

### Improved

- Settings, the instance editor and Add Instance share one cleaner layout.
- Empty lists tell you what to do, and disabled mods show an empty checkbox.
- "Launch" and "Kill" are now "Play" and "Stop".
- The animation stops while a game is running or the window is in the
  background. You can turn it off under View > Animate home scene (press Alt
  to show the menu bar).

### Fixed

- The main button on our pack page installed a second copy if you already had
  the pack. Update is now the main choice there.
- Ticked checkboxes had no tick and dropdowns had no arrow.
- The Blamdom page picked the wrong Java for Minecraft 26 packs.

## 0.1.15 — 2026-12-04

### Fixed

- **Game startup crash on NVIDIA machines (Minecraft 26.3+).** Since
  26.3-snapshot-10, the game's startup resource reload overflows the JVM's
  default stack shadow on Windows and dies before the window ever appears
  (the crash log says *"Excessive GC time and more stack shadow pages
  needed"*). This was upstream Prism Launcher bug #6073; upstream fixed it
  in their version metadata, but that only reaches instances created after
  the fix — installs whose cached metadata predates it still crashed. The
  Blamdom launcher now passes `-XX:StackShadowPages=32` itself — the same
  flag the official launcher always passes — whenever a 26.3-or-newer
  instance launches without it. Nothing changes for 1.x instances, and a
  value you (or the metadata) set yourself is never overridden.
- **Crash messages now name the exit code.** "Game crashed" is joined by
  the actual exit code, and the stack-overflow signature above gets a hint
  pointing at the fix instead of a dead end.
- Synced with upstream Prism Launcher (Dec 2026): launcher crash fixes
  (custom message boxes, VisualVM attach), a rewritten resource-icon
  pipeline replacing the cache behind random list-freeze crashes, pack
  updates committing to the right directory, and console-window fixes.

### Improved

- **The Cozy Night interface feels alive.** Lists, trees and tables now
  have proper hover states; selection fades back when a window loses focus
  so you always know where your keyboard is; buttons show a focus ring;
  spin-box arrows, headers, status-bar labels, toolbar separators, long
  scrolling menus, checkable group boxes and the disabled state of the
  amber Add-Instance pill all match the theme instead of leaking plain
  Fusion chrome.

## 0.1.14 — 2026-11-30

### Added

- **Updates now tell you what you're getting.** Every
  pack update — from the Blamdom section or the instance right-click menu —
  lists what's new in the versions you're about to download, straight from
  our manifest's changelog: only the releases newer than the version you
  have installed, newest first. After the update finishes, the "Pack
  updated" box shows the same notes under "What shipped", so you can read
  them without opening a browser.
- **Mod updates carry release notes.** The "Update … mods" confirmation now
  includes the newest release note for each mod being updated (again
  filtered to what's actually newer than your installed jar, per the
  catalog on mine.blamdom.dev).

### Changed

- Changelog entries the site marks `experimental`, and legacy "no changelog
  recorded" placeholders, are never shown in update dialogs — you only see
  notes for releases you're actually moving to.

## 0.1.13 — 2026-11-22

### Added

- **Update your pack straight from the launcher window.** Right-click any
  instance → **Blamdom pack → Update pack from Blamdom…**: the launcher
  checks mine.blamdom.dev, tells you the current and new version, and
  updates in place with one click — saves and settings are kept, unchanged
  files are skipped, files the new pack dropped are removed. It also says
  clearly when the instance is up to date or isn't one of our packs.

### Fixed

- **Installed packs are now recognized even when the launcher couldn't tell
  what version you have.** Pack detection now falls back through the
  instance's own settings and then its display name, so old installs (and
  packs installed before the launcher tracked the version) still get the
  "Update to v…" button in the Blamdom section instead of being treated as
  "not installed yet". When the version is unknown, the status row says so
  and the update still works.

## 0.1.12 — 2026-11-22

### Fixed

- **Blamdom section now shows fresh releases without a restart.** The pack
  and mod manifests were only fetched once per launcher session (when the
  Blamdom section was first opened), so a release published while the
  launcher was running stayed invisible — the section kept showing the old
  pack/mod versions forever. The section now re-fetches every time it is
  opened, matching the documented "fetched fresh on every open" contract.

## 0.1.11 — 2026-11-22

### Added

- **Our mods are now first-class citizens.** Mods we publish on our site
  (Cozy Quests, Cozy Fixes, …) are recognized automatically: fresh pack
  imports tag them with the **Blamdom** provider in the mod list instead of
  "Unknown", existing installs get the same when the Blamdom section is
  opened, and the launcher never asks you to "choose a mod provider" for
  them — the provider dialog stays for genuinely unknown mods only.
- **In-place updates for our mods.** When a new version of one of our mods is
  posted to the site, the Blamdom section shows it ("Update N mods to latest")
  and updates it in place — the jar is verified against the sha256 in our
  catalog before it replaces the old one, and a crash mid-update can never
  lose your current jar. You can also update a single mod from its
  "Change version" button in the mod list.

### Fixed

- **Self-update archive extraction.** Launcher self-updates (v0.1.10) rejected
  update archives made with common zip tools (Info-ZIP, 7-Zip, …) because of
  a directory entry such tools write for the top-level folder. Those archives
  now extract correctly; the update check itself was unaffected.

## 0.1.10 — 2026-11-21

### Added

- **Windows self-updates.** Windows now updates the launcher the same way
  Linux does: the new version is downloaded, its checksum is verified, and the
  launcher restarts into the new version — no more downloading a zip from the
  site by hand. Your shortcuts and the folder you installed to keep working,
  and your instances, accounts and settings are untouched.

### Changed

- The Windows download is now named `blamdom-launcher-windows-x86_64.zip`
  (same content as before — the old name said `x64`, which didn't match the
  Linux naming or the updater's asset lookup, so Windows update checks failed
  silently and fell back to the download page).

## 0.1.9 — 2026-11-21

### Added

- **Auto-trust for our own site.** Importing a modpack whose mods all come
  from Modrinth or from mine.blamdom.dev no longer shows the "Easy There!"
  untrusted-mods prompt — installing Our Cozy Pack (and our other packs) is
  now one click. Any mod hosted elsewhere still prompts, exactly as before.

## 0.1.8 — 2026-11-21

### Changed

- The Windows build now embeds the Blamdom icon (our grass block) in
  `blamdom-launcher.exe`. Previously the .exe showed the upstream
  Prism Launcher icon.

## 0.1.7 — 2026-11-19

### Added

- **Windows x64 release.** Self-contained zip: `blamdom-launcher.exe`, the
  `prismlauncher_filelink.exe` helper, the bundled Java helper jars, all
  Qt/runtime DLLs and the Windows platform plugin. Extract and run — no
  installer, no admin rights, no per-machine changes.
- Both platform builds now land in a single GitHub release with one merged
  `SHA256SUMS` for checksum verification.
- README installation instructions for Windows.

### Fixed

- Windows build pipeline: Qt install path, multi-config build targets
  (`BlamdomLauncher` + `BlamdomLauncher_filelink`), and the tag/version
  consistency check.

## 0.1.6 — 2026-11-18

### Fixed

- In-instance **Java install** and **pack updates** failed on fresh
  installs because the release tarball was missing the helper jars
  (`JavaCheck.jar`, `NewLaunch.jar`, `NewLaunchLegacy.jar`) that the
  launcher spawns from its own directory. They are now bundled in the
  Linux release.

## 0.1.5 — 2026-11-18

### Added

- **Install Java in the instance.** When a pack needs a Java major version
  that isn't installed, the instance settings show exactly which Java the
  pack needs and install it with one click (Adoptium download).
- **Update the pack in place.** Instances installed from a Blamdom pack
  detect newer pack versions on mine.blamdom.dev and update without
  re-importing.

## 0.1.4 — 2026-11-17

### Fixed

- When the self-updater can't update itself, it now points you at the
  per-user installer (no admin required) instead of dead-ending.

## 0.1.3 — 2026-11-17

### Changed

- Shipped **Cozy Night** — the launcher's permanent look: midnight-teal
  palette with ember-amber accents across the whole UI.

## 0.1.2 — 2026-11-17

### Fixed

- The Blamdom pack selector: our packs now auto-select, show their details
  (version, size, sha256), and instance creation works with the pack
  selected.

## 0.1.1 — 2026-11-17

### Changed

- Full UI re-theme to the Blamdom design reference (intermediate step
  before Cozy Night).

## 0.1.0 — 2026-11-16

### Added

- First public release of the Blamdom Launcher — a fork of
  [Prism Launcher](https://prismlauncher.org) (GPL-3.0) with full
  Prism feature set: Minecraft, Modrinth/CurseForge, instance management.
- **Blamdom section** in the launcher: fetches our packs straight from
  mine.blamdom.dev (replaces the FTB section).
- Our own Microsoft app registration for Mojang/MSA login
  (Mojang-enforcement approved).
- Self-updater points at `blamdom/blamdom-launcher` — updates come from us.
- Login success page points at mine.blamdom.dev.
- Java downloader enabled on Linux.
- First self-contained Linux x86_64 build (CI, Qt 6.9.3).

### Changed

- Full de-Prism: name, icons, desktop file, and our own data directory
  (`~/.local/share/BlamdomLauncher`) so it never shares settings with a
  real Prism install.
