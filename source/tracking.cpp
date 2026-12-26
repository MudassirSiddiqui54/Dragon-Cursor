#include "tracking.h"

#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <utility>

namespace Dragon
{
Tracking::Tracking(std::function<Target()> currentTarget)
    : m_currentTarget(std::move(currentTarget))
{
    m_timer.setInterval(std::chrono::nanoseconds(16'666'667)); // 60 Hz, rounded up
    m_timer.setTimerType(Qt::PreciseTimer);
    QObject::connect(&m_timer, &QChronoTimer::timeout, &m_timer, [this] { animate(); });
}

bool Tracking::attachedTo(KWin::Item *parent) const
{
    return parent && m_item && m_item->parentItem() == parent;
}

void Tracking::configure(const Settings &settings)
{
    m_pose.setSize(settings.size);
    m_artwork.setPalette(settings.palette);
    m_opacity = settings.opacity / 100.0;
    if (m_item) {
        m_item->setOpacity(m_opacity);
    }
}

void Tracking::refresh(const Target &target)
{
    if (target.suspended || !target.desktop || target.clip.isEmpty()) {
        clear();
        return;
    }
    if (attachedTo(target.desktop) && m_clip == target.clip) {
        return;
    }
    clear();
    m_item = std::make_unique<KWin::ImageItem>(target.desktop);
    m_item->setZ(1000);
    m_item->setOpacity(m_opacity);
    m_clip = target.clip;
    m_pose.reset(m_clip, QRandomGenerator::global()->generateDouble());
    m_pendingSteps = 0;
    m_stepClock.start();
    m_timer.start();
}

void Tracking::move(QPointF position, const Target &target)
{
    if (target.suspended) {
        clear();
        return;
    }
    // Never redirect flight to another output because of mouse motion inside an app.
    if (!canFollow(target.surface, false) || !std::isfinite(position.x()) || !std::isfinite(position.y())) {
        return;
    }
    refresh(target);
    if (m_item) {
        m_pose.pointAt(position, target.surface);
    }
}

void Tracking::animate()
{
    if (!m_item || !m_item->parentItem()) {
        clear();
        return;
    }
    const Target target = m_currentTarget();
    refresh(target);
    if (!m_item) {
        return;
    }
    // Drop long stalls after sleep instead of trying to render a burst of missed frames.
    const double elapsed = m_stepClock.nsecsElapsed() / 1e9;
    m_stepClock.restart();
    m_pendingSteps += std::min(elapsed * 60, 6.0);
    if (m_pendingSteps < 1) {
        return;
    }
    while (m_pendingSteps >= 1) {
        m_pose.advance();
        m_pendingSteps -= 1;
    }
    render(target);
}

void Tracking::render(const Target &target)
{
    const auto frame = m_artwork.render(m_pose, target.clip, target.scale);
    m_item->setVisible(!frame.pixels.isNull());
    if (!frame.pixels.isNull()) {
        m_item->setImage(frame.pixels);
        m_item->setGeometry(target.desktop->mapFromScene(frame.bounds));
    }
}

void Tracking::clear()
{
    m_timer.stop();
    if (m_item) {
        m_item->setVisible(false);
        m_item.reset();
    }
}
}
