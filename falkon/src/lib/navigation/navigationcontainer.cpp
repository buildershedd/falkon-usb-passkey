/* ============================================================
* Falkon - Qt web browser
* Copyright (C) 2013-2018 David Rosca <nowrep@gmail.com>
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
#include "navigationcontainer.h"
#include "navigationbar.h"
#include "qzsettings.h"
#include "tabbar.h"

#include <QEvent>
#include <QPainter>
#include <QVBoxLayout>

NavigationContainer::NavigationContainer(QWidget* parent)
    : QWidget(parent)
    , m_navigationBar(nullptr)
    , m_tabBar(nullptr)
    , m_activeTabColor(Qt::white)
    , m_fullScreenColor(QColor(185, 209, 234))
{
    setObjectName(QSL("navigation-container"));

    // libaero-qt gives widgets on glass its own stylesheet unless they already have one,
    // and that would win over the browser theme
    setStyleSheet(QSL("/* styled by the browser theme */"));

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    setLayout(m_layout);

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
}

void NavigationContainer::setBars(NavigationBar* navigationBar, TabBar* tabBar)
{
    m_navigationBar = navigationBar;
    m_tabBar = tabBar;
    m_layout->addWidget(m_navigationBar);

    connect(m_tabBar, &ComboTabBar::tabsRepainted, this, &NavigationContainer::checkActiveTabRect);

    updateTabBarPlacement();
}

void NavigationContainer::updateTabBarPlacement()
{
    const bool ownRow = qzSettings->tabsOnSeparateRow || m_navigationBar->isHidden();
    if (m_tabBarPlaced && ownRow == (m_layout->indexOf(m_tabBar) != -1)) {
        return;
    }
    m_tabBarPlaced = true;

    setUpdatesEnabled(false);

    if (ownRow) {
        m_navigationBar->setTabBar(nullptr);
        m_layout->addWidget(m_tabBar);
    } else {
        m_layout->removeWidget(m_tabBar);
        m_navigationBar->setTabBar(m_tabBar);
    }

    // Changing the parent hides the widget; this honors "hide tabs when there is only one"
    m_tabBar->setVisible(true);

    setUpdatesEnabled(true);
}

QColor NavigationContainer::activeTabColor() const
{
    return m_activeTabColor;
}

void NavigationContainer::setActiveTabColor(const QColor &color)
{
    m_activeTabColor = color;
    Q_EMIT activeTabRectChanged();
}

QColor NavigationContainer::fullScreenColor() const
{
    return m_fullScreenColor;
}

void NavigationContainer::setFullScreenColor(const QColor &color)
{
    m_fullScreenColor = color;
    update();
}

QRect NavigationContainer::activeTabRect() const
{
    // The outline of a tab that is being dragged is not where its index says
    if (!m_tabBar || !m_tabBar->isVisible() || m_tabBar->isDragInProgress()) {
        return {};
    }

    const QRect rect = m_tabBar->tabRect(m_tabBar->currentIndex());
    if (!rect.isValid()) {
        return {};
    }

    const QRect mapped(m_tabBar->mapTo(this, rect.topLeft()), rect.size());
    if (mapped.bottom() != height() - 1) {
        return {};
    }

    return mapped.translated(pos());
}

bool NavigationContainer::event(QEvent* event)
{
    const bool result = QWidget::event(event);

    if (event->type() == QEvent::LayoutRequest) {
        Q_EMIT layoutChanged();
    }

    return result;
}

void NavigationContainer::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);

    // The header lies over the page in fullscreen, so it can't be see-through
    if (window()->isFullScreen()) {
        QLinearGradient gradient(0, 0, 0, height());
        gradient.setColorAt(0, m_fullScreenColor.lighter(108));
        gradient.setColorAt(1, m_fullScreenColor);

        QPainter p(this);
        p.fillRect(rect(), gradient);
    }
}

void NavigationContainer::checkActiveTabRect()
{
    const QRect rect = activeTabRect();
    if (rect != m_lastActiveTabRect) {
        m_lastActiveTabRect = rect;
        Q_EMIT activeTabRectChanged();
    }
}
