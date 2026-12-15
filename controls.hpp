#pragma once
#include <QGuiApplication>
#include <QtCore>

// Only poll the hardware needed for the page on screen. Hardware tools
// run out of process, so a missing daemon cannot block the settings window.
class SystemControls : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap data READ data NOTIFY updated)
  Q_PROPERTY(QString error READ error NOTIFY errorChanged)
  QVariantMap values;
  QString problem;
  QTimer poll;
  QSet<QString> active;
  QVariantMap queued;
  const bool demo;
  int page = -1;
  QString backlight;

  static QString read(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
      return {};
    return QString::fromUtf8(f.readAll()).trimmed();
  }
  void put(const QString &name, const QVariant &v) {
    if (values.value(name) == v)
      return;
    if (v.isValid())
      values.insert(name, v);
    else
      values.remove(name);
    emit updated();
  }
  void fail(const QString &message) {
    problem = message;
    emit errorChanged();
  }
  using Callback = std::function<void(bool, const QString &)>;
  void run(const QString &name, const QString &program, const QStringList &args,
           Callback callback) {
    if (active.contains(name))
      return;
    if (QStandardPaths::findExecutable(program).isEmpty()) {
      callback(false, {});
      return;
    }
    active.insert(name);
    auto p = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    p->setProcessEnvironment(env);
    auto finish = [this, p, name, callback](bool ok) {
      if (!active.remove(name))
        return;
      auto out = QString::fromUtf8(p->readAllStandardOutput()).trimmed();
      p->deleteLater();
      callback(ok, out);
    };
    connect(p, &QProcess::errorOccurred, this,
            [finish](QProcess::ProcessError e) {
              if (e == QProcess::FailedToStart)
                finish(false);
            });
    connect(p, &QProcess::finished, this,
            [finish](int code, QProcess::ExitStatus status) {
              finish(code == 0 && status == QProcess::NormalExit);
            });
    QTimer::singleShot(3000, p, [p] {
      if (p->state() != QProcess::NotRunning)
        p->kill();
    });
    p->start(program, args, QIODevice::ReadOnly);
  }
  void query(const QString &key, const QString &program,
             const QStringList &args, std::function<QVariant(QString)> parse) {
    if (demo || active.contains("set-" + key))
      return;
    run(key, program, args, [this, key, parse](bool ok, const QString &text) {
      if (!active.contains("set-" + key))
        put(key, ok ? parse(text) : QVariant());
    });
  }
  void refresh() {
    if (page == 0) {
      QString interface;
      for (const auto &name :
           QDir("/sys/class/net")
               .entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const auto base = "/sys/class/net/" + name + "/";
        if (QFileInfo::exists(base + "device") &&
            read(base + "operstate") == "up") {
          interface = name;
          break;
        }
      }
      put("device", interface);
      query("wifi", "nmcli", {"radio", "wifi"},
            [](const QString &s) -> QVariant {
              if (s == "enabled" || s == "disabled")
                return s == "enabled";
              return {};
            });
    } else if (page == 1) {
      query("bluetooth", "bluetoothctl", {"show"},
            [](const QString &s) -> QVariant {
              if (s.contains("Powered:"))
                return s.contains("Powered: yes");
              return {};
            });
      query("paired", "bluetoothctl", {"devices", "Paired"},
            [](const QString &s) {
              return s.count(QRegularExpression("(^|\\n)Device "));
            });
    } else if (page == 2) {
      const auto paths = QDir("/sys/class/backlight")
                             .entryList(QDir::Dirs | QDir::NoDotAndDotDot);
      if (!paths.isEmpty()) {
        backlight = paths.first();
        auto base = "/sys/class/backlight/" + backlight + "/";
        double max = read(base + "max_brightness").toDouble();
        if (max > 0 &&
            !QStandardPaths::findExecutable("brightnessctl").isEmpty())
          put("brightness",
              qRound(100 * read(base + "brightness").toDouble() / max));
      }
    } else if (page == 3) {
      for (QString key : {"sound", "mic"}) {
        query(key, "wpctl",
              {"get-volume", key == "mic" ? "@DEFAULT_AUDIO_SOURCE@"
                                          : "@DEFAULT_AUDIO_SINK@"},
              [](const QString &s) -> QVariant {
                auto match = QRegularExpression("Volume: ([0-9.]+)").match(s);
                if (!match.hasMatch())
                  return {};
                return QVariantMap{
                    {"volume", qRound(100 * match.captured(1).toDouble())},
                    {"mute", s.contains("MUTED")}};
              });
      }
    } else if (page == 4) {
      for (auto f :
           QDir("/sys/class/power_supply").entryList({"BAT*"}, QDir::Dirs)) {
        auto base = "/sys/class/power_supply/" + f + "/";
        auto capacity = read(base + "capacity");
        if (!capacity.isEmpty()) {
          put("battery", capacity.toInt());
          put("charge", read(base + "status"));
          break;
        }
      }
      query("profile", "powerprofilesctl", {"get"},
            [](const QString &s) { return s; });
      query("profiles", "powerprofilesctl", {"list"}, [](const QString &s) {
        QStringList list;
        for (QString id : {"power-saver", "balanced", "performance"})
          if (s.contains(id + ":"))
            list << id;
        return list;
      });
    } else if (page == 10) {
      put("os", QSysInfo::prettyProductName());
      put("kernel", QSysInfo::kernelVersion());
      put("arch", QSysInfo::currentCpuArchitecture());
      put("qt", qVersion());
      auto mem = QRegularExpression("MemTotal:\\s+(\\d+)")
                     .match(read("/proc/meminfo"));
      if (mem.hasMatch())
        put("memory",
            QLocale().toString(mem.captured(1).toDouble() / 1048576, 'f', 1) +
                " ГиБ");
      auto cpu = QRegularExpression("model name\\s*:\\s*([^\\n]+)")
                     .match(read("/proc/cpuinfo"));
      if (cpu.hasMatch())
        put("cpu", cpu.captured(1));
      QStorageInfo home(QDir::homePath());
      if (home.isReady())
        put("free", QLocale().formattedDataSize(home.bytesAvailable()));
    }
  }

