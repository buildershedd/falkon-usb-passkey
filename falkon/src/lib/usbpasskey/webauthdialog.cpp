/*
 * USB Passkey plugin for Falkon
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Qt 6 Widgets dialog modeled on Qt WebEngine's simplebrowser WebAuth UX.
 */
#include "webauthdialog.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWebEngineWebAuthPinRequest>
#include <QWebEngineWebAuthUxRequest>

WebAuthDialog::WebAuthDialog(QWebEngineWebAuthUxRequest *request, QWidget *parent)
    : QDialog(parent)
    , m_request(request)
{
    setWindowTitle(tr("Security key"));
    setModal(false);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    setMinimumWidth(420);

    buildUi();
    updateDisplay();

    if (m_request) {
        connect(m_request, &QWebEngineWebAuthUxRequest::stateChanged, this, [this](QWebEngineWebAuthUxRequest::WebAuthUxState state) {
            onStateChanged(static_cast<int>(state));
        });
        connect(m_request, &QObject::destroyed, this, [this]() {
            m_closingFromRequest = true;
            close();
        });
    }
}

QWebEngineWebAuthUxRequest *WebAuthDialog::request() const
{
    return m_request;
}

void WebAuthDialog::closeEvent(QCloseEvent *event)
{
    if (!m_closingFromRequest && !requestFinished()) {
        cancelRequest();
    }
    QDialog::closeEvent(event);
}

void WebAuthDialog::reject()
{
    if (!m_closingFromRequest && !requestFinished()) {
        cancelRequest();
    }
    QDialog::reject();
}

void WebAuthDialog::onStateChanged(int)
{
    if (!m_request) {
        m_closingFromRequest = true;
        close();
        return;
    }

    if (requestFinished()) {
        m_closingFromRequest = true;
        close();
        return;
    }

    updateDisplay();
}

void WebAuthDialog::onAccept()
{
    if (!m_request) {
        return;
    }

    switch (m_request->state()) {
    case QWebEngineWebAuthUxRequest::WebAuthUxState::SelectAccount:
        if (QAbstractButton *checked = m_accountButtons->checkedButton()) {
            m_request->setSelectedAccount(checked->text());
        }
        break;
    case QWebEngineWebAuthUxRequest::WebAuthUxState::CollectPin: {
        const QString pin = m_pinEdit->text();
        const auto pinRequest = m_request->pinRequest();
        if (pinRequest.reason != QWebEngineWebAuthUxRequest::PinEntryReason::Challenge) {
            if (pin != m_confirmPinEdit->text()) {
                m_pinError->setText(tr("The PIN entries do not match."));
                return;
            }
            if (pin.size() < pinRequest.minPinLength) {
                m_pinError->setText(tr("The PIN must be at least %n character(s).", nullptr, pinRequest.minPinLength));
                return;
            }
        }
        m_request->setPin(pin);
        m_pinEdit->clear();
        m_confirmPinEdit->clear();
        break;
    }
    default:
        break;
    }
}

void WebAuthDialog::onRetry()
{
    if (m_request) {
        m_request->retry();
    }
}

void WebAuthDialog::buildUi()
{
    auto *layout = new QVBoxLayout(this);

    m_heading = new QLabel(this);
    m_heading->setWordWrap(true);
    QFont headingFont = m_heading->font();
    headingFont.setBold(true);
    headingFont.setPointSize(headingFont.pointSize() + 1);
    m_heading->setFont(headingFont);

    m_description = new QLabel(this);
    m_description->setWordWrap(true);
    m_description->setTextInteractionFlags(Qt::TextSelectableByMouse);

    m_accountButtons = new QButtonGroup(this);
    m_accountButtons->setExclusive(true);

    m_accountWidget = new QWidget(this);
    m_accountLayout = new QVBoxLayout(m_accountWidget);
    m_accountLayout->setAlignment(Qt::AlignTop);
    m_accountLayout->setContentsMargins(0, 0, 0, 0);

    m_accountScroll = new QScrollArea(this);
    m_accountScroll->setWidget(m_accountWidget);
    m_accountScroll->setWidgetResizable(true);
    m_accountScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_accountScroll->setMinimumHeight(120);
    m_accountScroll->hide();

    m_pinBox = new QWidget(this);
    auto *pinLayout = new QVBoxLayout(m_pinBox);
    pinLayout->setContentsMargins(0, 0, 0, 0);
    m_pinLabel = new QLabel(tr("PIN"), m_pinBox);
    m_pinEdit = new QLineEdit(m_pinBox);
    m_pinEdit->setEchoMode(QLineEdit::Password);
    m_pinEdit->setMaxLength(63);
    m_confirmPinLabel = new QLabel(tr("Confirm PIN"), m_pinBox);
    m_confirmPinEdit = new QLineEdit(m_pinBox);
    m_confirmPinEdit->setEchoMode(QLineEdit::Password);
    m_confirmPinEdit->setMaxLength(63);
    m_pinError = new QLabel(m_pinBox);
    m_pinError->setWordWrap(true);
    pinLayout->addWidget(m_pinLabel);
    pinLayout->addWidget(m_pinEdit);
    pinLayout->addWidget(m_confirmPinLabel);
    pinLayout->addWidget(m_confirmPinEdit);
    pinLayout->addWidget(m_pinError);
    m_pinBox->hide();

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Retry, this);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &WebAuthDialog::onAccept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &WebAuthDialog::reject);
    connect(m_buttons->button(QDialogButtonBox::Retry), &QPushButton::clicked, this, &WebAuthDialog::onRetry);
    connect(m_pinEdit, &QLineEdit::returnPressed, this, &WebAuthDialog::onAccept);
    connect(m_confirmPinEdit, &QLineEdit::returnPressed, this, &WebAuthDialog::onAccept);

    layout->addWidget(m_heading);
    layout->addWidget(m_description);
    layout->addWidget(m_accountScroll);
    layout->addWidget(m_pinBox);
    layout->addWidget(m_buttons);
}

