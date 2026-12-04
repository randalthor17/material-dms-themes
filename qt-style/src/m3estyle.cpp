#include "m3estyle.h"
#include "colors.h"
#include "tokens.h"
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QVariantAnimation>
#include <algorithm>
#include <cmath>

namespace {
using namespace tok;
inline const M3EColors &C(const QStyleOption *o) { return M3EColors::forPalette(o->palette); }
inline bool on(const QStyleOption *o, QStyle::StateFlag f) { return o->state & f; }

void rounded(QPainter *p, const QRectF &r, qreal radius, const QColor &fill) {
    p->setPen(Qt::NoPen); p->setBrush(fill);
    radius = std::min(radius, std::min(r.width(), r.height()) / 2);
    p->drawRoundedRect(r, radius, radius);
}
// per-corner radii (top-left, top-right, bottom-right, bottom-left), each capped to half the shorter side
void roundedCorners(QPainter *p, const QRectF &r, qreal tl, qreal tr, qreal br, qreal bl, const QColor &fill) {
    const qreal m = std::min(r.width(), r.height()) / 2;
    tl = std::min(tl, m); tr = std::min(tr, m); br = std::min(br, m); bl = std::min(bl, m);
    QPainterPath path;
    path.moveTo(r.left() + tl, r.top());
    path.lineTo(r.right() - tr, r.top());          path.arcTo(QRectF(r.right() - 2 * tr, r.top(), 2 * tr, 2 * tr), 90, -90);
    path.lineTo(r.right(), r.bottom() - br);       path.arcTo(QRectF(r.right() - 2 * br, r.bottom() - 2 * br, 2 * br, 2 * br), 0, -90);
    path.lineTo(r.left() + bl, r.bottom());        path.arcTo(QRectF(r.left(), r.bottom() - 2 * bl, 2 * bl, 2 * bl), 270, -90);
    path.lineTo(r.left(), r.top() + tl);           path.arcTo(QRectF(r.left(), r.top(), 2 * tl, 2 * tl), 180, -90);
    path.closeSubpath();
    p->setPen(Qt::NoPen); p->setBrush(fill); p->drawPath(path);
}
void outlined(QPainter *p, const QRectF &r, qreal radius, const QColor &line, qreal width, const QColor &fill = Qt::transparent) {
    QRectF rr = r.adjusted(width / 2, width / 2, -width / 2, -width / 2);
    p->setPen(QPen(line, width)); p->setBrush(fill);
    radius = std::min(radius, std::min(rr.width(), rr.height()) / 2);
    p->drawRoundedRect(rr, radius, radius);
}
void ring(QPainter *p, const QRectF &r, qreal radius, const QColor &c) {
    // focus ring: 3 dp outside the shape, 2 dp gap (state.focus_ring_*)
    qreal g = state_focus_ring_offset;
    outlined(p, r.adjusted(-g - state_focus_ring_width, -g - state_focus_ring_width, g + state_focus_ring_width, g + state_focus_ring_width),
             radius + g + state_focus_ring_width, c, state_focus_ring_width);
}
void chevron(QPainter *p, const QRectF &r, const QColor &c, bool down) {
    p->setPen(QPen(c, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p->setBrush(Qt::NoBrush);
    const qreal cx = r.center().x(), cy = r.center().y(), d = 3.5;
    QPolygonF pts; pts << QPointF(cx - d, cy - (down ? d / 2 : -d / 2)) << QPointF(cx, cy + (down ? d / 2 : -d / 2)) << QPointF(cx + d, cy - (down ? d / 2 : -d / 2));
    p->drawPolyline(pts);
}
}

// Phase (0..1) of an endless animation owned by the widget; keeps the widget repainting while it is visible.
static qreal loopPhase(const QWidget *w, int ms) {
    if (!w) return 0;
    auto *ww = const_cast<QWidget *>(w);
    auto *a = ww->findChild<QVariantAnimation *>(QStringLiteral("m3e.phase"), Qt::FindDirectChildrenOnly);
    if (!a) {
        a = new QVariantAnimation(ww); a->setObjectName(QStringLiteral("m3e.phase"));
        a->setStartValue(0.0); a->setEndValue(1.0); a->setDuration(ms); a->setLoopCount(-1);
        QObject::connect(a, &QVariantAnimation::valueChanged, ww, [ww] { if (ww->isVisible()) ww->update(); });
        a->start();
    }
    return a->currentValue().toReal();
}
// A horizontal wave of the given amplitude/wavelength between x0..x1 centred on cy, as a stroked round-capped path.
static void waveLine(QPainter *p, qreal x0, qreal x1, qreal cy, qreal amp, qreal wl, qreal phase, qreal thick, const QColor &col) {
    QPainterPath path; bool first = true;
    for (qreal x = x0; x <= x1 + 0.5; x += 1.5) {
        const qreal xx = std::min(x, x1), y = cy + amp * std::sin(2 * M_PI * ((xx - x0) / wl - phase));
        if (first) { path.moveTo(xx, y); first = false; } else path.lineTo(xx, y);
    }
    p->setBrush(Qt::NoBrush); p->setPen(QPen(col, thick, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p->drawPath(path);
}

M3EStyle::M3EStyle() : QProxyStyle(QStringLiteral("Fusion")) {
    // live colors: when the generated colors file changes, rebuild the application palette and repaint everything
    M3EColors::watch([] {
        if (!M3EColors::fromFile() || !qApp) return;
        QApplication::setPalette(M3EColors::palette());
        for (QWidget *w : QApplication::allWidgets()) w->update();
    });
}
M3EStyle::~M3EStyle() = default;

void M3EStyle::polish(QPalette &pal) {
    QProxyStyle::polish(pal);
    if (M3EColors::fromFile()) pal = M3EColors::palette();   // the roles carry the full scheme: no dependence on the platform theme
}

void M3EStyle::polish(QWidget *w) {
    QProxyStyle::polish(w);
    if (qobject_cast<QMenu *>(w) || w->inherits("QComboBoxPrivateContainer")) w->setAttribute(Qt::WA_TranslucentBackground);
    if (qobject_cast<QAbstractButton *>(w) || qobject_cast<QComboBox *>(w)) w->setAttribute(Qt::WA_Hover);
    if (auto *le = qobject_cast<QLineEdit *>(w); le && !le->parentWidget()->inherits("QAbstractSpinBox") && !qobject_cast<QComboBox *>(le->parentWidget()))
        le->setTextMargins(space_s150 - 4, 0, space_s150 - 4, 0);       // 12dp inside the outline
}
void M3EStyle::unpolish(QWidget *w) {
    if (auto *le = qobject_cast<QLineEdit *>(w)) le->setTextMargins(0, 0, 0, 0);
    QProxyStyle::unpolish(w);
}

qreal M3EStyle::animated(const QWidget *w, const char *key, qreal target) const {
    if (!w) return target;
    auto *ww = const_cast<QWidget *>(w);
    auto *a = ww->findChild<QVariantAnimation *>(QLatin1String(key), Qt::FindDirectChildrenOnly);
    if (!a) {
        a = new QVariantAnimation(ww); a->setObjectName(QLatin1String(key));
        a->setProperty("v", target); a->setProperty("t", target);
        connect(a, &QVariantAnimation::valueChanged, ww, [a, ww](const QVariant &v) { a->setProperty("v", v); ww->update(); });
        return target;
    }
    if (!qFuzzyCompare(a->property("t").toReal() + 1, target + 1)) {
        a->stop();
        a->setStartValue(a->property("v").toReal()); a->setEndValue(target); a->setProperty("t", target);
        a->setDuration(motion_medium);                     // fast/default spatial spring ~ overshoot ease
        QEasingCurve ec(QEasingCurve::OutBack); ec.setOvershoot(1.4); a->setEasingCurve(ec);
        a->start();
    }
    return a->state() == QAbstractAnimation::Running ? a->currentValue().toReal() : target;
}

int M3EStyle::pixelMetric(PixelMetric m, const QStyleOption *o, const QWidget *w) const {
    switch (m) {
    case PM_SliderThickness: return slider_handle_h;
    case PM_SliderLength: return slider_handle_w;
    case PM_SliderControlThickness: return slider_handle_h;
    case PM_ScrollBarExtent: return 14;
    case PM_ScrollBarSliderMin: return 36;
    case PM_IndicatorWidth: case PM_IndicatorHeight: return checkbox_box + 4;
    case PM_ExclusiveIndicatorWidth: case PM_ExclusiveIndicatorHeight: return radio_icon + 4;
    case PM_ButtonMargin: return 0;
    case PM_DefaultFrameWidth: return 1;
    case PM_TabBarTabVSpace: return 0;
    case PM_ProgressBarChunkWidth: return 1;
    case PM_MenuPanelWidth: return menu_group_pad;        // panel padding around the groups
    case PM_SmallIconSize: return 20;
    default: return QProxyStyle::pixelMetric(m, o, w);
    }
}

int M3EStyle::styleHint(StyleHint h, const QStyleOption *o, const QWidget *w, QStyleHintReturn *r) const {
    switch (h) {
    case SH_ComboBox_Popup: return 1;
    case SH_Menu_Scrollable: return 1;
    case SH_Slider_AbsoluteSetButtons: return Qt::LeftButton;
    case SH_ScrollBar_Transient: return 0;
    case SH_Widget_Animation_Duration: return motion_medium;
    default: return QProxyStyle::styleHint(h, o, w, r);
    }
}

QSize M3EStyle::sizeFromContents(ContentsType t, const QStyleOption *o, const QSize &s, const QWidget *w) const {
    switch (t) {
    case CT_PushButton: {
        QSize r = QProxyStyle::sizeFromContents(t, o, s, w);
        const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o);
        const bool text = b && !b->text.isEmpty();
        const int padx = text ? button_sm_pad * 2 : 0;
        r.setWidth(std::max(text ? 64 : button_sm_height, s.width() + padx));
        r.setHeight(std::max(button_sm_height, s.height()));
        return r;
    }
    case CT_LineEdit: case CT_SpinBox: case CT_ComboBox: {
        QSize r = QProxyStyle::sizeFromContents(t, o, s, w);
        r.setHeight(std::max(r.height(), button_sm_height));
        if (t == CT_ComboBox) r.setWidth(s.width() + 36 + space_s200 + 8);          // arrow area + left padding
        if (t == CT_SpinBox) r.setWidth(s.width() + 24 + space_s150 + 8);
        return r;
    }
    case CT_ItemViewItem: { QSize r = QProxyStyle::sizeFromContents(t, o, s, w); r.setHeight(std::max(r.height() + 6, density_list_row)); return r; }   // dense desktop lists, same value as the GTK sidebar rows
    case CT_TabBarTab: { QSize r = QProxyStyle::sizeFromContents(t, o, s, w); r.setHeight(tab_height); r.setWidth(r.width() + space_s200); return r; }
    case CT_MenuItem: {
        QSize r = QProxyStyle::sizeFromContents(t, o, s, w);
        const auto *mi = qstyleoption_cast<const QStyleOptionMenuItem *>(o);
        if (mi && mi->menuItemType == QStyleOptionMenuItem::Separator) return QSize(r.width(), menu_item_gap);   // the gap between groups
        r.setHeight(menu_item_h); r.setWidth(r.width() + menu_item_pad + 24); return r;
    }
    case CT_CheckBox: case CT_RadioButton: { QSize r = QProxyStyle::sizeFromContents(t, o, s, w); r.setHeight(std::max(r.height(), checkbox_state_layer)); return r; }
    case CT_ProgressBar: { QSize r = QProxyStyle::sizeFromContents(t, o, s, w); r.setHeight(std::max(progress_thickness + 8, r.height() - 8)); return r; }
    default: return QProxyStyle::sizeFromContents(t, o, s, w);
    }
}

QRect M3EStyle::subElementRect(SubElement e, const QStyleOption *o, const QWidget *w) const {
    if (e == SE_ProgressBarGroove || e == SE_ProgressBarContents || e == SE_ProgressBarLabel) return o->rect;
    return QProxyStyle::subElementRect(e, o, w);
}

// ---- buttons --------------------------------------------------------------------------------------------------------
void M3EStyle::drawButtonBevel(const QStyleOptionButton *o, QPainter *p, const QWidget *w) const {
    const M3EColors &c = C(o);
    const bool enabled = on(o, State_Enabled), hover = on(o, State_MouseOver), down = on(o, State_Sunken), checked = on(o, State_On);
    const bool inDialog = w && qobject_cast<QDialogButtonBox *>(w->parentWidget());    // dialog actions are text buttons
    const bool flat = (o->features & QStyleOptionButton::Flat) || inDialog, def = (o->features & QStyleOptionButton::DefaultButton) && !inDialog;
    QColor bg, fg;
    if (flat && !checked) { bg = Qt::transparent; fg = c.primary; }
    else if (checked) { bg = c.secondary; fg = c.onSecondary; }
    else if (def) { bg = c.primary; fg = c.onPrimary; }
    else { bg = c.secondaryContainer; fg = c.onSecondaryContainer; }
    const QRectF r = QRectF(o->rect);
    const qreal full = std::min({r.height() / 2, r.width() / 2, qreal(button_md_half)});   // pill, but tall buttons stay rounded rectangles
    // shape: pill at rest, 12 selected, 8 pressed (ButtonSmall tokens)
    const qreal target = !enabled ? full : down ? shape_sm : checked ? shape_md : full;
    const qreal radius = animated(w, "m3e.radius", target);
    p->setRenderHint(QPainter::Antialiasing);
    if (enabled) {
        rounded(p, r, radius, bg);
        const qreal layer = down ? state_pressed : hover ? state_hover : 0;
        if (layer > 0) rounded(p, r, radius, withAlpha(fg, layer));
        if (on(o, State_HasFocus) && on(o, State_KeyboardFocusChange)) ring(p, r, radius, c.secondary);
    } else {
        rounded(p, r, full, flat ? QColor(Qt::transparent) : withAlpha(c.onSurface, state_disabled_container));
    }
}

void M3EStyle::drawPrimitive(PrimitiveElement e, const QStyleOption *o, QPainter *p, const QWidget *w) const {
    const M3EColors &c = C(o);
    const bool enabled = on(o, State_Enabled), hover = on(o, State_MouseOver), down = on(o, State_Sunken);
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    struct Restore { QPainter *p; ~Restore() { p->restore(); } } restore{p};
    switch (e) {
    case PE_PanelButtonCommand:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o)) { drawButtonBevel(b, p, w); return; }
        break;
    case PE_FrameFocusRect: return;                                        // focus is drawn by each element
    case PE_PanelButtonTool: {
        const QRectF r(o->rect);
        const bool checked = on(o, State_On);
        QColor fg = checked ? c.onSecondaryContainer : c.onSurfaceVariant;
        if (checked) rounded(p, r, shape_md, c.secondaryContainer);
        const qreal layer = down ? state_pressed : (hover && enabled) ? state_hover : 0;
        if (layer > 0) rounded(p, r, checked ? shape_md : r.height() / 2, withAlpha(fg, layer));
        return;
    }
    case PE_PanelLineEdit: case PE_FrameLineEdit: {
        if (e == PE_PanelLineEdit) {
            const auto *f = qstyleoption_cast<const QStyleOptionFrame *>(o);
            if (f && f->lineWidth == 0) return;                          // frameless (inside combo/spin)
        }
        if (w && w->parentWidget() && (w->parentWidget()->inherits("QAbstractSpinBox") || qobject_cast<QComboBox *>(w->parentWidget()))) return;
        const QRectF r(o->rect);
        const bool focus = on(o, State_HasFocus);
        QColor line = !enabled ? withAlpha(c.onSurface, state_disabled_container) : focus ? c.primary : hover ? c.onSurface : c.outline;
        const qreal width = focus ? text_field_outline_focus : text_field_outline;
        const bool search = w && w->inherits("QLineEdit") && false;
        outlined(p, r, search ? r.height() / 2 : shape_xs, line, width);
        return;
    }
    case PE_Frame: case PE_FrameGroupBox: {
        outlined(p, QRectF(o->rect), shape_xs, c.outlineVariant, 1); return;
    }
    case PE_FrameTabWidget: return;
    case PE_FrameTabBarBase: { p->setPen(QPen(c.outlineVariant, 1)); p->drawLine(o->rect.bottomLeft(), o->rect.bottomRight()); return; }
    case PE_IndicatorCheckBox: {
        const QRectF box = QRectF(o->rect).adjusted(0, 0, 0, 0);
        const qreal s = checkbox_box;
        const QRectF b(box.center().x() - s / 2, box.center().y() - s / 2, s, s);
        const bool checked = on(o, State_On), partial = on(o, State_NoChange);
        if (enabled && (hover || down)) { // 40dp state layer
            const qreal d = checkbox_state_layer;
            QRectF layer(box.center().x() - d / 2, box.center().y() - d / 2, d, d);
            rounded(p, layer, d / 2, withAlpha(checked ? c.primary : c.onSurface, down ? state_pressed : state_hover));
        }
        const QColor edge = !enabled ? withAlpha(c.onSurface, state_disabled_content) : c.onSurfaceVariant;
        if (checked || partial) {
            rounded(p, b, 2, enabled ? c.primary : withAlpha(c.onSurface, state_disabled_content));
            p->setPen(QPen(enabled ? c.onPrimary : c.surface, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p->setBrush(Qt::NoBrush);
            if (partial) p->drawLine(QPointF(b.left() + 4, b.center().y()), QPointF(b.right() - 4, b.center().y()));
            else { QPolygonF chk; chk << QPointF(b.left() + 4, b.center().y() + .5) << QPointF(b.left() + 7.5, b.bottom() - 5) << QPointF(b.right() - 4, b.top() + 5); p->drawPolyline(chk); }
        } else outlined(p, b, 2, edge, checkbox_outline);
        return;
    }
    case PE_IndicatorRadioButton: {
        const QRectF box(o->rect); const qreal s = radio_icon;
        const QRectF b(box.center().x() - s / 2, box.center().y() - s / 2, s, s);
        const bool checked = on(o, State_On);
        if (enabled && (hover || down)) {
            const qreal d = radio_state_layer;
            rounded(p, QRectF(box.center().x() - d / 2, box.center().y() - d / 2, d, d), d / 2, withAlpha(checked ? c.primary : c.onSurface, down ? state_pressed : state_hover));
        }
        const QColor col = !enabled ? withAlpha(c.onSurface, state_disabled_content) : checked ? c.primary : c.onSurfaceVariant;
        outlined(p, b, s / 2, col, 2);
        if (checked) rounded(p, b.adjusted(5, 5, -5, -5), 5, col);
        return;
    }
    case PE_PanelMenu: {
        // Expressive grouped menu: items between separators form groups (large outer corners, small inner ones, 2 dp apart)
        rounded(p, QRectF(o->rect), shape_lg + 2, c.surfaceContainerLow);
        const auto *menu = qobject_cast<const QMenu *>(w);
        QList<QRectF> groups; QRectF cur;
        if (menu) {
            for (QAction *a : menu->actions()) {
                if (!a->isVisible()) continue;
                if (a->isSeparator()) { if (!cur.isNull()) groups << cur; cur = QRectF(); continue; }
                const QRectF g(menu->actionGeometry(a)); cur = cur.isNull() ? g : cur.united(g);
            }
            if (!cur.isNull()) groups << cur;
        }
        if (groups.isEmpty()) { rounded(p, QRectF(o->rect).adjusted(menu_group_pad, menu_group_pad, -menu_group_pad, -menu_group_pad), shape_lg, c.surfaceContainerHigh); return; }
        for (int i = 0; i < groups.size(); ++i) {
            const qreal top = i == 0 ? shape_lg : shape_xs, bot = i == groups.size() - 1 ? shape_lg : shape_xs;
            roundedCorners(p, groups[i].adjusted(0, i == 0 ? 0 : 0, 0, 0), top, top, bot, bot, c.surfaceContainerHigh);
        }
        return;
    }
    case PE_FrameMenu: return;
    case PE_PanelTipLabel: { rounded(p, QRectF(o->rect), shape_xs, c.inverseSurface); return; }
    case PE_FrameTabBarBase + 1000: break;
    case PE_PanelItemViewItem: {
        const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(o);
        if (!v) break;
        const QRectF r = QRectF(v->rect).adjusted(0, 1, 0, -1);
        const QColor fill = (v->state & State_Selected) ? c.secondaryContainer : (v->state & State_MouseOver) ? withAlpha(c.onSurface, state_hover) : QColor();
        if (!fill.isValid()) return;
        // multi-column rows: one pill across the row (round only the first cell's left and last cell's right corners)
        using Pos = QStyleOptionViewItem;
        const qreal rad = shape_md;
        const bool first = v->viewItemPosition == Pos::Beginning || v->viewItemPosition == Pos::OnlyOne || v->viewItemPosition == Pos::Invalid;
        const bool last = v->viewItemPosition == Pos::End || v->viewItemPosition == Pos::OnlyOne || v->viewItemPosition == Pos::Invalid;
        roundedCorners(p, r, first ? rad : 0, last ? rad : 0, last ? rad : 0, first ? rad : 0, fill);
        return;
    }
    default: break;
    }
    QProxyStyle::drawPrimitive(e, o, p, w);
}

void M3EStyle::drawControl(ControlElement e, const QStyleOption *o, QPainter *p, const QWidget *w) const {
    const M3EColors &c = C(o);
    switch (e) {
    case CE_PushButtonBevel:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o)) { p->save(); drawButtonBevel(b, p, w); p->restore(); return; }
        break;
    case CE_PushButtonLabel:
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o)) {
            QStyleOptionButton copy(*b);
            const bool inDialog = w && qobject_cast<QDialogButtonBox *>(w->parentWidget());
            const bool flat = (b->features & QStyleOptionButton::Flat) || inDialog, def = (b->features & QStyleOptionButton::DefaultButton) && !inDialog, checked = on(b, State_On);
            QColor fg = flat && !checked ? c.primary : checked ? c.onSecondary : def ? c.onPrimary : c.onSecondaryContainer;
            if (!on(b, State_Enabled)) fg = withAlpha(c.onSurface, state_disabled_content);
            for (auto g : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) { copy.palette.setColor(g, QPalette::ButtonText, fg); copy.palette.setColor(g, QPalette::WindowText, fg); }
            QFont f = p->font(); f.setWeight(QFont::Medium); p->setFont(f);               // label-large is weight 500 (GTK buttons too)
            QProxyStyle::drawControl(e, &copy, p, w); return;
        }
        break;
    case CE_HeaderSection: {                 // flat table header: bottom divider, hover state layer (not a pill button)
        p->save(); p->setRenderHint(QPainter::Antialiasing, false);
        if (on(o, State_MouseOver) && on(o, State_Enabled)) p->fillRect(o->rect, withAlpha(c.onSurface, state_hover));
        p->setPen(QPen(c.outlineVariant, 1)); p->drawLine(o->rect.bottomLeft(), o->rect.bottomRight());
        p->restore(); return;
    }
    case CE_ProgressBarGroove: return;       // drawn with the contents so the gap between fill and track is exact
    case CE_ProgressBarContents: {
        const auto *pb = qstyleoption_cast<const QStyleOptionProgressBar *>(o);
        if (!pb) break;
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        const bool horiz = pb->state & State_Horizontal;
        const qreal t = progress_thickness;
        QRectF track = QRectF(pb->rect);
        track = horiz ? QRectF(track.left(), track.center().y() - t / 2, track.width(), t) : QRectF(track.center().x() - t / 2, track.top(), t, track.height());
        const bool busy = pb->maximum == pb->minimum;
        const bool wavy = horiz && (busy || (w && w->property("m3eWavy").toBool()));
        if (wavy) {                              // wavy active indicator: 3 dp amplitude, 40 dp wavelength (20 indeterminate)
            const qreal len = track.width(), cy = track.center().y();
            const qreal ph = loopPhase(w, busy ? 1100 : 1600);
            const qreal frac = busy ? 0.35 : std::clamp((pb->progress - pb->minimum) / qreal(pb->maximum - pb->minimum), 0.0, 1.0);
            qreal a0 = track.left(), a1 = track.left() + len * frac;
            if (busy) { const qreal c0 = -0.35 + 1.35 * ph; a0 = track.left() + len * std::max(0.0, c0); a1 = track.left() + len * std::min(1.0, c0 + 0.35); }
            const qreal gapw = progress_gap + t / 2;
            if (a1 + gapw < track.right()) rounded(p, QRectF(a1 + gapw, cy - t / 2, track.right() - a1 - gapw, t), t / 2, c.secondaryContainer);
            if (busy && a0 - gapw > track.left()) rounded(p, QRectF(track.left(), cy - t / 2, a0 - gapw - track.left(), t), t / 2, c.secondaryContainer);
            if (a1 > a0 + 1) waveLine(p, a0 + t / 2, a1 - t / 2, cy, progress_wave_amplitude, busy ? progress_wave_length_indeterminate : progress_wave_length, busy ? 0 : ph, t, c.primary);
            p->restore(); return;
        }
        const qreal span = pb->maximum - pb->minimum;
        const qreal frac = span > 0 ? std::clamp((pb->progress - pb->minimum) / span, 0.0, 1.0) : 0.0;
        const qreal len = (horiz ? track.width() : track.height());
        const qreal fill = len * frac, gap = progress_gap;
        QRectF active = horiz ? QRectF(track.left(), track.top(), fill, t) : QRectF(track.left(), track.bottom() - fill, t, fill);
        QRectF rest = horiz ? QRectF(track.left() + fill + gap, track.top(), std::max(0.0, len - fill - gap), t) : QRectF(track.left(), track.top(), t, std::max(0.0, len - fill - gap));
        if (frac < 1 && rest.width() > 0 && rest.height() > 0) rounded(p, rest, t / 2, c.secondaryContainer);
        if (frac > 0) rounded(p, active, t / 2, c.primary);
        if (frac < 1 && horiz) rounded(p, QRectF(track.right() - t, track.center().y() - progress_stop / 2.0, progress_stop, progress_stop), progress_stop / 2.0, c.primary); // stop dot
        p->restore(); return;
    }
    case CE_ProgressBarLabel: break;
    case CE_TabBarTabShape: {
        const auto *t = qstyleoption_cast<const QStyleOptionTab *>(o);
        if (!t) break;
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        const bool sel = t->state & State_Selected;
        if ((t->state & State_MouseOver) && !sel) rounded(p, QRectF(t->rect).adjusted(4, 4, -4, -4), shape_md, withAlpha(c.onSurface, state_hover));
        if (sel) { QRectF r = QRectF(t->rect); QRectF ind(r.left() + 8, r.bottom() - tab_indicator, r.width() - 16, tab_indicator); rounded(p, ind, tab_indicator / 2.0, c.primary); }
        p->restore(); return;
    }
    case CE_TabBarTabLabel: {
        if (const auto *t = qstyleoption_cast<const QStyleOptionTab *>(o)) {
            QStyleOptionTab copy(*t);
            const QColor fg = (t->state & State_Selected) ? c.primary : c.onSurfaceVariant;
            for (auto g : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) copy.palette.setColor(g, QPalette::WindowText, fg);
            copy.palette.setColor(QPalette::ButtonText, fg);
            QProxyStyle::drawControl(e, &copy, p, w); return;
        }
        break;
    }
    case CE_MenuItem: {
        const auto *m = qstyleoption_cast<const QStyleOptionMenuItem *>(o);
        if (!m) break;
        if (m->menuItemType == QStyleOptionMenuItem::Separator) return;      // groups are separated by a gap, not a line
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(m->rect).adjusted(0, menu_item_gap / 2.0, 0, -menu_item_gap / 2.0);
        const bool sel = (m->state & State_Selected) && (m->state & State_Enabled);
        if (m->checked && m->menuItemType != QStyleOptionMenuItem::SubMenu) rounded(p, r, shape_md, c.tertiaryContainer);
        if (sel) rounded(p, r, shape_md, withAlpha(c.onSurface, state_hover));
        p->restore();
        QStyleOptionMenuItem copy(*m);
        copy.state &= ~State_Selected;                    // we painted the highlight; keep Fusion from painting its own
        copy.rect = m->rect.adjusted(menu_item_pad / 2, 0, -menu_item_pad / 2, 0);
        const QColor mfg = m->checked ? c.onTertiaryContainer : c.onSurface;
        for (auto g : {QPalette::Active, QPalette::Inactive}) { copy.palette.setColor(g, QPalette::Text, mfg); copy.palette.setColor(g, QPalette::WindowText, mfg); copy.palette.setColor(g, QPalette::ButtonText, mfg); }
        QProxyStyle::drawControl(e, &copy, p, w); return;
    }
    case CE_MenuEmptyArea: return;
    case CE_ScrollBarSlider: case CE_ScrollBarAddLine: case CE_ScrollBarSubLine: case CE_ScrollBarAddPage: case CE_ScrollBarSubPage: case CE_ScrollBarFirst: case CE_ScrollBarLast: return;
    default: break;
    }
    QProxyStyle::drawControl(e, o, p, w);
}

