#include "../shadow.hpp"
#include <KParts/ReadOnlyPart>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <QtWidgets>
#include <kde_terminal_interface.h>
class Header : public QWidget {
public:
  using QWidget::QWidget;
  void mousePressEvent(QMouseEvent *e) override {
    if (e->button() == Qt::LeftButton)
      window()->windowHandle()->startSystemMove();
  }
  void mouseDoubleClickEvent(QMouseEvent *) override {
    window()->isMaximized() ? window()->showNormal()
                            : window()->showMaximized();
  }
};
class Terminal : public QWidget {
  QTabWidget *stack;
  QHash<QWidget *, QPointer<KParts::ReadOnlyPart>> parts;
  int serial = 0;
  bool busy(QWidget *w) {
    auto t = qobject_cast<TerminalInterface *>(parts.value(w).data());
    return t && t->foregroundProcessId() > 0 &&
           t->foregroundProcessId() != t->terminalProcessId();
  }
  bool confirm() {
    return QMessageBox::question(
               this, "Терминал",
               "В терминале выполняется команда. Закрыть его?",
               QMessageBox::Yes | QMessageBox::No,
               QMessageBox::No) == QMessageBox::Yes;
  }
  void closeEvent(QCloseEvent *e) override {
    for (auto w : parts.keys())
      if (busy(w)) {
        if (!confirm())
          e->ignore();
        return;
      }
  }
  void remove(QWidget *w) {
    auto part = parts.take(w);
    stack->removeTab(stack->indexOf(w));
    if (part)
      part->deleteLater();
    if (parts.isEmpty())
      close();
  }
  void spawn() {
    auto m = KPluginMetaData(QStringLiteral("kf6/parts/konsolepart"));
    auto r = KPluginFactory::instantiatePlugin<KParts::ReadOnlyPart>(m, this);
    auto part = r.plugin;
    auto t = qobject_cast<TerminalInterface *>(part);
    if (!t) {
      qWarning() << r.errorString;
      if (parts.isEmpty()) {
        if (!QCoreApplication::arguments().contains("--test"))
          QProcess::startDetached("konsole", QStringList{});
        QTimer::singleShot(0, this, &QWidget::close);
      }
      return;
    }
    auto prev = qobject_cast<TerminalInterface *>(
        parts.value(stack->currentWidget()).data());
    auto folder = prev ? prev->currentWorkingDirectory() : QDir::homePath();
    auto w = part->widget();
    parts.insert(w, part);
    auto i = stack->addTab(w, "Терминал  " + QString::number(++serial));
    connect(part, &QObject::destroyed, this, [this, w] {
      parts.remove(w);
      if (parts.isEmpty())
        close();
    });
    stack->setCurrentIndex(i);
    t->showShellInDir(folder.isEmpty() ? QDir::homePath() : folder);
    w->setFocus();
  }

public:
  Terminal() {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setWindowTitle("Терминал — Lunaria");
    setAttribute(Qt::WA_TranslucentBackground);
    setMinimumSize(420, 270);
    resize(820, 525);
    setFont(QFont("Inter", 11));
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto frame = new QFrame;
    frame->setObjectName("surface");
    outer->addWidget(frame);
    auto body = new QVBoxLayout(frame);
    body->setContentsMargins(9, 4, 9, 10);
    body->setSpacing(1);
    auto header = new Header;
    header->setFixedHeight(45);
    body->addWidget(header);
    auto row = new QHBoxLayout(header);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    auto btn = [row](const QString &text, auto f) {
      auto b = new QPushButton(text);
      b->setFocusPolicy(Qt::NoFocus);
      b->setFixedSize(38, 32);
      row->addWidget(b);
      QObject::connect(b, &QPushButton::clicked, b, f);
    };
    btn("+", [this] { spawn(); });
    row->addSpacing(76);
    auto title = new QLabel("Терминал");
    title->setAlignment(Qt::AlignCenter);
    row->addWidget(title, 1);
    btn("−", [this] { showMinimized(); });
    btn("▣", [this] { isMaximized() ? showNormal() : showMaximized(); });
    btn("×", [this] { close(); });
    stack = new QTabWidget;
    stack->setTabsClosable(true);
    stack->setTabBarAutoHide(true);
    stack->setMovable(true);
    body->addWidget(stack);
    connect(stack, &QTabWidget::tabCloseRequested, this, [this](int i) {
      auto w = stack->widget(i);
      if (!busy(w) || confirm())
        remove(w);
    });
    setStyleSheet(
        "QFrame#surface{background:#10141e;border:3px solid "
        "#2c3545;border-radius:20px} QLabel{color:white;font-size:17px} "
        "QPushButton{color:white;font-size:20px;border:0;background:#252a34;"
        "border-radius:15px}QPushButton:hover{background:#49649b}QTabWidget::"
        "pane{border:0} QTabBar::tab{background:#141924;color:white;border:1px "
        "solid #374159;border-radius:10px;padding:5px "
        "16px;margin:2px;min-width:100px}QTabBar::tab:selected{background:#"
        "283244}");
    auto plus = new QShortcut(QKeySequence("Ctrl+Shift+T"), this);
    connect(plus, &QShortcut::activated, this, [this] { spawn(); });
    auto closeTab = new QShortcut(QKeySequence("Ctrl+Shift+W"), this);
    connect(closeTab, &QShortcut::activated, this, [this] {
      auto w = stack->currentWidget();
      if (w && (!busy(w) || confirm()))
        remove(w);
    });
    auto grip = new QSizeGrip(this);
    grip->setFixedSize(17, 17);
    grip->setObjectName("resize");
    spawn();
  }
  ~Terminal() override {
    for (auto p : parts)
      if (p)
        disconnect(p, nullptr, this, nullptr);
  }
  void resizeEvent(QResizeEvent *) override {
    if (auto g = findChild<QSizeGrip *>("resize"))
      g->move(width() - 20, height() - 20);
  }
};
int main(int argc, char **argv) {
  QApplication a(argc, argv);
  a.setApplicationName("Lunaria Terminal");
  a.setDesktopFileName("local.lunaria.terminal");
  a.setWindowIcon(QIcon(a.applicationDirPath() + "/terminal.svg"));
  Terminal t;
  t.show();
  addShadow(t.windowHandle());
  if (a.arguments().contains("--test"))
    QTimer::singleShot(1050, &t,
                       [&] { a.exit(t.grab().save("terminal.png") ? 0 : 1); });
  return a.exec();
}
