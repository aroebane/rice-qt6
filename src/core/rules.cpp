// SPDX-License-Identifier: GPL-3.0-or-later
#include "rules.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>
#include <rice-colors/rice-colors.h>

#include "elements.h"

namespace rice
{

namespace
{
double contrastRatio(const QColor &a, const QColor &b)
{
    auto rc = [](const QColor &c) {
        return ricecol_from_rgba16(c.red() * 257, c.green() * 257, c.blue() * 257, c.alpha() * 257);
    };
    return ricecol_contrast_ratio(rc(a), rc(b));
}
} // namespace

// The palette roles onto Qt's: surfaces stack background < surface < elevated; the outline is
// the control border; muted text is the placeholder and disabled tone. accent seeds Highlight.
void Rules::Colors::applyShell()
{
    const Shell &p = shell;
    window = p.background;
    windowText = text = buttonText = toolTipText = p.text;
    base = p.surface;
    alternateBase = p.background;
    button = toolTipBase = p.elevated;
    highlight = accent = p.accent;
    highlightedText = p.background;
    explicitSelection = p.selection.isValid() || control.contains(QLatin1String("selection"));
    overrides.insert(QStringLiteral("border"), p.outline);
    overrides.insert(QStringLiteral("focus"), p.focus);
    overrides.insert(QStringLiteral("placeholdertext"), p.textMuted);

    // Derived roles from the producer win over the engine's own derivation.
    auto has = [this](const char *k) { return control.contains(QLatin1String(k)); };
    auto get = [this](const char *k) { return control.value(QLatin1String(k)); };
    if (has("text"))
        windowText = text = buttonText = toolTipText = get("text");
    if (has("outline"))
        overrides.insert(QStringLiteral("border"), get("outline"));
    if (has("focus"))
        overrides.insert(QStringLiteral("focus"), get("focus"));
    if (has("muted"))
        overrides.insert(QStringLiteral("placeholdertext"), get("muted"));
    if (p.selection.isValid())
        highlight = p.selection;
    if (has("selection"))
        highlight = get("selection");
    // Text on the selection: the producer's value, else the background when it reads on the
    // selection (WCAG 4.5:1), else whichever of background and text reads better.
    if (has("selectionText")) {
        highlightedText = get("selectionText");
    } else if (contrastRatio(highlightedText, highlight) < 4.5 &&
               contrastRatio(text, highlight) > contrastRatio(highlightedText, highlight)) {
        highlightedText = text;
    }
    if (has("container"))
        overrides.insert(QStringLiteral("container"), get("container"));
    if (has("containerText"))
        overrides.insert(QStringLiteral("containertext"), get("containerText"));
}

const QStringList &Rules::controlRoles()
{
    static const QStringList roles = {"text",
                                      "muted",
                                      "hoverText",
                                      "outline",
                                      "focus",
                                      "hover",
                                      "primary",
                                      "primaryHover",
                                      "primaryFocus",
                                      "primaryPressed",
                                      "primaryText",
                                      "container",
                                      "containerHover",
                                      "containerPressed",
                                      "containerText",
                                      "current",
                                      "currentContainer",
                                      "currentText",
                                      "hoverSurface",
                                      "focusSurface",
                                      "pressedSurface",
                                      "disabledText",
                                      "disabledSurface",
                                      "disabledBorder",
                                      "selection",
                                      "selectionText",
                                      "track",
                                      "trackHover",
                                      "thumb",
                                      "thumbHover",
                                      "thumbActive",
                                      "visited",
                                      "tabText",
                                      "disabledStrong",
                                      "borderSubtle",
                                      "borderRule",
                                      "borderRestingLink"};
    return roles;
}

static const QStringList &elementKeys()
{
    static const QStringList keys = {"Fill",
                                     "Text",
                                     "Border",
                                     "Radius",
                                     "BorderWidth",
                                     "PaddingX",
                                     "PaddingY",
                                     "MinHeight",
                                     "Emphasis"};
    return keys;
}

const char *Rules::paintSection(Emphasis e)
{
    switch (e) {
    case Emphasis::Flat:
        return "Control.flat";
    case Emphasis::Solid:
        return "Control.solid";
    default:
        return "Control.outline";
    }
}

const char *Rules::paintKey(Slot s)
{
    static const char *const keys[SlotCount] = {"restBorder",
                                                "hoverBorder",
                                                "pressedFill",
                                                "pressedBorder",
                                                "selectFill",
                                                "selectText",
                                                "selectBorder",
                                                "disabledFill",
                                                "disabledBorder",
                                                "hoverText",
                                                "focusText",
                                                "pressedText",
                                                "hoverFill",
                                                "focusFill"};
    return keys[s];
}

const char *Rules::roleName(Role r)
{
    static const char *const names[int(Role::Count)] = {nullptr,
                                                        "none",
                                                        "surface",
                                                        "hoverSurface",
                                                        "focusSurface",
                                                        "pressedSurface",
                                                        "container",
                                                        "containerHover",
                                                        "containerPressed",
                                                        "currentContainer",
                                                        "disabledSurface",
                                                        "primary",
                                                        "primaryHover",
                                                        "primaryFocus",
                                                        "primaryPressed",
                                                        "text",
                                                        "muted",
                                                        "containerText",
                                                        "currentText",
                                                        "disabledText",
                                                        "primaryText",
                                                        "outline",
                                                        "focus",
                                                        "hover",
                                                        "current",
                                                        "disabledBorder",
                                                        "hoverText"};
    return names[int(r)];
}

const QStringList &Rules::paintRoles()
{
    static const QStringList roles = {
        "window",         "text",     "base",    "button",        "elevated",       "accent",
        "border",         "focus",    "muted",   "container",     "container_text", "primary",
        "primary_text",   "positive", "warning", "negative",      "info",           "selection",
        "selection_text", "track",    "thumb",   "border_subtle", "border_rule"};
    return roles;
}

const Rules::Element *Rules::element(const QString &id) const
{
    for (const Element &e : elements)
        if (e.id == id)
            return &e;
    return nullptr;
}

QStringList Rules::unknownKeys(const Ini &ini)
{
    static const QHash<QString, QStringList> known = [] {
        QHash<QString, QStringList> k;
        k["Source"] = {"Path"};
        k["Theme"] = QStringList{"Mode"};
        k["Palette"] = {"background",
                        "surface",
                        "surfaceVariant",
                        "elevated",
                        "text",
                        "textMuted",
                        "accent",
                        "positive",
                        "warning",
                        "negative",
                        "outline",
                        "focus",
                        "scrim",
                        "selection"};
        k["Control"] = controlRoles();
        k["Colors"] = {"Window",        "WindowText",  "Base",
                       "AlternateBase", "Text",        "Button",
                       "ButtonText",    "Highlight",   "HighlightedText",
                       "Link",          "ToolTipBase", "ToolTipText",
                       "Accent",        "Light",       "Midlight",
                       "Mid",           "Dark",        "Shadow",
                       "Border",        "Focus",       "PlaceholderText",
                       "DisabledText",  "Container",   "ContainerText"};
        k["Shape"] = {"Radius",
                      "BorderWidth",
                      "FocusWidth",
                      "FocusOffset",
                      "Spacing",
                      "Padding",
                      "ControlHeight",
                      "ScrollBarWidth",
                      "IndicatorSize"};
        k["State"] = {"HoverLayer",
                      "FocusLayer",
                      "PressedLayer",
                      "DisabledContent",
                      "DisabledContainer",
                      "PointerHover"};
        k["Contrast"] = {"Text", "Boundary", "Enforce"};
        k["Focus"] = {"Mode", "Visible"};
        k["Selection"] = {"Mode", "Boundary"};
        k["Motion"] = {"Enabled", "Duration"};
        k["Emphasis"] = {"Button", "Input", "Tab", "Row", "MenuItem"};
        for (const Emphasis e : {Emphasis::Outline, Emphasis::Flat, Emphasis::Solid}) {
            QStringList keys;
            for (int i = 0; i < SlotCount; ++i)
                keys << QString::fromLatin1(paintKey(Slot(i)));
            k[QString::fromLatin1(paintSection(e))] = keys;
        }
        k["Style"] = {"ColorScheme"};
        k["Design"] = {"Name", "Path"};
        k["Fonts"] = {"General", "Fixed", "Small"};
        k["Icons"] = {"Theme"};
        k["Export"] = {"QT_PLUGIN_PATH", "QML2_IMPORT_PATH", "LD_LIBRARY_PATH"};
        return k;
    }();
    QStringList out;
    for (const auto &e : ini.keys()) {
        if (e.first.startsWith(QLatin1String("Shape.")))
            continue; // rice-design judges the family blocks
        if (e.first.startsWith(QLatin1String("Element."))) {
            // An unknown id is reported by fromIni; a known one has a fixed key set.
            if (findElement(e.first.mid(8)) && !elementKeys().contains(e.second))
                out << QStringLiteral("[%1] %2 is unknown").arg(e.first, e.second);
            continue;
        }
        if (!known.contains(e.first))
            out << QStringLiteral("[%1] section is unknown").arg(e.first);
        else if (!known.value(e.first).contains(e.second))
            out << QStringLiteral("[%1] %2 is unknown").arg(e.first, e.second);
    }
    return out;
}

Rules Rules::defaults()
{
    Rules r;
    Colors::Shell &p = r.colors.shell;
    p.background = QColor(0x1e, 0x1e, 0x2e);
    p.surface = QColor(0x18, 0x18, 0x25);
    p.surfaceVariant = QColor(0x45, 0x47, 0x5a);
    p.elevated = QColor(0x31, 0x32, 0x44);
    p.text = QColor(0xcd, 0xd6, 0xf4);
    p.textMuted = QColor(0xa6, 0xad, 0xc8);
    p.accent = QColor(0xb4, 0xbe, 0xfe);
    p.positive = QColor(0xa6, 0xe3, 0xa1);
    p.warning = QColor(0xf9, 0xe2, 0xaf);
    p.negative = QColor(0xf3, 0x8b, 0xa8);
    p.outline = QColor(0x6c, 0x70, 0x86);
    p.focus = QColor(0xb4, 0xbe, 0xfe);
    p.scrim = QColor(0, 0, 0);
    r.colors.link = QColor(0x89, 0xb4, 0xfa);
    r.colors.applyShell();
    return r;
}

namespace
{

struct Reader {
    const Ini &ini;
    QStringList *problems;

