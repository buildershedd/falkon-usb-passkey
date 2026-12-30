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
#ifndef COMMANDRIBBON_H
#define COMMANDRIBBON_H

#include <SARibbonWidget.h>

#include "qzcommon.h"

class QAction;
class QMenu;

class SARibbonCategory;
class SARibbonPanel;

// Windows 7 style ribbon that takes the place of the classic menu bar
class FALKON_EXPORT CommandRibbon : public SARibbonWidget
{
    Q_OBJECT

public:
    explicit CommandRibbon(QWidget *parent = nullptr);

    void setFileMenu(QMenu *menu);
    SARibbonCategory *addCategory(const QString &title);

    static void addLarge(SARibbonPanel *panel, QAction *action);
    static void addSmall(SARibbonPanel *panel, QAction *action);
    static void addMenu(SARibbonPanel *panel, QMenu *menu, const QIcon &icon);

Q_SIGNALS:
    // The ribbon is about to be used, its actions should be brought up to date
    void refreshRequested();

private:
    void showEvent(QShowEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
};

#endif // COMMANDRIBBON_H
