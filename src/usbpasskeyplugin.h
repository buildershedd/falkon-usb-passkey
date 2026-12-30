/*
 * USB Passkey plugin for Falkon
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef USBPASSKEYPLUGIN_H
#define USBPASSKEYPLUGIN_H

#include "plugininterface.h"

#include <QHash>
#include <QObject>
#include <QPointer>

class QWebEngineWebAuthUxRequest;
class WebAuthDialog;
class WebPage;

class UsbPasskeyPlugin : public QObject, public PluginInterface
{
    Q_OBJECT
    Q_INTERFACES(PluginInterface)
    Q_PLUGIN_METADATA(IID "Falkon.Browser.plugin.UsbPasskey" FILE "usbpasskeyplugin.json")

public:
    explicit UsbPasskeyPlugin();

    void init(InitState state, const QString &settingsPath) override;
    void unload() override;
    bool testPlugin() override;

private Q_SLOTS:
    void attachPage(WebPage *page);
    void detachPage(WebPage *page);
    void handleWebAuthUxRequested(QWebEngineWebAuthUxRequest *request);

private:
    void attachExistingPages();
    QWidget *dialogParentFor(WebPage *page) const;
    bool anotherHandlerExists(WebPage *page) const;

    QHash<WebPage *, QMetaObject::Connection> m_pageConnections;
    QHash<QWebEngineWebAuthUxRequest *, QPointer<WebAuthDialog>> m_dialogs;
    bool m_initialized = false;
};

#endif
