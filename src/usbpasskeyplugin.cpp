/*
 * USB Passkey plugin for Falkon
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "usbpasskeyplugin.h"
#include "webauthdialog.h"

#include "config.h"
#include "browserwindow.h"
#include "mainapplication.h"
#include "pluginproxy.h"
#include "qzcommon.h"
#include "tabbedwebview.h"
#include "webpage.h"
#include "webview.h"

#include <QWebEnginePage>
#include <QWebEngineWebAuthUxRequest>
#include <QWidget>

UsbPasskeyPlugin::UsbPasskeyPlugin() = default;

void UsbPasskeyPlugin::init(InitState state, const QString &settingsPath)
{
    Q_UNUSED(state)
    Q_UNUSED(settingsPath)

    connect(mApp->plugins(), &PluginProxy::webPageCreated, this, &UsbPasskeyPlugin::attachPage);
    connect(mApp->plugins(), &PluginProxy::webPageDeleted, this, &UsbPasskeyPlugin::detachPage);
    attachExistingPages();
    m_initialized = true;
}

void UsbPasskeyPlugin::unload()
{
    const auto dialogs = m_dialogs;
    m_dialogs.clear();
    for (WebAuthDialog *dialog : dialogs) {
        if (dialog) {
            dialog->close();
            dialog->deleteLater();
        }
    }

    for (auto it = m_pageConnections.begin(); it != m_pageConnections.end(); ++it) {
        disconnect(it.value());
    }
    m_pageConnections.clear();

    if (mApp && mApp->plugins()) {
        disconnect(mApp->plugins(), nullptr, this, nullptr);
    }
    m_initialized = false;
}

bool UsbPasskeyPlugin::testPlugin()
{
    return QString::fromLatin1(Qz::VERSION) == QLatin1String("26.12.0")
        && QLatin1String(FALKON_VERSION) == QLatin1String("26.12.0");
}

void UsbPasskeyPlugin::attachPage(WebPage *page)
{
    if (!page || m_pageConnections.contains(page)) {
        return;
    }

    m_pageConnections.insert(page, connect(page, &QWebEnginePage::webAuthUxRequested,
                                           this, &UsbPasskeyPlugin::handleWebAuthUxRequested));
}

void UsbPasskeyPlugin::detachPage(WebPage *page)
{
    if (!page) {
        return;
    }

    if (m_pageConnections.contains(page)) {
        disconnect(m_pageConnections.take(page));
    }

    for (auto it = m_dialogs.begin(); it != m_dialogs.end();) {
        WebAuthDialog *dialog = it.value();
        if (!dialog || dialog->parent() == page->view() || (dialog->request() && dialog->request()->parent() == page)) {
            if (dialog) {
                dialog->close();
                dialog->deleteLater();
            }
            it = m_dialogs.erase(it);
        } else {
            ++it;
        }
    }
}

void UsbPasskeyPlugin::handleWebAuthUxRequested(QWebEngineWebAuthUxRequest *request)
{
    auto *page = qobject_cast<WebPage *>(sender());
    if (!request || !page) {
        return;
    }

    if (anotherHandlerExists(page)) {
        return;
    }

    if (m_dialogs.contains(request) && m_dialogs.value(request)) {
        m_dialogs.value(request)->raise();
        m_dialogs.value(request)->activateWindow();
        return;
    }

    auto *dialog = new WebAuthDialog(request, dialogParentFor(page));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    m_dialogs.insert(request, dialog);
    connect(dialog, &QObject::destroyed, this, [this, request]() {
        m_dialogs.remove(request);
    });
    dialog->show();
    dialog->raise();
    dialog->activateWindow();
}

void UsbPasskeyPlugin::attachExistingPages()
{
    const auto pages = mApp->findChildren<WebPage *>();
    for (WebPage *page : pages) {
        attachPage(page);
    }

    for (BrowserWindow *window : mApp->windows()) {
        if (!window) {
            continue;
        }
        for (int i = 0; i < window->tabCount(); ++i) {
            if (TabbedWebView *view = window->weView(i)) {
                attachPage(view->page());
            }
        }
    }
}

QWidget *UsbPasskeyPlugin::dialogParentFor(WebPage *page) const
{
    if (page && page->view()) {
        if (QWidget *window = page->view()->window()) {
            return window;
        }
        return page->view();
    }
    return mApp->getWindow();
}

bool UsbPasskeyPlugin::anotherHandlerExists(WebPage *page) const
{
    if (!page) {
        return false;
    }

    struct ReceiverAccess : QObject {
        using QObject::receivers;
    };
    const int count = static_cast<const ReceiverAccess *>(static_cast<const QObject *>(page))
                          ->receivers(SIGNAL(webAuthUxRequested(QWebEngineWebAuthUxRequest *)));
    return count > 1;
}
