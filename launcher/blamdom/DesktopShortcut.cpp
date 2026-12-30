#include "blamdom/DesktopShortcut.h"

#include "settings/SettingsObject.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QtGlobal>
#include <QDebug>

#ifdef Q_OS_WIN

#include <windows.h>
#include <initguid.h>  // define (not just declare) the GUIDs used below
#include <objidl.h>
#include <shlguid.h>
#include <shlobj.h>
#include <shobjidl.h>

namespace {

QString desktopFolder()
{
    // The known-folder API is the only reliable way: on OneDrive-redirected
    // machines %USERPROFILE%\Desktop is not where the Desktop icon lives.
    QString path;
    PWSTR wpath = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &wpath))) {
        path = QString::fromWCharArray(wpath);
        CoTaskMemFree(wpath);
    }
    if (path.isEmpty()) {
        path = qEnvironmentVariable("USERPROFILE") + QStringLiteral("/Desktop");
    }
    return path;
}

}  // namespace

namespace Blamdom {

void ensureDesktopShortcut(SettingsObject* settings)
{
    if (!settings) {
        return;
    }
    settings->registerSetting("DesktopShortcutCreated", false);
    if (settings->get("DesktopShortcutCreated").toBool()) {
        return;
    }

    const QString shortcutPath = QDir(desktopFolder()).filePath(QStringLiteral("Blamdom Launcher.lnk"));
    if (!QFileInfo::exists(shortcutPath)) {
        const QString exePath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        const QString exeDir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());

        // Qt leaves the GUI thread uninitialized for COM; S_OK means we own the
        // pairing, anything else (S_FALSE, RPC_E_CHANGED_MODE) means someone
        // else does and we must not uninitialize.
        const HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

        QString nativeShortcut = QDir::toNativeSeparators(shortcutPath);
        HRESULT hr = E_FAIL;
        IShellLink* link = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLink,
                                       reinterpret_cast<void**>(&link)))) {
            link->SetPath(reinterpret_cast<LPCWSTR>(exePath.utf16()));
            link->SetWorkingDirectory(reinterpret_cast<LPCWSTR>(exeDir.utf16()));
            link->SetIconLocation(reinterpret_cast<LPCWSTR>(exePath.utf16()), 0);  // embedded app icon
            link->SetDescription(L"Blamdom Launcher");
            IPersistFile* persistFile = nullptr;
            if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&persistFile)))) {
                hr = persistFile->Save(reinterpret_cast<LPCOLESTR>(nativeShortcut.utf16()), TRUE);
                persistFile->Release();
            }
            link->Release();
        }
        if (coHr == S_OK) {
            CoUninitialize();
        }

        if (SUCCEEDED(hr)) {
            qDebug() << "Created desktop shortcut:" << shortcutPath;
        } else {
            qWarning() << "Could not create the desktop shortcut (hr = 0x" << Qt::hex << static_cast<unsigned>(hr) << ").";
        }
    }

    // Marker either way: never retry on every start, never re-add a shortcut
    // the user deliberately deleted.
    settings->set("DesktopShortcutCreated", true);
}

}  // namespace Blamdom

#else  // not Windows: nothing to do, kept as a no-op so the call site needs no guards beyond the include

namespace Blamdom {
void ensureDesktopShortcut(SettingsObject* /*settings*/) {}
}  // namespace Blamdom

#endif
