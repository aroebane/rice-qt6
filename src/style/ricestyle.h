// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QCommonStyle>

#include "hooks.h"
#include "registry.h"

namespace rice
{

class RiceStyle : public QCommonStyle
{
    Q_OBJECT
  public:
    explicit RiceStyle(const Rules &rules = Rules::load());

    QPalette standardPalette() const override
    {
        return m_theme.palette();
    }

    void polish(QWidget *w) override;
    void unpolish(QWidget *w) override;
    using QCommonStyle::polish;
    using QCommonStyle::unpolish;

    void drawPrimitive(PrimitiveElement e,
                       const QStyleOption *o,
                       QPainter *p,
                       const QWidget *w) const override;
    void drawControl(ControlElement e,
                     const QStyleOption *o,
                     QPainter *p,
                     const QWidget *w) const override;
    void drawComplexControl(ComplexControl c,
                            const QStyleOptionComplex *o,
                            QPainter *p,
                            const QWidget *w) const override;
    int pixelMetric(PixelMetric m, const QStyleOption *o, const QWidget *w) const override;
    QRect subElementRect(SubElement e, const QStyleOption *o, const QWidget *w) const override;
    QSize sizeFromContents(ContentsType t,
                           const QStyleOption *o,
                           const QSize &s,
                           const QWidget *w) const override;
    QRect subControlRect(ComplexControl c,
                         const QStyleOptionComplex *o,
                         SubControl sc,
                         const QWidget *w) const override;
    QIcon
    standardIcon(StandardPixmap which, const QStyleOption *o, const QWidget *w) const override;
    int styleHint(StyleHint h,
                  const QStyleOption *o,
                  const QWidget *w,
                  QStyleHintReturn *r) const override;

    const Theme &theme() const
    {
        return m_theme;
    }

  private:
    const Theme::Element * override(HookKind kind, int value) const;

    Theme m_theme;
    Registry m_registry;
};

} // namespace rice
