#include "dragon.h"

#include <KCModule>
#include <KPluginFactory>
#include <QComboBox>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QSlider>
#include <QVBoxLayout>
#include <cmath>

class DragonConfig final : public KCModule
{
    Q_OBJECT

public:
    DragonConfig(QObject *parent, const KPluginMetaData &metadata)
        : KCModule(qobject_cast<QWidget *>(parent), metadata)
    {
        auto *layout = new QVBoxLayout(widget());
        m_preview = new QLabel(widget());
        m_preview->setAlignment(Qt::AlignCenter);
        m_preview->setAccessibleName(tr("Dragon preview"));
        layout->addWidget(m_preview);

        auto *form = new QFormLayout;
        layout->addLayout(form);
        m_size = addSlider(form, tr("&Size"), Dragon::Settings::minSize, Dragon::Settings::maxSize);
        m_opacity = addSlider(form, tr("&Opacity"), Dragon::Settings::minOpacity, 100);
        m_color = new QComboBox(widget());
        for (const auto &palette : Dragon::palettes) {
            QPixmap swatch(32, 16);
            QPainter painter(&swatch);
            QLinearGradient gradient(0, 0, 32, 0);
            gradient.setColorAt(0, QColor::fromRgb(palette.shadow));
            gradient.setColorAt(1, QColor::fromRgb(palette.highlight));
            painter.fillRect(swatch.rect(), gradient);
            painter.end();
            m_color->addItem(QIcon(swatch), QString::fromLatin1(palette.name));
        }
        m_color->setIconSize({32, 16});
        form->addRow(tr("&Color"), m_color);
        connect(m_color, &QComboBox::currentIndexChanged, this, &DragonConfig::changed);
        load();
    }

    void load() override
    {
        m_saved = Dragon::Settings::read();
        display(m_saved);
    }

    void defaults() override
    {
        display({});
    }

    void save() override
    {
        const auto settings = values();
        if (!settings.save()) {
            QMessageBox::warning(widget(), tr("Desktop Dragon"), tr("Could not save the dragon settings."));
            return;
        }
        m_saved = settings;
        setNeedsSave(false);
        auto message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"),
            QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"),
            QStringLiteral("reconfigureEffect"));
        message << QStringLiteral("desktopdragon");
        QDBusConnection::sessionBus().send(message);
    }

private:
    QSlider *addSlider(QFormLayout *form, const QString &label, int low, int high)
    {
        auto *row = new QHBoxLayout;
        auto *slider = new QSlider(Qt::Horizontal, widget());
        slider->setRange(low, high);
        slider->setPageStep(5);
        auto *number = new QLabel(widget());
        number->setMinimumWidth(number->fontMetrics().horizontalAdvance(QStringLiteral("150%")));
        number->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(slider);
        row->addWidget(number);
        auto *title = new QLabel(label, widget());
        title->setBuddy(slider);
        form->addRow(title, row);
        connect(slider, &QSlider::valueChanged, this, [this, number](int value) {
            number->setText(QString::number(value) + QLatin1Char('%'));
            changed();
        });
        return slider;
    }

    Dragon::Settings values() const
    {
        return {m_size->value(), m_opacity->value(), m_color->currentIndex()};
    }

    void display(const Dragon::Settings &settings)
    {
        m_loading = true;
        m_size->setValue(settings.size);
        m_opacity->setValue(settings.opacity);
        m_color->setCurrentIndex(settings.palette);
        m_loading = false;
        changed();
    }

    void changed()
    {
        if (m_loading) {
            return;
        }
        const auto settings = values();
        setNeedsSave(settings != m_saved);
        setRepresentsDefaults(settings == Dragon::Settings{});
        if (settings.palette != m_previewPalette) {
            // Render one still with the same sprites and joint transforms as the effect.
            Dragon::Pose pose;
            const QRect screen(0, 0, 2200, 1600);
            pose.reset(screen, 0.25);
            for (int i = 0; i < 180; ++i) {
                pose.pointAt({1850.0 - 7 * i, 800.0 + 160 * std::sin(i * 0.035)}, Dragon::PointerSurface::Desktop);
                pose.advance();
            }
            m_still = Dragon::Artwork(settings.palette).render(pose, screen, 1).pixels;
            m_previewPalette = settings.palette;
        }
        QPixmap image(440, 244);
        QPainter painter(&image);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        QLinearGradient sky(0, 0, 0, image.height());
        sky.setColorAt(0, QColor(162, 179, 198));
        sky.setColorAt(1, QColor(235, 231, 218));
        painter.fillRect(image.rect(), sky);
        painter.setOpacity(settings.opacity / 100.0);
        const QSize size = m_still.size().scaled(432, 236, Qt::KeepAspectRatio) * (settings.size / 150.0);
        QRectF rect(QPointF(), size);
        rect.moveCenter(QRectF(image.rect()).center());
        painter.drawImage(rect, m_still.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        painter.end();
        m_preview->setPixmap(image);
    }

    bool m_loading = false;
    int m_previewPalette = -1;
    QImage m_still;
    Dragon::Settings m_saved;
    QLabel *m_preview;
    QSlider *m_size;
    QSlider *m_opacity;
    QComboBox *m_color;
};

K_PLUGIN_CLASS(DragonConfig)
#include "config.moc"
