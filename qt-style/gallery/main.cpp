// Widget gallery for the m3e style. Usage: m3e-gallery [--colors FILE.colors] [--dark] [--shot out.png] [--menu]
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
#include <QLabel>
#include <QPainter>
#include <QPixmap>

static QColor kc(QSettings &s, const QString &group, const char *key) {
    const auto v = s.value(group + "/" + key).toStringList(); // "r,g,b"
    return v.size() == 3 ? QColor(v[0].toInt(), v[1].toInt(), v[2].toInt()) : QColor();
}
// KDE color scheme -> QPalette (what KColorScheme/qtengine do)
static QPalette paletteFrom(const QString &file) {
    QSettings s(file, QSettings::IniFormat); QPalette p;
    auto set = [&](QPalette::ColorRole r, const QString &g, const char *k) { QColor c = kc(s, g, k); if (c.isValid()) p.setColor(r, c); };
    set(QPalette::Window, "Colors:Window", "BackgroundNormal"); set(QPalette::WindowText, "Colors:Window", "ForegroundNormal");
    set(QPalette::Base, "Colors:View", "BackgroundNormal"); set(QPalette::AlternateBase, "Colors:View", "BackgroundAlternate"); set(QPalette::Text, "Colors:View", "ForegroundNormal");
    set(QPalette::Button, "Colors:Button", "BackgroundNormal"); set(QPalette::ButtonText, "Colors:Button", "ForegroundNormal");
    set(QPalette::Highlight, "Colors:Selection", "BackgroundNormal"); set(QPalette::HighlightedText, "Colors:Selection", "ForegroundNormal");
    set(QPalette::ToolTipBase, "Colors:Tooltip", "BackgroundNormal"); set(QPalette::ToolTipText, "Colors:Tooltip", "ForegroundNormal");
    set(QPalette::Accent, "Colors:View", "DecorationFocus"); set(QPalette::Link, "Colors:View", "ForegroundLink");
    p.setColor(QPalette::Mid, kc(s, "Colors:View", "ForegroundInactive")); p.setColor(QPalette::PlaceholderText, kc(s, "Colors:View", "ForegroundInactive"));
    return p;
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QString colors, shot; bool menu = false;
    for (int i = 1; i < argc; ++i) { QString a = argv[i]; if (a == "--colors" && i + 1 < argc) colors = argv[++i]; else if (a == "--shot" && i + 1 < argc) shot = argv[++i]; else if (a == "--menu") menu = true; }
    QApplication::setStyle(QStyleFactory::create("m3e") ? QStyleFactory::create("m3e") : QStyleFactory::create("Fusion"));
    if (!colors.isEmpty()) QApplication::setPalette(paletteFrom(colors));
    QFont f = app.font(); f.setPointSize(10); app.setFont(f);

    QWidget win; win.resize(900, 640); win.setWindowTitle("m3e gallery");
    auto *root = new QVBoxLayout(&win); root->setContentsMargins(24, 20, 24, 20); root->setSpacing(14);
    auto row = [&](const QString &title, std::initializer_list<QWidget *> ws) {
        auto *h = new QHBoxLayout; auto *l = new QLabel(title); l->setMinimumWidth(90); h->addWidget(l);
        for (auto *w : ws) h->addWidget(w); h->addStretch(); root->addLayout(h);
    };
    auto *def = new QPushButton("Suggested"); def->setDefault(true);
    auto *flat = new QPushButton("Flat"); flat->setFlat(true);
    auto *dis = new QPushButton("Disabled"); dis->setEnabled(false);
    auto *tog = new QPushButton("Toggle"); tog->setCheckable(true); tog->setChecked(true);
    auto *tool = new QToolButton; tool->setText("Tool"); tool->setAutoRaise(true);
    row("Buttons", {new QPushButton("Default"), def, flat, dis, tog, tool});
    auto *le = new QLineEdit; le->setPlaceholderText("Outlined field"); le->setMinimumWidth(240);
    auto *le2 = new QLineEdit("With text"); le2->setMinimumWidth(180);
    auto *cb = new QComboBox; cb->addItems({"Option A", "Option B"}); auto *sp = new QSpinBox; sp->setValue(3);
    row("Fields", {le, le2, cb, sp});
    auto *c1 = new QCheckBox("Checked"); c1->setChecked(true); auto *c3 = new QCheckBox("Partial"); c3->setTristate(true); c3->setCheckState(Qt::PartiallyChecked);
    auto *r1 = new QRadioButton("Radio on"); r1->setChecked(true);
    row("Controls", {c1, new QCheckBox("Unchecked"), c3, r1, new QRadioButton("Radio off")});
    auto *sl = new QSlider(Qt::Horizontal); sl->setValue(60); sl->setMinimumWidth(420);
    row("Slider", {sl});
    auto *pb = new QProgressBar; pb->setValue(60); pb->setTextVisible(false); pb->setMinimumWidth(420);
    auto *pw = new QProgressBar; pw->setValue(60); pw->setTextVisible(false); pw->setMinimumWidth(200); pw->setProperty("m3eWavy", true);
    auto *pi = new QProgressBar; pi->setRange(0, 0); pi->setTextVisible(false); pi->setMinimumWidth(200);
    row("Progress", {pb, pw, pi});
    auto *tabs = new QTabWidget; tabs->addTab(new QLabel("  Page one"), "General"); tabs->addTab(new QLabel("  Two"), "Advanced"); tabs->addTab(new QLabel("  Three"), "About");
    auto *list = new QListWidget; list->addItems({"Wi-Fi", "Bluetooth", "Dark style", "Notifications"}); list->setCurrentRow(1);
    auto *h = new QHBoxLayout; h->addWidget(tabs, 1); h->addWidget(list, 1); root->addLayout(h, 1);
    auto *bb = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Ok); root->addWidget(bb);
    win.show();
    QMenu *m = nullptr;
    if (menu) { m = new QMenu(&win); m->addAction("New window"); m->addAction("Preferences"); m->addSeparator(); m->addAction("Settings");  m->addSeparator(); auto *a = m->addAction("Checked item"); a->setCheckable(true); a->setChecked(true); m->addAction("Quit"); }
    QTimer::singleShot(600, [&] {
        if (m) m->popup(win.mapToGlobal(QPoint(560, 120)));
        QTimer::singleShot(600, [&] {
            if (!shot.isEmpty()) { QPixmap px = win.grab(); if (m) { QPainter p(&px); p.drawPixmap(QPoint(560, 120), m->grab()); } px.save(shot); app.quit(); }
        });
    });
    return app.exec();
}