    void bad(const QString &section, const QString &key, const char *why) const
    {
        if (problems)
            problems->append(QStringLiteral("[%1] %2: %3").arg(section, key, QLatin1String(why)));
    }

    // An empty value resets the key: the built-in default stays (and, in a merge,
    // it drops the palette's value).
    bool set(const QString &s, const QString &k) const
    {
        return !ini.value(s, k).isEmpty();
    }

    void color(const QString &s, const QString &k, QColor &out) const
    {
        if (!set(s, k))
            return;
        if (auto v = Ini::toColor(ini.value(s, k)))
            out = *v;
        else
            bad(s, k, "not a color (#rrggbb or #aarrggbb)");
    }

    void integer(const QString &s, const QString &k, int &out, int lo, int hi) const
    {
        if (!set(s, k))
            return;
        auto v = Ini::toInt(ini.value(s, k));
        if (v && *v >= lo && *v <= hi)
            out = *v;
        else
            bad(s, k, "not an integer in range");
    }

    void boolean(const QString &s, const QString &k, bool &out) const
    {
        if (!set(s, k))
            return;
        if (auto v = Ini::toBool(ini.value(s, k)))
            out = *v;
        else
            bad(s, k, "expected true or false");
    }

    void real(const QString &s, const QString &k, double &out, double lo, double hi) const
    {
        if (!set(s, k))
            return;
        auto v = Ini::toDouble(ini.value(s, k));
        if (v && *v >= lo && *v <= hi)
            out = *v;
        else
            bad(s, k, "not a number in range");
    }

