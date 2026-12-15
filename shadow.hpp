#pragma once
#include <KWindowShadow>
#include <QGuiApplication>
#include <QImage>
#include <QWindow>
#include <cmath>

// KWin composites these tiles outside the client area. The window keeps
// its exact input region, resize handles and snap geometry.
inline void addShadow(QWindow *window) {
  if (!window || !QGuiApplication::platformName().startsWith("wayland"))
    return;
  constexpr int n = 48;
  QImage im(2 * n + 1, 2 * n + 1, QImage::Format_ARGB32_Premultiplied);
  for (int y = 0; y < im.height(); y++)
    for (int x = 0; x < im.width(); x++) {
      double r = std::max(0., std::hypot(double(x - n), double(y - n)) - 19.);
      im.setPixel(x, y, qRgba(0, 0, 0, int(std::exp(-r * r / 240.) * 58)));
    }
  auto tile = [&](int x, int y, int w, int h) {
    auto t = KWindowShadowTile::Ptr::create();
    t->setImage(im.copy(x, y, w, h));
    return t;
  };
  auto s = new KWindowShadow(window);
  s->setWindow(window);
  s->setTopLeftTile(tile(0, 0, n, n));
  s->setTopTile(tile(n, 0, 1, n));
  s->setTopRightTile(tile(n + 1, 0, n, n));
  s->setRightTile(tile(n + 1, n, n, 1));
  s->setBottomRightTile(tile(n + 1, n + 1, n, n));
  s->setBottomTile(tile(n, n + 1, 1, n));
  s->setBottomLeftTile(tile(0, n + 1, n, n));
  s->setLeftTile(tile(0, n, n, 1));
  s->setPadding(QMargins(24, 21, 24, 27));
  s->create();
}
