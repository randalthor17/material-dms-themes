#pragma once
#include <QColor>
#include <QHash>
#include <QPalette>
#include <QString>
#include <functional>

// Material roles for the style. Loaded from ~/.config/m3e/colors.conf (written by matugen, all roles, both modes);
// without that file, derived from the QPalette so the style still works under any color scheme.
struct M3EColors {
    QColor primary, onPrimary, primaryContainer, onPrimaryContainer;
    QColor secondary, onSecondary, secondaryContainer, onSecondaryContainer;
    QColor tertiary, onTertiary, tertiaryContainer, onTertiaryContainer;
    QColor error, onError, surface, onSurface, onSurfaceVariant;
    QColor surfaceContainerLowest, surfaceContainerLow, surfaceContainer, surfaceContainerHigh, surfaceContainerHighest;
    QColor outline, outlineVariant, inverseSurface, inverseOnSurface, shadow;

    static const M3EColors &forPalette(const QPalette &pal);
    static void reload();
    // True when ~/.config/m3e/colors.conf (or $M3E_COLORS) provided the roles of the running mode.
    static bool fromFile();
    // The full application palette built from the roles of the running mode (what the KDE color scheme carries), so the
    // style does not depend on the platform theme re-reading a scheme file when the colors change.
    static QPalette palette();
    // Calls `onChange` (GUI thread, debounced) whenever the colors file changes. Reloads the colors before calling.
    static void watch(std::function<void()> onChange);
};
// `base` with `content` laid over it at `opacity` (a Material state layer)
QColor stateLayer(const QColor &base, const QColor &content, qreal opacity);
QColor withAlpha(QColor c, qreal a);