// ---- complex controls ------------------------------------------------------------------------------------------------
QRect M3EStyle::scrollHandleRect(const QStyleOptionSlider *o) const {
    const bool horiz = o->orientation == Qt::Horizontal;
    const int len = horiz ? o->rect.width() : o->rect.height();
    const int range = o->maximum - o->minimum;
    int sl = range > 0 ? int(qint64(len) * o->pageStep / (range + o->pageStep)) : len;
    sl = std::clamp(sl, 36, std::max(36, len));
    const int pos = range > 0 ? sliderPositionFromValue(o->minimum, o->maximum, o->sliderPosition, len - sl, o->upsideDown) : 0;
    return horiz ? QRect(o->rect.x() + pos, o->rect.y(), sl, o->rect.height()) : QRect(o->rect.x(), o->rect.y() + pos, o->rect.width(), sl);
}

void M3EStyle::drawScrollBar(const QStyleOptionSlider *o, QPainter *p, const QWidget *) const {
    const M3EColors &c = C(o);
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    const bool horiz = o->orientation == Qt::Horizontal;
    QRectF h = QRectF(scrollHandleRect(o));
    const qreal thick = (o->state & (State_MouseOver | State_Sunken)) ? 8 : 6;
    h = horiz ? QRectF(h.left() + 1, h.center().y() - thick / 2, h.width() - 2, thick) : QRectF(h.center().x() - thick / 2, h.top() + 1, thick, h.height() - 2);
    if (o->maximum > o->minimum) rounded(p, h, thick / 2, withAlpha(c.onSurfaceVariant, (o->state & State_Sunken) ? 0.9 : 0.55));
    p->restore();
}