public:
  explicit SystemControls(bool preview) : demo(preview) {
    poll.setInterval(4000);
    connect(&poll, &QTimer::timeout, this, &SystemControls::refresh);
  }
  QVariantMap data() const { return values; }
  QString error() const { return problem; }
  Q_INVOKABLE void select(int index) {
    page = index;
    fail({});
    poll.stop();
    if (index < 0)
      return;
    refresh();
    if (index < 5 && !demo)
      poll.start();
  }
  Q_INVOKABLE void dismiss() { fail({}); }
  Q_INVOKABLE void apply(QString key, QVariant value) {
    if (demo)
      return;
    QString program;
    QStringList args;
    const QString state = value.toBool() ? "on" : "off";
    if (key == "wifi") {
      program = "nmcli";
      args = {"radio", "wifi", state};
    } else if (key == "bluetooth") {
      program = "bluetoothctl";
      args = {"power", state};
    } else if (key == "brightness" && !backlight.isEmpty()) {
      program = "brightnessctl";
      args = {"-d", backlight, "set",
              QString::number(qBound(5, value.toInt(), 100)) + "%"};
    } else if (key == "sound" || key == "mic") {
      program = "wpctl";
      QString device =
          key == "mic" ? "@DEFAULT_AUDIO_SOURCE@" : "@DEFAULT_AUDIO_SINK@";
      if (value.typeId() == QMetaType::Bool)
        args = {"set-mute", device, value.toBool() ? "1" : "0"};
      else
        args = {"set-volume", device,
                QString::number(qBound(0, value.toInt(), 100)) + "%"};
    } else if (key == "profile" && values.value("profiles")
                                       .toStringList()
                                       .contains(value.toString())) {
      program = "powerprofilesctl";
      args = {"set", value.toString()};
    } else
      return;
    if (active.contains("set-" + key)) {
      queued[key] = value;
      return;
    }
    fail({});
    put(key + "Busy", true);
    run("set-" + key, program, args, [this, key](bool ok, const QString &) {
      if (queued.contains(key)) {
        apply(key, queued.take(key));
        return;
      }
      put(key + "Busy", false);
      if (!ok)
        fail("Изменить параметр не удалось. Проверьте устройство и права "
             "доступа.");
      refresh();
      QTimer::singleShot(450, this, [this] { refresh(); });
    });
  }
  Q_INVOKABLE void module(QString id) {
    if (demo) {
      fail("Системные модули доступны при отдельном запуске настроек.");
      return;
    }
    if (!QRegularExpression("^kcm_[a-z0-9_-]+$").match(id).hasMatch())
      return;
    fail({});
    // A module may outlive the settings window.
    const auto dir =
        QLibraryInfo::path(QLibraryInfo::PluginsPath) + "/plasma/kcms/";
    auto installed = [&](const QString &subdir) {
      return QFileInfo::exists(dir + subdir + id + ".so");
    };
    if (QDir(dir).exists() && !installed("") && !installed("systemsettings/") &&
        !installed("systemsettings_qwidgets/") && !installed("kinfocenter/") &&
        !installed("kinfocenter_qwidgets/")) {
      fail("Этот модуль KDE не установлен.");
      return;
    }
    if (!QProcess::startDetached("kcmshell6", {id}))
      fail("Не удалось запустить системные параметры KDE.");
  }
signals:
  void updated();
  void errorChanged();
};