void WebAuthDialog::updateDisplay()
{
    if (!m_request) {
        return;
    }

    switch (m_request->state()) {
    case QWebEngineWebAuthUxRequest::WebAuthUxState::SelectAccount:
        setupSelectAccountUi();
        break;
    case QWebEngineWebAuthUxRequest::WebAuthUxState::CollectPin:
        setupCollectPinUi();
        break;
    case QWebEngineWebAuthUxRequest::WebAuthUxState::FinishTokenCollection:
        setupFinishTokenUi();
        break;
    case QWebEngineWebAuthUxRequest::WebAuthUxState::RequestFailed:
        setupErrorUi();
        break;
    case QWebEngineWebAuthUxRequest::WebAuthUxState::Discovery:
        setupDiscoveryUi();
        break;
    default:
        setupIdleUi();
        break;
    }

    adjustSize();
}

void WebAuthDialog::setupDiscoveryUi()
{
    clearAccountButtons();
    m_heading->setText(tr("Insert your security key"));
    m_description->setText(tr("%1 wants to use a USB security key. Insert the key and touch it if it blinks.")
                               .arg(m_request->relyingPartyId()));
    m_accountScroll->hide();
    m_pinBox->hide();
    setButtons(false, true, false);
}

void WebAuthDialog::setupSelectAccountUi()
{
    clearAccountButtons();
    m_heading->setText(tr("Choose a passkey"));
    m_description->setText(tr("Which passkey do you want to use for %1?").arg(m_request->relyingPartyId()));
    m_pinBox->hide();
    m_accountScroll->show();

    const QStringList names = m_request->userNames();
    for (const QString &name : names) {
        auto *button = new QRadioButton(name, m_accountWidget);
        m_accountLayout->addWidget(button);
        m_accountButtons->addButton(button);
    }
    if (QAbstractButton *first = m_accountButtons->buttons().value(0)) {
        first->setChecked(true);
        first->setFocus();
    }

    setButtons(true, true, false, tr("Continue"));
}

void WebAuthDialog::setupCollectPinUi()
{
    clearAccountButtons();
    m_accountScroll->hide();
    m_pinBox->show();

    const auto pinRequest = m_request->pinRequest();
    const bool needsConfirm = pinRequest.reason != QWebEngineWebAuthUxRequest::PinEntryReason::Challenge;
    m_confirmPinLabel->setVisible(needsConfirm);
    m_confirmPinEdit->setVisible(needsConfirm);

    if (pinRequest.reason == QWebEngineWebAuthUxRequest::PinEntryReason::Challenge) {
        m_heading->setText(tr("PIN required"));
        m_description->setText(tr("Enter the PIN for your security key to continue with %1.")
                                   .arg(m_request->relyingPartyId()));
    } else if (pinRequest.reason == QWebEngineWebAuthUxRequest::PinEntryReason::Set) {
        m_heading->setText(tr("New PIN required"));
        m_description->setText(tr("Set a PIN for your security key. It must be at least %n character(s).",
                                  nullptr, pinRequest.minPinLength));
    } else {
        m_heading->setText(tr("Change PIN required"));
        m_description->setText(tr("Change the PIN for your security key before continuing."));
    }

    QString errorDetails;
    switch (pinRequest.error) {
    case QWebEngineWebAuthUxRequest::PinEntryError::NoError:
        break;
    case QWebEngineWebAuthUxRequest::PinEntryError::InternalUvLocked:
        errorDetails = tr("Built-in verification is locked, so the key is asking for its PIN.");
        break;
    case QWebEngineWebAuthUxRequest::PinEntryError::WrongPin:
        errorDetails = tr("Wrong PIN.");
        break;
    case QWebEngineWebAuthUxRequest::PinEntryError::TooShort:
        errorDetails = tr("That PIN is too short.");
        break;
    case QWebEngineWebAuthUxRequest::PinEntryError::InvalidCharacters:
        errorDetails = tr("That PIN contains invalid characters.");
        break;
    case QWebEngineWebAuthUxRequest::PinEntryError::SameAsCurrentPin:
        errorDetails = tr("The new PIN must be different from the current PIN.");
        break;
    }
    if (!errorDetails.isEmpty() && pinRequest.reason == QWebEngineWebAuthUxRequest::PinEntryReason::Challenge) {
        errorDetails += tr(" %n attempt(s) remaining.", nullptr, pinRequest.remainingAttempts);
    }
    m_pinError->setText(errorDetails);

    setButtons(true, true, false, tr("Continue"));
    m_pinEdit->setFocus();
}

