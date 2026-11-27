// SPDX-License-Identifier: GPL-3.0-or-later
// Qt face of rice-ini (the shared C reader): same format, Qt types.
#pragma once
#include <QColor>
#include <QList>
#include <QPair>
#include <QString>
#include <memory>
#include <optional>

struct riceini;

namespace rice
{

class Ini
{
  public:
    struct Issue {
        int line;
        QString text;
    };

    Ini(); // empty

    // Parses text. Bad lines are skipped and reported in issues().
    static Ini parse(const QString &text);
    // A missing or unreadable file gives an empty Ini and no issue.
    static Ini load(const QString &path);
    // Every key of base, then every key of over (over wins). Carries no issues.
    static Ini merged(const Ini &base, const Ini &over);

    bool has(const QString &section, const QString &key) const;
    QString value(const QString &section, const QString &key) const;
    const QList<Issue> &issues() const
    {
        return m_issues;
    }
    const riceini *raw() const
    {
        return m_ini.get();
    }
    // Every (section, key) in file order, so callers can report keys they do not know.
    QList<QPair<QString, QString>> keys() const;

    // Typed readers for one raw value. nullopt means the text is not valid.
    static std::optional<QColor> toColor(const QString &text); // #rrggbb or #aarrggbb
    static std::optional<bool> toBool(const QString &text);    // true/false/yes/no/1/0/on/off
    static std::optional<int> toInt(const QString &text);
    static std::optional<double> toDouble(const QString &text);

  private:
    explicit Ini(std::shared_ptr<riceini> ini);
    std::shared_ptr<riceini> m_ini;
    QList<Issue> m_issues;
};

} // namespace rice
