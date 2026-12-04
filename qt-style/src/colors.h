#pragma once
#include <QColor>
#include <QHash>
#include <QPalette>
#include <QString>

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
};
// `base` with `content` laid over it at `opacity` (a Material state layer)
QColor stateLayer(const QColor &base, const QColor &content, qreal opacity);
QColor withAlpha(QColor c, qreal a);
