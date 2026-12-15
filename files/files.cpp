#include "../shadow.hpp"
#include <QAbstractButton>
#include <QApplication>
#include <QAudioOutput>
#include <QClipboard>
#include <QCollator>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileSystemWatcher>
#include <QImageReader>
#include <QKeyEvent>
#include <QLineEdit>
#include <QList>
#include <QMediaPlayer>
#include <QMenu>
#include <QMimeDatabase>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTextEdit>
#include <QTimer>
#include <QToolTip>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>
#include <QWidget>
#include <QWindow>
#include <QXmlStreamReader>

namespace {
bool night;
QColor ink() { return night ? QColor("#fafafa") : QColor("#202020"); }
QColor gray() { return night ? QColor("#93989e") : QColor("#656974"); }
QColor bg() { return night ? QColor("#0c0e10") : QColor("#f5f8fb"); }
QColor chip() { return night ? QColor("#1e2125") : QColor("#ffffff"); }
QColor sel() { return night ? QColor("#1c2a4b") : QColor("#dce8ff"); }
QColor blue("#4880ff");
QFont ui(int px, QFont::Weight w = QFont::Medium) {
  QFont f("Inter");
  f.setPixelSize(px);
  f.setWeight(w);
  f.setHintingPreference(QFont::PreferNoHinting);
  return f;
}
QString fileIconPath() {
  auto base = QCoreApplication::applicationDirPath();
  QString path = base + "/files/folder.svg";
  if (!QFile::exists(path))
    path = base + "/folder.svg";
  return path;
}
void drawGlyph(QPainter &p, const QString &id, QRectF target, QColor color) {
  static const QHash<QString, QString> glyphs{
      {"home", "<path d='M4 10Q4 9 5 8L10 4Q12 2.5 14 4L19 8Q20 9 20 10V19Q20 "
               "21 18 21H14V15Q12 13 10 15V21H6Q4 21 4 19Z'/>"},
      {"recent",
       "<circle cx='12' cy='12' r='8.5' fill='none' stroke='currentColor' "
       "stroke-width='2.5'/><path d='M8 9L12 12L16 8' fill='none' "
       "stroke='currentColor' stroke-width='1.8'/>"},
      {"down", "<path d='M12 3V16M7 11L12 16L17 11M4 17V20H20V17' fill='none' "
               "stroke='currentColor' stroke-width='2.7'/>"},
      {"desktop", "<rect x='2' y='3' width='20' height='13' rx='1.2'/><path "
                  "d='M11 16V19H7V21H17V19H13V16Z'/>"},
      {"folder", "<path fill-rule='evenodd' d='M2 5Q2 3 4 3H10L12 5H20Q22 5 22 "
                 "7V20Q22 21 20 21H3Q2 21 2 20ZM4 7V9H20V7Z'/>"},
      {"photo", "<path fill-rule='evenodd' d='M5 4H19Q22 4 22 7V17Q22 20 19 "
                "20H5Q2 20 2 17V7Q2 4 5 4ZM4 18H20L14 12L10 16L8 14ZM6 9A2 2 0 "
                "1 1 10 9A2 2 0 1 1 6 9Z'/>"},
      {"video", "<rect x='2' y='5' width='14' height='14' rx='2'/><path d='M17 "
                "9L22 6V18L17 15Z'/>"},
      {"note",
       "<path d='M9 5L21 3V16A4 3 0 1 1 19 13V8L11 9V18A4 3 0 1 1 9 15Z'/>"},
      {"docs", "<path d='M8 3H15L20 8V17H8ZM15 3V8H20M8 8H4V21H15V17' "
               "fill='none' stroke='currentColor' stroke-width='1.9'/>"},
      {"apps",
       "<circle cx='5' cy='5' r='1.6'/><circle cx='12' cy='5' r='1.6'/><circle "
       "cx='19' cy='5' r='1.6'/><circle cx='5' cy='12' r='1.6'/><circle "
       "cx='12' cy='12' r='1.6'/><circle cx='19' cy='12' r='1.6'/><circle "
       "cx='5' cy='19' r='1.6'/><circle cx='12' cy='19' r='1.6'/><circle "
       "cx='19' cy='19' r='1.6'/>"},
      {"drive", "<rect x='4' y='3' width='16' height='16' rx='2'/><path d='M2 "
                "21H22' stroke='currentColor' stroke-width='2'/>"},
      {"trash", "<path d='M4 7L6 20Q6 21 8 21H16Q18 21 18 20L20 7L18 3H6ZM4 "
                "7H20' fill='none' stroke='currentColor' stroke-width='2.4'/>"},
      {"left", "<path d='M15 5L8 12L15 19' fill='none' stroke='currentColor' "
               "stroke-width='2.8'/>"},
      {"right", "<path d='M9 5L16 12L9 19' fill='none' stroke='currentColor' "
                "stroke-width='2.8'/>"},
      {"search", "<circle cx='10' cy='10' r='6.6' stroke='currentColor' "
                 "stroke-width='2.6' fill='none'/><path d='M15 15L20 20' "
                 "stroke='currentColor' stroke-width='2.6'/>"},
      {"grid", "<g stroke='currentColor' fill='none' stroke-width='2'><rect "
               "x='3.5' y='3.5' width='7' height='7' rx='1.5'/><rect x='13.5' "
               "y='3.5' width='7' height='7' rx='1.5'/><rect x='3.5' y='13.5' "
               "width='7' height='7' rx='1.5'/><rect x='13.5' y='13.5' "
               "width='7' height='7' rx='1.5'/></g>"},
      {"list", "<path stroke='currentColor' stroke-width='2.5' d='M4 5H20M4 "
               "12H20M4 19H20'/>"},
      {"sort", "<path d='M12 2L18 10H6ZM12 22L18 14H6Z'/>"},
      {"more", "<circle cx='4' cy='12' r='2.1'/><circle cx='12' cy='12' "
               "r='2.1'/><circle cx='20' cy='12' r='2.1'/>"},
      {"min", "<path stroke='currentColor' stroke-width='2.8' d='M6 12H18'/>"},
      {"max", "<rect opacity='.5' x='8' y='3' width='13' height='13' "
              "rx='3'/><rect x='3' y='8' width='13' height='13' rx='3'/>"},
      {"close", "<path stroke='currentColor' stroke-width='2.6' d='M6 6L18 "
                "18M6 18L18 6'/>"},
      {"play", "<path d='M7 4L20 12L7 20Z'/>"},
      {"pause", "<path d='M6 4H10V20H6ZM14 4H18V20H14Z'/>"}};
  auto svg =
      QString(
          "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' "
          "stroke-linejoin='round' stroke-linecap='round' fill='%1'>%2</svg>")
          .arg(color.name(), glyphs.value(id))
          .replace("currentColor", color.name());
  QSvgRenderer r(svg.toUtf8());
  r.render(&p, target);
}
void rr(QPainter &p, QRectF r, qreal radius, QColor c) {
  p.setPen(Qt::NoPen);
  p.setBrush(c);
  p.drawRoundedRect(r, radius, radius);
}
void caption(QPainter &p, QRect r, const QString &text, int px, QColor color,
             Qt::Alignment flags = Qt::AlignVCenter | Qt::AlignLeft,
             QFont::Weight weight = QFont::Medium,
             Qt::TextElideMode mode = Qt::ElideRight) {
  p.setPen(color);
  p.setFont(ui(px, weight));
  p.drawText(r, flags, p.fontMetrics().elidedText(text, mode, r.width()));
}
void capsule(QPainter &p, QRect r) {
  if (!night)
    for (int layer = 11; layer > 0; layer--)
      rr(p, r.translated(0, 4).adjusted(-layer, -layer, layer, layer),
         16 + layer, QColor(0, 0, 0, layer > 6 ? 1 : 2));
  rr(p, r, 16, chip());
}
struct Button final : QAbstractButton {
  QString glyph;
  bool backing = false;
  Button(QWidget *parent, QString id, QString tip, std::function<void()> cb)
      : QAbstractButton(parent), glyph(id) {
    setToolTip(tip);
    setAccessibleName(tip);
    setCursor(Qt::PointingHandCursor);
    connect(this, &QAbstractButton::clicked, this, [cb] { cb(); });
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    bool hover = isEnabled() && (underMouse() || isDown());
    if (hover || backing)
      rr(p, rect(), height() / 2,
         glyph == "close" && hover ? QColor("#ee5549")
                                   : QColor(140, 148, 158, hover ? 70 : 38));
    if (!isEnabled())
      p.setOpacity(.26);
    int size = backing ? 16 : 22;
    drawGlyph(p, glyph,
              QRectF((width() - size) / 2., (height() - size) / 2., size, size),
              glyph == "close" && hover ? Qt::white : ink());
  }
};
QString mimeOf(const QFileInfo &f) {
  return QMimeDatabase()
      .mimeTypeForFile(f, QMimeDatabase::MatchExtension)
      .name();
}
QString sizeOf(const QFileInfo &f) {
  return QLocale().formattedDataSize(f.size(), 1,
                                     QLocale::DataSizeTraditionalFormat);
}
QImage readImage(const QString &path, QSize s) {
  QImageReader reader(path);
  reader.setAutoTransform(true);
  if (!reader.size().isValid() || reader.size().width() > 25000 ||
      reader.size().height() > 25000)
    return {};
  reader.setScaledSize(reader.size().scaled(s, Qt::KeepAspectRatio));
  return reader.read();
}
void drawImage(QPainter &p, const QImage &i, QRect dest, int radius) {
  if (i.isNull())
    return;
  QRect r(QPoint(), i.size().scaled(dest.size(), Qt::KeepAspectRatio));
  r.moveCenter(dest.center());
  p.save();
  QPainterPath clip;
  clip.addRoundedRect(r, radius, radius);
  p.setClipPath(clip, Qt::IntersectClip);
  p.setRenderHint(QPainter::SmoothPixmapTransform);
  p.drawImage(r, i);
  p.restore();
}
struct Preview final : QWidget {
  QFileInfo entry;
  QImage frame;
  Button *closeButton, *play = nullptr;
  QMediaPlayer *player = nullptr;
  QSlider *bar = nullptr;
  QTextEdit *edit = nullptr;
  QRect area, pic, controls;
  Preview(QWidget *parent, QFileInfo f) : QWidget(parent), entry(f) {
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::StrongFocus);
    closeButton = new Button(this, "close", "Закрыть", [this] { close(); });
    closeButton->backing = true;
    auto type = mimeOf(f);
    if (type.startsWith("image/"))
      frame = readImage(f.filePath(), {1600, 1000});
    else if (type.startsWith("video/") || type.startsWith("audio/")) {
      player = new QMediaPlayer(this);
      auto sink = new QVideoSink(this);
      player->setVideoSink(sink);
      player->setAudioOutput(new QAudioOutput(this));
      play = new Button(this, "play", "Воспроизвести или приостановить",
                        [this] { toggle(); });
      play->backing = true;
      bar = new QSlider(Qt::Horizontal, this);
      bar->setStyleSheet(
          "QSlider{background:transparent} "
          "QSlider::groove:horizontal{height:9px;border-radius:4px;background:"
          "rgba(255,255,255,70)} "
          "QSlider::sub-page:horizontal{border-radius:4px;background:#8cb5ff} "
          "QSlider::handle:horizontal{width:9px;border:3px solid "
          "#e6ecff;margin:-3px 0;background:#90b3ff;border-radius:7px}");
      connect(bar, &QSlider::sliderMoved, player, &QMediaPlayer::setPosition);
      connect(player, &QMediaPlayer::durationChanged, this,
              [this](qint64 d) { bar->setRange(0, d); });
      connect(player, &QMediaPlayer::positionChanged, this, [this](qint64 t) {
        if (!bar->isSliderDown())
          bar->setValue(t);
      });
      connect(player, &QMediaPlayer::playbackStateChanged, this, [this] {
        play->glyph = player->isPlaying() ? "pause" : "play";
        play->update();
      });
      connect(sink, &QVideoSink::videoFrameChanged, this,
              [this](const QVideoFrame &v) {
                if (v.isValid()) {
                  frame = v.toImage();
                  update();
                }
              });
      player->setSource(QUrl::fromLocalFile(f.filePath()));
      player->pause();
    } else if (type.startsWith("text/") || type == "application/json") {
      edit = new QTextEdit(this);
      edit->setReadOnly(true);
      edit->setStyleSheet(QString("background:transparent;border:none;color:%1")
                              .arg(ink().name()));
      QFile file(f.filePath());
      if (file.open(QIODevice::ReadOnly))
        edit->setPlainText(QString::fromUtf8(file.read(1024 * 1024)));
    }
    auto quit = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    quit->setContext(Qt::WidgetWithChildrenShortcut);
    connect(quit, &QShortcut::activated, this, [this] { close(); });
    setGeometry(parent->rect());
    show();
    raise();
    setFocus();
  }
  void toggle() {
    if (player) {
      if (player->isPlaying())
        player->pause();
      else
        player->play();
    }
  }
  void resizeEvent(QResizeEvent *) override {
    int h = qMin(650, height() - 62),
        w = qMin(width() - 56, qRound((h - 80) * 16. / 9) + 30);
    area = QRect((width() - w) / 2, (height() - h) / 2, w, h);
    pic = area.adjusted(15, 62, -15, -18);
    closeButton->setGeometry(area.right() - 44, area.y() + 14, 30, 30);
    if (bar) {
      controls = pic.adjusted(20, pic.height() - 50, -20, -6);
      play->setGeometry(controls.left() + 7, controls.top() + 7, 30, 30);
      bar->setGeometry(controls.adjusted(53, 5, -20, -5));
    }
    if (edit)
      edit->setGeometry(pic);
  }
  void mousePressEvent(QMouseEvent *e) override {
    if (!area.contains(e->pos()))
      close();
    else if (pic.contains(e->pos()))
      toggle();
  }
  void keyPressEvent(QKeyEvent *e) override {
    if (e->key() == Qt::Key_Space && player)
      toggle();
    else if (e->key() == Qt::Key_Space || e->key() == Qt::Key_Escape)
      close();
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    rr(p, rect(), 22, QColor(0, 0, 0, 176));
    for (int i = 14; i > 0; --i)
      rr(p, area.adjusted(-i, -i, i, i), 19 + i, QColor(0, 0, 0, 6));
    rr(p, area, 19, night ? QColor("#07080a") : bg());
    caption(p, area.adjusted(20, 8, -55, -area.height() + 34), entry.fileName(),
            15, ink(), Qt::AlignVCenter | Qt::AlignLeft, QFont::DemiBold);
    caption(p, area.adjusted(20, 32, -55, -area.height() + 51),
            sizeOf(entry) + " · " + mimeOf(entry) + " · " +
                entry.lastModified().toString("dd.MM.yy HH:mm"),
            12, gray());
    if (!frame.isNull())
      drawImage(p, frame, pic, 8);
    else if (!edit)
      caption(p, pic, player ? "Медиаплеер" : "Предпросмотр недоступен", 15,
              gray(), Qt::AlignCenter);
    if (bar)
      rr(p, controls, 22, QColor(50, 53, 60, 205));
  }
};

