// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Blamdom Launcher - Minecraft Launcher
 *  A fork of Prism Launcher with the Blamdom section: our packs, our mods, our launcher.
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

#include "BlamdomPage.h"
#include "ui_BlamdomPage.h"

#include <QAbstractItemView>
#include <QDateTime>
#include <QDesktopServices>
#include <QDirIterator>
#include <QFileInfo>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLocale>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStandardItemModel>
#include <QUrl>

#include <functional>

#include "Application.h"
#include "FileSystem.h"
#include "InstanceImportTask.h"
#include "InstanceList.h"
#include "SysInfo.h"
#include "java/JavaInstall.h"
#include "java/JavaInstallList.h"
#include "java/download/ArchiveDownloadTask.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "minecraft/VersionFile.h"
#include "minecraft/mod/MetadataHandler.h"
#include "modplatform/blamdom/ModUpdateTask.h"
#include "net/ApiRequest.h"
#include "net/ChecksumValidator.h"
#include "net/NetJob.h"
#include "settings/SettingsObject.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/dialogs/ProgressDialog.h"

namespace {

QByteArray humanSize(qint64 bytes)
{
    if (bytes >= 1024 * 1024) {
        return QStringLiteral("%1 MB").arg(QString::number(bytes / (1024.0 * 1024.0), 'f', 1)).toUtf8();
    }
    if (bytes >= 1024) {
        return QStringLiteral("%1 KB").arg(QString::number(bytes / 1024.0, 'f', 0)).toUtf8();
    }
    return QStringLiteral("%1 B").arg(bytes).toUtf8();
}

//! Recursively visit every file under a mods folder.
void forModsFiles(const QString& dir, const std::function<void(const QFileInfo&)>& fn)
{
    QDirIterator it(dir, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    while (it.hasNext()) {
        fn(it.nextFileInfo());
    }
}

//! "fabric" -> "Fabric"
QString loaderName(QString loader)
{
    if (!loader.isEmpty()) {
        loader[0] = loader[0].toUpper();
    }
    return loader;
}

QString niceDate(const QString& iso)
{
    const QDate date = QDate::fromString(iso.left(10), Qt::ISODate);
    return date.isValid() ? QLocale().toString(date, "d MMM yyyy") : iso;
}

//! Picture of the mod's spot on the island. Mods newer than this launcher get the campfire view.
QPixmap modPicture(const QString& id, const QSize& size, qreal dpr)
{
    QImage image(QStringLiteral(":/blamdom/mods/%1.jpg").arg(id));
    if (image.isNull()) {
        image = QImage(":/blamdom/mods/hero.jpg");
    }
    const QSize target = size * dpr;
    image = image.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QPixmap out(target);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(QPointF(0, 0), QSizeF(target)), 9 * dpr, 9 * dpr);
    p.setClipPath(clip);
    p.drawImage((target.width() - image.width()) / 2, (target.height() - image.height()) / 2, image);
    p.end();
    out.setDevicePixelRatio(dpr);
    return out;
}

}  // namespace

BlamdomPage::BlamdomPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_ui(new Ui::BlamdomPage), m_dialog(dialog)
{
    m_ui->setupUi(this);

    auto* model = new QStandardItemModel(0, 2, this);
    model->setHorizontalHeaderLabels({ tr("Pack"), tr("Version") });
    m_ui->packView->setModel(model);
    m_ui->packView->setRootIsDecorated(false);
    m_ui->packView->setUniformRowHeights(true);
    m_ui->searchEdit->hide();
    m_ui->packView->hide();
    // for themes without our stylesheet
    QFont title = font();
    title.setBold(true);
    title.setPointSize(font().pointSize() + 10);
    m_ui->packTitle->setFont(title);
    title.setPointSize(font().pointSize() + 4);
    m_ui->modsHeader->setFont(title);
    for (auto* button : { m_ui->updateButton, m_ui->javaButton }) {
        button->setFixedHeight(38);
        button->setAutoDefault(false);
        button->hide();
    }
    m_ui->modsUpdateButton->setAutoDefault(false);
    m_ui->modsUpdateButton->hide();

    connect(m_ui->searchEdit, &QLineEdit::textChanged, this, &BlamdomPage::onSearchChanged);
    connect(m_ui->packView->selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex&, const QModelIndex&) { onSelectionChanged(); });
    // No connectSlotsByName here — wire the status-row buttons explicitly.
    connect(m_ui->updateButton, &QPushButton::clicked, this, &BlamdomPage::onUpdateButton_clicked);
    connect(m_ui->javaButton, &QPushButton::clicked, this, &BlamdomPage::onJavaButton_clicked);
    connect(m_ui->modsUpdateButton, &QPushButton::clicked, this, &BlamdomPage::onModsUpdateButton_clicked);
}

