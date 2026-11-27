// SPDX-License-Identifier: GPL-3.0-or-later
#include <QStylePlugin>

#include "keys.h"
#include "ricestyle.h"

class RiceStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "rice-style.json")
  public:
    QStyle *create(const QString &key) override
    {
        return key.compare(QLatin1String(RICE_KEY), Qt::CaseInsensitive) == 0 ? new rice::RiceStyle
                                                                              : nullptr;
    }
};

#include "styleplugin.moc"
