#pragma once
#include <QProxyStyle>
#include <QStyleOption>

// Material 3 Expressive style for Qt Widgets: Fusion's behavior and layout, M3E shapes, colors and states.
class M3EStyle : public QProxyStyle {
    Q_OBJECT
public:
    M3EStyle();
    void polish(QPalette &pal) override;
    void polish(QWidget *w) override;
    void unpolish(QWidget *w) override;
    using QProxyStyle::polish;
    ~M3EStyle() override;
    using QProxyStyle::unpolish;

    void drawPrimitive(PrimitiveElement e, const QStyleOption *o, QPainter *p, const QWidget *w) const override;
    void drawControl(ControlElement e, const QStyleOption *o, QPainter *p, const QWidget *w) const override;
    void drawComplexControl(ComplexControl c, const QStyleOptionComplex *o, QPainter *p, const QWidget *w) const override;
    QRect subControlRect(ComplexControl c, const QStyleOptionComplex *o, SubControl sc, const QWidget *w) const override;
    QRect subElementRect(SubElement e, const QStyleOption *o, const QWidget *w) const override;
    QSize sizeFromContents(ContentsType t, const QStyleOption *o, const QSize &s, const QWidget *w) const override;
    int pixelMetric(PixelMetric m, const QStyleOption *o, const QWidget *w) const override;
    int styleHint(StyleHint h, const QStyleOption *o, const QWidget *w, QStyleHintReturn *r) const override;

private:
    // spring-like animation of a per-widget value (corner radius): returns the current value, animating towards `target`
    qreal animated(const QWidget *w, const char *key, qreal target) const;
    void drawButtonBevel(const QStyleOptionButton *o, QPainter *p, const QWidget *w) const;
    void drawSlider(const QStyleOptionSlider *o, QPainter *p, const QWidget *w) const;
    void drawScrollBar(const QStyleOptionSlider *o, QPainter *p, const QWidget *w) const;
    QRect scrollHandleRect(const QStyleOptionSlider *o) const;
};
