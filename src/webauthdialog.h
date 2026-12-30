/*
 * USB Passkey plugin for Falkon
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef WEBAUTHDIALOG_H
#define WEBAUTHDIALOG_H

#include <QDialog>
#include <QPointer>

class QButtonGroup;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QScrollArea;
class QVBoxLayout;
class QWidget;
class QWebEngineWebAuthUxRequest;

class WebAuthDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WebAuthDialog(QWebEngineWebAuthUxRequest *request, QWidget *parent = nullptr);

    QWebEngineWebAuthUxRequest *request() const;

protected:
    void closeEvent(QCloseEvent *event) override;
    void reject() override;

private Q_SLOTS:
    void onStateChanged(int state);
    void onAccept();
    void onRetry();

private:
    void buildUi();
    void updateDisplay();
    void setupDiscoveryUi();
    void setupSelectAccountUi();
    void setupCollectPinUi();
    void setupFinishTokenUi();
    void setupErrorUi();
    void setupIdleUi();
    void clearAccountButtons();
    void cancelRequest();
    void setButtons(bool ok, bool cancel, bool retry, const QString &okText = QString(), const QString &cancelText = QString());
    QString failureText() const;
    bool retryAllowed() const;
    bool requestFinished() const;

    QPointer<QWebEngineWebAuthUxRequest> m_request;
    QLabel *m_heading = nullptr;
    QLabel *m_description = nullptr;
    QLabel *m_pinError = nullptr;
    QLabel *m_pinLabel = nullptr;
    QLabel *m_confirmPinLabel = nullptr;
    QLineEdit *m_pinEdit = nullptr;
    QLineEdit *m_confirmPinEdit = nullptr;
    QWidget *m_pinBox = nullptr;
    QScrollArea *m_accountScroll = nullptr;
    QWidget *m_accountWidget = nullptr;
    QVBoxLayout *m_accountLayout = nullptr;
    QButtonGroup *m_accountButtons = nullptr;
    QDialogButtonBox *m_buttons = nullptr;
    bool m_closingFromRequest = false;
};

#endif