void WebAuthDialog::setupFinishTokenUi()
{
    clearAccountButtons();
    m_heading->setText(tr("Touch your security key"));
    m_description->setText(tr("Touch your security key again to finish signing in to %1.")
                               .arg(m_request->relyingPartyId()));
    m_accountScroll->hide();
    m_pinBox->hide();
    setButtons(false, true, false);
}

void WebAuthDialog::setupErrorUi()
{
    clearAccountButtons();
    m_heading->setText(tr("Security key request failed"));
    m_description->setText(failureText());
    m_accountScroll->hide();
    m_pinBox->hide();
    const bool retry = retryAllowed();
    setButtons(false, true, retry, QString(), tr("Close"));
    if (retry) {
        m_buttons->button(QDialogButtonBox::Retry)->setFocus();
    }
}

void WebAuthDialog::setupIdleUi()
{
    clearAccountButtons();
    m_heading->setText(tr("Waiting for your security key"));
    m_description->setText(tr("%1 asked for a USB security key.").arg(m_request->relyingPartyId()));
    m_accountScroll->hide();
    m_pinBox->hide();
    setButtons(false, true, false);
}

void WebAuthDialog::clearAccountButtons()
{
    const QList<QAbstractButton *> buttons = m_accountButtons->buttons();
    for (QAbstractButton *button : buttons) {
        m_accountLayout->removeWidget(button);
        m_accountButtons->removeButton(button);
        button->deleteLater();
    }
}

void WebAuthDialog::cancelRequest()
{
    if (m_request && !requestFinished()) {
        m_request->cancel();
    }
}

void WebAuthDialog::setButtons(bool ok, bool cancel, bool retry, const QString &okText, const QString &cancelText)
{
    m_buttons->button(QDialogButtonBox::Ok)->setVisible(ok);
    m_buttons->button(QDialogButtonBox::Cancel)->setVisible(cancel);
    m_buttons->button(QDialogButtonBox::Retry)->setVisible(retry);
    if (!okText.isEmpty()) {
        m_buttons->button(QDialogButtonBox::Ok)->setText(okText);
    }
    m_buttons->button(QDialogButtonBox::Cancel)->setText(cancelText.isEmpty() ? tr("Cancel") : cancelText);
}

QString WebAuthDialog::failureText() const
{
    if (!m_request) {
        return tr("The security key request is no longer available.");
    }

    switch (m_request->requestFailureReason()) {
    case QWebEngineWebAuthUxRequest::RequestFailureReason::Timeout:
        return tr("The security key request timed out.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::KeyNotRegistered:
        return tr("This security key is not registered for %1.").arg(m_request->relyingPartyId());
    case QWebEngineWebAuthUxRequest::RequestFailureReason::KeyAlreadyRegistered:
        return tr("This security key is already registered. Try a different key.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::SoftPinBlock:
        return tr("The security key is locked because the wrong PIN was entered too many times. Remove and reinsert the key, then try again.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::HardPinBlock:
        return tr("The security key is locked because the wrong PIN was entered too many times. Reset the key before using it again.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::AuthenticatorRemovedDuringPinEntry:
        return tr("The security key was removed during PIN entry. Reinsert it and try again.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::AuthenticatorMissingResidentKeys:
        return tr("This security key cannot store passkeys.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::AuthenticatorMissingUserVerification:
        return tr("This security key does not support PIN or other user verification.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::AuthenticatorMissingLargeBlob:
        return tr("This security key does not support the large blob extension.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::NoCommonAlgorithms:
        return tr("This security key does not support the algorithms requested by the site.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::StorageFull:
        return tr("This security key has no space left for another passkey.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::UserConsentDenied:
        return tr("The security key request was denied.");
    case QWebEngineWebAuthUxRequest::RequestFailureReason::WinUserCancelled:
        return tr("The security key request was cancelled.");
    }
    return tr("The security key request failed.");
}

bool WebAuthDialog::retryAllowed() const
{
    if (!m_request) {
        return false;
    }

    switch (m_request->requestFailureReason()) {
    case QWebEngineWebAuthUxRequest::RequestFailureReason::KeyAlreadyRegistered:
    case QWebEngineWebAuthUxRequest::RequestFailureReason::SoftPinBlock:
    case QWebEngineWebAuthUxRequest::RequestFailureReason::AuthenticatorRemovedDuringPinEntry:
        return true;
    default:
        return false;
    }
}

bool WebAuthDialog::requestFinished() const
{
    if (!m_request) {
        return true;
    }
    const auto state = m_request->state();
    return state == QWebEngineWebAuthUxRequest::WebAuthUxState::Completed
        || state == QWebEngineWebAuthUxRequest::WebAuthUxState::Cancelled;
}
