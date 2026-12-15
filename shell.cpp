#include "controls.hpp"
#include "library.hpp"
#include "shadow.hpp"
#include <KApplicationTrader>
#include <KGlobalAccel>
#include <KService>
#include <KWindowEffects>
#include <KWindowSystem>
#include <LayerShellQt/Window>
#include <QAction>
#include <QApplication>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QQuickTextDocument>
#include <QSettings>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QtDBus>
#include <QtQuick>
using Layer = LayerShellQt::Window;
QString dir;
struct Icons : QQuickImageProvider {
  Icons() : QQuickImageProvider(Pixmap) {}
  QPixmap requestPixmap(const QString &key, QSize *size,
                        const QSize &req) override {
    auto parts = key.split("~");
    auto id = parts[0];
    int s = req.width() > 0 ? req.width() : 64;
    QIcon icon;
    if (parts.size() > 1 && QFile::exists(dir + "/shape-" + id + ".svg"))
      icon = QIcon(dir + "/shape-" + id + ".svg");
    else if (id.startsWith(":"))
      icon = QIcon(dir + "/" + id.mid(1) + ".svg");
    else if (id.startsWith("/"))
      icon = QIcon(id);
    else
      icon = QIcon::fromTheme(id, QIcon::fromTheme("application-x-executable"));
    auto p = icon.pixmap(s, s);
    if (parts.size() > 1 && !p.isNull()) {
      QPainter q(&p);
      q.setCompositionMode(QPainter::CompositionMode_SourceIn);
      q.fillRect(p.rect(), QColor("#" + parts[1]));
    }
    *size = p.size();
    return p;
  }
};
class Tray final : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
  Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ items)
  Q_PROPERTY(bool IsStatusNotifierHostRegistered READ active)
  Q_PROPERTY(int ProtocolVersion READ version)
  Q_PROPERTY(QVariantList icons READ icons NOTIFY updated)
  QDBusServiceWatcher watcher;
  QHash<QString, QString> names;

public:
  Tray() {
    watcher.setConnection(QDBusConnection::sessionBus());
    watcher.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(&watcher, &QDBusServiceWatcher::serviceUnregistered, this,
            [this](QString service) {
              for (auto id : names.keys())
                if (id.section('/', 0, 0) == service) {
                  names.remove(id);
                  emit StatusNotifierItemUnregistered(id);
                  emit updated();
                }
              watcher.removeWatchedService(service);
            });
  }
  bool active() const { return true; }
  int version() const { return 0; }
  QStringList items() const { return names.keys(); }
  QVariantList icons() const {
    QVariantList out;
    for (auto id : names.keys())
      out << QVariant(QVariantMap{{"id", id}, {"icon", names[id]}});
    return out;
  }
  Q_INVOKABLE void click(QString id, bool right) {
    if (!names.contains(id))
      return;
    auto c = QDBusMessage::createMethodCall(
        id.section('/', 0, 0), "/" + id.section('/', 1),
        "org.kde.StatusNotifierItem", right ? "ContextMenu" : "Activate");
    c << 0 << 0;
    QDBusConnection::sessionBus().asyncCall(c);
  }
public slots:
  void RegisterStatusNotifierHost(QString) {
    emit StatusNotifierHostRegistered();
  }
  void RegisterStatusNotifierItem(QString item) {
    if (!calledFromDBus() || item.isEmpty())
      return;
    auto bus = connection();
    auto service = item.startsWith("/") ? message().service() : item;
    auto path = item.startsWith("/") ? item : QString("/StatusNotifierItem");
    auto id = service + path;
    if (names.contains(id) || names.size() > 60 ||
        !QRegularExpression("^/(?:[A-Za-z0-9_]+(?:/[A-Za-z0-9_]+)*)?$")
             .match(path)
             .hasMatch())
      return;
    if (service != message().service() &&
        bus.interface()->serviceOwner(service).value() != message().service())
      return;
    names[id] = "application-x-executable";
    watcher.addWatchedService(service);
    emit StatusNotifierItemRegistered(id);
    emit updated();
    auto c = QDBusMessage::createMethodCall(
        service, path, "org.freedesktop.DBus.Properties", "Get");
    c << QString("org.kde.StatusNotifierItem") << QString("IconName");
    auto pending = new QDBusPendingCallWatcher(bus.asyncCall(c, 1800), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, id, pending] {
              QDBusPendingReply<QDBusVariant> r = *pending;
              pending->deleteLater();
              if (!r.isError() && names.contains(id)) {
                auto icon = r.value().variant().toString();
                if (!icon.isEmpty() && !icon.contains('/')) {
                  names[id] = icon;
                  emit updated();
                }
              }
            });
  }
