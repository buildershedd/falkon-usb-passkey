# USB Passkey for Falkon 26.12.0

Falkon 26.12.0 can load pages that ask for WebAuthn, but it never handles Qt WebEngine's `webAuthUxRequested` signal. Without that host UI, a site that calls `navigator.credentials.create()` or `navigator.credentials.get()` waits until timeout.

This plugin supplies the missing Qt 6 Widgets dialogs. Qt WebEngine still talks to the USB key. The plugin only asks you to insert or touch the key, enter a PIN, pick a resident account, retry, or cancel.

## What works

- Linux, Falkon **26.12.0**, Qt / Qt WebEngine **6.12+**
- USB FIDO2 / CTAP keys such as a YubiKey
- Registration and sign-in, including passkeys stored on the key
- PIN set, change, and challenge
- Account selection, touch prompts, failures, retry, and cancel

## What this cannot add

Qt WebEngine on Linux does not provide Chromium's full passkey surface. This plugin cannot add:

- Phone / hybrid QR passkeys
- Password-manager or operating-system passkeys
- A replacement USB / CTAP stack

## Runtime requirements

- A native Falkon 26.12.0 build using Qt WebEngine 6.12 or later, with system libudev
- Read access to the key's `/dev/hidraw*` node. Current systemd desktops usually grant this through `fido_id` and `uaccess`
- For the Falkon Flatpak, hidraw access needs `--device=all`. `--device=usb` is not enough

## Build

You need Falkon 26.12.0 headers and `libFalkonPrivate`, plus Qt 6.12 or later.

```sh
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.1/gcc_64 \
  -DFALKON_SOURCE_DIR=/path/to/falkon-26.12.0 \
  -DFALKON_BUILD_DIR=/path/to/falkon-26.12.0/build
cmake --build build
```

If Falkon is installed with development files:

```sh
cmake -S . -B build \
  -DFALKON_INCLUDE_DIR=/usr/include/falkon \
  -DFALKON_LIBRARY=/usr/lib/libFalkonPrivate.so
cmake --build build
```

The plugin ABI is tied to Falkon 26.12.0. Rebuild after a Falkon upgrade. `testPlugin()` refuses to load on any other Falkon version.

## Install

Copy `libUsbPasskey.so` into one of Falkon's plugin directories:

- `~/.local/share/falkon/plugins/`
- `~/.config/falkon/plugins/`
- the system plugin directory used by your Falkon package

Then start Falkon, open **Preferences → Extensions**, and enable **USB Passkey**.

To try a build without installing:

```sh
FALKON_PLUGIN_PATH="$PWD/build" falkon
```

Enable the plugin, then register or sign in with a USB key on a site such as [webauthn.io](https://webauthn.io).

## Use

1. Enable the plugin.
2. Open a site that asks for a security key.
3. Insert the USB key when the dialog asks.
4. Enter the key PIN if prompted, choose an account if several passkeys are stored on the key, and touch the key.

Cancel closes the request so the page can offer another sign-in method.

## Verification

This plugin was built against Falkon 26.12.0 and Qt WebEngine 6.12, then loaded in a Falkon profile. Falkon reported the plugin among the loaded extensions.

A local WebAuthn test page on `http://localhost` called `navigator.credentials.create()`. With the plugin enabled, Falkon showed the Qt Widgets **Security key** dialog: “Insert your security key”, with Cancel. Cancel closed the dialog and the page received `NotAllowedError` instead of hanging until timeout.

This environment has no USB FIDO2 key and no `/dev/hidraw*` device, so register/sign-in with a physical YubiKey, PIN prompts, and unplug-during-Discovery still need a Linux desktop with a key. Use [webauthn.io](https://webauthn.io) for that check. WebAuthn relying-party IDs cannot be IP addresses; test with `localhost` or a real hostname.

## License

GPL-3.0-or-later, matching Falkon.
