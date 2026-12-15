#include <QFileInfo>
#include <QFile>
#include <QRegularExpression>
#pragma once
#include <QBuffer>
#include <QImageReader>
#include <QQuickImageProvider>
#include <taglib/audioproperties.h>
#include <taglib/fileref.h>
#include <taglib/tag.h>

inline QVariantMap tagsFor(const QUrl &url, bool getLines = false) {
  QString path = url.toLocalFile();
  QFileInfo f(path);
  QVariantMap m{{"title", f.completeBaseName()},
                {"artist", ""},
                {"album", ""},
                {"time", ""},
                {"cover", false},
                {"lyrics", QVariantList{}}};
  if (!f.isFile())
    return m;
  TagLib::FileRef ref(QFile::encodeName(path).constData());
  if (!ref.isNull()) {
    if (auto t = ref.tag()) {
      auto str = [](const TagLib::String &s) {
        return QString::fromStdString(s.to8Bit(true));
      };
      if (!t->title().isEmpty())
        m["title"] = str(t->title());
      m["artist"] = str(t->artist());
      m["album"] = str(t->album());
    }
    if (auto audio = ref.audioProperties()) {
      auto sec = audio->lengthInSeconds();
      m["time"] =
          QString("%1:%2").arg(sec / 60).arg(sec % 60, 2, 10, QChar('0'));
    }
    m["cover"] = ref.complexPropertyKeys().contains("PICTURE");
  }
  if (getLines) {
    QFile lines(f.absolutePath() + "/" + f.completeBaseName() + ".lrc");
    if (lines.size() < 500000 && lines.open(QFile::ReadOnly)) {
      QRegularExpression stamp(R"(\[(\d{1,3}):(\d{2})(?:\.(\d{1,3}))?\])");
      QMap<int, QString> sorted;
      while (!lines.atEnd()) {
        auto line = QString::fromUtf8(lines.readLine()).trimmed();
        auto matches = stamp.globalMatch(line);
        QString text = QString(line).remove(stamp).trimmed();
        while (matches.hasNext()) {
          auto match = matches.next();
          if (!text.isEmpty())
            sorted[(match.captured(1).toInt() * 60 +
                    match.captured(2).toInt()) *
                       1000 +
                   match.captured(3).leftJustified(3, '0').toInt()] = text;
        }
      }
      QVariantList l;
      for (auto it = sorted.cbegin(); it != sorted.cend(); ++it)
        l.append(QVariantMap{{"ms", it.key()}, {"text", it.value()}});
      m["lyrics"] = l;
    }
  }
  return m;
}
struct Covers : QQuickImageProvider {
  Covers()
      : QQuickImageProvider(
            QQuickImageProvider::Image,
            QQmlImageProviderBase::ForceAsynchronousImageLoading) {}
  QImage requestImage(const QString &id, QSize *size,
                      const QSize &requested) override {
    auto file = QUrl(QUrl::fromPercentEncoding(id.toUtf8())).toLocalFile();
    if (!QFileInfo(file).isFile())
      return {};
    TagLib::FileRef ref(QFile::encodeName(file).constData(), false);
    if (ref.isNull())
      return {};
    auto covers = ref.complexProperties("PICTURE");
    if (covers.isEmpty())
      return {};
    auto data = covers.front()["data"].toByteVector();
    if (data.size() > 24000000)
      return {};
    QBuffer buffer;
    buffer.setData(data.data(), data.size());
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    if (reader.format() != "jpeg" && reader.format() != "png" &&
        reader.format() != "webp")
      return {};
    auto sz = reader.size();
    if (!sz.isValid() || sz.width() > 12000 || sz.height() > 12000)
      return {};
    reader.setScaledSize(
        sz.scaled(requested.isValid() ? requested : QSize(480, 480),
                  Qt::KeepAspectRatio));
    auto im = reader.read();
    *size = im.size();
    return im;
  }
};
