// SPDX-License-Identifier: GPL-3.0-or-later
// Platform theme: answers palette, fonts, style name, icon theme and color scheme
// from the rice rules. Painting is the style plugin's job.
#include <QFont>
#include <QGuiApplication>
#include <QStringList>
#include <QVariant>
#include <qpa/qplatformtheme.h>
#include <qpa/qplatformthemeplugin.h>

#include "keys.h"
#include "theme.h"

namespace rice
{

// The size of the general font when no design or config gives one.
static constexpr qreal kDefaultPointSize = 10;

class PlatformTheme : public QPlatformTheme
{
  public:
    PlatformTheme() : m_theme(Rules::load())
    {
        const Rules::Fonts &f = m_theme.rules().fonts;
        m_hasGeneral = Rules::parseFont(f.general, &m_general);
        if (!m_hasGeneral) {
            // No font from the design or the config: do not leave it to Qt, whose own fallback
            // is 12 pt (16 px), too large for these controls. Keep the family, set the size.
            m_general = QFont();
            m_general.setPointSizeF(kDefaultPointSize);
            m_hasGeneral = true;
        }
        m_hasFixed = Rules::parseFont(f.fixed, &m_fixed);
        m_hasSmall = Rules::parseFont(f.small, &m_small);
        // Qt reads the palette from the theme but keeps its own 12 pt application font, so the
        // theme sets the font itself. This runs while the application is being constructed, before
        // its own code: an application that sets its own font afterwards still wins.
        QGuiApplication::setFont(m_general);
    }

    const QPalette *palette(Palette type = SystemPalette) const override
    {
        return type == SystemPalette ? &m_theme.palette() : nullptr;
    }

    const QFont *font(Font type = SystemFont) const override
    {
        switch (type) {
        case SystemFont:
            return m_hasGeneral ? &m_general : nullptr;
        case FixedFont:
            return m_hasFixed ? &m_fixed : nullptr;
        case SmallFont:
        case MiniFont:
            return m_hasSmall ? &m_small : nullptr;
        default:
            return nullptr;
        }
    }

    QVariant themeHint(ThemeHint hint) const override
    {
        switch (hint) {
        case StyleNames:
            return QStringList{QStringLiteral(RICE_KEY)};
        case UiEffects:
            // Hover only, as Qt's generic Unix theme answers. Left unsaid, Qt reads it as none,
            // and every Qt Quick control starts with hoverEnabled off: nothing in a QML menu,
            // list or button answers the pointer. The animation flags stay off (it is [Motion]).
            return QVariant(int(HoverEffect));
        case SystemIconThemeName:
            if (!m_theme.rules().icons.theme.isEmpty())
                return m_theme.rules().icons.theme;
            break;
        default:
            break;
        }
        return QPlatformTheme::themeHint(hint);
    }

    Qt::ColorScheme colorScheme() const override
    {
        return m_theme.rules().style.dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light;
    }

  private:
    Theme m_theme;
    QFont m_general, m_fixed, m_small;
    bool m_hasGeneral = false, m_hasFixed = false, m_hasSmall = false;
};

} // namespace rice

class RiceThemePlugin : public QPlatformThemePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformThemeFactoryInterface_iid FILE "rice-theme.json")
  public:
    QPlatformTheme *create(const QString &key, const QStringList &) override
    {
        return key.compare(QLatin1String(RICE_KEY), Qt::CaseInsensitive) == 0
                   ? new rice::PlatformTheme
                   : nullptr;
    }
};

#include "themeplugin.moc"
