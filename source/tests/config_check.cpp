#include "settings.h"
#include <KCModule>
#include <KPluginFactory>
#include <QApplication>
#include <QComboBox>
#include <QSlider>
#include <QTemporaryDir>
#include <memory>

int main(int argc, char **argv)
{
    QTemporaryDir root;
    if (!root.isValid()) {
        return 1;
    }
    qputenv("XDG_CONFIG_HOME", root.path().toUtf8());
    qputenv("XDG_CONFIG_DIRS", root.path().toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/dragon-test");
    QApplication app(argc, argv);
    const KPluginMetaData effect(QString::fromLocal8Bit(argv[1]));
    const QString configId = effect.value(QStringLiteral("X-KDE-ConfigModule"));
    const KPluginMetaData module(QString::fromLocal8Bit(argv[2]), KPluginMetaData::AllowEmptyMetaData);
    if (!module.isValid() || module.pluginId() != configId) {
        qFatal("Settings module does not match the effect.");
    }
    auto open = [&]() {
        auto result = KPluginFactory::instantiatePlugin<KCModule>(module);
        if (!result) {
            qFatal("%s", qPrintable(result.errorString));
        }
        return std::unique_ptr<KCModule>(result.plugin);
    };
    auto config = open();
    auto *widget = config->widget();
    const auto sliders = widget->findChildren<QSlider *>();
    auto *color = widget->findChild<QComboBox *>();
    if (sliders.size() != 2 || !color || color->count() != 5 || config->needsSave() || !config->representsDefaults()) {
        qFatal("Unexpected initial appearance settings.");
    }
    widget->adjustSize();
    const auto original = widget->grab().toImage();
    for (int i = 1; i < color->count(); ++i) {
        color->setCurrentIndex(i);
        if (!config->needsSave() || widget->grab().toImage() == original) {
            qFatal("Failed to refresh the preview.");
        }
    }
    sliders[0]->setValue(75);
    sliders[1]->setValue(85);
    color->setCurrentIndex(2);
    if (argc == 4) {
        widget->grab().save(QString::fromLocal8Bit(argv[3]));
    }
    config->save();
    if (config->needsSave() || Dragon::Settings::read() != Dragon::Settings{75, 85, 2}) {
        qFatal("Settings failed to persist.");
    }
    config.reset();
    config = open();
    if (config->widget()->findChild<QComboBox *>()->currentIndex() != 2 || config->needsSave()) {
        qFatal("Reopening lost the color selection.");
    }
    config->defaults();
    if (!config->needsSave() || !config->representsDefaults()) {
        qFatal("Defaults did not mark the module as changed.");
    }
    config->save();
    if (Dragon::Settings::read() != Dragon::Settings{}) {
        qFatal("Default restoration failed.");
    }
}
