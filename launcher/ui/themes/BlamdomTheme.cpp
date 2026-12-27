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

#include "BlamdomTheme.h"

#include <QApplication>
#include <QDebug>
#include <QFontDatabase>

namespace {
// "Cozy Night" palette (design direction B, approved by Dominic, Nov 2026):
// midnight-teal surfaces with an ember-amber primary action; the green cube stays for brand.
constexpr const char* kBg = "#0a1418";      // base: window, instance list (darkest)
constexpr const char* kBg2 = "#0a1418";     // window
constexpr const char* kSurf = "#13262d";    // rows, buttons, inputs
constexpr const char* kSurf2 = "#183139";   // hover surface
constexpr const char* kPanel = "#0e1b20";   // toolbar, status bar, sidebar, menus
constexpr const char* kPanel2 = "#13262d";  // buttons (== surface)
constexpr const char* kLine = "#1e3a42";
constexpr const char* kLine2 = "#27464f";
constexpr const char* kText = "#e7f0ea";
constexpr const char* kMuted = "#8fa8a0";
constexpr const char* kDim = "#587369";
constexpr const char* kAcc = "#f5a524";     // primary ember amber
constexpr const char* kAccH = "#ffc356";    // hover (brighter amber)
constexpr const char* kAccP = "#d97706";    // pressed (deeper amber)
constexpr const char* kOnAcc = "#241503";   // dark brown text on amber
constexpr const char* kSel = "#33301f";     // selected rows: the surface with a touch of ember
constexpr const char* kGreen = "#3ddc97";   // brand green (links, success)
}  // namespace

void BlamdomTheme::apply(bool initial)
{
    static const bool loaded = [] {
        bool ok = true;
        for (const char* file : { "Figtree-400", "Figtree-700", "Gabarito-700" }) {
            ok &= QFontDatabase::addApplicationFont(QStringLiteral(":/blamdom/fonts/%1.ttf").arg(QLatin1String(file))) != -1;
        }
        if (!ok) {
            qWarning() << "Blamdom fonts could not be loaded, using the system font";
        }
        return ok;
    }();
    if (loaded) {
        QFont font = QApplication::font();
        QStringList families{ "Figtree" };
        families << font.families();  // scripts Figtree doesn't cover
        families.removeDuplicates();
        font.setFamilies(families);
        QApplication::setFont(font);
    }
    FusionTheme::apply(initial);
}

QString BlamdomTheme::id()
{
    return "blamdom";
}

QString BlamdomTheme::name()
{
    return QObject::tr("Blamdom");
}

QString BlamdomTheme::tooltip()
{
    return QObject::tr("Cozy Night: midnight teal with ember-amber accents");
}

QPalette BlamdomTheme::colorScheme()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(kBg2));
    p.setColor(QPalette::WindowText, QColor(kText));
    p.setColor(QPalette::Base, QColor(kBg));
    p.setColor(QPalette::AlternateBase, QColor("#0d1a20"));
    p.setColor(QPalette::ToolTipBase, QColor(kSurf));
    p.setColor(QPalette::ToolTipText, QColor(kText));
    p.setColor(QPalette::Text, QColor(kText));
    p.setColor(QPalette::Button, QColor(kPanel2));
    p.setColor(QPalette::ButtonText, QColor(kText));
    p.setColor(QPalette::BrightText, QColor("#f4645c"));
    p.setColor(QPalette::Link, QColor(kGreen));
    p.setColor(QPalette::LinkVisited, QColor("#2a8f6a"));
    p.setColor(QPalette::Highlight, QColor(kAcc));
    p.setColor(QPalette::HighlightedText, QColor(kOnAcc));
    p.setColor(QPalette::PlaceholderText, QColor(kDim));
    // bevel colors Fusion derives frames from
    p.setColor(QPalette::Light, QColor(kLine2));
    p.setColor(QPalette::Midlight, QColor(kLine));
    p.setColor(QPalette::Mid, QColor(kLine));
    p.setColor(QPalette::Dark, QColor("#060d10"));
    p.setColor(QPalette::Shadow, QColor("#000000"));
    for (auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        p.setColor(QPalette::Disabled, role, QColor(kDim));
    }
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(kLine));
    p.setColor(QPalette::Disabled, QPalette::HighlightedText, QColor(kDim));
    return fadeInactive(p, fadeAmount(), fadeColor());
}

double BlamdomTheme::fadeAmount()
{
    return 0.4;
}

QColor BlamdomTheme::fadeColor()
{
    return QColor(kBg2);
}

bool BlamdomTheme::hasStyleSheet()
{
    return true;
}