    void text(const QString &s, const QString &k, QString &out) const
    {
        if (set(s, k))
            out = ini.value(s, k);
    }
};

} // namespace

namespace
{

// RICE_QT6_DESIGN_PATH (a file) > RICE_QT6_DESIGN (a name) > [Design] Path > [Design] Name.
// Search dirs: $RICE_QT6_DESIGN_DIR (':' list), <config folder>/designs, the install dir.
void loadDesign(Rules &r, const Ini &ini, QStringList *problems, const QString &configPath)
{
    QByteArray start = qgetenv("RICE_QT6_DESIGN_PATH");
    bool isPath = !start.isEmpty();
    if (!isPath)
        start = qgetenv("RICE_QT6_DESIGN");
    if (start.isEmpty()) {
        const QString p = ini.value(QStringLiteral("Design"), QStringLiteral("Path"));
        const QString n = ini.value(QStringLiteral("Design"), QStringLiteral("Name"));
        isPath = !p.isEmpty();
        start = (isPath ? p : n).toLocal8Bit();
    }
    if (start.isEmpty())
        return;
    if (isPath && !QDir::isAbsolutePath(QString::fromLocal8Bit(start)) && !configPath.isEmpty())
        start = QFileInfo(configPath)
                    .absoluteDir()
                    .filePath(QString::fromLocal8Bit(start))
                    .toLocal8Bit();

    QList<QByteArray> dirs;
    for (const QByteArray &d : qgetenv("RICE_QT6_DESIGN_DIR").split(':'))
        if (!d.isEmpty())
            dirs << d;
    if (!configPath.isEmpty())
        dirs << QFileInfo(configPath)
                    .absoluteDir()
                    .filePath(QStringLiteral("designs"))
                    .toLocal8Bit();
#ifdef RICE_DESIGN_DIR
    dirs << QByteArray(RICE_DESIGN_DIR);
#endif
    std::vector<const char *> list;
    for (const QByteArray &d : dirs)
        list.push_back(d.constData());
    list.push_back(nullptr);

    std::shared_ptr<ricedes_t> des(ricedes_new(), ricedes_free);
    if (!des)
        return;
    ricedes_load(des.get(), start.constData(), isPath, list.data());
    ricedes_apply_config(des.get(), ini.raw(), "config");
    if (problems) {
        static const char *const tag[] = {"design: ", "design: unknown key ", "design: clamped "};
        for (int k = 0; k < RICEDES_D_COUNT; ++k)
            for (size_t i = 0; i < ricedes_diag_count(des.get(), ricedes_diag_t(k)); ++i)
                problems->append(QString::fromUtf8(tag[k]) + QString::fromUtf8(ricedes_diag_at(
                                                                 des.get(), ricedes_diag_t(k), i)));
    }
    if (!ricedes_name(des.get()))
        return; // nothing applied
    r.design.des = des;

    struct M {
        ricedes_metric_t m;
        int *out;
    } const metrics[] = {{RICEDES_M_BORDER_WIDTH, &r.shape.borderWidth},
                         {RICEDES_M_SPACING, &r.shape.spacing},
                         {RICEDES_M_PADDING, &r.shape.padding},
                         {RICEDES_M_CONTROL_HEIGHT, &r.shape.controlHeight},
                         {RICEDES_M_SCROLLBAR_WIDTH, &r.shape.scrollBarWidth},
                         {RICEDES_M_INDICATOR_SIZE, &r.shape.indicatorSize},
                         {RICEDES_M_FOCUS_WIDTH, &r.shape.focusWidth},
                         {RICEDES_M_FOCUS_OFFSET, &r.shape.focusOffset}};
    for (const M &m : metrics) {
        int v;
        if (ricedes_metric(des.get(), m.m, &v))
            *m.out = v;
    }
    if (const char *f = ricedes_font(des.get()); f && r.fonts.general.isEmpty())
        r.fonts.general = QString::fromUtf8(f);

    // The only treatment Qt 6 draws differently from what is asked.
    for (int f = 0; f < RICEDES_FAMILY_COUNT; ++f) {
        ricedes_corners_t c;
        ricedes_resolve(des.get(), ricedes_family_t(f), -1, 0, 0, &c);
        for (int i = 0; i < 4; ++i)
            if (c.treatment[i] == RICEDES_TR_CUT) {
                r.design.downgrades
                    << QStringLiteral("%1: cut is drawn as a chamfer")
                           .arg(QString::fromUtf8(ricedes_family_name(ricedes_family_t(f))));
                break;
            }
    }
}

} // namespace

bool Rules::parseFont(const QString &text, QFont *out)
{
    const QString t = text.trimmed();
    if (t.isEmpty())
        return false;
    QFont f;
    if (t.contains(QLatin1Char(','))) {
        if (!f.fromString(t))
            return false;
        *out = f;
        return true;
    }
    QStringList words = t.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    bool ok = false;
    const double size = words.last().toDouble(&ok);
    if (ok) {
        if (size <= 0)
            return false;
        f.setPointSizeF(size);
        words.removeLast();
    }
    // Style words close the name: "Inter Bold Italic 10".
    while (words.size() > 1) {
        const QString w = words.last().toLower();
        if (w == QLatin1String("bold"))
            f.setBold(true);
        else if (w == QLatin1String("italic") || w == QLatin1String("oblique"))
            f.setItalic(true);
        else
            break;
        words.removeLast();
    }
    if (words.isEmpty())
        return false;
    f.setFamily(words.join(QLatin1Char(' ')));
    *out = f;
    return true;
}

Corners Rules::corners(ricedes_family_t f, const QSizeF &box) const
{
    if (!design.des)
        return Corners::uniform(shape.radius);
    ricedes_corners_t c;
    ricedes_resolve(
        design.des.get(), f, design.radiusSet ? shape.radius : -1, box.width(), box.height(), &c);
    Corners out;
    for (int i = 0; i < 4; ++i) {
        out.kind[i] = c.treatment[i] == RICEDES_TR_UNSET ? RICEDES_TR_SHARP : c.treatment[i];
        out.size[i] = c.size[i];
    }
    return out;
}

namespace
{

bool parseEmphasis(const QString &v, Rules::Emphasis &out)
{
    if (v == QLatin1String("outline"))
        out = Rules::Emphasis::Outline;
    else if (v == QLatin1String("flat"))
        out = Rules::Emphasis::Flat;
    else if (v == QLatin1String("solid"))
        out = Rules::Emphasis::Solid;
    else if (v == QLatin1String("default"))
        out = Rules::Emphasis::Default;
    else
        return false;
    return true;
}

// A role name (with or without '@'), none/transparent, or a hex colour, in the stored form
// ("@role", "transparent", "#rrggbb[aa]"); empty if it is none of these.
QString parsePaint(const QString &v)
{
    if (v == QLatin1String("none") || v == QLatin1String("transparent"))
        return QStringLiteral("transparent");
    const QString role = v.startsWith(QLatin1Char('@')) ? v.mid(1) : v;
    if (Rules::paintRoles().contains(role))
        return QLatin1Char('@') + role;
    if (v.startsWith(QLatin1Char('#')))
        if (auto c = Ini::toColor(v))
            return c->alpha() == 255 ? c->name(QColor::HexRgb) : c->name(QColor::HexArgb);
    return QString();
}

void readPaint(Rules &r, const Reader &rd)
{
    for (const Rules::Emphasis e :
         {Rules::Emphasis::Outline, Rules::Emphasis::Flat, Rules::Emphasis::Solid}) {
        const QString section = QString::fromLatin1(Rules::paintSection(e));
        for (int s = 0; s < Rules::SlotCount; ++s) {
            const QString key = QString::fromLatin1(Rules::paintKey(Rules::Slot(s)));
            if (!rd.set(section, key))
                continue;
            const QString v = rd.ini.value(section, key);
            bool found = false;
            for (int i = int(Rules::Role::None); i < int(Rules::Role::Count); ++i)
                if (v == QLatin1String(Rules::roleName(Rules::Role(i)))) {
                    r.paint.role[int(e) - int(Rules::Emphasis::Outline)][s] = Rules::Role(i);
                    found = true;
                }
            if (!found)
                rd.bad(section, key, "unknown role name");
        }
    }
}

void readEmphasis(Rules &r, const Reader &rd)
{
    const QString E = QStringLiteral("Emphasis");
    const struct {
        const char *key;
        Rules::Emphasis *out;
    } families[] = {{"Button", &r.emphasis.button},
                    {"Input", &r.emphasis.input},
                    {"Tab", &r.emphasis.tab},
                    {"Row", &r.emphasis.row},
                    {"MenuItem", &r.emphasis.menuItem}};
    for (const auto &f : families) {
        const QString k = QLatin1String(f.key);
        if (rd.set(E, k) && !parseEmphasis(rd.ini.value(E, k), *f.out))
            rd.bad(E, k, "expected outline, flat, solid or default");
    }
}

void readElements(Rules &r, const Reader &rd, const Ini &ini)
{
    QStringList seen;
    for (const auto &entry : ini.keys()) {
        const QString &s = entry.first;
        if (!s.startsWith(QLatin1String("Element.")) || seen.contains(s))
            continue;
        seen << s;
        const QString id = s.mid(8);
        if (!findElement(id)) {
            rd.bad(s, QStringLiteral("(section)"), "not an element id of the element manifests");
            continue;
        }
        Rules::Element e;
        e.id = id;
        const struct {
            const char *key;
            QString *out;
        } paints[] = {{"Fill", &e.fill}, {"Text", &e.text}, {"Border", &e.border}};
        for (const auto &p : paints) {
            const QString k = QLatin1String(p.key);
            if (!rd.set(s, k))
                continue;
            const QString v = parsePaint(ini.value(s, k));
            if (v.isEmpty())
                rd.bad(s, k, "expected a role name, transparent or #rrggbb[aa]");
            else
                *p.out = v;
        }
        rd.integer(s, QStringLiteral("Radius"), e.radius, 0, 64);
        rd.integer(s, QStringLiteral("BorderWidth"), e.borderWidth, 0, 8);
        rd.integer(s, QStringLiteral("PaddingX"), e.padX, 0, 64);
        rd.integer(s, QStringLiteral("PaddingY"), e.padY, 0, 64);
        rd.integer(s, QStringLiteral("MinHeight"), e.minHeight, 0, 256);
        if (rd.set(s, QStringLiteral("Emphasis")) &&
            !parseEmphasis(ini.value(s, QStringLiteral("Emphasis")), e.emphasis))
            rd.bad(s, QStringLiteral("Emphasis"), "expected outline, flat, solid or default");
        r.elements.append(e);
    }
}

} // namespace

Rules Rules::fromIni(const Ini &ini, QStringList *problems, const QString &configPath)
{
    Rules r = defaults();
    const Reader rd{ini, problems};
    const QString C = QStringLiteral("Colors"), S = QStringLiteral("Shape");

    const QString P = QStringLiteral("Palette");
    Colors::Shell &sh = r.colors.shell;
    rd.color(P, QStringLiteral("background"), sh.background);
    rd.color(P, QStringLiteral("surface"), sh.surface);
    rd.color(P, QStringLiteral("surfaceVariant"), sh.surfaceVariant);
    rd.color(P, QStringLiteral("elevated"), sh.elevated);
    rd.color(P, QStringLiteral("text"), sh.text);
    rd.color(P, QStringLiteral("textMuted"), sh.textMuted);
    rd.color(P, QStringLiteral("accent"), sh.accent);
    rd.color(P, QStringLiteral("positive"), sh.positive);
    rd.color(P, QStringLiteral("warning"), sh.warning);
    rd.color(P, QStringLiteral("negative"), sh.negative);
    rd.color(P, QStringLiteral("outline"), sh.outline);
    rd.color(P, QStringLiteral("focus"), sh.focus);
    rd.color(P, QStringLiteral("scrim"), sh.scrim);
    rd.color(P, QStringLiteral("selection"), sh.selection);
    // [Control]: roles the producer already derived. Unknown or empty keys are ignored.
    const QString K = QStringLiteral("Control");
    for (const QString &key : controlRoles()) {
        QColor c;
        rd.color(K, key, c);
        if (c.isValid())
            r.colors.control.insert(key, c);
    }
    r.colors.applyShell();

    rd.color(C, QStringLiteral("Window"), r.colors.window);
    rd.color(C, QStringLiteral("WindowText"), r.colors.windowText);
    rd.color(C, QStringLiteral("Base"), r.colors.base);
    rd.color(C, QStringLiteral("AlternateBase"), r.colors.alternateBase);
    rd.color(C, QStringLiteral("Text"), r.colors.text);
    rd.color(C, QStringLiteral("Button"), r.colors.button);
    rd.color(C, QStringLiteral("ButtonText"), r.colors.buttonText);
    rd.color(C, QStringLiteral("Highlight"), r.colors.highlight);
    rd.color(C, QStringLiteral("HighlightedText"), r.colors.highlightedText);
    rd.color(C, QStringLiteral("Link"), r.colors.link);
    rd.color(C, QStringLiteral("ToolTipBase"), r.colors.toolTipBase);
    rd.color(C, QStringLiteral("ToolTipText"), r.colors.toolTipText);
    rd.color(C, QStringLiteral("Accent"), r.colors.accent);

    static const char *const overrideKeys[] = {"Light",
                                               "Midlight",
                                               "Mid",
                                               "Dark",
                                               "Shadow",
                                               "Border",
                                               "Focus",
                                               "PlaceholderText",
                                               "DisabledText",
                                               "Container",
                                               "ContainerText"};
    for (const char *name : overrideKeys) {
        QColor c;
        rd.color(C, QLatin1String(name), c);
        if (c.isValid())
            r.colors.overrides.insert(QLatin1String(name).toString().toLower(), c);
    }

    loadDesign(r, ini, problems, configPath);
    r.design.radiusSet = rd.set(S, QStringLiteral("Radius"));
    rd.real(S, QStringLiteral("Radius"), r.shape.radius, 0, 50);
    rd.integer(S, QStringLiteral("BorderWidth"), r.shape.borderWidth, 0, 8);
    rd.integer(S, QStringLiteral("FocusWidth"), r.shape.focusWidth, 0, 8);
    rd.integer(S, QStringLiteral("FocusOffset"), r.shape.focusOffset, 0, 8);
    rd.integer(S, QStringLiteral("Spacing"), r.shape.spacing, 0, 32);
    rd.integer(S, QStringLiteral("Padding"), r.shape.padding, 0, 32);
    rd.integer(S, QStringLiteral("ControlHeight"), r.shape.controlHeight, 16, 80);
    rd.integer(S, QStringLiteral("ScrollBarWidth"), r.shape.scrollBarWidth, 4, 40);
    rd.integer(S, QStringLiteral("IndicatorSize"), r.shape.indicatorSize, 8, 40);

    // The bridge writes the theme's mode into the palette file; [Style] ColorScheme below overrides
    // it.
    if (rd.set(QStringLiteral("Theme"), QStringLiteral("Mode"))) {
        const QString m = ini.value(QStringLiteral("Theme"), QStringLiteral("Mode")).toLower();
        if (m == QLatin1String("dark"))
            r.style.dark = true;
        else if (m == QLatin1String("light"))
            r.style.dark = false;
        else
            rd.bad(QStringLiteral("Theme"), QStringLiteral("Mode"), "expected dark or light");
    }

    const QString Sa = QStringLiteral("State");
    rd.real(Sa, QStringLiteral("HoverLayer"), r.state.hoverLayer, 0, 0.5);
    rd.real(Sa, QStringLiteral("FocusLayer"), r.state.focusLayer, 0, 0.5);
    rd.real(Sa, QStringLiteral("PressedLayer"), r.state.pressedLayer, 0, 0.5);
    rd.real(Sa, QStringLiteral("DisabledContent"), r.state.disabledContent, 0, 1);
    rd.real(Sa, QStringLiteral("DisabledContainer"), r.state.disabledContainer, 0, 1);
    rd.boolean(Sa, QStringLiteral("PointerHover"), r.state.pointerHover);

    const QString Co = QStringLiteral("Contrast");
    rd.real(Co, QStringLiteral("Text"), r.contrast.text, 1, 21);
    rd.real(Co, QStringLiteral("Boundary"), r.contrast.boundary, 1, 21);
    rd.boolean(Co, QStringLiteral("Enforce"), r.contrast.enforce);

    const QString Fo = QStringLiteral("Focus");
    if (rd.set(Fo, QStringLiteral("Mode"))) {
        const QString v = ini.value(Fo, QStringLiteral("Mode")).toLower();
        if (v == QLatin1String("inset"))
            r.focus.mode = Focus::Mode::Inset;
        else if (v == QLatin1String("outer"))
            r.focus.mode = Focus::Mode::Outer;
        else if (v == QLatin1String("border"))
            r.focus.mode = Focus::Mode::Border;
        else
            rd.bad(Fo, QStringLiteral("Mode"), "expected inset, outer or border");
    }
    if (rd.set(Fo, QStringLiteral("Visible"))) {
        const QString v = ini.value(Fo, QStringLiteral("Visible")).toLower();
        if (v == QLatin1String("keyboard"))
            r.focus.always = false;
        else if (v == QLatin1String("always"))
            r.focus.always = true;
        else
            rd.bad(Fo, QStringLiteral("Visible"), "expected keyboard or always");
    }

    const QString Se = QStringLiteral("Selection");
    if (rd.set(Se, QStringLiteral("Mode"))) {
        const QString v = ini.value(Se, QStringLiteral("Mode")).toLower();
        if (v == QLatin1String("tonal"))
            r.selection.solid = false;
        else if (v == QLatin1String("solid"))
            r.selection.solid = true;
        else
            rd.bad(Se, QStringLiteral("Mode"), "expected tonal or solid");
    }
    rd.boolean(Se, QStringLiteral("Boundary"), r.selection.boundary);

    const QString Mo = QStringLiteral("Motion");
    rd.boolean(Mo, QStringLiteral("Enabled"), r.motion.enabled);
    rd.integer(Mo, QStringLiteral("Duration"), r.motion.duration, 0, 1000);

    readEmphasis(r, rd);
    readPaint(r, rd);
    readElements(r, rd, ini);

    const QString St = QStringLiteral("Style");
    if (rd.set(St, QStringLiteral("ColorScheme"))) {
        const QString v = ini.value(St, QStringLiteral("ColorScheme")).toLower();
        if (v == QLatin1String("dark"))
            r.style.dark = true;
        else if (v == QLatin1String("light"))
            r.style.dark = false;
        else
            rd.bad(St, QStringLiteral("ColorScheme"), "expected dark or light");
    }

    rd.text(QStringLiteral("Fonts"), QStringLiteral("General"), r.fonts.general);
    rd.text(QStringLiteral("Fonts"), QStringLiteral("Fixed"), r.fonts.fixed);
    rd.text(QStringLiteral("Fonts"), QStringLiteral("Small"), r.fonts.small);
    rd.text(QStringLiteral("Icons"), QStringLiteral("Theme"), r.icons.theme);
    return r;
}

QString Rules::configPath()
{
    const QByteArray env = qgetenv("RICE_QT6_CONFIG");
    if (!env.isEmpty())
        return QString::fromLocal8Bit(env);
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
           QStringLiteral("/rice/qt6.conf");
}

QString Rules::sourcePath(const Ini &ini, const QString &configPath)
{
    const QDir dir = QFileInfo(configPath).absoluteDir();
    const QString path = ini.value(QStringLiteral("Source"), QStringLiteral("Path"));
    if (path.isEmpty())
        return dir.filePath(QStringLiteral("qt6-palette.ini"));
    return QDir::isAbsolutePath(path) ? path : dir.filePath(path);
}

Rules Rules::load()
{
    return loadFrom(configPath());
}

// The palette file ([Source] Path=) is the base; the engine ini overrides it key by key.
Rules Rules::loadFrom(const QString &configPath)
{
    const Ini ini = Ini::load(configPath);
    const QString source = sourcePath(ini, configPath);
    const Ini palette = Ini::load(source);
    QStringList problems;
    const Rules r = fromIni(Ini::merged(palette, ini), &problems, configPath);
    if (qgetenv("RICE_QT6_DEBUG") == "1") {
        QTextStream err(stderr);
        for (const Ini::Issue &i : ini.issues())
            err << "rice-qt6: " << configPath << ':' << i.line << ": " << i.text << '\n';
        for (const Ini::Issue &i : palette.issues())
            err << "rice-qt6: " << source << ':' << i.line << ": " << i.text << '\n';
        for (const QString &u : unknownKeys(ini))
            err << "rice-qt6: " << configPath << ": " << u << '\n';
        for (const QString &u : unknownKeys(palette))
            err << "rice-qt6: " << source << ": " << u << '\n';
        for (const QString &p : problems)
            err << "rice-qt6: " << configPath << ": " << p << '\n';
        if (!QFileInfo::exists(source))
            err << "rice-qt6: palette " << source << " not found, using defaults\n";
    }
    return r;
}

} // namespace rice