void M3EStyle::drawSlider(const QStyleOptionSlider *o, QPainter *p, const QWidget *) const {
    const M3EColors &c = C(o);
    p->save(); p->setRenderHint(QPainter::Antialiasing);
    const bool horiz = o->orientation == Qt::Horizontal, enabled = on(o, State_Enabled);
    const QRectF groove = QRectF(subControlRect(CC_Slider, o, SC_SliderGroove, nullptr));
    const QRectF handle = QRectF(subControlRect(CC_Slider, o, SC_SliderHandle, nullptr));
    const qreal gap = slider_gap, t = slider_track;
    const QColor active = enabled ? c.primary : withAlpha(c.onSurface, state_disabled_content);
    const QColor inactive = enabled ? c.secondaryContainer : withAlpha(c.onSurface, state_disabled_container);
    if (horiz) {
        const qreal cy = groove.center().y();
        QRectF left(groove.left(), cy - t / 2, std::max(0.0, handle.left() - gap - groove.left()), t);
        QRectF right(handle.right() + gap, cy - t / 2, std::max(0.0, groove.right() - handle.right() - gap), t);
        const qreal in = 2;                                  // corners facing the handle (slider spec image)
        if (left.width() > 0) roundedCorners(p, left, t / 2, in, in, t / 2, active);
        if (right.width() > 0) roundedCorners(p, right, in, t / 2, t / 2, in, inactive);
        if (right.width() > slider_stop * 2) rounded(p, QRectF(right.right() - slider_stop_gap - slider_stop, cy - slider_stop / 2.0, slider_stop, slider_stop), slider_stop / 2.0, active);
    } else {
        const qreal cx = groove.center().x();
        QRectF bottom(cx - t / 2, handle.bottom() + gap, t, std::max(0.0, groove.bottom() - handle.bottom() - gap));
        QRectF top(cx - t / 2, groove.top(), t, std::max(0.0, handle.top() - gap - groove.top()));
        const qreal in = 2;
        if (bottom.height() > 0) roundedCorners(p, bottom, in, in, t / 2, t / 2, active);
        if (top.height() > 0) roundedCorners(p, top, t / 2, t / 2, in, in, inactive);
    }
    const qreal hw = (o->state & State_Sunken) ? slider_handle_w_pressed : slider_handle_w;
    QRectF hr = handle; if (horiz) hr = QRectF(handle.center().x() - hw / 2, handle.top(), hw, handle.height()); else hr = QRectF(handle.left(), handle.center().y() - hw / 2, handle.width(), hw);
    rounded(p, hr, hw / 2, active);
    if ((o->state & State_HasFocus) && (o->state & State_KeyboardFocusChange)) ring(p, hr, hw / 2, c.primary);
    p->restore();
}

