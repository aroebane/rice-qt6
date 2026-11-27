// SPDX-License-Identifier: GPL-3.0-or-later
#include "ini.h"

#include <QByteArray>
#include <QFile>
#include <QtGlobal>
#include <climits>
#include <cstdint>
#include <rice-ini/rice-ini.h>

namespace rice
{

static std::shared_ptr<riceini> own(riceini *p)
{
    return std::shared_ptr<riceini>(p, riceini_free);
}

Ini::Ini() : Ini(own(riceini_parse("", 0))) {}

Ini::Ini(std::shared_ptr<riceini> ini) : m_ini(std::move(ini))
{
    if (!m_ini)
        return;
    for (size_t i = 0; i < riceini_issue_count(m_ini.get()); ++i)
        m_issues.append({riceini_issue_line(m_ini.get(), i),
                         QString::fromUtf8(riceini_issue_text(m_ini.get(), i))});
}

Ini Ini::parse(const QString &text)
{
    const QByteArray u = text.toUtf8();
    return Ini(own(riceini_parse(u.constData(), size_t(u.size()))));
}

Ini Ini::load(const QString &path)
{
    return Ini(own(riceini_load(QFile::encodeName(path).constData())));
}

Ini Ini::merged(const Ini &base, const Ini &over)
{
    std::shared_ptr<riceini> out = own(riceini_parse("", 0));
    if (out && base.m_ini)
        riceini_overlay(out.get(), base.m_ini.get());
    if (out && over.m_ini)
        riceini_overlay(out.get(), over.m_ini.get());
    return Ini(out);
}

bool Ini::has(const QString &section, const QString &key) const
{
    return riceini_get(m_ini.get(), section.toUtf8().constData(), key.toUtf8().constData()) !=
           nullptr;
}

QList<QPair<QString, QString>> Ini::keys() const
{
    QList<QPair<QString, QString>> out;
    const size_t n = riceini_entry_count(m_ini.get());
    for (size_t i = 0; i < n; ++i)
        out.append({QString::fromUtf8(riceini_entry_section(m_ini.get(), i)),
                    QString::fromUtf8(riceini_entry_key(m_ini.get(), i))});
    return out;
}

QString Ini::value(const QString &section, const QString &key) const
{
    const char *v =
        riceini_get(m_ini.get(), section.toUtf8().constData(), key.toUtf8().constData());
    return v ? QString::fromUtf8(v) : QString();
}

std::optional<QColor> Ini::toColor(const QString &text)
{
    uint8_t c[4];
    if (!riceini_to_color(text.toUtf8().constData(), c))
        return std::nullopt;
    return QColor(c[0], c[1], c[2], c[3]);
}

std::optional<bool> Ini::toBool(const QString &text)
{
    int b;
    if (!riceini_to_bool(text.toUtf8().constData(), &b))
        return std::nullopt;
    return b != 0;
}

std::optional<int> Ini::toInt(const QString &text)
{
    int64_t l;
    if (!riceini_to_int(text.toUtf8().constData(), &l) || l < INT_MIN || l > INT_MAX)
        return std::nullopt;
    return int(l);
}

std::optional<double> Ini::toDouble(const QString &text)
{
    double d;
    if (!riceini_to_double(text.toUtf8().constData(), &d))
        return std::nullopt;
    return d;
}

} // namespace rice
