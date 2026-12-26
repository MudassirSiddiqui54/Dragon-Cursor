#include "tracking.h"

#include <core/output.h>
#include <effect/effect.h>
#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <input.h>
#include <scene/windowitem.h>
#include <wayland_server.h>
#include <window.h>
#include <workspace.h>

#include <QPointer>
#include <QTimer>

namespace KWin
{
class DesktopDragonEffect final : public Effect
{
    Q_OBJECT

public:
    DesktopDragonEffect()
        : m_tracking([this] { return sceneTarget(); })
    {
        reconfigure(ReconfigureAll);
        m_refresh.setSingleShot(true);
        connect(&m_refresh, &QTimer::timeout, this, &DesktopDragonEffect::refresh);
        connect(input(), &InputRedirection::globalPointerChanged, this, &DesktopDragonEffect::trackPointer);
        connect(effects, &EffectsHandler::screenAboutToLock, this, &DesktopDragonEffect::clear);
        connect(effects, &EffectsHandler::screenLockingChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::screenRemoved, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::activeFullScreenEffectChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::desktopChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::showingDesktopChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::stackingOrderChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(effects, &EffectsHandler::windowClosed, this, [this](EffectWindow *closed) {
            if (closed->window() == m_desktop) {
                clear();
                m_desktop = nullptr;
            }
            scheduleRefresh();
        });
        connect(effects, &EffectsHandler::windowAdded, this, [this](EffectWindow *added) {
            watch(added->window());
            scheduleRefresh();
        });
        for (Window *window : workspace()->stackingOrder()) {
            watch(window);
        }
        scheduleRefresh();
    }

    ~DesktopDragonEffect() override
    {
        clear();
    }

    void reconfigure(ReconfigureFlags) override
    {
        m_tracking.configure(Dragon::Settings::read());
    }

    static bool supported()
    {
        return waylandServer() && input() && effects;
    }

    bool blocksDirectScanout() const override { return false; }
    // ImageItem belongs to the desktop scene and requires no effect paint hooks.
    bool isActive() const override { return false; }

private:
    void watch(Window *window)
    {
        if (!window) {
            return;
        }
        connect(window, &Window::fullScreenChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(window, &Window::minimizedChanged, this, &DesktopDragonEffect::scheduleRefresh);
        connect(window, &Window::hiddenChanged, this, &DesktopDragonEffect::scheduleRefresh);
    }

    void scheduleRefresh()
    {
        m_refresh.start(0);
    }

    static bool visible(Window *window)
    {
        return window && !window->isDeleted() && window->isShown() && !window->isMinimized()
            && !window->isHiddenByShowDesktop() && window->isOnCurrentDesktop() && window->isOnCurrentActivity();
    }

    static Window *wallpaperAt(const QPointF &position)
    {
        const auto &stack = workspace()->stackingOrder();
        for (auto it = stack.crbegin(); it != stack.crend(); ++it) {
            Window *window = *it;
            if (window->isDesktop() && visible(window) && window->windowItem()
                && window->frameGeometry().contains(position)) {
                return window;
            }
        }
        return nullptr;
    }

    Dragon::Target sceneTarget() const
    {
        if (effects->isScreenLocked() || effects->activeFullScreenEffect() || !visible(m_desktop)) {
            return {.suspended = true};
        }
        const QRect bounds = QRectF(m_desktop->frameGeometry()).toAlignedRect();
        const LogicalOutput *output = m_desktop->output();
        const QRect clip = output ? bounds.intersected(output->geometry()) : bounds;
        for (Window *window : workspace()->stackingOrder()) {
            if (window->isFullScreen() && !window->isDesktop() && visible(window)
                && window->opacity() == 1 && window->frameGeometry().contains(RectF(clip))) {
                return {.suspended = true};
            }
        }
        return {Dragon::PointerSurface::Other, m_desktop->windowItem(), clip, output ? output->scale() : 1};
    }

    void refresh()
    {
        if (!visible(m_desktop)) {
            m_desktop = wallpaperAt(input()->globalPointer());
        }
        m_tracking.refresh(sceneTarget());
    }

    void trackPointer(const QPointF &position)
    {
        if (effects->isScreenLocked() || effects->activeFullScreenEffect() || workspace()->moveResizeWindow()) {
            return;
        }
        Window *hit = input()->findToplevel(position);
        if (!hit) {
            return;
        }
        Window *desktop = hit->isDesktop() ? hit : wallpaperAt(position);
        if (!desktop) {
            return;
        }
        QPointF anchor = position;
        auto surface = Dragon::PointerSurface::Desktop;
        if (!hit->isDesktop()) {
            const auto panel = QRectF(hit->frameGeometry());
            const auto screen = QRectF(desktop->frameGeometry());
            if (!hit->isDock() && !hit->hasStrut()
                && !Dragon::isShellPanel(hit->resourceClass(), hit->windowRole(), panel, screen)) {
                return;
            }
            surface = Dragon::PointerSurface::Panel;
            anchor = Dragon::panelAnchor(position, panel, screen);
        }
        m_desktop = desktop;
        auto target = sceneTarget();
        target.surface = surface;
        m_tracking.move(anchor, target);
    }

    void clear()
    {
        m_refresh.stop();
        m_tracking.clear();
    }

    QTimer m_refresh;
    QPointer<Window> m_desktop;
    Dragon::Tracking m_tracking;
};

KWIN_EFFECT_FACTORY_SUPPORTED_ENABLED(DesktopDragonEffect, "desktopdragon.json",
                                      return DesktopDragonEffect::supported();, return false;)
}
#include "effect.moc"
