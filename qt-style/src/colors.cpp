#include "colors.h"
#include <QFile>
#include <QFileSystemWatcher>
#include <QFileInfo>
#include <QTimer>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QtGlobal>

namespace {
struct Cache { M3EColors light, dark; bool fileLight = false, fileDark = false; bool loaded = false; int mode = -1; /* 0 light, 1 dark, -1 unknown */ };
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
    const QString mode = s.value("m3e/mode").toString();
    c.mode = mode == "dark" ? 1 : mode == "light" ? 0 : -1;
    c.loaded = true;
    Q_UNUSED(p)
}
}

void M3EColors::reload() { cache().loaded = false; }

const M3EColors &M3EColors::forPalette(const QPalette &pal) {
    Cache &c = cache();
    if (!c.loaded) load(pal);
    const bool dark = c.mode >= 0 ? c.mode == 1 : pal.color(QPalette::Window).lightnessF() < 0.5;   // the file knows the running mode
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

bool M3EColors::fromFile() {
    Cache &c = cache();
    if (!c.loaded) load(QPalette());
    return c.mode == 1 ? c.fileDark : c.mode == 0 ? c.fileLight : (c.fileDark || c.fileLight);
}

QPalette M3EColors::palette() {
    Cache &c = cache();
    if (!c.loaded) load(QPalette());
    const bool dark = c.mode == 1;
    const M3EColors &r = dark ? c.dark : c.light;
    QPalette p;
    const QColor view = dark ? r.surfaceContainerLow : r.surfaceContainerLowest;
    auto set = [&](QPalette::ColorRole role, const QColor &col) { for (auto g : {QPalette::Active, QPalette::Inactive}) p.setColor(g, role, col); };
    set(QPalette::Window, r.surface); set(QPalette::WindowText, r.onSurface);
    set(QPalette::Base, view); set(QPalette::AlternateBase, r.surfaceContainerLow); set(QPalette::Text, r.onSurface);
    set(QPalette::Button, r.secondaryContainer); set(QPalette::ButtonText, r.onSecondaryContainer);
    set(QPalette::Highlight, r.secondaryContainer); set(QPalette::HighlightedText, r.onSecondaryContainer);
    set(QPalette::ToolTipBase, r.inverseSurface); set(QPalette::ToolTipText, r.inverseOnSurface);
    set(QPalette::Link, r.primary); set(QPalette::LinkVisited, r.tertiary); set(QPalette::Accent, r.primary);
    set(QPalette::PlaceholderText, r.onSurfaceVariant);
    set(QPalette::BrightText, r.onError);
    set(QPalette::Light, stateLayer(r.surface, r.onSurface, 0.12)); set(QPalette::Midlight, r.outlineVariant);
    set(QPalette::Mid, r.outline); set(QPalette::Dark, stateLayer(r.surface, Qt::black, 0.25)); set(QPalette::Shadow, r.shadow);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::HighlightedText})   // disabled: 38%
        p.setColor(QPalette::Disabled, role, withAlpha(p.color(QPalette::Active, role), 0.38));
    for (auto role : {QPalette::Window, QPalette::Base, QPalette::Button, QPalette::Highlight, QPalette::AlternateBase, QPalette::ToolTipBase,
                      QPalette::Light, QPalette::Midlight, QPalette::Mid, QPalette::Dark, QPalette::Shadow, QPalette::Link, QPalette::Accent})
        p.setColor(QPalette::Disabled, role, p.color(QPalette::Active, role));
    return p;
}

void M3EColors::watch(std::function<void()> onChange) {
    static QFileSystemWatcher *w = nullptr;
    static QTimer *debounce = nullptr;
    static std::function<void()> cb;
    cb = std::move(onChange);
    if (w) return;
    w = new QFileSystemWatcher;
    debounce = new QTimer; debounce->setSingleShot(true); debounce->setInterval(200);
    const QString path = confPath();
    auto arm = [path] {   // matugen may replace the file: (re)watch both the file and its directory
        const QFileInfo fi(path);
        if (fi.exists() && !w->files().contains(path)) w->addPath(path);
        if (fi.dir().exists() && !w->directories().contains(fi.absolutePath())) w->addPath(fi.absolutePath());
    };
    arm();
    QObject::connect(w, &QFileSystemWatcher::fileChanged, debounce, [arm] { arm(); debounce->start(); });
    QObject::connect(w, &QFileSystemWatcher::directoryChanged, debounce, [arm] { arm(); debounce->start(); });
    QObject::connect(debounce, &QTimer::timeout, [] { M3EColors::reload(); if (cb) cb(); });
}
