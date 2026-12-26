#pragma once

#include "settings.h"
#include <QImage>
#include <QPointF>
#include <QRect>
#include <array>

namespace Dragon
{

enum class PointerSurface { Other, Desktop, Panel };

constexpr bool canFollow(PointerSurface surface, bool suspended)
{
    return !suspended && (surface == PointerSurface::Desktop || surface == PointerSurface::Panel);
}

bool isShellPanel(const QString &app, const QString &role, QRectF panel, QRectF screen);
QPointF panelAnchor(QPointF pointer, QRectF panel, QRectF screen);

class Pose
{
public:
    static constexpr int segmentCount = 40;

    void reset(const QRect &screen, double phase);
    void pointAt(QPointF position, PointerSurface surface);
    void advance();
    void setSize(int percent);
    double scale() const { return m_scale; }

    const std::array<QPointF, segmentCount> &joints() const { return m_joints; }

private:
    double m_scale = 1;
    QRect m_screen;
    QPointF m_anchor;
    double m_radius = 0;
    double m_phase = 0;
    std::array<QPointF, segmentCount> m_joints{};
};

struct Frame {
    QImage pixels;
    QRect bounds;
};

class Artwork
{
public:
    explicit Artwork(int palette = 0);
    void setPalette(int palette);
    bool isValid() const;
    Frame render(const Pose &pose, const QRect &clip, qreal outputScale) const;

private:
    struct Sprite {
        QImage image;
        QRectF bounds;
    };
    Sprite loadSprite(const QString &path) const;
    int m_palette = -1;

    Sprite m_head;
    Sprite m_fin;
    Sprite m_spine;
};

}
