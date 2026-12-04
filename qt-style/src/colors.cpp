#include "colors.h"
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QtGlobal>

namespace {
struct Cache { M3EColors light, dark; bool fileLight = false, fileDark = false; bool loaded = false; };
Cache &cache() { static Cache c; return c; }

QString confPath() {
    const QByteArray env = qgetenv("M3E_COLORS");
    if (!env.isEmpty()) return QString::fromLocal8Bit(env);
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/m3e/colors.conf";
}

bool fromFile(QSettings &s, const QString &group, M3EColors &c) {
    s.beginGroup(group);
    if (!s.contains("primary")) { s.endGroup(); return false; }
    auto get = [&](const char *k) { return QColor(s.value(QLatin1String(k)).toString()); };
    c.primary = get("primary"); c.onPrimary = get("on_primary"); c.primaryContainer = get("primary_container"); c.onPrimaryContainer = get("on_primary_container");
    c.secondary = get("secondary"); c.onSecondary = get("on_secondary"); c.secondaryContainer = get("secondary_container"); c.onSecondaryContainer = get("on_secondary_container");
    c.tertiary = get("tertiary"); c.onTertiary = get("on_tertiary"); c.tertiaryContainer = get("tertiary_container"); c.onTertiaryContainer = get("on_tertiary_container");
    c.error = get("error"); c.onError = get("on_error"); c.surface = get("surface"); c.onSurface = get("on_surface"); c.onSurfaceVariant = get("on_surface_variant");
    c.surfaceContainerLowest = get("surface_container_lowest"); c.surfaceContainerLow = get("surface_container_low"); c.surfaceContainer = get("surface_container");
    c.surfaceContainerHigh = get("surface_container_high"); c.surfaceContainerHighest = get("surface_container_highest");
    c.outline = get("outline"); c.outlineVariant = get("outline_variant"); c.inverseSurface = get("inverse_surface"); c.inverseOnSurface = get("inverse_on_surface"); c.shadow = get("shadow");
    s.endGroup();
    return true;
}

M3EColors fromPalette(const QPalette &p) {
    M3EColors c;
    c.primary = p.color(QPalette::Active, QPalette::Accent); c.onPrimary = p.color(QPalette::Active, QPalette::HighlightedText);
    c.primaryContainer = p.color(QPalette::Highlight); c.onPrimaryContainer = p.color(QPalette::HighlightedText);
    c.secondary = c.primary; c.onSecondary = c.onPrimary;
    c.secondaryContainer = p.color(QPalette::Button); c.onSecondaryContainer = p.color(QPalette::ButtonText);
    c.tertiary = c.primary; c.onTertiary = c.onPrimary; c.tertiaryContainer = c.secondaryContainer; c.onTertiaryContainer = c.onSecondaryContainer;
    c.error = QColor("#B3261E"); c.onError = Qt::white;
    c.surface = p.color(QPalette::Window); c.onSurface = p.color(QPalette::WindowText); c.onSurfaceVariant = stateLayer(c.surface, c.onSurface, 0.72);
    c.surfaceContainerLowest = p.color(QPalette::Base); c.surfaceContainerLow = p.color(QPalette::AlternateBase); c.surfaceContainer = p.color(QPalette::Button);
    c.surfaceContainerHigh = p.color(QPalette::Button); c.surfaceContainerHighest = p.color(QPalette::Button);
    c.outline = p.color(QPalette::Mid); c.outlineVariant = p.color(QPalette::Midlight);
    c.inverseSurface = p.color(QPalette::ToolTipBase); c.inverseOnSurface = p.color(QPalette::ToolTipText); c.shadow = Qt::black;
    return c;
}
void load(const QPalette &p) {
    Cache &c = cache();
    QSettings s(confPath(), QSettings::IniFormat);
    c.fileLight = fromFile(s, "light", c.light);
    c.fileDark = fromFile(s, "dark", c.dark);
    c.loaded = true;
    Q_UNUSED(p)
}
}

void M3EColors::reload() { cache().loaded = false; }

const M3EColors &M3EColors::forPalette(const QPalette &pal) {
    Cache &c = cache();
    if (!c.loaded) load(pal);
    const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
    if (dark ? c.fileDark : c.fileLight) return dark ? c.dark : c.light;
    static thread_local M3EColors derived;   // no colors file: follow the palette
    derived = fromPalette(pal);
    return derived;
}

QColor stateLayer(const QColor &base, const QColor &content, qreal o) {
    return QColor::fromRgbF(base.redF() * (1 - o) + content.redF() * o, base.greenF() * (1 - o) + content.greenF() * o,
                            base.blueF() * (1 - o) + content.blueF() * o, base.alphaF());
}
QColor withAlpha(QColor c, qreal a) { c.setAlphaF(a); return c; }
