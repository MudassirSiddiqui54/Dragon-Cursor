#include "tracking.h"
#include <QEventLoop>
#include <QTimer>

#include <effect/effect.h>
#include <scene/imageitem.h>
#include <scene/item.h>

#include <QGuiApplication>
#include <QPluginLoader>
#include <cmath>
#include <iostream>
#include <memory>

namespace
{
void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}
}

int main(int argc, char **argv)
{
    const QGuiApplication application(argc, argv);
    require(argc >= 2, "The plugin path is required.");
    QPluginLoader loader(QString::fromLocal8Bit(argv[1]));
    auto *factory = qobject_cast<KWin::EffectPluginFactory *>(loader.instance());
    require(factory, qPrintable(loader.errorString()));
    require(!factory->enabledByDefault(), "The factory must stay disabled by default.");
    const QJsonObject metadata = loader.metaData()["MetaData"].toObject()["KPlugin"].toObject();
    require(metadata["Id"] == QStringLiteral("desktopdragon"), "Incorrect effect ID.");
    require(metadata["EnabledByDefault"].isBool() && !metadata["EnabledByDefault"].toBool(),
            "The metadata must keep the effect disabled by default.");

    using Dragon::PointerSurface;
    require(Dragon::canFollow(PointerSurface::Desktop, false), "Desktop should track.");
    require(Dragon::canFollow(PointerSurface::Panel, false), "Panel should track.");
    require(!Dragon::canFollow(PointerSurface::Other, false), "Application should pause.");
    require(!Dragon::canFollow(PointerSurface::Desktop, true), "A suspended effect should pause.");
    require(!Dragon::canFollow(PointerSurface::Panel, true), "A suspended panel should pause.");

    const QRect desktop(0, 0, 1280, 720);
    const QRect top(0, 0, 1280, 36);
    const QRect bottom(250, 670, 780, 45);
    require(Dragon::isShellPanel("plasmashell", "", top, desktop), "Top panel was missed.");
    require(Dragon::isShellPanel("org.kde.plasmashell", "", bottom, desktop), "Floating dock was missed.");
    require(!Dragon::isShellPanel("terminal", "", top, desktop), "An app was mistaken for a panel.");
    require(!Dragon::isShellPanel("plasmashell", "", QRect(0, 0, 400, 500), desktop), "Launcher tracked input.");
    require(Dragon::panelAnchor({930, 705}, bottom, desktop) == QPointF(930, 610), "Bottom anchor is hidden.");
    require(Dragon::panelAnchor({400, 5}, top, desktop) == QPointF(400, 96), "Top anchor is hidden.");
    require(Dragon::panelAnchor({4, 590}, QRect(0, 0, 40, 720), desktop) == QPointF(100, 590),
            "Side panel anchor is hidden.");

    // Independent reference values for the original JS equations at a fixed initial phase.
    struct Sample { int tick; QPointF head; QPointF tail; };
    const Sample samples[] = {
        {1, {640.000000000, 36.000000000}, {640.000000000, 2.432000000}},
        {60, {670.818700451, 387.342440794}, {640.000000000, 6.069457621}},
        {120, {564.962266097, 389.256708385}, {640.000000185, 25.317947360}},
        {205, {372.716645149, 329.654548963}, {640.000444676, 55.438016457}},
        {350, {458.764208044, 295.274683853}, {621.182870284, 137.187891933}},
        {600, {1227.309942156, 545.155913774}, {609.892238192, 159.455974434}},
        {900, {165.917476009, 212.832563305}, {875.105451733, 459.100252408}},
    };
    Dragon::Pose pose;
    pose.reset(desktop, 0.25);
    for (int tick = 1; tick <= 900; ++tick) {
        if (tick == 120) {
            pose.pointAt({180, 250}, PointerSurface::Desktop);
        }
        if (tick == 205) {
            pose.pointAt({930, 610}, PointerSurface::Panel);
        }
        if (tick > 205) {
            pose.pointAt({double(tick), 70}, PointerSurface::Other);
        }
        pose.advance();
        for (const auto &sample : samples) {
            if (sample.tick == tick) {
                require(QLineF(pose.joints().front(), sample.head).length() < 0.001, "Head diverged from JS.");
                require(QLineF(pose.joints().back(), sample.tail).length() < 0.001, "Tail diverged from JS.");
            }
        }
    }
    Dragon::Artwork artwork;
    require(artwork.isValid(), "The original sprite assets did not load.");
    pose.reset(desktop, 0.25);
    for (int i = 0; i < 100; ++i) {
        pose.advance();
    }
    const auto frame = artwork.render(pose, desktop, 1);
    require(!frame.pixels.isNull(), "The frame was empty.");
    require(desktop.contains(frame.bounds) && frame.bounds.size() != desktop.size(),
            "The render should be confined to the dragon's footprint.");
    int colored = 0;
    int transparent = 0;
    for (int y = 0; y < frame.pixels.height(); ++y) {
        for (int x = 0; x < frame.pixels.width(); ++x) {
            if (qAlpha(frame.pixels.pixel(x, y))) {
                ++colored;
            } else {
                ++transparent;
            }
        }
    }
    require(colored > 1000 && transparent > 1000, "Expected original artwork and transparency.");
    const auto head = pose.joints().front();
    const auto tail = pose.joints().back();
    pose.setSize(50);
    require(pose.joints().front() == head && QLineF(pose.joints().back(), (head + tail) / 2).length() < 0.001,
            "Resizing moved the head or lost the body proportions.");
    const auto small = artwork.render(pose, desktop, 1);
    require(small.bounds.width() < frame.bounds.width(), "The size control did not shrink the artwork.");
    pose.setSize(100);
    artwork.setPalette(2);
    const auto coloredFrame = artwork.render(pose, desktop, 1);
    require(coloredFrame.pixels != frame.pixels && coloredFrame.bounds == frame.bounds,
            "Changing the color must preserve geometry and change rendered pixels.");
    artwork.setPalette(0);
    const QRect smallOutput(610, 300, 80, 80);
    const auto cropped = artwork.render(pose, smallOutput, 2);
    require(!cropped.pixels.isNull() && smallOutput.contains(cropped.bounds),
            "A dragon crossing a desktop edge must be clipped.");
    require(cropped.pixels.size() == cropped.bounds.size() * 2,
            "The HiDPI frame should retain its logical size.");
    require(artwork.render(pose, QRect(-200, -200, 40, 40), 1).pixels.isNull(),
            "An off-screen dragon must produce no image.");

    KWin::Item scene;
    KWin::Item desktopLayer(&scene);
    KWin::Item wallpaper(&desktopLayer);
    KWin::Item appLayer(&scene);
    appLayer.setZ(1);
    auto dragon = std::make_unique<KWin::ImageItem>(&desktopLayer);
    dragon->setZ(1000);
    dragon->setImage(frame.pixels);
    dragon->setGeometry(frame.bounds);
    require(desktopLayer.sortedChildItems().back() == dragon.get(),
            "The dragon must stack above the wallpaper.");
    require(scene.sortedChildItems().back() == &appLayer,
            "The app layer must stack above the entire desktop.");
    require(dragon->image() == frame.pixels, "The scene item lost the artwork.");
    dragon.reset();
    require(desktopLayer.childItems().size() == 1, "Unloading left an extra scene item.");
    auto waitForEvents = [](int ms) {
        QEventLoop loop;
        QTimer::singleShot(ms, &loop, &QEventLoop::quit);
        loop.exec();
    };
    Dragon::Target target{PointerSurface::Desktop, &desktopLayer, desktop, 1};
    int timerTicks = 0;
    Dragon::Tracking tracking([&] {
        ++timerTicks;
        return target;
    });
    tracking.move({250, 320}, target);
    auto imageKey = [&]() {
        auto *item = qobject_cast<KWin::ImageItem *>(desktopLayer.sortedChildItems().back());
        require(item && !item->image().isNull(), "Expected a visible image item.");
        return item->image().cacheKey();
    };
    waitForEvents(150);
    tracking.configure({75, 85, 2});
    require(qFuzzyCompare(desktopLayer.sortedChildItems().back()->opacity(), 0.85),
            "The active dragon ignored its opacity setting.");
    tracking.configure({});
    const auto initial = imageKey();
    tracking.move({850, 380}, target);
    waitForEvents(130);
    require(tracking.animating() && imageKey() != initial, "Desktop motion failed.");
    target.surface = PointerSurface::Other;
    const auto beforePause = imageKey();
    waitForEvents(120);
    require(tracking.animating() && imageKey() != beforePause, "Free flight stopped over an app.");
    const auto beforeInput = imageKey();
    for (int i = 0; i < 2000; ++i) {
        tracking.move({double(i % 1000), double(i % 600)}, target);
    }
    require(tracking.animating() && imageKey() == beforeInput, "App input affected the dragon.");
    target.surface = PointerSurface::Panel;
    tracking.move({930, 705}, target);
    waitForEvents(150);
    require(tracking.animating() && imageKey() != beforeInput, "Dock motion failed.");
    target.surface = PointerSurface::Other;
    tracking.move({900, 500}, target);
    require(tracking.animating(), "Entering an app stopped free flight.");
    target.surface = PointerSurface::Desktop;
    tracking.move({50, 40}, target);
    QElapsedTimer pacing;
    pacing.start();
    timerTicks = 0;
    waitForEvents(1900);
    const double seconds = pacing.nsecsElapsed() / 1e9;
    std::cout << "Animation callbacks per second: " << timerTicks / seconds << '\n';
    require(timerTicks <= std::ceil(seconds * 60) + 1, "Animation exceeds the 60 Hz cap.");
    require(tracking.animating(), "The idle flight stopped.");
    const auto idle = imageKey();
    waitForEvents(220);
    require(tracking.animating() && imageKey() != idle, "An idle pointer froze flight.");
    auto second = std::make_unique<KWin::Item>(&scene);
    second->setPosition({-1280, 0});
    target = {PointerSurface::Desktop, second.get(), QRect(-1280, 0, 1280, 720), 1.5};
    tracking.move({-600, 200}, target);
    require(tracking.attachedTo(second.get()) && desktopLayer.childItems().size() == 1,
            "Switching monitors left a duplicate.");
    tracking.move({-120, 220}, target);
    second.reset();
    target = {};
    waitForEvents(100);
    require(!tracking.animating(), "Timer survived desktop removal.");
    target = {PointerSurface::Desktop, &desktopLayer, desktop, 1};
    for (int i = 0; i < 20; ++i) {
        tracking.move({100, 100}, target);
        tracking.move({720, 450}, target);
        tracking.clear();
        require(!tracking.animating() && desktopLayer.childItems().size() == 1, "Clear leaked state.");
    }
    tracking.move({500, 400}, target);
    tracking.move({1000, 200}, target);
    target.suspended = true;
    waitForEvents(110);
    require(!tracking.animating() && desktopLayer.childItems().size() == 1, "Suspension left the dragon visible.");
    std::cout << "Passed timed desktop, panel, app, idle, monitor removal and suspension checks.\n";
    if (argc == 3) {
        require(frame.pixels.save(QString::fromLocal8Bit(argv[2])), "Could not save render preview.");
    }
    std::cout << "Passed plugin ABI, default-off metadata, pointer policy, motion, clipping, "
                 "HiDPI rendering, scene stacking, and item cleanup.\n";
}
