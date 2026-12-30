# IE9 fork: plan and status

Status: `falkon/` is still unmodified Falkon 26.12.0. Nothing below is implemented yet.

## Goal

Falkon with an Internet Explorer 9 look, built on libAeroQt and SARibbon (the
libraries AeroThemePlasma's README lists), with the USB Passkey plugin built in.

## Dependencies

| Library | Source | Notes |
| --- | --- | --- |
| libAeroQt | gitgud.io/atmk/libaero-qt; GitHub mirror Sr-0w/libaero-qt (read at a420c05) | No licence file found in the mirror, so do not vendor it. Use `find_package(AeroQt)`, falling back to a pinned FetchContent. Its CMake asks for KF6 WidgetsAddons, WindowSystem, CoreAddons, Completion and KIO. |
| SARibbon | github.com/czyt1988/SARibbon (read at 2.11.0, c6f09c2) | Use upstream. Same find_package / FetchContent approach. libAeroQt's stylesheet targets `SARibbonWidget[ribbonTheme="2"]`. |

## Planned design

- One row on the glass frame: large round Back and small Forward
  (`Aero::NavButtons`), address bar, tabs, then Home / Favorites / Tools.
- Glass header through `Aero::makeInsetWindow`.
- Search, refresh and stop inside the address bar; separate search box hidden.
- Menu, favorites and status bars hidden by default, as in IE9.
- IE9 has no ribbon, so SARibbon (`SARibbonWidget`) replaces the classic menu
  bar and stays hidden until Alt is pressed.
- New `themes/ie9`, set as the default theme (`DEFAULT_THEME_NAME` in
  `src/lib/app/qzcommon.h`).

## Where to change things

- Window layout: `src/lib/app/browserwindow.cpp` (`setupUi`, `setupMenu`, `loadSettings`)
- Toolbar: `src/lib/navigation/navigationbar.cpp`, `navigationcontainer.cpp`
- Address bar: `src/lib/navigation/locationbar.cpp`
- Tabs: `src/lib/tabwidget/tabbar.cpp`, `tabwidget.cpp`, `combotabbar.cpp`
- Style and theme loading: `src/lib/app/mainapplication.cpp`
  (`Aero::registerStylesheet` sets the app stylesheet and style, and
  `loadTheme` then replaces the stylesheet, so the two must be combined)
- Built-in plugin: `src/lib/plugins/plugins.cpp`. Register
  `internal:usbpasskey` next to `internal:adblock` in `loadInternalPlugin`,
  `loadAvailablePlugins` and the default allowed list. Sources are in `../src`.

## Build requirements

Qt and Qt WebEngine 6.12+ (needed by the passkey plugin), KF6, libudev.