BlamdomPage::~BlamdomPage()
{
    delete m_ui;
}

void BlamdomPage::retranslate()
{
    m_ui->retranslateUi(this);
    auto* model = qobject_cast<QStandardItemModel*>(m_ui->packView->model());
    if (model) {
        model->setHorizontalHeaderLabels({ tr("Pack"), tr("Version") });
    }
}

void BlamdomPage::openedImpl()
{
    // Re-fetch on every open: releases publish while the launcher runs, and
    // keeping the first session's catalog would hide them until a restart
    // (the documented contract is "fetched fresh on every open of the page").
    if (m_loaded) {
        m_loaded = false;
    }
    refresh();
}

void BlamdomPage::closedImpl()
{
    if (m_packsJob) {
        m_packsJob->abort();
    }
    if (m_modsJob) {
        m_modsJob->abort();
    }
}

void BlamdomPage::refresh()
{
    if (m_loaded || m_packsJob || m_modsJob) {
        return;
    }

    showMessage(tr("Loading…"), tr("Getting the list from mine.blamdom.dev."));

    auto [packsJob, packsResponse] = Blamdom::BlamdomAPI::fetchPacks();
    QObject::connect(packsJob.get(), &NetJob::succeeded, this, [this, packsResponse] { packsLoaded(packsResponse); });
    QObject::connect(packsJob.get(), &NetJob::failed, this,
                     [this](const QString& reason) { requestFailed(tr("Failed to load packs: %1").arg(reason)); });
    m_packsJob = packsJob;
    m_packsJob->start();

    auto [modsJob, modsResponse] = Blamdom::BlamdomAPI::fetchMods();
    QObject::connect(modsJob.get(), &NetJob::succeeded, this, [this, modsResponse] { modsLoaded(modsResponse); });
    QObject::connect(modsJob.get(), &NetJob::failed, this,
                     [this](const QString& reason) { qDebug() << "Blamdom: mods manifest failed:" << reason; });
    m_modsJob = modsJob;
    m_modsJob->start();
}

void BlamdomPage::packsLoaded(QByteArray* response)
{
    m_packsJob.reset();
    m_packs = Blamdom::BlamdomAPI::parsePacks(std::move(*response));
    m_installed = Blamdom::BlamdomAPI::findInstalled(m_packs);
    m_loaded = true;
    // One pack needs no list, a handful needs no search.
    m_ui->packView->setVisible(m_packs.size() > 1);
    m_ui->searchEdit->setVisible(m_packs.size() > 6);
    applyFilter();
    if (m_packs.isEmpty()) {
        showMessage(tr("No packs yet"), tr("The next one shows up here as soon as it is published."));
    }
    if (!m_mods.isEmpty()) {
        resolveLocalMods();
    }
}

void BlamdomPage::modsLoaded(QByteArray* response)
{
    m_modsJob.reset();
    const QByteArray raw = std::move(*response);
    m_mods = Blamdom::BlamdomAPI::parseMods(raw);
    // Keep the shared in-memory catalog in sync with what the page shows, so
    // other code paths (pack import, the update-check dialog) resolve our mods
    // without fetching again.
    Blamdom::BlamdomAPI::setCachedMods(raw);

    showMods();

    if (m_loaded) {
        resolveLocalMods();
    }
}

void BlamdomPage::requestFailed(const QString& reason)
{
    m_packsJob.reset();
    showMessage(tr("Couldn't reach mine.blamdom.dev"), tr("Check your connection and open this page again.") + QStringLiteral("\n") + reason);
}

void BlamdomPage::showMessage(const QString& title, const QString& text)
{
    m_ui->packTitle->setText(title);
    m_ui->packMeta->clear();
    m_ui->packDescription->setText(text);
    m_ui->packStatusLabel->clear();
    m_ui->javaStatusLabel->clear();
    m_ui->updateButton->hide();
    m_ui->javaButton->hide();
}