void M3EStyle::drawComplexControl(ComplexControl cc, const QStyleOptionComplex *o, QPainter *p, const QWidget *w) const {
    const M3EColors &c = C(o);
    switch (cc) {
    case CC_Slider: if (const auto *s = qstyleoption_cast<const QStyleOptionSlider *>(o)) { drawSlider(s, p, w); return; } break;
    case CC_ScrollBar: if (const auto *s = qstyleoption_cast<const QStyleOptionSlider *>(o)) { drawScrollBar(s, p, w); return; } break;
    case CC_ComboBox: {
        const auto *cb = qstyleoption_cast<const QStyleOptionComboBox *>(o);
        if (!cb) break;
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        const bool enabled = on(o, State_Enabled), focus = on(o, State_HasFocus) || (cb->state & State_On), hover = on(o, State_MouseOver);
        if (cb->frame) {
            const QColor line = !enabled ? withAlpha(c.onSurface, state_disabled_container) : focus ? c.primary : hover ? c.onSurface : c.outline;
            outlined(p, QRectF(o->rect), shape_xs, line, focus ? text_field_outline_focus : text_field_outline);
        }
        chevron(p, QRectF(subControlRect(cc, o, SC_ComboBoxArrow, w)), enabled ? c.onSurfaceVariant : withAlpha(c.onSurface, state_disabled_content), true);
        p->restore();
        return;                                     // QComboBox draws its label itself (CE_ComboBoxLabel)
    }
    case CC_SpinBox: {
        const auto *sb = qstyleoption_cast<const QStyleOptionSpinBox *>(o);
        if (!sb) break;
        p->save(); p->setRenderHint(QPainter::Antialiasing);
        const bool enabled = on(o, State_Enabled), focus = on(o, State_HasFocus) || (w && w->hasFocus());
        if (sb->frame) outlined(p, QRectF(o->rect), shape_xs, !enabled ? withAlpha(c.onSurface, state_disabled_container) : focus ? c.primary : c.outline, focus ? text_field_outline_focus : text_field_outline);
        const QColor ac = enabled ? c.onSurfaceVariant : withAlpha(c.onSurface, state_disabled_content);
        chevron(p, QRectF(subControlRect(cc, o, SC_SpinBoxUp, w)), ac, false);
        chevron(p, QRectF(subControlRect(cc, o, SC_SpinBoxDown, w)), ac, true);
        p->restore(); return;
    }
    default: break;
    }
    QProxyStyle::drawComplexControl(cc, o, p, w);
}

