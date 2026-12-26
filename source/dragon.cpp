#include "dragon.h"

#include <QPainter>
#include <QSvgRenderer>
#include <algorithm>
#include <cmath>

static void initializeDragonResources()
{
    Q_INIT_RESOURCE(dragon_assets);
}

namespace Dragon
{
namespace
{
constexpr double svgRasterScale = 6;

}

bool isShellPanel(const QString &app, const QString &role, QRectF panel, QRectF screen)
{
    if (app != QStringLiteral("plasmashell") && app != QStringLiteral("org.kde.plasmashell")) {
        return false;
    }
    if (role.contains(QStringLiteral("panel"), Qt::CaseInsensitive)) {
        return true;
    }
    const bool horizontal = panel.width() > 3 * panel.height();
    const bool vertical = panel.height() > 3 * panel.width();
    const double gap = 32;
    return (horizontal && panel.height() <= 128
            && (panel.top() <= screen.top() + gap || panel.bottom() >= screen.bottom() - gap))
        || (vertical && panel.width() <= 128
            && (panel.left() <= screen.left() + gap || panel.right() >= screen.right() - gap));
}

QPointF panelAnchor(QPointF pointer, QRectF panel, QRectF screen)
{
    // Keep the head visible on the wallpaper side of the panel, including floating panels.
    constexpr double inset = 60;
    if (panel.width() >= panel.height()) {
        pointer.setY(panel.center().y() < screen.center().y() ? panel.bottom() + inset : panel.top() - inset);
    } else {
        pointer.setX(panel.center().x() < screen.center().x() ? panel.right() + inset : panel.left() - inset);
    }
    return {std::clamp(pointer.x(), screen.left(), screen.right()),
            std::clamp(pointer.y(), screen.top(), screen.bottom())};
}

void Pose::reset(const QRect &screen, double phase)
{
    m_screen = screen;
    m_phase = phase;
    m_radius = 0;
    m_anchor = QRectF(screen).center();
    m_joints.fill(QPointF(m_anchor.x(), screen.top()));
}

void Pose::pointAt(QPointF position, PointerSurface surface)
{
    if (canFollow(surface, false)) {
        m_anchor = position;
        m_radius = 0;
    }
}

void Pose::setSize(int percent)
{
    const double next = percent / 100.0;
    const QPointF head = m_joints.front();
    for (auto &joint : m_joints) {
        joint = head + (joint - head) * (next / m_scale);
    }
    m_scale = next;
}

// One original requestAnimationFrame step, simulated at 60 Hz independently of painting.
void Pose::advance()
{
    if (m_screen.isEmpty()) {
        return;
    }
    const double width = m_screen.width();
    const double height = m_screen.height();
    const QPointF offset(std::cos(3 * m_phase) * m_radius * width / height,
                         std::sin(4 * m_phase) * m_radius * height / width);
    m_joints.front() += (m_anchor + offset - m_joints.front()) / 10;
    for (int i = 1; i < segmentCount; ++i) {
        const QPointF delta = m_joints[i] - m_joints[i - 1];
        const double angle = std::atan2(delta.y(), delta.x());
        const QPointF rest = QPointF(std::cos(angle), std::sin(angle)) * ((100 - i) * m_scale / 5.0);
        m_joints[i] += (rest - delta) / 4;
    }
    if (m_radius < std::min(width, height) / 2 - 20) {
        ++m_radius;
    }
    m_phase += 0.003;
    if (m_radius > 60) {
        m_anchor += (QRectF(m_screen).center() - m_anchor) * 0.05;
    }
}

Artwork::Artwork(int palette)
{
    initializeDragonResources();
    setPalette(palette);
}

void Artwork::setPalette(int palette)
{
    if (m_palette == palette) {
        return;
    }
    m_palette = palette;
    m_head = loadSprite(QStringLiteral(":/desktop-dragon/assets/head.svg"));
    m_fin = loadSprite(QStringLiteral(":/desktop-dragon/assets/fin.svg"));
    m_spine = loadSprite(QStringLiteral(":/desktop-dragon/assets/spine.svg"));
}

Artwork::Sprite Artwork::loadSprite(const QString &path) const
{
    QSvgRenderer svg(path);
    if (!svg.isValid()) {
        return {};
    }
    const QRectF bounds = svg.viewBoxF();
    QImage image((bounds.size() * svgRasterScale).toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        svg.render(&painter);
    }
    // Colorize cached sprites once. Work in premultiplied alpha to preserve soft edges.
    const auto &colors = palettes.at(m_palette);
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = line[x];
            const int r = qRed(pixel);
            const int g = qGreen(pixel);
            const int b = qBlue(pixel);
            const int a = qAlpha(pixel);
            if (m_palette != 0 && a && r < a) {
                // The source SVG is grayscale. Keep white eye and nostril details.
                const auto channel = [a, r](int dark, int light) {
                    return (dark * (a - r) + light * r + 127) / 255;
                };
                line[x] = qRgba(channel(qRed(colors.shadow), qRed(colors.highlight)),
                                channel(qGreen(colors.shadow), qGreen(colors.highlight)),
                                channel(qBlue(colors.shadow), qBlue(colors.highlight)), a);
                continue;
            }
            line[x] = qRgba(qMin(a, qRound(0.8786 * r + 0.1538 * g + 0.0378 * b)),
                            qMin(a, qRound(0.0698 * r + 0.9372 * g + 0.0336 * b)),
                            qMin(a, qRound(0.0544 * r + 0.1068 * g + 0.8262 * b)), a);
        }
    }
    return {image, bounds};
}