void BlamdomPage::showMods()
{
    qDeleteAll(m_modCards);
    m_modCards.clear();
    m_ui->modsHeader->setVisible(!m_mods.isEmpty());

    for (const auto& mod : m_mods) {
        auto* card = new QFrame;
        card->setProperty("card", true);
        auto* row = new QHBoxLayout(card);
        row->setContentsMargins(10, 10, 12, 10);
        row->setSpacing(14);

        auto* picture = new QLabel;
        picture->setPixmap(modPicture(mod.id, { 132, 104 }, devicePixelRatioF()));
        picture->setFixedSize(132, 104);
        row->addWidget(picture, 0, Qt::AlignTop);

        auto* column = new QVBoxLayout;
        column->setSpacing(3);
        auto* name = new QLabel(mod.name);
        name->setObjectName("cardTitle");
        auto* facts = new QLabel(QStringLiteral("%1  ·  %2 %3").arg(mod.version, mod.minecraft, loaderName(mod.loader)));
        facts->setProperty("muted", true);
        auto* text = new QLabel(mod.description);
        text->setWordWrap(true);
        text->setTextFormat(Qt::PlainText);
        const QString page = QStringLiteral("%1/mods/%2/").arg(Blamdom::BlamdomAPI::PROD_URL, mod.id);
        auto* links = new QLabel(QStringLiteral("<a href=\"%1\">%2</a> &nbsp;&nbsp; <a href=\"%3\">%4</a>")
                                     .arg(mod.download.toHtmlEscaped(),
                                          tr("Download (%1)").arg(QString::fromUtf8(humanSize(mod.sizeBytes))), page.toHtmlEscaped(),
                                          tr("What it does")));
        links->setOpenExternalLinks(true);
        column->addWidget(name);
        column->addWidget(facts);
        column->addWidget(text);
        column->addStretch(1);
        column->addWidget(links);
        row->addLayout(column, 1);
        m_modCards.append(card);
    }
    arrangeMods();
}

void BlamdomPage::arrangeMods()
{
    // two columns when there is room, one in a narrow window
    const int columns = width() < 760 ? 1 : 2;
    for (int i = 0; i < m_modCards.size(); ++i) {
        m_ui->modsGrid->removeWidget(m_modCards[i]);
        m_ui->modsGrid->addWidget(m_modCards[i], i / columns, i % columns);
    }
    m_ui->modsGrid->setColumnStretch(1, columns - 1);
}

void BlamdomPage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    arrangeMods();
}

void BlamdomPage::onSearchChanged()
{
    applyFilter();
}

void BlamdomPage::applyFilter()
{
    auto* model = qobject_cast<QStandardItemModel*>(m_ui->packView->model());
    if (!model) {
        return;
    }

    const QString term = m_ui->searchEdit->text().trimmed().toLower();
    model->removeRows(0, model->rowCount());

    for (const auto& p : m_packs) {
        const QString hay = (p.name + " " + p.description + " " + p.minecraft).toLower();
        if (!term.isEmpty() && !hay.contains(term)) {
            continue;
        }
        auto* nameItem = new QStandardItem(p.name);
        nameItem->setData(p.name, Qt::UserRole);
        auto* verItem = new QStandardItem(QStringLiteral("v%1 · MC %2").arg(p.version, p.minecraft));
        model->appendRow({ nameItem, verItem });
    }

    // Blamdom fork: keep a selection so the details panel and the dialog's OK
    // button are ready immediately (upstream leaves the list unselected, which
    // left the panel stuck on "Loading…" and OK disabled).
    if (model->rowCount() > 0 && !m_ui->packView->currentIndex().isValid()) {
        m_ui->packView->setCurrentIndex(model->index(0, 0));
    }
    // Drive the details + suggested-pack from the current selection. (A
    // programmatic setCurrentIndex doesn't always emit currentChanged.)
    if (m_ui->packView->currentIndex().isValid()) {
        onSelectionChanged();
    }
}

void BlamdomPage::onSelectionChanged()
{
    auto* model = qobject_cast<QStandardItemModel*>(m_ui->packView->model());
    const auto idx = m_ui->packView->currentIndex();
    m_selected = {};
    if (model && idx.isValid()) {
        const auto name = model->itemFromIndex(model->index(idx.row(), 0))->data(Qt::UserRole).toString();
        for (const auto& p : m_packs) {
            if (p.name == name) {
                m_selected = p;
                break;
            }
        }
    }

    if (m_selected.name.isEmpty()) {
        showMessage(tr("Pick a pack"), tr("Choose one above to see what is in it."));
    } else {
        m_ui->packTitle->setText(m_selected.name);
        m_ui->packMeta->setText(QStringLiteral("%1   ·   Minecraft %2 %3   ·   %4   ·   %5")
                                    .arg(m_selected.version, m_selected.minecraft, loaderName(m_selected.loader), niceDate(m_selected.released),
                                         QString::fromUtf8(humanSize(m_selected.sizeBytes))));
        m_ui->packDescription->setText(m_selected.description);
        m_ui->packDescription->setToolTip(QStringLiteral("sha256: ") + m_selected.sha256);
    }

    suggestCurrent();
    updatePackStatus();
}

