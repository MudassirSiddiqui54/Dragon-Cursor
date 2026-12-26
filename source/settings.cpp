#include "settings.h"
#include <KConfig>
#include <KConfigGroup>

namespace Dragon
{
Settings Settings::read()
{
    KConfig config(QStringLiteral("desktopdragonrc"), KConfig::SimpleConfig);
    const KConfigGroup group(&config, QStringLiteral("Appearance"));
    Settings result;
    result.size = qBound(minSize, group.readEntry("Size", result.size), maxSize);
    result.opacity = qBound(minOpacity, group.readEntry("Opacity", result.opacity), 100);
    const QString color = group.readEntry("Color", QString());
    for (int i = 0; i < int(palettes.size()); ++i) {
        if (color == QLatin1String(palettes[i].name)) {
            result.palette = i;
            break;
        }
    }
    return result;
}

bool Settings::save() const
{
    KConfig config(QStringLiteral("desktopdragonrc"), KConfig::SimpleConfig);
    KConfigGroup group(&config, QStringLiteral("Appearance"));
    group.writeEntry("Size", size);
    group.writeEntry("Opacity", opacity);
    group.writeEntry("Color", QString::fromLatin1(palettes.at(palette).name));
    return config.sync();
}
}