bool Artwork::isValid() const
{
    return !m_head.image.isNull() && !m_fin.image.isNull() && !m_spine.image.isNull();
}

Frame Artwork::render(const Pose &pose, const QRect &clip, qreal outputScale) const
{
    if (!isValid() || clip.isEmpty()) {
        return {};
    }

    struct Segment {
        const Sprite *sprite;
        QTransform transform;
    };
    std::array<Segment, Pose::segmentCount - 1> segments;
    QRectF extents;
    const auto &joints = pose.joints();
    for (int i = 1; i < Pose::segmentCount; ++i) {
        const Sprite *sprite = i == 1 ? &m_head : (i == 8 || i == 14 ? &m_fin : &m_spine);
        const QPointF center = (joints[i - 1] + joints[i]) / 2;
        const QPointF delta = joints[i] - joints[i - 1];
        const double scale = pose.scale() * (162 + 4 * (1 - i)) / 50.0;
        QTransform transform;
        transform.translate(center.x(), center.y());
        transform.rotateRadians(std::atan2(delta.y(), delta.x()));
        transform.scale(scale, scale);
        extents = extents.united(transform.mapRect(sprite->bounds));
        segments[i - 1] = {sprite, transform};
    }

    const QRect bounds = extents.adjusted(-2, -2, 2, 2).toAlignedRect().intersected(clip);
    if (bounds.isEmpty()) {
        return {};
    }

    // Rasterize just the dragon's damaged footprint. Keep the allocation bounded on HiDPI.
    const qreal density = std::clamp(outputScale, 1.0, 2.0);
    QImage image(QSize(qCeil(bounds.width() * density), qCeil(bounds.height() * density)),
                 QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return {};
    }
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QTransform toImage;
    toImage.scale(qreal(image.width()) / bounds.width(), qreal(image.height()) / bounds.height());
    toImage.translate(-bounds.x(), -bounds.y());
    // Match the SVG's prepend order, with the head and first joints drawn last.
    for (auto it = segments.rbegin(); it != segments.rend(); ++it) {
        painter.setWorldTransform(it->transform * toImage);
        painter.drawImage(it->sprite->bounds, it->sprite->image);
    }
    painter.end();
    return {image, bounds};
}
}