Blamdom::InstalledPack BlamdomPage::installedFor(const Blamdom::Pack& pack) const
{
    for (const auto& ip : m_installed) {
        if (ip.packName == pack.name) {
            return ip;
        }
    }
    return {};
}

int BlamdomPage::requiredJavaMajor(const QString& minecraft)
{
    // "1.20.1" → major 1, minor 20, patch 1
    const auto parts = minecraft.split('.');
    if (parts.size() < 2) {
        return 17;
    }
    const int major = parts[0].toInt();
    const int minor = parts[1].toInt();
    const int patch = parts.size() > 2 ? parts[2].section('.', 0, 0).toInt() : 0;
    if (major >= 26) {
        return 25;  // the year-based versions
    }
    if (major > 1) {
        return 21;
    }
    if (minor >= 21) {
        return 21;
    }
    if (minor == 20) {
        return patch >= 5 ? 21 : 17;
    }
    if (minor >= 17) {
        return 17;
    }
    return 8;
}

bool BlamdomPage::hasJavaMajor(int major)
{
    auto* javalist = APPLICATION->javalist();
    for (int i = 0; i < javalist->count(); ++i) {
        auto java = std::dynamic_pointer_cast<JavaInstall>(javalist->at(i));
        if (java && java->id.major() == major) {
            return true;
        }
    }
    return false;
}

void BlamdomPage::updatePackStatus()
{
    m_ui->updateButton->setVisible(false);
    m_ui->javaButton->setVisible(false);
    if (m_selected.name.isEmpty()) {
        m_ui->packStatusLabel->clear();
        m_ui->javaStatusLabel->clear();
        m_dialog->setAcceptAction(tr("Install"));
        return;
    }

    const auto installed = installedFor(m_selected);
    QString line;
    if (installed.instanceId.isEmpty()) {
    } else if (!installed.installedVersion.isEmpty() && installed.installedVersion == m_selected.version) {
        line = tr("Installed as <b>%1</b>, up to date.").arg(installed.instanceName.toHtmlEscaped());
    } else {
        // Behind the live catalog — or installed so the launcher lost track of
        // the version (old install, foreign import). The in-place update
        // works in both cases.
        const QString old = installed.installedVersion.isEmpty()
                                ? tr("version unknown")
                                : installed.installedVersion.toHtmlEscaped();
        line = tr("Installed as <b>%1</b> (%2).").arg(installed.instanceName.toHtmlEscaped(), old);
        m_ui->updateButton->setVisible(true);
        m_ui->updateButton->setText(tr("Update to %1").arg(m_selected.version));
    }
    m_ui->packStatusLabel->setText(line);
    m_ui->packStatusLabel->setVisible(!line.isEmpty());
    // Already installed: a second copy is possible, but should not be the obvious thing to press.
    const bool fresh = installed.instanceId.isEmpty();
    if (isOpened) {
        m_dialog->setAcceptAction(fresh ? tr("Install") : tr("Install a second copy"), fresh);
    }

    // Java requirement for this pack's Minecraft version, on its own line.
    const int major = requiredJavaMajor(m_selected.minecraft);
    auto* javalist = APPLICATION->javalist();
    auto* settings = APPLICATION->settings();
    if (settings->get("AutomaticJavaDownload").toBool() && settings->get("AutomaticJavaSwitch").toBool()) {
        m_ui->javaStatusLabel->clear();  // the launcher fetches the right Java by itself on first launch
    } else if (javalist->isLoaded()) {
        if (hasJavaMajor(major)) {
            m_ui->javaStatusLabel->clear();  // nothing to do, nothing to say
        } else {
            m_ui->javaStatusLabel->setText(tr("Needs Java %1, which isn't installed yet.").arg(major));
            m_ui->javaButton->setVisible(true);
        }
    } else {
        m_ui->javaStatusLabel->setText(QString());
        auto task = javalist->getLoadTask();
        QObject::connect(task.get(), &Task::finished, this, [this] { updatePackStatus(); });
        if (!task->isRunning()) {
            task->start();
        }
    }
}