signals:
  void StatusNotifierHostRegistered();
  void StatusNotifierItemRegistered(QString id);
  void StatusNotifierItemUnregistered(QString id);
  void updated();
};

class Playback : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "local.lunaria.Playback")
  Q_PROPERTY(QString title READ title NOTIFY changed)
  Q_PROPERTY(QString remoteTitle READ remoteTitle NOTIFY remoteChanged)
  QString current, remote;

public:
  QString title() const { return current; }
  QString remoteTitle() const { return remote; }
  void watch() {
    auto bus = QDBusConnection::sessionBus();
    bus.connect("local.lunaria.music", "/Player", "local.lunaria.Playback",
                "changed", this, SLOT(update(QString)));
    auto w = new QDBusServiceWatcher(
        "local.lunaria.music", bus, QDBusServiceWatcher::WatchForUnregistration,
        this);
    connect(w, &QDBusServiceWatcher::serviceUnregistered, this,
            [this] { update(""); });
  }
  Q_INVOKABLE void publish(QString text) {
    if (current != text) {
      current = text;
      emit changed(text);
    }
  }
  Q_INVOKABLE void send(QString action) {
    if (!QStringList{"play-pause", "next", "previous"}.contains(action))
      return;
    if (remote.isEmpty()) {
      QProcess::startDetached("playerctl", {action});
      return;
    }
    auto c = QDBusMessage::createMethodCall(
        "local.lunaria.music", "/Player", "local.lunaria.Playback", "Command");
    c << action;
    QDBusConnection::sessionBus().asyncCall(c);
  }
public slots:
  void Command(QString command) {
    if (command == "play-pause" || command == "next" || command == "previous")
      emit control(command);
  }
private slots:
  void update(QString s) {
    remote = s.left(120);
    emit remoteChanged();
  }
signals:
  void control(QString action);
  void changed(QString title);
  void remoteChanged();
};

class Alerts : public QObject, protected QDBusContext {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
  uint serial = 0;
public slots:
  QStringList GetCapabilities() { return {"body"}; }
  QString GetServerInformation(QString &vendor, QString &version,
                               QString &spec) {
    vendor = "Lunaria";
    version = "1";
    spec = "1.2";
    return vendor;
  }
  uint Notify(QString app, uint replace, QString, QString title, QString body,
              QStringList, QVariantMap, int timeout) {
    uint id = replace ? replace : ++serial;
    emit received(
        title.isEmpty() ? app : title,
        QTextDocumentFragment::fromHtml(body).toPlainText().left(500));
    if (timeout != 0)
      QTimer::singleShot(timeout < 0 ? 5500 : qMin(timeout, 60000), this,
                         [=, this] { emit NotificationClosed(id, 1); });
    return id;
  }
  void CloseNotification(uint id) { emit NotificationClosed(id, 3); }
signals:
  void NotificationClosed(uint id, uint reason);
  void received(QString title, QString body);
};
class NoteWindow : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "local.lunaria.Window")
public:
  QWindow *window = nullptr;
public slots:
  void Raise() {
    if (window) {
      window->showNormal();
      window->requestActivate();
    }
  }
};
class Desk : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap prefs READ prefs NOTIFY changed)
  Q_PROPERTY(QVariantList apps READ apps CONSTANT)
  Q_PROPERTY(QString popup READ popup NOTIFY opened)
  Q_PROPERTY(QString user READ user CONSTANT)
  Q_PROPERTY(QVariantMap status READ status NOTIFY measured)
  Q_PROPERTY(QVariantList messages READ messages NOTIFY news)
  Q_PROPERTY(QStringList songs READ songs CONSTANT)
  Q_PROPERTY(QStringList photos READ photos CONSTANT)
