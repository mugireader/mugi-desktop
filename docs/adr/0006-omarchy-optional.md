# Omarchy integration is optional

Approved by the owner's delegation, 2026-12-27 (D-02).

The app follows the omarchy-app conventions (qmake6, `bin/build|test|install`, PKGBUILD, Theme, Translator, portal file chooser) but must run for anyone on Linux. Omarchy-specific behavior (accent from `~/.local/state/omarchy/current/theme/colors.toml`, Hyprland rounding via `hyprctl`, language from `~/.config/omarchy/language`) is used only when those files or tools exist, and silently falls back: own Mugi theme with accent `#9B2CF5`, rounding 8, system locale. Dialogs use xdg-desktop-portal and fall back to Qt Quick Dialogs. Package dependencies name Qt and libmpv only.