void BlamdomPage::onUpdateButton_clicked()
{
    const auto installed = installedFor(m_selected);
    if (installed.instanceId.isEmpty() || m_updateJob) {
        return;
    }

    QString text = tr("This updates the installed pack to <b>v%1</b> in place.<br>"
                      "Your saves and settings are kept; pack files are updated and "
                      "old versions of pack files are removed.")
                       .arg(m_selected.version.toHtmlEscaped());
    if (const auto news = Blamdom::BlamdomAPI::changesSince(m_selected.history, installed.installedVersion); !news.isEmpty()) {
        QStringList escaped;
        for (const auto& line : news) {
            escaped << line.toHtmlEscaped();
        }
        text += tr("<br><br><b>What you'll get:</b><br>• %1").arg(escaped.join(QStringLiteral("<br>• ")));
    }

    auto* question = CustomMessageBox::selectable(this, tr("Update %1?").arg(m_selected.name), text, QMessageBox::NoIcon,
                                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    question->button(QMessageBox::Yes)->setText(tr("Update"));
    question->button(QMessageBox::No)->setText(tr("Not now"));
    if (question->exec() != QMessageBox::Yes) {
        return;
    }
    runUpdate(installed);
}

void BlamdomPage::runUpdate(const Blamdom::InstalledPack& installed)
{
    auto* inst = APPLICATION->instances()->getInstanceById(installed.instanceId);
    if (!inst) {
        m_ui->packStatusLabel->setText(tr("The installed instance is no longer available."));
        return;
    }

    // With original_instance_id set, the stock Modrinth import reuses the
    // existing instance: files whose hash is unchanged are skipped, files
    // the old pack installed and the new one dropped are removed, and the
    // pack's overrides are re-applied. That is the whole update.
    QMap<QString, QString> extra;
    extra.insert("pack_id", m_selected.name);
    extra.insert("pack_version_id", m_selected.version);
    extra.insert("original_instance_id", installed.instanceId);

    auto* task = new InstanceImportTask(QUrl(m_selected.download), true, this, extra);
    task->setName(inst->name());
    task->setGroup(APPLICATION->instances()->getInstanceGroup(installed.instanceId));
    task->setIcon(inst->iconKey());
    task->setConfirmUpdate(false);  // the user already clicked Update

    m_updateJob = Task::Ptr(APPLICATION->instances()->wrapInstanceTask(task));

    QObject::connect(m_updateJob.get(), &Task::failed, this, [this](const QString& reason) {
        m_ui->packStatusLabel->setText(tr("Update failed: %1").arg(reason.toHtmlEscaped()));
        CustomMessageBox::selectable(this, tr("Update failed"), reason, QMessageBox::Critical)->show();
    });
    QObject::connect(m_updateJob.get(), &Task::succeeded, this, [this, installed] {
        m_installed = Blamdom::BlamdomAPI::findInstalled(m_packs);
        updatePackStatus();
        QString text = tr("%1 is now on <b>v%2</b>.").arg(m_selected.name.toHtmlEscaped(), m_selected.version.toHtmlEscaped());
        // What the update actually shipped — from the manifest's own history, so
        // the user can read the notes after the fact without opening a browser.
        if (const auto news = Blamdom::BlamdomAPI::changesSince(m_selected.history, installed.installedVersion); !news.isEmpty()) {
            QStringList escaped;
            for (const auto& line : news) {
                escaped << line.toHtmlEscaped();
            }
            text += tr("<br><br><b>What shipped:</b><br>• %1").arg(escaped.join(QStringLiteral("<br>• ")));
        }
        CustomMessageBox::selectable(this, tr("Pack updated"), text, QMessageBox::Information)->show();
    });

    m_ui->updateButton->setEnabled(false);
    m_ui->packStatusLabel->setText(tr("Updating to <b>v%1</b>… (saves and settings are kept)").arg(m_selected.version.toHtmlEscaped()));

    ProgressDialog pg(this);
    pg.showSkipButton();
    pg.execWithTask(m_updateJob.get());
    m_updateJob.reset();
}

void BlamdomPage::resolveLocalMods()
{
    m_modUpdates.clear();
    if (m_mods.isEmpty() || m_installed.isEmpty()) {
        updateModsStatus();
        return;
    }

    for (const auto& ip : m_installed) {
        auto* inst = APPLICATION->instances()->getInstanceById(ip.instanceId);
        if (!inst) {
            continue;
        }
        const QString modsDir = inst->modsRoot();
        QDir mods(modsDir);
        if (!mods.exists()) {
            continue;
        }
        const QDir indexDir(FS::PathCombine(modsDir, ".index"));

        // Sweep temp names left behind by a crashed mod update (the old jar
        // itself is never lost — these are just the staging/backup names).
        forModsFiles(modsDir, [](const QFileInfo& entry) {
            const QString fn = entry.fileName();
            if (fn.endsWith(QStringLiteral(".update-new")) || fn.endsWith(QStringLiteral(".update-old"))) {
                QFile::remove(entry.filePath());
            }
        });

        forModsFiles(modsDir, [&](const QFileInfo& entry) {
            const auto* mod = Blamdom::BlamdomAPI::matchModFile(m_mods, entry.fileName());
            if (!mod) {
                return;
            }

            // (a) Our own mod with no (or a foreign) provider entry: write the
            //     Blamdom metadata so the mod list shows "Blamdom", never "Unknown".
            auto meta = Metadata::get(indexDir, mod->id);
            if (!meta.isValid() || meta.provider != ModPlatform::ResourceProvider::BLAMDOM) {
                meta = Blamdom::BlamdomAPI::buildModMetadata(*mod, entry.fileName());
                Blamdom::BlamdomAPI::writeModMetadata(indexDir, meta);
            }

            // (b) Installed file behind the live catalog?
            const QString installedVer = Blamdom::BlamdomAPI::modFileVersion(mod->id, entry.fileName());
            if (Blamdom::BlamdomAPI::isNewerVersion(mod->version, installedVer)) {
                ModUpdate up;
                up.instanceId = inst->id();
                up.instanceName = inst->name();
                up.mod = *mod;
                up.fileName = mods.relativeFilePath(entry.filePath());
                up.oldVersion = installedVer;
                m_modUpdates.append(up);
            }
        });
    }
    updateModsStatus();
}

void BlamdomPage::updateModsStatus()
{
    m_ui->modsUpdateButton->setVisible(false);
    if (m_modUpdates.isEmpty()) {
        if (m_installed.isEmpty()) {
            m_ui->modsStatusLabel->clear();
        } else {
            m_ui->modsStatusLabel->setText(tr("Up to date in your installed packs."));
        }
        return;
    }

    QStringList lines;
    for (const auto& up : m_modUpdates) {
        lines << tr("%1 on “%2”: v%3 → v%4")
                     .arg(up.mod.name.toHtmlEscaped(), up.instanceName.toHtmlEscaped(),
                          up.oldVersion.isEmpty() ? QStringLiteral("?") : up.oldVersion.toHtmlEscaped(), up.mod.version.toHtmlEscaped());
    }
    m_ui->modsStatusLabel->setText(tr("<b>Updates available:</b> %1").arg(lines.join(QStringLiteral(" · "))));
    m_ui->modsUpdateButton->setVisible(true);
    if (m_modUpdates.size() == 1) {
        m_ui->modsUpdateButton->setText(tr("Update %1 to v%2").arg(m_modUpdates.first().mod.name, m_modUpdates.first().mod.version));
    } else {
        m_ui->modsUpdateButton->setText(tr("Update %1 mods to latest").arg(m_modUpdates.size()));
    }
}

void BlamdomPage::onModsUpdateButton_clicked()
{
    if (m_modUpdates.isEmpty() || m_modUpdateJob) {
        return;
    }

    QString what;
    if (m_modUpdates.size() == 1) {
        what = tr("This updates <b>%1</b> to <b>v%2</b> in place.<br>Jar is verified against the sha256 in our catalog.")
                   .arg(m_modUpdates.first().mod.name.toHtmlEscaped(), m_modUpdates.first().mod.version.toHtmlEscaped());
        if (const auto news = Blamdom::BlamdomAPI::changesSince(m_modUpdates.first().mod.releases, m_modUpdates.first().oldVersion, 1);
            !news.isEmpty()) {
            what += tr("<br><br><b>What's new:</b> %1").arg(news.first().toHtmlEscaped());
        }
    } else {
        QStringList lines;
        for (const auto& up : m_modUpdates) {
            QString line = tr("%1 (v%2 → v%3)").arg(up.mod.name).arg(up.oldVersion).arg(up.mod.version);
            if (const auto news = Blamdom::BlamdomAPI::changesSince(up.mod.releases, up.oldVersion, 1); !news.isEmpty()) {
                line += QStringLiteral(" — ") + news.first().toHtmlEscaped();
            }
            lines << line;
        }
        what = tr("This updates <b>%1</b> mods in place:<br>%2<br>Each jar is verified against the sha256 in our catalog.")
                   .arg(m_modUpdates.size())
                   .arg(lines.join(QStringLiteral("<br>")));
    }

    auto response =
        CustomMessageBox::selectable(this, tr("Update Blamdom mods?"), what, QMessageBox::Question, QMessageBox::Yes | QMessageBox::No)
            ->exec();
    if (response != QMessageBox::Yes) {
        return;
    }
    runModUpdates();
}

void BlamdomPage::runModUpdates()
{
    m_pendingMods = m_modUpdates;
    m_ui->modsUpdateButton->setEnabled(false);
    startNextModUpdate();
}

void BlamdomPage::startNextModUpdate()
{
    if (m_pendingMods.isEmpty()) {
        m_modUpdateJob.reset();
        m_ui->modsUpdateButton->setEnabled(true);
        m_ui->modsStatusLabel->setText(tr("Our mods are up to date."));
        m_modUpdates.clear();
        CustomMessageBox::selectable(this, tr("Mods updated"), tr("Your Blamdom mods are up to date."), QMessageBox::Information)->show();
        return;
    }

    auto up = m_pendingMods.takeFirst();

    auto* inst = APPLICATION->instances()->getInstanceById(up.instanceId);
    const QString modsDir = inst ? inst->modsRoot() : QString();
    const QString oldPath = FS::PathCombine(modsDir, up.fileName);

    if (!inst || !QFile::exists(oldPath)) {
        m_ui->modsStatusLabel->setText(tr("Update failed: the installed file of %1 is missing.").arg(up.mod.name.toHtmlEscaped()));
        CustomMessageBox::selectable(this, tr("Mod update failed"),
                                     tr("Could not find <b>%1</b> in the instance “%2” — it may have been removed.")
                                         .arg(up.mod.name.toHtmlEscaped(), up.instanceName.toHtmlEscaped()),
                                     QMessageBox::Critical)
            ->show();
        m_pendingMods.clear();
        m_ui->modsUpdateButton->setEnabled(true);
        return;
    }

    m_ui->modsStatusLabel->setText(
        tr("Updating <b>%1</b> to <b>v%2</b>…").arg(up.mod.name.toHtmlEscaped(), up.mod.version.toHtmlEscaped()));
    m_ui->modsUpdateButton->setEnabled(false);

    m_modUpdateJob = makeShared<Blamdom::ModUpdateTask>(up.mod, oldPath, FS::PathCombine(modsDir, QStringLiteral(".index")));
    QObject::connect(m_modUpdateJob.get(), &Task::failed, this, [this, up](const QString& reason) {
        m_modUpdateJob.reset();
        m_ui->modsStatusLabel->setText(tr("Update failed: %1").arg(reason.toHtmlEscaped()));
        CustomMessageBox::selectable(this, tr("Mod update failed"), reason, QMessageBox::Critical)->show();
        m_pendingMods.clear();
        m_ui->modsUpdateButton->setEnabled(true);
    });
    QObject::connect(m_modUpdateJob.get(), &Task::succeeded, this, [this, up]() {
        m_modUpdateJob.reset();
        m_ui->modsStatusLabel->setText(tr("%1 is now on <b>v%2</b>.").arg(up.mod.name.toHtmlEscaped(), up.mod.version.toHtmlEscaped()));
        startNextModUpdate();
    });
    QObject::connect(m_modUpdateJob.get(), &Task::aborted, this, [this]() {
        m_modUpdateJob.reset();
        m_pendingMods.clear();
        m_ui->modsUpdateButton->setEnabled(true);
    });

    ProgressDialog pg(this);
    pg.showSkipButton();
    pg.execWithTask(m_modUpdateJob.get());
}

void BlamdomPage::onJavaButton_clicked()
{
    if (m_selected.name.isEmpty() || m_javaJob) {
        return;
    }
    downloadTemurin(requiredJavaMajor(m_selected.minecraft));
}

void BlamdomPage::downloadTemurin(int major)
{
    const QString majorId = QStringLiteral("java%1").arg(major);
    m_ui->javaButton->setEnabled(false);
    m_ui->javaStatusLabel->setText(tr("Loading the Temurin list…"));

    auto job = APPLICATION->metadataIndex()->loadVersion("net.adoptium.java", majorId);
    if (!job) {
        m_ui->javaButton->setEnabled(true);
        m_ui->javaStatusLabel->setText(tr("Couldn't load the Java version list."));
        return;
    }

    QObject::connect(job.get(), &Task::succeeded, this, [this, major, majorId] {
        auto ver = APPLICATION->metadataIndex()->get("net.adoptium.java")->getVersion(majorId);
        const auto arch = SysInfo::getSupportedJavaArchitecture();
        if (!ver->isLoaded() || !ver->data() || arch.isEmpty()) {
            m_ui->javaButton->setEnabled(true);
            m_ui->javaStatusLabel->setText(tr("No Temurin %1 metadata available for this system.").arg(major));
            return;
        }

        // Newest JRE for this system (fall back to a JDK if there is no JRE).
        auto newer = [](const Java::MetadataPtr& a, const Java::MetadataPtr& b) {
            if (a->version.major() != b->version.major())
                return a->version.major() > b->version.major();
            if (a->version.minor() != b->version.minor())
                return a->version.minor() > b->version.minor();
            return a->version.security() > b->version.security();
        };
        Java::MetadataPtr jre, jdk;
        for (const auto& rt : ver->data()->runtimes) {
            if (rt->runtimeOS != arch) {
                continue;
            }
            if (rt->packageType == "jre" && (!jre || newer(rt, jre))) {
                jre = rt;
            } else if (rt->packageType == "jdk" && (!jdk || newer(rt, jdk))) {
                jdk = rt;
            }
        }
        auto pick = jre ? jre : jdk;
        if (!pick) {
            m_ui->javaButton->setEnabled(true);
            m_ui->javaStatusLabel->setText(tr("No Temurin %1 build for this system (%2).").arg(QString::number(major), arch));
            return;
        }

        m_ui->javaStatusLabel->setText(
            tr("Downloading <b>%1</b> (Eclipse Temurin %2, ~45 MB)…").arg(pick->m_name.toHtmlEscaped(), QString::number(major)));
        auto dl = makeShared<Java::ArchiveDownloadTask>(pick->url, FS::PathCombine(APPLICATION->javaPath(), pick->m_name),
                                                        pick->checksumType, pick->checksumHash);

        QObject::connect(dl.get(), &Task::failed, this, [this](const QString& reason) {
            m_ui->javaButton->setEnabled(true);
            m_ui->javaStatusLabel->setText(tr("Java download failed: %1").arg(reason.toHtmlEscaped()));
            CustomMessageBox::selectable(this, tr("Java download failed"), reason, QMessageBox::Warning)->show();
        });
        QObject::connect(dl.get(), &Task::succeeded, this, [this, major] {
            // Make sure the launcher picks the new installation up, then
            // re-render the status line (it will show "Java N: found").
            auto refresh = APPLICATION->javalist()->getLoadTask(true);
            QObject::connect(refresh.get(), &Task::finished, this, [this] { updatePackStatus(); });
            if (!refresh->isRunning()) {
                refresh->start();
            }
            CustomMessageBox::selectable(this, tr("Java installed"),
                                         tr("Eclipse Temurin %1 is installed. You can launch the game now.").arg(major),
                                         QMessageBox::Information)
                ->show();
        });

        m_javaJob = dl;
        ProgressDialog pg(this);
        pg.showSkipButton();
        pg.execWithTask(dl.get());
        m_javaJob.reset();
        m_ui->javaButton->setEnabled(true);
    });
    QObject::connect(job.get(), &Task::failed, this, [this](const QString& reason) {
        m_ui->javaButton->setEnabled(true);
        m_ui->javaStatusLabel->setText(tr("Couldn't load the Java list: %1").arg(reason.toHtmlEscaped()));
        CustomMessageBox::selectable(this, tr("Java list unavailable"), reason, QMessageBox::Warning)->show();
    });
    m_javaJob = job;
    if (!job->isRunning()) {
        job->start();
    }
}

void BlamdomPage::suggestCurrent()
{
    if (!isOpened || m_selected.name.isEmpty()) {
        m_dialog->setSuggestedPack();
        return;
    }

    // Our packs ship as .mrpack (Modrinth pack format) from our own host.
    // The stock import task downloads and installs it — no third party involved.
    m_dialog->setSuggestedPack(m_selected.name, new InstanceImportTask(QUrl(m_selected.download), false, this));
    m_dialog->setSuggestedIcon("default");
}

void BlamdomPage::setSearchTerm(QString term)
{
    m_ui->searchEdit->setText(term);
}

QString BlamdomPage::getSerachTerm() const
{
    return m_ui->searchEdit->text();
}