struct Entry {
  QFileInfo file;
  QString name, icon;
  bool app = false;
  int bundled = -1;
};
struct Pin {
  QString title, where, glyph;
  int y = 0;
};
class Browser final : public QWidget {
public:
  QString dir;
  QList<Entry> items, visible;
  QStringList history;
  QList<Pin> pins;
  int index = -1, sideScroll = 0, sideMax = 0, yHover = -1, hover = -1;
  QSet<int> selected;
  int current = -1;
  QLineEdit *field;
  QScrollBar *scroll;
  Button *back, *forward, *view, *more, *sort;
  QFileSystemWatcher watcher;
  QTimer refresh;
  bool hidden = false, list = false, descending = false, editing = false;
  int order = 0;
  QString query;
  QSvgRenderer folder{fileIconPath()};
  QHash<QString, QImage> thumbs;
  explicit Browser(QString initial) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowIcon(QIcon(fileIconPath()));
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(705, 400);
    auto button = [this](QString id, QString tip, std::function<void()> cb) {
      auto b = new Button(this, id, tip, cb);
      b->setFixedSize(31, 30);
      return b;
    };
    back = button("left", "Назад (Alt+←)", [this] { go(-1); });
    forward = button("right", "Вперёд (Alt+→)", [this] { go(1); });
    auto magnifier =
        button("search", "Поиск (Ctrl+F)", [this] { edit(false); });
    view = button("grid", "Сетка / список", [this] {
      list = !list;
      view->glyph = list ? "list" : "grid";
      view->update();
      updateRange();
    });
    sort = button("sort", "Сортировка", [this] { sortMenu(); });
    more = button("more", "Параметры", [this] { options(); });
    auto mini = button("min", "Свернуть", [this] { showMinimized(); });
    auto maxi = button("max", "Развернуть", [this] { maximize(); });
    auto close = button("close", "Закрыть", [this] { this->close(); });
    buttons = {magnifier, view, sort, more, mini, maxi, close};
    field = new QLineEdit(this);
    field->setClearButtonEnabled(true);
    field->hide();
    field->installEventFilter(this);
    connect(field, &QLineEdit::textChanged, this, [this](const QString &q) {
      if (!editing) {
        query = q;
        filter();
      }
    });
    connect(field, &QLineEdit::returnPressed, this, [this] {
      if (editing) {
        auto path = field->text();
        if (path.startsWith("~/"))
          path = QDir::homePath() + path.mid(1);
        if (QDir::isRelativePath(path))
          path = QDir(dir).absoluteFilePath(path);
        navigate(path);
      } else if (visible.size())
        activate(0);
    });
    scroll = new QScrollBar(Qt::Vertical, this);
    scroll->setSingleStep(40);
    scroll->setStyleSheet(
        "QScrollBar{background:transparent;border:none;width:6px} "
        "QScrollBar::handle{min-height:28px;background:rgba(128,133,141,96);"
        "border-radius:3px} "
        "QScrollBar::add-line,QScrollBar::sub-line,QScrollBar::sub-page,"
        "QScrollBar::add-page{width:0;height:0;background:transparent}");
    connect(scroll, &QScrollBar::valueChanged, this, [this] { update(); });
    refresh.setSingleShot(true);
    connect(&watcher, &QFileSystemWatcher::directoryChanged, this,
            [this] { refresh.start(140); });
    connect(&refresh, &QTimer::timeout, this, [this] {
      int old = scroll->value();
      load();
      scroll->setValue(old);
    });
    auto hook = [this](const QString &seq, std::function<void()> f) {
      auto sc = new QShortcut(QKeySequence(seq), this);
      sc->setContext(Qt::WidgetShortcut);
      connect(sc, &QShortcut::activated, this, [f] { f(); });
    };
    hook("Ctrl+L", [this] { edit(true); });
    hook("Ctrl+F", [this] { edit(false); });
    hook("Ctrl+H", [this] {
      hidden = !hidden;
      load();
    });
    hook("Ctrl+A", [this] {
      for (int j = 0; j < visible.count(); j++)
        selected.insert(j);
      update();
    });
    hook("Ctrl+C", [this] { copy(); });
    hook("Ctrl+W", [this] { this->close(); });
    hook("Alt+Left", [this] { go(-1); });
    hook("Alt+Right", [this] { go(1); });
    hook("Alt+Up", [this] { up(); });
    hook("Alt+Home", [this] { navigate(QDir::homePath()); });
    hook("F5", [this] { load(); });
    hook("F11", [this] { maximize(); });
    setupPins();
    resize(828, 440);
    navigate(initial);
    if (index < 0)
      navigate(QDir::homePath());
  }
  QList<Button *> buttons;
  void setupPins() {
    using S = QStandardPaths;
    auto pin = [this](QString text, QString path, QString icon) {
      if (path.startsWith(":") || QFileInfo(path).isDir())
        pins.append(Pin{text, path, icon});
    };
    pin("Домашняя", QDir::homePath(), "home");
    pin("Недавние", ":recent", "recent");
    pins.append(Pin{"Избранное", {}, {}});
    pin("Загрузки", S::writableLocation(S::DownloadLocation), "down");
    pin("Рабочий стол", S::writableLocation(S::DesktopLocation), "desktop");
    pin("Lunaria", QCoreApplication::applicationDirPath(), "folder");
    pin("Изображения", S::writableLocation(S::PicturesLocation), "photo");
    pin("Видео", S::writableLocation(S::MoviesLocation), "video");
    pin("Музыка", S::writableLocation(S::MusicLocation), "note");
    pin("Документы", S::writableLocation(S::DocumentsLocation), "docs");
    pin("Приложения", ":apps", "apps");
    pins.append(Pin{"Устройства", {}, {}});
    pin("Компьютер", "/", "drive");
    pin("Корзина", S::writableLocation(S::GenericDataLocation) + "/Trash/files",
        "trash");
    int y = 54;
    for (auto &pin : pins) {
      pin.y = y;
      y += (pin.where.isEmpty() ? 35 : 46);
      if (pin.glyph == "home")
        y += 5;
    }
    sideMax = y;
  }
  bool eventFilter(QObject *obj, QEvent *e) override {
    if (obj == field && e->type() == QEvent::KeyPress &&
        static_cast<QKeyEvent *>(e)->key() == Qt::Key_Escape) {
      cancel();
      filter();
      return true;
    }
    return false;
  }
  void maximize() {
    if (isMaximized())
      showNormal();
    else
      showMaximized();
  }
  void cancel() {
    field->hide();
    editing = true;
    field->clear();
    query.clear();
    editing = false;
    setFocus();
  }
  void edit(bool path) {
    editing = path;
    field->setText(path ? (dir.startsWith(":") ? QDir::homePath() : dir)
                        : query);
    field->setPlaceholderText(path ? "Путь" : "Поиск");
    field->setStyleSheet(
        QString("QLineEdit{padding-left:12px;border-radius:14px;color:%1;"
                "background:%2;border:1px solid #4880ff}")
            .arg(ink().name(), chip().name()));
    field->show();
    field->setFocus();
    field->selectAll();
  }
  void alert(QString t) {
    QToolTip::showText(mapToGlobal(rect().center()), t, this);
  }
  void navigate(QString to) {
    if (to != ":apps" && to != ":recent") {
      QFileInfo f(to);
      if (!f.isDir() || !f.isReadable() || !f.isExecutable()) {
        alert("Папка недоступна");
        return;
      }
      to = QDir::cleanPath(f.absoluteFilePath());
    }
    if (to != dir) {
      while (history.size() > index + 1)
        history.removeLast();
      history.append(to);
      ++index;
    }
    go(0);
  }
  void go(int n) {
    if (index + n < 0 || index + n >= history.size())
      return;
    index += n;
    dir = history[index];
    back->setEnabled(index > 0);
    forward->setEnabled(index + 1 < history.size());
    setWindowTitle(folderName() + " — Lunaria Files");
    for (const auto &pin : pins)
      if (pin.where == dir) {
        if (pin.y - sideScroll < 54)
          sideScroll = qMax(0, pin.y - 54);
        else if (pin.y - sideScroll + 42 > height() - 4)
          sideScroll = pin.y + 50 - height();
      }
    cancel();
    load();
  }
  QString folderName() const {
    return dir == ":apps"     ? "Приложения"
           : dir == ":recent" ? "Недавние"
           : dir == "/"       ? "Компьютер"
                              : QFileInfo(dir).fileName();
  }
  void up() {
    if (dir.startsWith(":")) {
      navigate(QDir::homePath());
      return;
    }
    QDir p(dir);
    if (p.cdUp())
      navigate(p.absolutePath());
  }
  const QStringList commands{"calc",  "clock",  "files",    "music",
                             "notes", "photos", "settings", "terminal"};
  void applications() {
    QString root = QCoreApplication::applicationDirPath();
    QStringList names{"Калькулятор", "Часы", "Файлы",     "Музыка",
                      "Заметки",     "Фото", "Настройки", "Терминал"};
    for (int j = 0; j < commands.size(); j++) {
      auto id = commands[j];
      QString exe = id == "terminal" ? root + "/lunaria-terminal"
                    : id == "files"  ? QCoreApplication::applicationFilePath()
                                     : root + "/lunaria-shell";
      QString icon = id == "files" ? fileIconPath() : root + "/" + id + ".svg";
      if (!QFileInfo::exists(icon))
        icon = root + "/files/photos.svg";
      if (!exe.isEmpty() && QFileInfo(exe).isExecutable())
        items.append(Entry{QFileInfo(exe), names[j], icon, true, j});
    }
    QSet<QString> seen;
    const auto paths =
        QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const auto &path : paths) {
      QDirIterator it(path, {"*.desktop"}, QDir::Files,
                      QDirIterator::Subdirectories);
      while (it.hasNext()) {
        it.next();
        if (seen.contains(it.fileName()) ||
            it.fileName().startsWith("local.lunaria"))
          continue;
        seen.insert(it.fileName());
        QFile f(it.filePath());
        if (!f.open(QIODevice::ReadOnly))
          continue;
        QHash<QString, QString> attr;
        bool main = false;
        for (auto raw : f.read(128 * 1024).split(10)) {
          raw = raw.trimmed();
          if (raw.startsWith('[')) {
            if (main)
              break;
            main = (raw == "[Desktop Entry]");
          } else if (main) {
            int eq = raw.indexOf('=');
            if (eq > 0)
              attr.insert(QString::fromUtf8(raw.left(eq)),
                          QString::fromUtf8(raw.mid(eq + 1)));
          }
        }
        if (attr.value("Type") != "Application" ||
            attr.value("Hidden") == "true" ||
            attr.value("NoDisplay") == "true" || attr.value("Name").isEmpty())
          continue;
        auto name = attr.value("Name[ru]", attr.value("Name"));
        items.append(Entry{it.fileInfo(), name, attr.value("Icon"), true});
      }
    }
  }
  void load() {
    if (!watcher.directories().isEmpty())
      watcher.removePaths(watcher.directories());
    items.clear();
    thumbs.clear();
    if (dir == ":apps") {
      sideScroll = qMax(0, sideMax + 6 - height() - 25);
      applications();
    } else if (dir == ":recent") {
      QFile recent(QStandardPaths::writableLocation(
                       QStandardPaths::GenericDataLocation) +
                   "/recently-used.xbel");
      if (recent.open(QIODevice::ReadOnly)) {
        QXmlStreamReader reader(&recent);
        QSet<QString> seen;
        while (!reader.atEnd()) {
          reader.readNext();
          if (!reader.isStartElement() ||
              reader.name() != QStringLiteral("bookmark"))
            continue;
          auto url = QUrl(reader.attributes().value("href").toString());
          if (!url.isLocalFile())
            continue;
          auto path = url.toLocalFile();
          QFileInfo f(path);
          if (!seen.contains(path) && f.isFile()) {
            items.append(Entry{f, f.fileName(), {}});
            seen.insert(path);
          }
        }
      }
    } else {
      watcher.addPath(dir);
      auto flags = QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot;
      if (hidden)
        flags |= QDir::Hidden;
      auto files = QDir(dir).entryInfoList(flags, QDir::NoSort);
      for (auto &f : files)
        items.append(Entry{f, f.fileName(), {}});
    }
    sortItems();
  }
  void sortItems() {
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(items.begin(), items.end(), [&](const Entry &a, const Entry &b) {
      if (a.bundled != b.bundled)
        return a.bundled >= 0 && (b.bundled < 0 || a.bundled < b.bundled);
      if (a.file.isDir() != b.file.isDir())
        return a.file.isDir();
      if (order == 1 && a.file.lastModified() != b.file.lastModified())
        return (a.file.lastModified() > b.file.lastModified()) != descending;
      if (order == 2 && a.file.size() != b.file.size())
        return (a.file.size() > b.file.size()) != descending;
      int n = collator.compare(a.name, b.name);
      return descending ? n > 0 : n < 0;
    });
    filter();
  }
  void filter() {
    visible.clear();
    for (const auto &e : items)
      if (e.name.contains(query.trimmed(), Qt::CaseInsensitive))
        visible.append(e);
    selected.clear();
    hover = -1;
    current = -1;
    scroll->setValue(0);
    updateRange();
  }
  int countX() const { return list ? 1 : qMax(1, (width() - 227) / 120); }
  int rowHeight() const { return list ? 45 : 140; }
  int tileWidth() const { return (width() - 227) / countX(); }
  int columnStart() const {
    return 223 + (width() - 227 - countX() * tileWidth()) / 2;
  }
  QRect tile(int j) const {
    return {columnStart() + (j % countX()) * tileWidth(),
            51 + j / countX() * rowHeight() - scroll->value(), tileWidth(),
            rowHeight()};
  }
  void updateRange() {
    int h = height() - 55;
    scroll->setPageStep(h);
    scroll->setRange(0, qMax(0, (int(visible.size()) + countX() - 1) /
                                        countX() * rowHeight() -
                                    h));
    scroll->setVisible(scroll->maximum() > 0);
    update();
  }
  void resizeEvent(QResizeEvent *) override {
    int w = width();
    back->move(230, 11);
    forward->move(275, 11);
    QList<int> pos{w - 288, w - 244, w - 200, w - 156, w - 119, w - 80, w - 42};
    for (int j = 0; j < pos.size(); j++)
      buttons[j]->move(pos[j], 11);
    field->setGeometry(310, 10, w - 603, 32);
    scroll->setGeometry(w - 12, 59, 6, height() - 80);
    updateRange();
  }
  void drawIcon(QPainter &p, QRect r, const Entry &e) {
    if (e.file.isHidden())
      p.setOpacity(.46);
    if (e.file.isDir())
      folder.render(&p, r.adjusted(0, 2, 0, -2));
    else {
      QIcon ico;
      if (!e.app && mimeOf(e.file).startsWith("image/") &&
          e.file.size() < 30000000 && r.width() > 30) {
        QString key = e.file.filePath();
        if (!thumbs.contains(key)) {
          if (thumbs.size() > 512)
            thumbs.clear();
          thumbs.insert(key, readImage(key, {140, 140}));
        }
        if (!thumbs[key].isNull()) {
          drawImage(p, thumbs[key], r, 6);
          p.setOpacity(1);
          return;
        }
      }
      QString name =
          e.app ? e.icon
                : QMimeDatabase()
                      .mimeTypeForFile(e.file, QMimeDatabase::MatchExtension)
                      .iconName();
      ico = name.startsWith("/") ? QIcon(name) : QIcon::fromTheme(name);
      if (ico.isNull() && !name.isEmpty() && !name.contains("/")) {
        const QStringList layouts{
            "breeze/apps/48/%1.svg",        "breeze/mimetypes/64/%1.svg",
            "hicolor/scalable/apps/%1.svg", "hicolor/128x128/apps/%1.png",
            "hicolor/64x64/apps/%1.png",    "hicolor/48x48/apps/%1.png",
            "hicolor/256x256/apps/%1.png"};
        for (auto path : layouts) {
          auto pathName = "/usr/share/icons/" + path.arg(name);
          if (QFileInfo::exists(pathName)) {
            ico = QIcon(pathName);
            break;
          }
        }
      }
      if (ico.isNull())
        ico = QIcon::fromTheme(e.app ? "application-x-executable"
                                     : "text-x-generic");
      if (!ico.isNull())
        ico.paint(&p, r);
      else {
        if (e.app) {
          rr(p, r.adjusted(4, 4, -4, -4), 12,
             QColor::fromHsv(int(qHash(e.name, 0) % 360), 175, 215));
          caption(p, r, e.name.left(1).toUpper(), r.width() / 2, Qt::white,
                  Qt::AlignCenter, QFont::DemiBold);
        } else
          drawGlyph(p, "docs", r, gray());
      }
    }
    p.setOpacity(1);
  }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    int w = width(), h = height();
    rr(p, rect(), isMaximized() ? 0 : 24,
       night ? QColor(45, 50, 59, 222) : QColor(248, 251, 253, 237));
    rr(p, {4, 4, 216., h - 8.}, 20, bg());
    rr(p, {223, 4, w - 227., h - 8.}, 20, bg());
    p.save();
    QPainterPath area;
    area.addRoundedRect(QRect(223, 4, w - 227, h - 8), 20, 20);
    p.setClipPath(area);
    p.setClipRect(QRect(223, 51, w - 227, h - 55), Qt::IntersectClip);
    int first = scroll->value() / rowHeight() * countX();
    for (int j = first; j < visible.size(); j++) {
      auto r = tile(j);
      if (r.top() > h)
        break;
      const auto &e = visible[j];
      if (selected.contains(j) || hover == j || e.bundled >= 0)
        rr(p, r.adjusted(8, list ? 1 : 8, -8, list ? -1 : -8), list ? 9 : 14,
           selected.contains(j) ? QColor(72, 128, 255, 140)
           : hover == j         ? QColor(140, 148, 158, 50)
                                : sel());
      if (list) {
        drawIcon(p, QRect(r.x() + 16, r.y() + 7, 31, 31), e);
        caption(p, r.adjusted(57, 0, -235, 0), e.name, 14, ink());
        caption(p, r.adjusted(r.width() - 222, 0, -105, 0),
                e.file.lastModified().toString("dd.MM.yy HH:mm"), 12, gray());
        if (!e.file.isDir())
          caption(p, r.adjusted(r.width() - 103, 0, -22, 0), sizeOf(e.file), 12,
                  gray(), Qt::AlignVCenter | Qt::AlignRight);
      } else {
        drawIcon(p, {r.x() + r.width() / 2 - 30, r.y() + 19, 60, 60}, e);
        caption(p, r.adjusted(12, 89, -12, -25), e.name, 13, ink(),
                Qt::AlignCenter, QFont::Medium, Qt::ElideMiddle);
      }
    }
    if (visible.isEmpty())
      caption(p, QRect(223, 51, w - 227, h - 55),
              !query.isEmpty()   ? "Ничего не найдено"
              : dir == ":recent" ? "Нет недавних файлов"
                                 : "Папка пуста",
              15, gray(), Qt::AlignCenter);
    p.restore();
    p.save();
    QPainterPath side;
    side.addRoundedRect(QRect(4, 4, 216, h - 8), 20, 20);
    p.setClipPath(side);
    p.setClipRect(QRect(4, 51, 216, h - 53), Qt::IntersectClip);
    for (auto &pin : pins) {
      int y = pin.y - sideScroll;
      if (y + 42 < 51 || y > h)
        continue;
      if (pin.where.isEmpty()) {
        caption(p, {16, y + 5, 186, 29}, pin.title, 15, gray());
        continue;
      }
      bool on = dir == pin.where;
      if (on || yHover == pin.y)
        rr(p, {17., double(y), 190., 42.}, 13,
           on ? blue : QColor(140, 148, 158, 37));
      auto col = on ? QColor(Qt::white) : ink();
      drawGlyph(p, pin.glyph, QRect(26, y + 10, 22, 22), col);
      caption(p, {63, y, 138, 42}, pin.title, 15, col);
    }
    p.restore();
    caption(p, {16, 11, 190, 36}, "Файлы", 21, ink(),
            Qt::AlignLeft | Qt::AlignVCenter, QFont::DemiBold);
    if (field->isHidden())
      caption(p, {310, 9, w - 603, 33}, folderName(), 15, ink(),
              Qt::AlignCenter);
    capsule(p, {229, 10, 76, 32});
    capsule(p, {w - 288, 10, 164, 32});
    capsule(p, {w - 118, 10, 108, 32});
    if (selected.size()) {
      auto status = QString("Выбрано %1").arg(selected.size());
      if (selected.size() == 1 && !visible[*selected.begin()].file.isDir())
        status += "  ·  " + sizeOf(visible[*selected.begin()].file);
      int len = QFontMetrics(ui(12)).horizontalAdvance(status) + 25;
      QRect s(w - len - 16, h - 40, len, 26);
      rr(p, s, 13, chip());
      caption(p, s, status, 12, gray(), Qt::AlignCenter);
    }
  }
  void activate(int j, bool preview = false) {
    if (j < 0 || j >= visible.size())
      return;
    auto entry = visible[j];
    auto f = entry.file;
    if (entry.bundled >= 0) {
      auto id = commands[entry.bundled];
      QStringList args;
      if (id == "files")
        args << (night ? "--dark" : "--light");
      else if (id != "terminal")
        args << "--" + id;
      if (!QProcess::startDetached(f.filePath(), args))
        alert("Не удалось запустить приложение");
      return;
    }
    if (entry.app) {
      if (!QProcess::startDetached("gio", {"launch", f.filePath()}))
        alert("Не удалось запустить приложение");
      return;
    }
    if (f.isDir()) {
      navigate(f.filePath());
      return;
    }
    if (!f.isReadable() || !f.isFile()) {
      alert("Файл недоступен");
      return;
    }
    auto type = mimeOf(f);
    if (preview) {
      new Preview(this, f);
      return;
    }
    if (f.isExecutable() || f.suffix().toLower() == "desktop" ||
        type == "application/x-executable") {
      alert("Исполняемый файл. Пробел для просмотра");
      return;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(f.absoluteFilePath())))
      alert("Не удалось открыть файл");
  }
  void copy() {
    QStringList names;
    for (int j : selected)
      if (j >= 0 && j < visible.size())
        names << visible[j].file.absoluteFilePath();
    if (!names.isEmpty())
      QApplication::clipboard()->setText(names.join("\n"));
  }
  void sortMenu() {
    QMenu menu(this);
    QStringList names{"По имени", "По дате", "По размеру"};
    for (int i = 0; i < names.size(); i++) {
      auto a = menu.addAction(names[i]);
      a->setCheckable(true);
      a->setChecked(order == i);
      connect(a, &QAction::triggered, this, [this, i] {
        order = i;
        sortItems();
      });
    }
    menu.addSeparator();
    auto rev = menu.addAction("Обратный порядок");
    rev->setCheckable(true);
    rev->setChecked(descending);
    if (menu.exec(sort->mapToGlobal(QPoint(0, 35))) == rev) {
      descending = !descending;
      sortItems();
    }
  }
  void options() {
    QMenu menu(this);
    auto parent = menu.addAction("На уровень выше    Alt+↑");
    auto path = menu.addAction("Перейти к папке    Ctrl+L");
    auto apps = menu.addAction("Приложения");
    menu.addSeparator();
    auto dots = menu.addAction("Скрытые файлы    Ctrl+H");
    dots->setCheckable(true);
    dots->setChecked(hidden);
    auto theme = menu.addAction(night ? "Светлая тема" : "Тёмная тема");
    auto a = menu.exec(more->mapToGlobal(QPoint(0, 35)));
    if (a == dots) {
      hidden = !hidden;
      load();
    }
    if (a == path)
      edit(true);
    if (a == parent)
      up();
    if (a == apps)
      navigate(":apps");
    if (a == theme) {
      night = !night;
      update();
      for (auto child : findChildren<QAbstractButton *>())
        child->update();
    }
  }
  int hit(QPoint pt) const {
    if (pt.x() < columnStart() ||
        pt.x() >= columnStart() + tileWidth() * countX() || pt.y() < 51)
      return -1;
    int j = (pt.x() - columnStart()) / tileWidth() +
            (pt.y() + scroll->value() - 51) / rowHeight() * countX();
    return j < visible.size() ? j : -1;
  }
  Qt::Edges edge(QPoint pt) const {
    Qt::Edges e;
    if (isMaximized())
      return e;
    if (pt.x() < 6)
      e |= Qt::LeftEdge;
    if (pt.x() > width() - 7)
      e |= Qt::RightEdge;
    if (pt.y() < 6)
      e |= Qt::TopEdge;
    if (pt.y() > height() - 7)
      e |= Qt::BottomEdge;
    return e;
  }
  void mouseMoveEvent(QMouseEvent *e) override {
    auto pt = e->pos();
    auto edges = edge(pt);
    yHover = -1;
    hover = hit(pt);
    if (pt.x() > 15 && pt.x() < 207 && pt.y() > 51)
      for (auto &pin : pins)
        if (!pin.where.isEmpty() && pt.y() + sideScroll >= pin.y &&
            pt.y() + sideScroll < pin.y + 42)
          yHover = pin.y;
    Qt::CursorShape shape =
        yHover >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor;
    if (edges.testFlag(Qt::LeftEdge) || edges.testFlag(Qt::RightEdge))
      shape = Qt::SizeHorCursor;
    if (edges.testFlag(Qt::TopEdge) || edges.testFlag(Qt::BottomEdge))
      shape = Qt::SizeVerCursor;
    if (edges == (Qt::LeftEdge | Qt::TopEdge) ||
        edges == (Qt::RightEdge | Qt::BottomEdge))
      shape = Qt::SizeFDiagCursor;
    if (edges == (Qt::LeftEdge | Qt::BottomEdge) ||
        edges == (Qt::RightEdge | Qt::TopEdge))
      shape = Qt::SizeBDiagCursor;
    setCursor(shape);
    update();
  }
  void leaveEvent(QEvent *) override {
    hover = -1;
    yHover = -1;
    update();
  }
  void mousePressEvent(QMouseEvent *e) override {
    auto pt = e->pos();
    auto edges = edge(pt);
    if (e->button() == Qt::BackButton) {
      go(-1);
      return;
    }
    if (e->button() == Qt::ForwardButton) {
      go(1);
      return;
    }
    if (edges && e->button() == Qt::LeftButton) {
      windowHandle()->startSystemResize(edges);
      return;
    }
    if (pt.y() < 51 && e->button() == Qt::LeftButton) {
      windowHandle()->startSystemMove();
      return;
    }
    if (pt.x() < 223) {
      for (auto &pin : pins)
        if (!pin.where.isEmpty() && pt.y() + sideScroll >= pin.y &&
            pt.y() + sideScroll < pin.y + 42) {
          navigate(pin.where);
          break;
        }
      return;
    }
    setFocus();
    int j = hit(pt);
    if (!(e->modifiers() & Qt::ControlModifier))
      selected.clear();
    if ((e->modifiers() & Qt::ShiftModifier) && j >= 0 && current >= 0) {
      for (int k = qMin(j, current); k <= qMax(j, current); k++)
        selected.insert(k);
    } else if (j >= 0) {
      if (selected.contains(j))
        selected.remove(j);
      else
        selected.insert(j);
    }
    current = j;
    update();
    if (e->button() == Qt::RightButton && j >= 0) {
      QMenu menu(this);
      auto open = menu.addAction("Открыть");
      auto pre = menu.addAction("Быстрый просмотр    Пробел");
      pre->setEnabled(!visible[j].app && !visible[j].file.isDir());
      auto cp = menu.addAction("Копировать путь");
      auto a = menu.exec(e->globalPosition().toPoint());
      if (a == open || a == pre)
        activate(j, a == pre);
      if (a == cp)
        copy();
    }
  }
  void mouseDoubleClickEvent(QMouseEvent *e) override {
    if (e->button() != Qt::LeftButton)
      return;
    if (e->pos().y() < 51) {
      maximize();
      return;
    }
    activate(hit(e->pos()));
  }
  void wheelEvent(QWheelEvent *e) override {
    int delta = e->pixelDelta().isNull() ? e->angleDelta().y() / 2
                                         : e->pixelDelta().y();
    if (e->position().x() < 223) {
      sideScroll =
          qBound(0, sideScroll - delta, qMax(0, sideMax + 6 - height()));
      yHover = -1;
      update();
    } else
      scroll->setValue(scroll->value() - delta);
  }
  void keyPressEvent(QKeyEvent *e) override {
    int j = current;
    switch (e->key()) {
    case Qt::Key_Left:
      --j;
      break;
    case Qt::Key_Right:
      ++j;
      break;
    case Qt::Key_Up:
      j -= countX();
      break;
    case Qt::Key_Down:
      j += countX();
      break;
    case Qt::Key_Home:
      j = 0;
      break;
    case Qt::Key_End:
      j = visible.size() - 1;
      break;
    case Qt::Key_Enter:
    case Qt::Key_Return:
      activate(current);
      return;
    case Qt::Key_Space:
      activate(current, true);
      return;
    case Qt::Key_Backspace:
      up();
      return;
    case Qt::Key_Escape:
      cancel();
      filter();
      return;
    default:
      QWidget::keyPressEvent(e);
      return;
    }
    if (visible.isEmpty())
      return;
    current = qBound(0, j, int(visible.size()) - 1);
    selected = {current};
    auto r = tile(current);
    if (r.top() < 51)
      scroll->setValue(scroll->value() + r.y() - 51);
    else if (r.bottom() > height() - 5)
      scroll->setValue(scroll->value() + r.bottom() - height() + 5);
    update();
  }
};
} // namespace
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  app.setApplicationName("Lunaria Files");
  app.setDesktopFileName("local.lunaria.files");
  app.setStyle("Fusion");
  app.setFont(ui(14));
  if (!QIcon::hasThemeIcon("folder"))
    QIcon::setThemeName("breeze");
  auto args = app.arguments();
  night = !QSettings("LunariaLocal", "Desktop").value("light", false).toBool();
  QString path = QDir::homePath(), shot;
  for (int i = 1; i < args.size(); i++) {
    if (args[i] == "--dark")
      night = true;
    else if (args[i] == "--light")
      night = false;
    else if (args[i] == "--preview" && i + 1 < args.size())
      shot = args[++i];
    else if (args[i] == "--apps")
      path = ":apps";
    else if (!args[i].startsWith('-'))
      path = args[i];
  }
  Browser b(path);
  b.show();
  addShadow(b.windowHandle());
  if (!shot.isEmpty())
    QTimer::singleShot(300, &b, [&] { app.exit(b.grab().save(shot) ? 0 : 1); });
  return app.exec();
}