public:
  bool demo = false;
  QString mode, tab;
  QStringList audio, pictures;
  QVariantList menu, history;
  QHash<QString, QString> paths;
  QVariantMap cfg, stats;
  QSettings store{"LunariaLocal", "Desktop"};
  QVariantMap prefs() const { return cfg; }
  QVariantMap status() const { return stats; }
  QVariantList apps() const { return menu; }
  QVariantList messages() const { return history; }
  QString popup() const { return tab; }
  QString user() const { return qEnvironmentVariable("USER", "Lunaria"); }
  QStringList songs() const { return audio; }
  QStringList photos() const { return pictures; }
  void load() {
    store.sync();
    QVariantMap m;
    for (auto k : store.allKeys())
      if (!k.startsWith("notes"))
        m[k] = (k == "light" || k == "icons" || k == "flush" || k == "quiet" ||
                k == "seconds" || k == "toasts" || k == "hints" ||
                k == "singleClick")
                   ? QVariant(store.value(k).toBool())
                   : store.value(k);
    if (m != cfg) {
      cfg = m;
      emit changed();
    }
  }
  void init() {
    load();
    auto add = [&](QString id, QString name, QString icon, QString cat,
                   QString extra = "") {
      menu.append(QVariantMap{{"id", id},
                              {"name", name},
                              {"icon", icon},
                              {"cat", cat},
                              {"extra", extra}});
    };
    add("files", "Файлы", ":files/folder", "Office");
    add("notes", "Заметки", ":notes", "Office");
    add("music", "Музыка", ":music", "AudioVideo");
    add("settings", "Настройки", ":settings", "Settings");
    add("calc", "Калькулятор", ":calc", "Office");
    add("clock", "Часы", ":clock", "Office");
    add("photos", "Фото", "gwenview", "Graphics");
    add("terminal", "Терминал", ":terminal", "Development");
    if (mode == "shell" || mode == "preview") {
      auto services = KApplicationTrader::query([](const KService::Ptr &s) {
        return !s->noDisplay() && !s->storageId().startsWith("local.lunaria.");
      });
      std::sort(services.begin(), services.end(), [](auto x, auto y) {
        return x->name().localeAwareCompare(y->name()) < 0;
      });
      for (auto s : services) {
        QString p = s->entryPath();
        if (!p.startsWith("/"))
          p = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, p);
        if (p.isEmpty())
          continue;
        paths[s->storageId()] = p;
        add(s->storageId(), s->name(), s->icon(), s->categories().join(","),
            s->genericName());
      }
    }
    if (mode == "music" || mode == "photos") {
      bool music = mode == "music";
      auto root = QStandardPaths::writableLocation(
          music ? QStandardPaths::MusicLocation
                : QStandardPaths::PicturesLocation);
      if (!root.isEmpty() && root != QDir::homePath()) {
        QDirIterator it(root,
                        music
                            ? QStringList{"*.mp3", "*.flac", "*.ogg", "*.m4a",
                                          "*.wav", "*.opus"}
                            : QStringList{"*.png", "*.jpg", "*.jpeg", "*.webp"},
                        QDir::Files, QDirIterator::Subdirectories);
        auto &l = music ? audio : pictures;
        while (it.hasNext() && l.size() < 1200)
          l << QUrl::fromLocalFile(it.next()).toString();
      }
    }
  }
  void report(QString title, QString body) {
    history.prepend(
        QVariantMap{{"title", title},
                    {"body", body},
                    {"time", QTime::currentTime().toString("HH:mm")}});
    if (history.size() > 40)
      history.removeLast();
    emit news();
  }
  Q_INVOKABLE void clear() {
    history.clear();
    emit news();
  }
  Q_INVOKABLE void save(QString k, QVariant v) {
    if (demo) {
      cfg[k] = v;
      emit changed();
      return;
    }
    store.setValue(k, v);
    load();
  }
  Q_INVOKABLE void toggle(QString name) {
    tab = tab == name ? "" : name;
    emit opened();
  }
  Q_INVOKABLE void closeMenu() {
    if (!tab.isEmpty()) {
      tab.clear();
      emit opened();
    }
  }
  Q_INVOKABLE QStringList choose(bool music) {
    QStringList out;
    auto files = QFileDialog::getOpenFileUrls(
        nullptr, music ? "Открыть музыку" : "Открыть фотографии", {},
        music ? "Аудио (*.mp3 *.m4a *.flac *.ogg *.wav *.opus)"
              : "Изображения (*.png *.jpg *.jpeg *.webp)");
    for (auto f : files)
      if (f.isLocalFile())
        out << f.toString();
    return out;
  }
  Q_INVOKABLE QVariantMap tags(QUrl url, bool lines) {
    return tagsFor(url, lines);
  }
  Q_INVOKABLE QString notes() { return store.value("notes", "[]").toString(); }
  Q_INVOKABLE void format(QObject *source, int begin, int end, int style) {
    auto q = qobject_cast<QQuickTextDocument *>(source);
    if (!q || !q->textDocument())
      return;
    QTextCursor cursor(q->textDocument());
    cursor.setPosition(begin);
    cursor.setPosition(end, QTextCursor::KeepAnchor);
    if (!cursor.hasSelection())
      cursor.select(style >= 6 ? QTextCursor::BlockUnderCursor
                               : QTextCursor::WordUnderCursor);
    auto old = cursor.charFormat();
    QTextCharFormat f;
    if (style == 0)
      f.setFontWeight(old.fontWeight() >= 600 ? 400 : 700);
    if (style == 1)
      f.setFontItalic(!old.fontItalic());
    if (style == 2)
      f.setFontUnderline(!old.fontUnderline());
    if (style == 3)
      f.setFontStrikeOut(!old.fontStrikeOut());
    if (style >= 6) {
      f.setFontPointSize(style == 6 ? 23 : style == 7 ? 18 : 12);
      f.setFontWeight(style == 8 ? 400 : 650);
    }
    cursor.mergeCharFormat(f);
  }
  Q_INVOKABLE void writeNotes(QString v) {
    if (!demo) {
      store.setValue("notes", v);
      store.sync();
    }
  }
  Q_INVOKABLE QString chooseBackground() {
    const auto path = QFileDialog::getOpenFileName(
        nullptr, "Обои рабочего стола",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Изображения (*.jpg *.jpeg *.png *.webp *.JPG *.JPEG *.PNG *.WEBP)",
        nullptr, QFileDialog::DontUseNativeDialog);
    if (path.isEmpty())
      return {};
    QImageReader reader(path);
    if (!reader.canRead() || !reader.size().isValid())
      return "Не удалось прочитать изображение";
    save("wallpaper", QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded));
    return {};
  }
  Q_INVOKABLE void openSettings(int page = -1) {
    closeMenu();
    emit settingsRequested(page);
    if (mode == "preview" || mode == "settings" || demo)
      return;
    auto start = [this, page] {
      if (!QProcess::startDetached(
              dir + "/lunaria-shell",
              {"--settings", "--page", QString::number(page)}))
        report("Настройки", "Не удалось открыть окно");
    };
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
      start();
      return;
    }
    auto msg =
        QDBusMessage::createMethodCall("local.lunaria.settings", "/Settings",
                                       "local.lunaria.Settings", "Show");
    msg.setAutoStartService(false);
    msg << page << QString();
    auto w = new QDBusPendingCallWatcher(bus.asyncCall(msg, 1200), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [w, start] {
      if (w->isError())
        start();
      w->deleteLater();
    });
  }
  Q_INVOKABLE void launch(QString id) {
    if (id == "settings") {
      openSettings();
      return;
    }
    closeMenu();
    if (id == "lock" && demo)
      return;
    if (id == "exit") {
      if (!demo || mode == "preview")
        QCoreApplication::quit();
      return;
    }
    QString bin;
    QStringList args;
    if (QStringList{"notes", "calc", "clock", "photos", "music"}.contains(id)) {
      bin = dir + "/lunaria-shell";
      args << "--" + id;
    } else if (id == "files") {
      bin = dir + "/lunaria-files";
      args << (cfg.value("light", false).toBool() ? "--light" : "--dark");
    } else if (id == "trash") {
      bin = "dolphin";
      args << "trash:/";
    } else if (id == "terminal")
      bin = dir + "/lunaria-terminal";
    else if (id == "tools")
      bin = dir + "/lunaria";
    else if (id == "lock") {
      bin = "loginctl";
      args << "lock-session";
    } else if (id.startsWith("kcm_")) {
      bin = "kcmshell6";
      args << id;
    } else if (paths.contains(id)) {
      bin = "gio";
      args << "launch" << paths[id];
    }
    if (bin.isEmpty() || !QProcess::startDetached(bin, args))
      report("Не удалось открыть", id);
  }
  Q_INVOKABLE void volume(int value) {
    if (!demo)
      QProcess::startDetached("wpctl",
                              {"set-volume", "@DEFAULT_AUDIO_SINK@",
                               QString::number(qBound(0, value, 100)) + "%"});
  }
  Q_INVOKABLE void mute() {
    if (!demo)
      QProcess::startDetached("wpctl",
                              {"set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"});
  }
  void measure() {
    if (demo)
      return;
    QVariantMap m;
    for (auto f :
         QDir("/sys/class/power_supply").entryList({"BAT*"}, QDir::Dirs)) {
      QFile file("/sys/class/power_supply/" + f + "/capacity");
      if (file.open(QFile::ReadOnly))
        m["battery"] = file.readAll().trimmed().toInt();
    }
    for (auto f :
         QDir("/sys/class/net").entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
      QFile file("/sys/class/net/" + f + "/operstate");
      if (file.open(QFile::ReadOnly) && file.readAll().startsWith("up")) {
        m["net"] = f.startsWith("wl") ? "wifi" : "wired";
        break;
      }
    }
    auto proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc, m](int) mutable {
      auto text = QString::fromUtf8(proc->readAllStandardOutput());
      m["volume"] = qRound(text.section(" ", 1, 1).trimmed().toDouble() * 100);
      m["mute"] = text.contains("MUTED");
      proc->deleteLater();
      if (stats != m) {
        stats = m;
        emit measured();
      }
    });
    proc->start("wpctl", {"get-volume", "@DEFAULT_AUDIO_SINK@"});
  }
