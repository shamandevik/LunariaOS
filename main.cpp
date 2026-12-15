#include <KApplicationTrader>
#include <KService>
#include <QtWidgets>

int main(int argc, char **argv) {
  QApplication a(argc, argv);
  a.setApplicationName("Lunaria");
  a.setDesktopFileName("local.lunaria");
  a.setStyle("Fusion");
  if (!QIcon::hasThemeIcon("folder"))
    QIcon::setThemeName("breeze");
  auto icon = [](QString s) {
    return s.startsWith("/") ? QIcon(s) : QIcon::fromTheme(s);
  };
  QWidget w;
  w.setWindowTitle("Lunaria");
  w.setWindowIcon(QIcon(a.applicationDirPath() + "/moon.svg"));
  w.resize(930, 630);
  QSettings settings("Local", "Lunaria");
  auto row = new QHBoxLayout(&w);
  row->setContentsMargins(0, 0, 0, 0);
  row->setSpacing(0);
  auto side = new QFrame;
  side->setObjectName("side");
  side->setFixedWidth(204);
  row->addWidget(side);
  auto nav = new QVBoxLayout(side);
  nav->setContentsMargins(14, 24, 14, 18);
  nav->setSpacing(6);
  auto brand = new QLabel("  ◐   Lunaria");
  brand->setObjectName("brand");
  nav->addWidget(brand);
  nav->addSpacing(24);
  auto pages = new QStackedWidget;
  row->addWidget(pages, 1);
  auto apps = new QWidget;
  pages->addWidget(apps);
  auto box = new QVBoxLayout(apps);
  box->setContentsMargins(26, 22, 26, 14);
  box->setSpacing(15);
  auto search = new QLineEdit;
  search->setPlaceholderText("Поиск приложений");
  search->setClearButtonEnabled(true);
  box->addWidget(search);
  auto banner = new QLabel;
  banner->setFixedHeight(144);
  box->addWidget(banner);
  QTimer minute;
  auto updateTime = [&] {
    QPixmap canvas(banner->width(), 144);
    if (banner->isHidden() || !w.isVisible())
      return;
    static QString last;
    QString key = QTime::currentTime().toString("HH:mm") +
                  QString::number(banner->width());
    if (key == last)
      return;
    last = key;
    canvas.fill(QColor("#163776"));
    QPainter painter(&canvas);
    static QPixmap bg(a.applicationDirPath() + "/LunariaNight.png");
    if (!bg.isNull()) {
      auto scaled = bg.scaled(canvas.size(), Qt::KeepAspectRatioByExpanding,
                              Qt::SmoothTransformation);
      painter.drawPixmap(0, (144 - scaled.height()) / 2, scaled);
    }
    QLinearGradient shade(0, 0, canvas.width(), 0);
    shade.setColorAt(0, QColor(6, 16, 50, 175));
    shade.setColorAt(1, Qt::transparent);
    painter.fillRect(canvas.rect(), shade);
    painter.setPen(Qt::white);
    painter.setFont(QFont("Noto Sans", 32, QFont::DemiBold));
    painter.drawText(26, 79, QTime::currentTime().toString("HH:mm"));
    painter.setFont(QFont("Noto Sans", 12));
    painter.drawText(29, 109,
                     QLocale(QLocale::Russian)
                         .toString(QDate::currentDate(), "dddd, d MMMM"));
    painter.end();
    QPainterPath shape;
    shape.addRoundedRect(canvas.rect(), 17, 17);
    banner->setMask(QRegion(shape.toFillPolygon().toPolygon()));
    banner->setPixmap(canvas);
    banner->setScaledContents(true);
  };
  banner->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
  QObject::connect(&minute, &QTimer::timeout, &w, updateTime);
  minute.start(1000);
  QTimer::singleShot(0, &w, updateTime);
  auto title = new QLabel;
  title->setObjectName("title");
  box->addWidget(title);
  auto grid = new QListWidget;
  grid->setViewMode(QListView::IconMode);
  grid->setMovement(QListView::Static);
  grid->setResizeMode(QListView::Adjust);
  grid->setIconSize({48, 48});
  grid->setGridSize({130, 104});
  grid->setWordWrap(true);
  grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  grid->setContextMenuPolicy(Qt::CustomContextMenu);
  box->addWidget(grid);
  auto info = new QLabel("Правая кнопка мыши — изменить избранное");
  info->setObjectName("hint");
  box->addWidget(info);
  auto services = KApplicationTrader::query([](const KService::Ptr &s) {
    return !s->noDisplay() && s->storageId() != "local.lunaria.desktop";
  });
  std::sort(services.begin(), services.end(), [](auto x, auto y) {
    return x->name().localeAwareCompare(y->name()) < 0;
  });
  QStringList fav =
      settings
          .value("fav",
                 QStringList{"org.kde.dolphin.desktop", "firefox.desktop",
                             "org.kde.gwenview.desktop",
                             "org.kde.haruna.desktop", "org.kde.kate.desktop",
                             "org.kde.konsole.desktop", "org.kde.kcalc.desktop",
                             "org.kde.spectacle.desktop", "org.kde.ark.desktop",
                             "systemsettings.desktop"})
          .toStringList();
  int mode = 0;
  auto fill = [&] {
    grid->clear();
    auto q = search->text().trimmed();
    banner->setVisible(!mode && q.isEmpty());
    title->setText(q.isEmpty() ? (mode ? "Все приложения" : "Избранное")
                               : "Результаты поиска");
    auto list = services;
    if (!mode && q.isEmpty())
      std::stable_sort(list.begin(), list.end(), [&](auto x, auto y) {
        return fav.indexOf(x->storageId()) < fav.indexOf(y->storageId());
      });
    for (auto s : list) {
      if (q.isEmpty() && !mode && !fav.contains(s->storageId()))
        continue;
      if (!(s->name() + " " + s->genericName() + " " + s->storageId())
               .contains(q, Qt::CaseInsensitive))
        continue;
      auto path = s->entryPath();
      if (!path.startsWith("/"))
        path =
            QStandardPaths::locate(QStandardPaths::ApplicationsLocation, path);
      if (path.isEmpty())
        continue;
      auto item = new QListWidgetItem(icon(s->icon()), s->name(), grid);
      item->setData(Qt::UserRole, path);
      item->setData(Qt::UserRole + 1, s->storageId());
      item->setToolTip(s->name() + "\n" + s->genericName());
    }
    info->setText(grid->count()
                      ? "Правая кнопка мыши — изменить избранное"
                      : (q.isEmpty() ? "Добавьте приложения из общего списка"
                                     : "Ничего не найдено"));
  };
  auto launch = [&](QListWidgetItem *i) {
    if (!i)
      return;
    auto p = new QProcess(&w);
    QObject::connect(p, &QProcess::finished, &w, [&, p](int code) {
      if (code == 0)
        w.showMinimized();
      else
        info->setText("Не удалось открыть приложение");
      p->deleteLater();
    });
    p->start("gio", {"launch", i->data(Qt::UserRole).toString()});
  };
  QObject::connect(grid, &QListWidget::itemClicked, &w, launch);
  QObject::connect(search, &QLineEdit::returnPressed, &w,
                   [&] { launch(grid->item(0)); });
  QObject::connect(search, &QLineEdit::textChanged, &w, fill);
  QObject::connect(grid, &QListWidget::customContextMenuRequested, &w,
                   [&](QPoint pt) {
                     auto i = grid->itemAt(pt);
                     if (!i)
                       return;
                     auto id = i->data(Qt::UserRole + 1).toString();
                     bool has = fav.contains(id);
                     QMenu m;
                     m.addAction(has ? "Убрать из избранного" : "В избранное");
                     if (m.exec(grid->viewport()->mapToGlobal(pt))) {
                       if (has)
                         fav.removeAll(id);
                       else
                         fav.append(id);
                       settings.setValue("fav", fav);
                       fill();
                     }
                   });
  auto note = new QWidget;
  pages->addWidget(note);
  auto n = new QVBoxLayout(note);
  n->setContentsMargins(27, 28, 27, 25);
  auto label = new QLabel("Блокнот");
  label->setObjectName("title");
  n->addWidget(label);
  auto editor = new QPlainTextEdit(settings.value("note").toString());
  editor->setPlaceholderText("Запишите мысль…");
  n->addWidget(editor);
  QObject::connect(editor, &QPlainTextEdit::textChanged, &w,
                   [&] { settings.setValue("note", editor->toPlainText()); });
  auto focus = new QWidget;
  pages->addWidget(focus);
  auto f = new QVBoxLayout(focus);
  f->setAlignment(Qt::AlignCenter);
  auto clock = new QLabel("25:00");
  clock->setObjectName("clock");
  clock->setAlignment(Qt::AlignCenter);
  f->addWidget(clock);
  auto start = new QPushButton("Начать");
  start->setObjectName("primary");
  f->addWidget(start);
  auto reset = new QPushButton("Сбросить");
  f->addWidget(reset);
  QTimer timer;
  QElapsedTimer elapsed;
  int remaining = 1500000;
  auto tick = [&] {
    int t = qMax(
        0, int((remaining - (timer.isActive() ? elapsed.elapsed() : 0) + 999) /
               1000));
    clock->setText(QString("%1:%2")
                       .arg(t / 60, 2, 10, QChar('0'))
                       .arg(t % 60, 2, 10, QChar('0')));
    if (!t) {
      timer.stop();
      remaining = 1500000;
      start->setText("Начать");
      QApplication::alert(&w);
      QApplication::beep();
    }
  };
  QObject::connect(&timer, &QTimer::timeout, &w, tick);
  QObject::connect(start, &QPushButton::clicked, &w, [&] {
    if (timer.isActive()) {
      remaining = qMax(1, remaining - int(elapsed.elapsed()));
      timer.stop();
      start->setText("Продолжить");
    } else {
      elapsed.start();
      timer.start(250);
      start->setText("Пауза");
    }
    tick();
  });
  QObject::connect(reset, &QPushButton::clicked, &w, [&] {
    timer.stop();
    remaining = 1500000;
    start->setText("Начать");
    tick();
  });
  QButtonGroup buttons;
  QStringList names = {"Избранное", "Приложения", "Блокнот", "Фокус"},
              icons = {"starred", "view-grid", "accessories-text-editor",
                       "chronometer"};
  for (int j = 0; j < 4; j++) {
    auto b = new QPushButton(icon(icons[j]), "  " + names[j]);
    nav->addWidget(b);
    buttons.addButton(b, j);
    b->setCheckable(true);
    b->setChecked(!j);
    QObject::connect(b, &QPushButton::clicked, &w, [&, j] {
      pages->setCurrentIndex(qMax(0, j - 1));
      if (j < 2) {
        mode = j;
        search->clear();
        fill();
        search->setFocus();
      }
    });
  }
  nav->addStretch();
  for (auto pair : {std::pair{"Домашняя папка", "folder-home"},
                    std::pair{"Загрузки", "folder-download"}}) {
    auto b = new QPushButton(icon(pair.second), QString("  ") + pair.first);
    nav->addWidget(b);
    QObject::connect(b, &QPushButton::clicked, &w, [pair] {
      QDesktopServices::openUrl(
          QUrl::fromLocalFile(QStandardPaths::writableLocation(
              QString(pair.second) == "folder-home"
                  ? QStandardPaths::HomeLocation
                  : QStandardPaths::DownloadLocation)));
    });
  }
  auto theme = new QPushButton;
  nav->addWidget(theme);
  auto paint = [&](bool dark) {
    theme->setText(dark ? "  ☀    Светлая тема" : "  ☾    Тёмная тема");
    w.setStyleSheet(
        QString(R"(
 QWidget{background:%1;color:%2;font:14px "Noto Sans"}
 #side,#brand{background:%3} #brand,#title{font-size:21px;font-weight:700}
 QPushButton{background:transparent;text-align:left;border:none;padding:11px 8px;border-radius:10px}
 QPushButton:hover,QListWidget::item:hover,QMenu::item:selected{background:%4}
 QPushButton:checked,#primary,QListWidget::item:selected{background:#4479ed;color:white}
 #primary,#clock{text-align:center}#clock{font-size:86px;font-weight:600}
 QLineEdit,QPlainTextEdit{border:none;background:%4;padding:12px;border-radius:14px;selection-background-color:#477aff}
 QPlainTextEdit{font-size:17px} QListWidget{border:0;outline:0} QListWidget::item{border-radius:14px;padding:7px}
 #hint{font-size:12px;color:%5} QMenu::item{padding:10px}
 )")
            .arg(dark ? "#171d29" : "#f5f7fb", dark ? "#f5f8ff" : "#202634",
                 dark ? "#0e121b" : "#e7edf7", dark ? "#273247" : "#ffffff",
                 dark ? "#acbbd4" : "#53627d"));
  };
  QObject::connect(theme, &QPushButton::clicked, &w, [&] {
    bool d = !settings.value("dark", true).toBool();
    settings.setValue("dark", d);
    paint(d);
  });
  paint(settings.value("dark", true).toBool());
  fill();
  search->setFocus();
  w.show();
  if (a.arguments().contains("--test")) {
    QTimer::singleShot(400, &w, [&] {
      w.grab().save("preview.png");
      int count = grid->count();
      buttons.button(1)->click();
      int total = grid->count();
      search->setText("dolphin");
      bool ok = grid->count() > 0;
      buttons.button(2)->click();
      ok &= pages->currentIndex() == 1;
      buttons.button(3)->click();
      start->click();
      ok &= timer.isActive();
      reset->click();
      qInfo() << count << total << ok;
      a.exit(ok && count > 0 ? 0 : 1);
    });
  }
  return a.exec();
}
