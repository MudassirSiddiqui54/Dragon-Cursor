#pragma once

#include "dragon.h"
#include <scene/imageitem.h>
#include <QElapsedTimer>
#include <QChronoTimer>
#include <functional>
#include <memory>

namespace Dragon
{
struct Target {
    PointerSurface surface = PointerSurface::Other;
    KWin::Item *desktop = nullptr;
    QRect clip;
    double scale = 1;
    bool suspended = false;
};

class Tracking
{
public:
    explicit Tracking(std::function<Target()> currentTarget);
    void configure(const Settings &settings);
    void refresh(const Target &target);
    void move(QPointF position, const Target &target);
    void clear();
    bool attachedTo(KWin::Item *parent) const;
    bool animating() const { return m_timer.isActive(); }

private:
    void animate();
    void render(const Target &target);

    std::function<Target()> m_currentTarget;
    QChronoTimer m_timer;
    QElapsedTimer m_stepClock;
    double m_pendingSteps = 0;
    std::unique_ptr<KWin::ImageItem> m_item;
    QRect m_clip;
    double m_opacity = 1;
    Pose m_pose;
    Artwork m_artwork;
};
}