signals:
  void changed();
  void settingsRequested(int page);
  void opened();
  void measured();
  void news();
};
// Scoped to the current session bus. The nested compositor and Plasma
// can each own a settings window without stealing each other's focus.
class SettingsWindow : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "local.lunaria.Settings")
public:
  QQuickView *window = nullptr;
  Desk *desk = nullptr;
  int page = -1;
  QString token;
public slots:
  void Show(int index, QString activation) {
    if (index >= 0 && index < 11)
      page = index;
    token = activation;
    if (!window)
      return;
    if (page >= 0)
      emit desk->settingsRequested(page);
    page = -1;
    if (window->windowStates().testFlag(Qt::WindowMinimized))
      window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
    if (!window->isVisible())
      window->show();
    if (!token.isEmpty())
      KWindowSystem::setCurrentXdgActivationToken(token);
    KWindowSystem::activateWindow(window);
    window->requestActivate();
  }
};
int main(int argc, char **argv) {
  const QString activation = qEnvironmentVariable("XDG_ACTIVATION_TOKEN");
  if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORMTHEME") ||
      qgetenv("QT_QPA_PLATFORMTHEME") == "plasma")
    qputenv("QT_QPA_PLATFORMTHEME", "kde");
  QQuickWindow::setDefaultAlphaBuffer(true);
  QApplication a(argc, argv);
  QLocale::setDefault(QLocale(QLocale::Russian));
  dir = a.applicationDirPath();
  auto args = a.arguments();
  Desk d;
  d.mode = "shell";
  for (QString k :
       {"settings", "notes", "music", "calc", "photos", "clock", "preview"})
    if (args.contains("--" + k))
      d.mode = k;
  bool live = d.mode == "shell";
  bool capture = args.contains("--capture");
  d.demo = d.mode == "preview" || capture;
  if (live && (capture || !qEnvironmentVariableIsSet("LUNARIA_SESSION"))) {
    d.mode = "preview";
    live = false;
    d.demo = true;
  }
  a.setApplicationName("Lunaria");
  a.setDesktopFileName("local.lunaria." + d.mode);
  a.setQuitOnLastWindowClosed(!live);
  a.setFont(QFont("Inter", 10));
  if (QIcon::themeName().isEmpty())
    QIcon::setThemeName("breeze");
  QLockFile notesLock(
      QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) +
      "/lunaria-notes.lock");
  if (d.mode == "notes" && !capture) {
    notesLock.setStaleLockTime(0);
    if (!notesLock.tryLock(0)) {
      QDBusInterface other("local.lunaria.notes", "/Notes",
                           "local.lunaria.Window");
      other.asyncCall("Raise");
      return 0;
    }
  }
  auto bus = QDBusConnection::sessionBus();
  SettingsWindow settings;
  settings.desk = &d;
  bool validPage = false;
  int index = args.indexOf("--page");
  int page = index >= 0 ? args.value(index + 1).toInt(&validPage) : -1;
  if (!validPage || page < 0 || page >= 11)
    page = -1;
  settings.page = page;
  settings.token = activation;
  if (d.mode == "settings" && !capture && bus.isConnected() &&
      bus.registerObject("/Settings", &settings,
                         QDBusConnection::ExportAllSlots) &&
      !bus.registerService("local.lunaria.settings")) {
    auto msg =
        QDBusMessage::createMethodCall("local.lunaria.settings", "/Settings",
                                       "local.lunaria.Settings", "Show");
    msg.setAutoStartService(false);
    msg << page << activation;
    if (bus.call(msg, QDBus::Block, 2200).type() == QDBusMessage::ReplyMessage)
      return 0;
    // The old instance can disappear between name lookup and delivery.
    // Keep opening locally even if the session bus itself has failed.
    bus.registerService("local.lunaria.settings");
  }
  d.init();
  if (args.contains("--light"))
    d.cfg["light"] = true;
  // QSettings replaces the file atomically, so watch the containing
  // directory. Keep the existing poll as a fallback on other filesystems.
  if (live) {
    auto watcher = new QFileSystemWatcher(&d);
    const auto configDir = QFileInfo(d.store.fileName()).absolutePath();
    if (QDir().mkpath(configDir) && watcher->addPath(configDir)) {
      auto readSettings = new QTimer(watcher);
      readSettings->setSingleShot(true);
      QObject::connect(watcher, &QFileSystemWatcher::directoryChanged, &d,
                       [readSettings] { readSettings->start(30); });
      QObject::connect(readSettings, &QTimer::timeout, &d, &Desk::load);
    }
  }
  QTimer sync;
  QObject::connect(&sync, &QTimer::timeout, &d, [&] {
    d.load();
    if (live)
      d.measure();
  });
  if (!d.demo) {
    sync.start(1800);
    if (live)
      d.measure();
  }
  Playback playback;
  Tray tray;
  QQmlEngine engine;
  engine.addImageProvider("icon", new Icons);
  engine.addImageProvider("cover", new Covers);
  auto ctx = engine.rootContext();
  SystemControls controls(d.demo);
  ctx->setContextProperty("controls", &controls);
  ctx->setContextProperty("desk", &d);
  ctx->setContextProperty("tray", &tray);
  ctx->setContextProperty("playback", &playback);
  ctx->setContextProperty("appMode", d.mode);
  ctx->setContextProperty("capture", capture);
  // Reserve exactly one strip of logical pixels for the panel. Menus
  // (including the outside-click target) never cover that strip.
  constexpr int panelHeight = 64;
  ctx->setContextProperty("reservedPanelHeight", panelHeight);
  const bool blurAvailable =
      live && KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
  ctx->setContextProperty("blurAvailable", blurAvailable);
  auto view = [&](QString file, QSize size) {
    auto v = new QQuickView(&engine, nullptr);
    v->setResizeMode(QQuickView::SizeRootObjectToView);
    v->setColor(Qt::transparent);
    if (d.mode != "preview")
      v->setFlags(Qt::Window | Qt::FramelessWindowHint);
    v->setSource(QUrl::fromLocalFile(dir + "/" + file + ".qml"));
    if (v->status() != QQuickView::Ready)
      exit(2);
    v->resize(size);
    return v;
  };
  QList<QQuickView *> views;
  Alerts alerts;
  if (d.mode == "music" && !capture &&
      bus.registerService("local.lunaria.music"))
    bus.registerObject("/Player", &playback,
                       QDBusConnection::ExportAllSlots |
                           QDBusConnection::ExportAllSignals);
  if (live) {
    playback.watch();
    if (bus.registerService("org.kde.StatusNotifierWatcher"))
      bus.registerObject("/StatusNotifierWatcher", &tray,
                         QDBusConnection::ExportAllSlots |
                             QDBusConnection::ExportAllProperties |
                             QDBusConnection::ExportAllSignals);
    if (bus.registerService("org.freedesktop.Notifications"))
      bus.registerObject("/org/freedesktop/Notifications", &alerts,
                         QDBusConnection::ExportAllSlots |
                             QDBusConnection::ExportAllSignals);
    QObject::connect(&alerts, &Alerts::received, &d, &Desk::report);
    auto surface = [&](QString name, QScreen *screen, Layer::Layer z,
                       Layer::Anchors anchor, int h, int zone) {
      auto v =
          view(name, {screen->size().width(), h ? h : screen->size().height()});
      views << v;
      v->setScreen(screen);
      auto l = Layer::get(v);
      l->setScope("lunaria-" + name.toLower());
      l->setScreen(screen);
      l->setLayer(z);
      l->setAnchors(anchor);
      l->setExclusiveZone(zone);
      l->setDesiredSize({0, h});
      l->setKeyboardInteractivity(name == "Flyouts"
                                      ? Layer::KeyboardInteractivityExclusive
                                      : Layer::KeyboardInteractivityNone);
      return v;
    };
    auto bottom = Layer::Anchors(Layer::AnchorLeft) | Layer::AnchorRight |
                  Layer::AnchorBottom;
    auto full = bottom | Layer::AnchorTop;
    for (auto s : a.screens()) {
      auto v = surface("Desktop", s, Layer::LayerBackground, full, 0, -1);
      v->show();
    }
    auto s = a.primaryScreen();
    auto panel =
        surface("Panel", s, Layer::LayerTop, bottom, panelHeight, panelHeight);
    Layer::get(panel)->setExclusiveEdge(Layer::AnchorBottom);
    panel->show();
    auto fly = surface("Flyouts", s, Layer::LayerOverlay, full, 0, -1);
    Layer::get(fly)->setMargins({0, 0, 0, panelHeight});
    fly->resize(s->size().width(), qMax(1, s->size().height() - panelHeight));
    auto root = fly->rootObject();
    auto box = root->findChild<QQuickItem *>("popupBox");
    auto bar = panel->rootObject()->findChild<QQuickItem *>("barBackground");
    if (!box || !bar)
      return 2;

    // Keep blur local to the rounded material. Empty regions would request
    // whole-screen blur on KWin, so never submit one. Geometry is stable
    // throughout an opening/closing transition.
    auto syncBlur = [&d, blurAvailable](QQuickView *window, QQuickItem *item) {
      if (!blurAvailable || !window->isVisible())
        return;
      bool enabled = d.cfg.value("material").toString() == "glass";
      QRegion region;
      if (enabled) {
        auto r = item->mapRectToScene(item->boundingRect())
                     .intersected(QRectF(QPointF(), window->size()));
        if (!r.isEmpty()) {
          QPainterPath path;
          const qreal radius = item->property("radius").toReal();
          path.addRoundedRect(r, radius, radius);
          region = QRegion(path.toFillPolygon().toPolygon());
        }
      }
      KWindowEffects::enableBlurBehind(window, enabled && !region.isEmpty(),
                                       region);
    };
    auto bindMaterial = [&](QQuickView *v, QQuickItem *item) {
      auto pending = new QTimer(v);
      pending->setSingleShot(true);
      auto schedule = [pending] { pending->start(0); };
      QObject::connect(pending, &QTimer::timeout, v,
                       [=] { syncBlur(v, item); });
      QObject::connect(item, &QQuickItem::widthChanged, v, schedule);
      QObject::connect(item, &QQuickItem::heightChanged, v, schedule);
      QObject::connect(item, &QQuickItem::xChanged, v, schedule);
      QObject::connect(item, &QQuickItem::yChanged, v, schedule);
      QObject::connect(v, &QWindow::visibleChanged, v, schedule);
      QObject::connect(&d, &Desk::changed, v, schedule);
      schedule();
    };
    bindMaterial(panel, bar);
    bindMaterial(fly, box);
    QObject::connect(root, &QQuickItem::visibleChanged, fly, [root, fly] {
      if (root->isVisible()) {
        fly->show();
        fly->requestActivate();
      } else
        fly->hide();
    });
    QObject::connect(&d, &Desk::opened, fly, [fly, &d] {
      // Hand focus back at the start of dismissal, including rapid
      // reversals and direct switches to another taskbar button.
      Layer::get(fly)->setKeyboardInteractivity(
          d.tab.isEmpty() ? Layer::KeyboardInteractivityNone
                          : Layer::KeyboardInteractivityExclusive);
    });
    auto toast = surface(
        "Toast", s, Layer::LayerTop,
        Layer::Anchors(Layer::AnchorRight) | Layer::AnchorBottom, 90, 0);
    auto tl = Layer::get(toast);
    tl->setDesiredSize({386, 90});
    toast->resize(386, 90);
    tl->setMargins({0, 0, 0, 5});
    auto hide = new QTimer(toast);
    hide->setSingleShot(true);
    QObject::connect(hide, &QTimer::timeout, toast, &QWindow::hide);
    QObject::connect(&d, &Desk::news, toast, [&d, toast, hide] {
      if (!d.history.isEmpty() && !d.cfg.value("quiet").toBool() &&
          d.cfg.value("toasts", true).toBool()) {
        toast->show();
        hide->start(qBound(2, d.cfg.value("timeout", 5).toInt(), 15) * 1000);
      } else
        toast->hide();
    });
    auto shortcut = [&](QString id, QString key, auto fn) {
      auto act = new QAction(&a);
      act->setObjectName(id);
      act->setText(id);
      QObject::connect(act, &QAction::triggered, &d, fn);
      KGlobalAccel::self()->setShortcut(act, {QKeySequence(key)});
    };
    shortcut("Lunaria Files", "Meta+E", [&] { d.launch("files"); });
    shortcut("Lunaria Terminal", "Meta+Return", [&] { d.launch("terminal"); });
    shortcut("Lunaria Menu", "Meta+Space", [&] { d.toggle("menu"); });
    shortcut("Lunaria Settings", "Meta+I", [&] { d.launch("settings"); });
    shortcut("Lunaria Exit", "Meta+Shift+Q", [&] { d.toggle("exit"); });
  } else {
    auto sz =
        QHash<QString, QSize>{{"settings", {940, 630}}, {"notes", {850, 480}},
                              {"music", {830, 560}},    {"calc", {340, 502}},
                              {"clock", {440, 400}},    {"photos", {900, 610}},
                              {"preview", {1366, 768}}}
            .value(d.mode);
    if (!capture)
      sz = sz.boundedTo(a.primaryScreen()->availableSize() - QSize(30, 60));
    auto v = view(d.mode == "preview" ? "Preview" : "App", sz);
    views << v;
    if (d.mode == "notes" && !capture &&
        bus.registerService("local.lunaria.notes")) {
      auto api = new NoteWindow;
      api->setParent(v);
      api->window = v;
      bus.registerObject("/Notes", api, QDBusConnection::ExportAllSlots);
    }
    v->setMinimumSize(sz.boundedTo({680, 420}));
    v->show();
    if (d.mode == "settings") {
      settings.window = v;
      if (capture)
        emit d.settingsRequested(page);
      else
        settings.Show(settings.page, settings.token);
    }
    if (!capture && d.mode != "preview")
      addShadow(v);
    if (capture) {
      for (QString key : {"material", "motion"}) {
        auto pos = args.indexOf("--" + key);
        if (pos >= 0)
          d.save(key, args.value(pos + 1));
      }
    }
    if (args.contains("--menu"))
      d.toggle("menu");
    if (capture && args.contains("--popup"))
      d.toggle(args.value(args.indexOf("--popup") + 1));
    if (capture)
      QTimer::singleShot(1500, v, [&, v] {
        a.exit(v->grabWindow().save(args.value(args.indexOf("--capture") + 1))
                   ? 0
                   : 3);
      });
  }
  int code = a.exec();
  qDeleteAll(views);
  return code;
}
#include "controls.moc"
#include "shell.moc"