QString BlamdomTheme::appStyleSheet()
{
    // Cozy Night: midnight-teal surfaces, ember-amber primary, 14px card rounding.
    const QString css = QStringLiteral(R"(
QToolTip { background: %PANEL%; color: %TEXT%; border: 1px solid %LINE2%; border-radius: 6px; padding: 4px 8px; }

QMainWindow, QDialog { background: %BG2%; }

QMenuBar { background: %PANEL%; border-bottom: 1px solid %LINE%; padding: 2px 4px; }
QMenuBar::item { background: transparent; padding: 6px 12px; border-radius: 6px; }
QMenuBar::item:selected { background: %SURF2%; }
QMenu { background: %PANEL%; border: 1px solid %LINE2%; border-radius: 10px; padding: 6px; }
QMenu::item { padding: 6px 28px 6px 14px; border-radius: 6px; }
QMenu::item:selected { background: %SURF2%; color: %TEXT%; }
QMenu::item:disabled { color: %DIM%; background: transparent; }
QMenu::separator { height: 1px; background: %LINE%; margin: 6px 8px; }

QToolBar { background: %PANEL%; border: none; border-bottom: 1px solid %LINE%; spacing: 4px; padding: 4px; }
QToolButton { background: transparent; border: 1px solid transparent; border-radius: 9px; padding: 5px 8px; }
QToolButton:hover { background: %SURF2%; border-color: %LINE2%; }
QToolButton:pressed { background: %SURF2%; border-color: %LINE2%; }
QToolButton:checked { background: %SURF2%; border-color: %LINE2%; }
QToolButton:disabled { color: %DIM%; }
QToolButton::menu-button { border: none; background: transparent; width: 16px; }
QToolButton[popupMode="1"] { padding-right: 18px; }
QToolButton[popupMode="2"] { padding-right: 24px; }
QToolButton::menu-indicator, QToolButton::menu-arrow { image: url(:/blamdom/chevron-down.svg); width: 12px; height: 12px; }
QToolButton::menu-indicator { subcontrol-origin: border; subcontrol-position: right center; right: 8px; }
/* primary call-to-action (Add Instance): ember-amber pill */
QToolButton[primary="true"] { background: %ACC%; color: %ONACC%; border: 1px solid %ACCH%; border-radius: 18px; padding: 6px 16px; font-weight: 700; }
QToolButton[primary="true"]:hover { background: %ACCH%; }
QToolButton[primary="true"]:pressed { background: %ACCP%; }
QToolButton[primary="true"]:disabled { background: %PANEL%; color: %DIM%; border-color: %LINE%; }
QToolBar::separator { background: %LINE%; width: 1px; margin: 4px 6px; }
/* long menus (server lists) scroll cleanly inside the rounded panel */
QMenu::scroller { background: %PANEL%; border: none; }
/* the instance-name label sizes itself to its text; borders/padding would clip it */
EditableLabel QTextEdit { border: none; padding: 0; background: transparent; }

/* sidebar action rows: full width, icon left, rounded, spaced */
#instanceToolBar { padding: 10px 8px; spacing: 2px; border: none; border-left: 1px solid %LINE%; }
#instanceToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: 9px; padding: 6px 12px; min-height: 24px; text-align: left; }
#instanceToolBar QToolButton:hover { background: %SURF2%; }
#instanceToolBar QToolButton:pressed { background: %SURF%; }
#instanceToolBar QToolButton:disabled { color: %DIM%; }

QDialogButtonBox { dialogbuttonbox-buttons-have-icons: 0; }
QPushButton { background: %SURF%; border: 1px solid %LINE2%; border-radius: 10px; padding: 6px 14px; min-height: 20px; }
QPushButton:hover { border-color: %ACC%; }
QPushButton:pressed { background: %SURF2%; }
QPushButton:focus { border-color: %ACCH%; }
QPushButton:default { background: %ACC%; color: %ONACC%; border: 1px solid %ACCH%; }
QPushButton:default:hover { background: %ACCH%; }
QPushButton:default:pressed { background: %ACCP%; }
QPushButton:disabled { background: %PANEL%; color: %DIM%; border-color: %LINE%; }

QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser, QSpinBox, QDoubleSpinBox, QComboBox {
    background: %SURF%; border: 1px solid %LINE2%; border-radius: 9px; padding: 5px 8px;
    selection-background-color: %ACC%; selection-color: %ONACC%;
}
/* large text areas (notes, logs) stay calm */
QPlainTextEdit, QTextEdit, QTextBrowser { background: %PANEL%; border-color: %LINE%; }
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border-color: %ACC%; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { color: %DIM%; background: %PANEL%; }
QComboBox QAbstractItemView { background: %PANEL%; border: 1px solid %LINE2%; selection-background-color: %SURF2%; selection-color: %TEXT%; outline: 0; padding: 4px; }

QAbstractItemView { background: %BG%; alternate-background-color: #0d1a20; border: 1px solid %LINE%; border-radius: 12px;
    selection-background-color: %SEL%; selection-color: %TEXT%; outline: 0; }
/* selection fades back when the window is not focused, so active items stand out */
QAbstractItemView:!active { selection-background-color: %SURF2%; selection-color: %TEXT%; }
/* hover states on lists/trees/tables (Fusion alone is nearly invisible on these surfaces);
   the hover:selected rules keep an already-selected row from losing its ember highlight */
QListView::item:hover, QTreeView::item:hover, QTableView::item:hover { background: %SURF2%; }
QListView::item:hover:selected, QTreeView::item:hover:selected, QTableView::item:hover:selected { background: %SEL%; color: %TEXT%; }
QHeaderView { background: transparent; border: none; }
QHeaderView::section { background: transparent; color: %MUTED%; border: none; border-bottom: 1px solid %LINE%; padding: 6px 8px; font-weight: 600; }
QHeaderView::section:hover { color: %TEXT%; }
QHeaderView::section:pressed { color: %ACC%; }

QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid %LINE2%; background: %SURF%; }
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 9px; }
QAbstractItemView::indicator { width: 14px; height: 14px; border: 1px solid %LINE2%; border-radius: 4px; background: %SURF%; }
QAbstractItemView::indicator:hover { border-color: %ACC%; }
QAbstractItemView::indicator:checked { background: %ACC%; border-color: %ACC%; image: url(:/blamdom/check.svg); }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: %ACC%; }
QCheckBox::indicator:checked { background: %ACC%; border-color: %ACC%; image: url(:/blamdom/check.svg); }
QRadioButton::indicator:checked { border-color: %ACC%; background: qradialgradient(cx: 0.5, cy: 0.5, radius: 0.5, fx: 0.5, fy: 0.5, stop: 0 %ACC%, stop: 0.5 %ACC%, stop: 0.56 %SURF%, stop: 1 %SURF%); }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: %LINE%; background: %PANEL%; }
/* checkable group boxes get the same checkbox look */
QGroupBox::indicator { width: 16px; height: 16px; border: 1px solid %LINE2%; border-radius: 4px; background: %SURF%; }
QGroupBox::indicator:hover { border-color: %ACC%; }
QGroupBox::indicator:checked { background: %ACC%; border-color: %ACC%; image: url(:/blamdom/check.svg); }
QCheckBox::indicator:checked:disabled, QGroupBox::indicator:checked:disabled { background: %LINE2%; border-color: %LINE2%; }
QCheckBox, QRadioButton { spacing: 9px; padding: 3px 0; }
QComboBox { padding-right: 26px; }
QComboBox::drop-down { border: none; width: 28px; }
QComboBox::down-arrow, QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url(:/blamdom/chevron-down.svg); width: 12px; height: 12px; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url(:/blamdom/chevron-up.svg); width: 12px; height: 12px; }
/* spin box arrows sit on a clean hover pill instead of Fusion's beveled blocks */
QSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { background: transparent; border: none; width: 18px; }
QSpinBox::up-button:hover, QSpinBox::down-button:hover, QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover { background: %SURF2%; border-radius: 5px; }
QTabWidget::pane { border: none; border-top: 1px solid %LINE%; top: -1px; }
QScrollArea { border: none; background: transparent; }
QTabBar::tab { background: transparent; color: %MUTED%; padding: 8px 16px; border: none; border-bottom: 2px solid transparent; }
QTabBar::tab:hover { color: %TEXT%; }
QTabBar::tab:selected { color: %TEXT%; border-bottom: 2px solid %ACC%; }

