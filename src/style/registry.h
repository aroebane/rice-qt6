// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Rule tables. Painters, metrics, size rules and rect rules are registered per Qt
// style element; anything not registered falls back to QCommonStyle.
#include <QHash>
#include <QStyle>
#include <functional>

#include "paint.h"

namespace rice
{

using Painter = std::function<bool(const PaintContext &)>; // false: fall back
using Metric = std::function<int(const Theme &)>;
using SizeRule = std::function<QSize(
    const Theme &, const QStyleOption *, const QSize &content)>; // invalid: fall back
using RectRule = std::function<QRect(
    const Theme &, const QStyleOptionComplex *, QStyle::SubControl)>; // null: fall back

class Registry
{
  public:
    void primitive(QStyle::PrimitiveElement e, Painter f)
    {
        m_primitive.insert(e, std::move(f));
    }
    void control(QStyle::ControlElement e, Painter f)
    {
        m_control.insert(e, std::move(f));
    }
    void complex(QStyle::ComplexControl e, Painter f)
    {
        m_complex.insert(e, std::move(f));
    }
    void metric(QStyle::PixelMetric m, Metric f)
    {
        m_metric.insert(m, std::move(f));
    }
    void size(QStyle::ContentsType t, SizeRule f)
    {
        m_size.insert(t, std::move(f));
    }
    void rect(QStyle::ComplexControl c, RectRule f)
    {
        m_rect.insert(c, std::move(f));
    }

    const Painter *primitive(QStyle::PrimitiveElement e) const
    {
        return find(m_primitive, e);
    }
    const Painter *control(QStyle::ControlElement e) const
    {
        return find(m_control, e);
    }
    const Painter *complex(QStyle::ComplexControl e) const
    {
        return find(m_complex, e);
    }
    const Metric *metric(QStyle::PixelMetric m) const
    {
        return find(m_metric, m);
    }
    const SizeRule *size(QStyle::ContentsType t) const
    {
        return find(m_size, t);
    }
    const RectRule *rect(QStyle::ComplexControl c) const
    {
        return find(m_rect, c);
    }

  private:
    template <class V, class K> static const V *find(const QHash<int, V> &h, K k)
    {
        const auto it = h.constFind(int(k));
        return it == h.cend() ? nullptr : &it.value();
    }
    QHash<int, Painter> m_primitive, m_control, m_complex;
    QHash<int, Metric> m_metric;
    QHash<int, SizeRule> m_size;
    QHash<int, RectRule> m_rect;
};

// One install function per widget family; the list lives in painters/all.cpp.
void installAll(Registry &r);

} // namespace rice
