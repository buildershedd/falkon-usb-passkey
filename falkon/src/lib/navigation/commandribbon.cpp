/* ============================================================
* Falkon - Qt web browser
*
* This program is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation, either version 3 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program.  If not, see <http://www.gnu.org/licenses/>.
* ============================================================ */
#include "commandribbon.h"

#include <SARibbonBar.h>
#include <SARibbonCategory.h>
#include <SARibbonPanel.h>
#include <SARibbonTabBar.h>

#include <QMenu>
#include <QTimer>
#include <QToolButton>

CommandRibbon::CommandRibbon(QWidget *parent)
    : SARibbonWidget(parent)
{
    setObjectName(QSL("command-ribbon"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // The window already has a title bar, so leave only the tabs and the panels
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
    ribbonBar()->setTitleVisible(false);
    ribbonBar()->setTabDoubleClickToMinimumMode(false);

    // libaero-qt styles this theme to look like the Windows 7 ribbon.
    // SARibbon asks for themes to be set outside of the constructor.
    QTimer::singleShot(0, this, [this]() {
        setRibbonTheme(SARibbonTheme::RibbonThemeOffice2016Blue);

        // The theme draws unselected tabs in white, meant for the dark blue bar of Office 2016
        ribbonBar()->ribbonTabBar()->setStyleSheet(QSL("SARibbonTabBar::tab { color: #1e395b; }"));
    });
}

void CommandRibbon::setFileMenu(QMenu *menu)
{
    if (auto *button = qobject_cast<QToolButton*>(ribbonBar()->applicationButton())) {
        button->setText(QString());
        button->setToolTip(menu->title().remove(QL1C('&')));
        button->setMenu(menu);
        button->setPopupMode(QToolButton::InstantPopup);
    }
}

SARibbonCategory *CommandRibbon::addCategory(const QString &title)
{
    return ribbonBar()->addCategoryPage(title);
}

void CommandRibbon::addLarge(SARibbonPanel *panel, QAction *action)
{
    panel->addLargeAction(action);
}

void CommandRibbon::addSmall(SARibbonPanel *panel, QAction *action)
{
    panel->addSmallAction(action);
}

void CommandRibbon::addMenu(SARibbonPanel *panel, QMenu *menu, const QIcon &icon)
{
    if (menu->icon().isNull()) {
        menu->setIcon(icon);
    }
    panel->addLargeAction(menu->menuAction(), QToolButton::InstantPopup);
}

void CommandRibbon::showEvent(QShowEvent *event)
{
    Q_EMIT refreshRequested();
    SARibbonWidget::showEvent(event);
}

void CommandRibbon::enterEvent(QEnterEvent *event)
{
    Q_EMIT refreshRequested();
    SARibbonWidget::enterEvent(event);
}