/* sections: a clear heading over one quiet panel; sections inside sections lose the panel */
QGroupBox { background: %PANEL%; border: none; border-radius: 12px; margin-top: 28px; padding: 5px; font-weight: 700; }
QGroupBox[title=""] { margin-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 2px; top: 5px; padding: 0; color: %TEXT%; }
QGroupBox QGroupBox { background: transparent; border-radius: 0; padding: 6px 0 0 0; }
QGroupBox QGroupBox::title { color: %MUTED%; }
QTabWidget > QStackedWidget > QWidget, QScrollArea > QWidget > QWidget { background: transparent; }

QScrollBar:vertical { background: transparent; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: %LINE2%; border-radius: 3px; min-height: 32px; margin: 3px; }
QScrollBar::handle:vertical:hover { background: #35585f; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: %LINE2%; border-radius: 3px; min-width: 32px; margin: 3px; }
QScrollBar::handle:horizontal:hover { background: #35585f; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QProgressBar { background: %SURF%; border: 1px solid %LINE2%; border-radius: 8px; text-align: center; min-height: 16px; }
QProgressBar::chunk { background: %ACC%; border-radius: 7px; }

/* window shell shared by settings, instance and new-instance windows */
#pageList { background: %PANEL%; border: none; border-right: 1px solid %LINE%; border-radius: 0; padding: 10px 0; }
#pageHeader { font-family: "Gabarito"; font-size: 24px; font-weight: 700; }
#pageFooter { background: %PANEL%; border: none; border-top: 1px solid %LINE%; }
#emptyHint { color: %MUTED%; background: transparent; }
QLabel[muted="true"] { color: %MUTED%; }
QFrame[card="true"] { background: %PANEL%; border: 1px solid %LINE%; border-radius: 14px; }
#packTitle { font-family: "Gabarito"; font-size: 30px; font-weight: 700; }
#packMeta { color: #c3d5cd; }
#modsHeader { font-family: "Gabarito"; font-size: 19px; font-weight: 700; }
#cardTitle { font-size: 15px; font-weight: 700; }
QPushButton[primary="true"] { background: %ACC%; color: %ONACC%; border: 1px solid %ACCH%; font-weight: 700; padding: 6px 24px; }
QPushButton[primary="true"]:hover { background: %ACCH%; }
QPushButton[primary="true"]:pressed { background: %ACCP%; }
QPushButton[primary="true"]:disabled { background: %PANEL%; color: %DIM%; border-color: %LINE%; }
#launchOptions { background: %SURF%; border: 1px solid %LINE2%; border-radius: 10px; min-width: 18px; min-height: 20px; padding: 6px; }
#launchOptions::menu-indicator { subcontrol-origin: border; subcontrol-position: center; right: 0; }
QTreeView::item { min-height: 28px; }
/* action lists beside a table */
WideBar { background: transparent; border: none; padding: 0 0 0 14px; }
WideBar QToolButton { text-align: left; padding: 7px 12px; }
WideBar::separator { background: %LINE%; height: 1px; margin: 6px 12px; }
/* sits right under the home scene */
InstanceView { border: none; border-radius: 0; }
/* buttons on the home scene, over artwork */
QPushButton[home] { font-size: 14px; font-weight: 700; border-radius: 12px; min-height: 0; padding: 0 20px; }
#LoginWizardPage QPushButton[home] { min-height: 38px; }
QPushButton[home="primary"] { background: %ACC%; color: %ONACC%; border: 2px solid %ACC%; font-size: 16px; }
QPushButton[home="primary"]:hover { background: %ACCH%; border-color: %ACCH%; }
QPushButton[home="primary"]:pressed { background: %ACCP%; border-color: %ACCP%; }
QPushButton[home="primary"]:focus { border-color: %TEXT%; }
QPushButton[home="primary"]:disabled { background: %SURF2%; color: %MUTED%; border-color: %SURF2%; }
QPushButton[home="ghost"] { background: rgba(8, 18, 22, 150); color: %TEXT%; border: 1px solid rgba(231, 240, 234, 50); }
QPushButton[home="ghost"]:hover { background: rgba(24, 49, 57, 220); border-color: rgba(231, 240, 234, 110); }
QPushButton[home="ghost"]:focus { border-color: %ACC%; }
QPushButton[home="update"] { background: rgba(8, 18, 22, 170); color: %ACCH%; border: 1px solid %ACC%; }
QPushButton[home="update"]:hover { background: %ACC%; color: %ONACC%; }

QStatusBar { background: %PANEL%; border-top: 1px solid %LINE%; color: %MUTED%; }
QStatusBar QLabel { color: %MUTED%; padding: 3px 10px; }
QStatusBar::item { border: none; }  /* drop Fusion's sunken frames around status labels */
QSplitter::handle { background: transparent; }
QSplitter::handle:horizontal { width: 10px; }
QSplitter::handle:vertical { height: 10px; }
QSlider::groove:horizontal { height: 4px; border-radius: 2px; background: %LINE2%; }
QSlider::sub-page:horizontal { border-radius: 2px; background: %ACC%; }
QSlider::handle:horizontal { width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; background: %TEXT%; }
QLabel:disabled { color: %DIM%; }
)");
    QString out = css;
    const QList<QPair<QString, const char*>> subs = {
        { "%BG2%", kBg2 },     { "%BG%", kBg },     { "%SURF2%", kSurf2 },  { "%SURF%", kSurf },
        { "%PANEL2%", kPanel2 }, { "%PANEL%", kPanel }, { "%LINE2%", kLine2 }, { "%LINE%", kLine },
        { "%SEL%", kSel },
        { "%TEXT%", kText },   { "%MUTED%", kMuted }, { "%DIM%", kDim },    { "%ACC%", kAcc },
        { "%ACCP%", kAccP },   { "%ACCH%", kAccH },  { "%ONACC%", kOnAcc },
    };
    for (const auto& [key, value] : subs) {
        out.replace(key, QString::fromLatin1(value));
    }
    return out;
}