QRect M3EStyle::subControlRect(ComplexControl cc, const QStyleOptionComplex *o, SubControl sc, const QWidget *w) const {
    switch (cc) {
    case CC_ScrollBar: {
        const auto *s = qstyleoption_cast<const QStyleOptionSlider *>(o);
        if (!s) break;
        switch (sc) {
        case SC_ScrollBarGroove: return s->rect;
        case SC_ScrollBarSlider: return scrollHandleRect(s);
        case SC_ScrollBarAddLine: case SC_ScrollBarSubLine: return QRect();
        case SC_ScrollBarAddPage: { QRect sl = scrollHandleRect(s); return s->orientation == Qt::Horizontal ? QRect(sl.right() + 1, s->rect.y(), s->rect.right() - sl.right(), s->rect.height()) : QRect(s->rect.x(), sl.bottom() + 1, s->rect.width(), s->rect.bottom() - sl.bottom()); }
        case SC_ScrollBarSubPage: { QRect sl = scrollHandleRect(s); return s->orientation == Qt::Horizontal ? QRect(s->rect.x(), s->rect.y(), sl.left() - s->rect.x(), s->rect.height()) : QRect(s->rect.x(), s->rect.y(), s->rect.width(), sl.top() - s->rect.y()); }
        default: break;
        }
        break;
    }
    case CC_Slider: {
        const auto *s = qstyleoption_cast<const QStyleOptionSlider *>(o);
        if (!s) break;
        const bool horiz = s->orientation == Qt::Horizontal;
        const int thick = slider_handle_h, hl = slider_handle_w + 2 * slider_gap;      // handle plus its gaps travels the groove
        const QRect r = s->rect;
        const int len = (horiz ? r.width() : r.height()) - hl;
        const int pos = sliderPositionFromValue(s->minimum, s->maximum, s->sliderPosition, std::max(0, len), s->upsideDown);
        if (sc == SC_SliderGroove) return horiz ? QRect(r.x(), r.center().y() - slider_track / 2, r.width(), slider_track) : QRect(r.center().x() - slider_track / 2, r.y(), slider_track, r.height());
        if (sc == SC_SliderHandle) return horiz ? QRect(r.x() + pos + slider_gap, r.center().y() - thick / 2, slider_handle_w, thick) : QRect(r.center().x() - thick / 2, r.y() + pos + slider_gap, thick, slider_handle_w);
        break;
    }
    case CC_ComboBox: {
        const QRect r = o->rect; const int ar = 36;
        if (sc == SC_ComboBoxArrow) return QRect(r.right() - ar + 1, r.y(), ar, r.height());
        if (sc == SC_ComboBoxEditField) return QRect(r.x() + space_s200, r.y() + 2, r.width() - ar - space_s200, r.height() - 4);
        if (sc == SC_ComboBoxFrame) return r;
        if (sc == SC_ComboBoxListBoxPopup) return r;
        break;
    }
    case CC_SpinBox: {
        const QRect r = o->rect; const int bw = 24;
        if (sc == SC_SpinBoxUp) return QRect(r.right() - bw, r.y() + 2, bw - 2, r.height() / 2 - 2);
        if (sc == SC_SpinBoxDown) return QRect(r.right() - bw, r.center().y() + 1, bw - 2, r.height() / 2 - 2);
        if (sc == SC_SpinBoxEditField) return QRect(r.x() + space_s150, r.y() + 2, r.width() - bw - space_s150 - 2, r.height() - 4);
        if (sc == SC_SpinBoxFrame) return r;
        break;
    }
    default: break;
    }
    return QProxyStyle::subControlRect(cc, o, sc, w);
}
