/* ============================================================
* Falkon - Qt web browser
* Copyright (C) 2013-2014  David Rosca <nowrep@gmail.com>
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
#ifndef NAVIGATIONCONTAINER_H
#define NAVIGATIONCONTAINER_H

#include <QWidget>

#include "qzcommon.h"

class QVBoxLayout;

class NavigationBar;
class TabBar;

// The glass header of the window: address bar, tabs and command buttons
class FALKON_EXPORT NavigationContainer : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QColor activeTabColor READ activeTabColor WRITE setActiveTabColor)
    Q_PROPERTY(QColor fullScreenColor READ fullScreenColor WRITE setFullScreenColor)

public:
    explicit NavigationContainer(QWidget* parent = nullptr);

    void setBars(NavigationBar* navigationBar, TabBar* tabBar);

    // Tabs share the row with the address bar, unless the user wants them on their own row
    // or the navigation bar is hidden
    void updateTabBarPlacement();

    // Color of the bottom edge of the active tab, used to join it with the page
    QColor activeTabColor() const;
    void setActiveTabColor(const QColor &color);

    // Color behind the header in fullscreen, where there is no glass
    QColor fullScreenColor() const;
    void setFullScreenColor(const QColor &color);

    // Active tab in window coordinates; empty when it doesn't stand on the bottom edge
    QRect activeTabRect() const;

Q_SIGNALS:
    void layoutChanged();
    void activeTabRectChanged();

private:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

    void checkActiveTabRect();

    QVBoxLayout* m_layout;
    NavigationBar* m_navigationBar;
    TabBar* m_tabBar;
    bool m_tabBarPlaced = false;
    QColor m_activeTabColor;
    QColor m_fullScreenColor;
    QRect m_lastActiveTabRect;
};

#endif // NAVIGATIONCONTAINER_H
