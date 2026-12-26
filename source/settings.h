#pragma once

#include <QColor>
#include <array>

namespace Dragon
{
struct Palette {
    const char *name;
    QRgb shadow;
    QRgb highlight;
};

inline constexpr std::array<Palette, 5> palettes{{
    {"Original", 0x000000, 0xCCC9C1},
    {"Charcoal", 0x101216, 0x929AA4},
    {"Midnight", 0x091329, 0x617FBA},
    {"Forest", 0x071F1B, 0x589486},
    {"Oxblood", 0x270912, 0xAA5364},
}};

struct Settings {
    static constexpr int minSize = 40;
    static constexpr int maxSize = 150;
    static constexpr int minOpacity = 25;

    int size = 100;
    int opacity = 100;
    int palette = 0;

    bool operator==(const Settings &) const = default;
    static Settings read();
    bool save() const;
};
}
