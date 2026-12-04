#include <QStylePlugin>
#include "m3estyle.h"

class M3EStylePlugin : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "m3e.json")
public:
    QStyle *create(const QString &key) override { return key.compare(QLatin1String("m3e"), Qt::CaseInsensitive) == 0 ? new M3EStyle : nullptr; }
};
#include "plugin.moc"
