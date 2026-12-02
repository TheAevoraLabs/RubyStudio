#include "ruby_texture_provider.h"
#include "platform/pvr_loader.h"
#include <QDataStream>
#include <QFile>
#include <QSaveFile>
#include <QFileInfo>
#include <QDir>
#include <QUrl>
#include <QUrlQuery>
#include <QTransform>
#include <vector>
#include <limits>

namespace ruby::android {

namespace {

QImage decodeGameTexture(QFile& input) {
    if (!input.open(QIODevice::ReadOnly))
        return {};
    const QByteArray bytes = input.readAll();
    input.close();
    std::vector<uint8_t> rgba;
    int width = 0, height = 0;
    if (!pvr_decode_to_rgba(reinterpret_cast<const uint8_t*>(bytes.constData()),
                            static_cast<size_t>(bytes.size()), rgba, width, height))
        return {};

    // Game assets store bottom-up, premultiplied pixels. PNGs are top-down
    // with straight alpha. Clamp stray RGB in externally authored textures
    // before Qt interprets the buffer as premultiplied.
    for (size_t i = 0; i < rgba.size(); i += 4) {
        rgba[i] = qMin(rgba[i], rgba[i + 3]);
        rgba[i + 1] = qMin(rgba[i + 1], rgba[i + 3]);
        rgba[i + 2] = qMin(rgba[i + 2], rgba[i + 3]);
    }
    return QImage(rgba.data(), width, height, QImage::Format_RGBA8888_Premultiplied)
        .mirrored(false, true).convertToFormat(QImage::Format_RGBA8888);
}

} // namespace

RubyTextureProvider::RubyTextureProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

bool RubyTextureProvider::decodeImage(const QString& path, QImage& outImage, bool& outIsPvr) {
    QFile input(path);
    const QString low = path.toLower();
    const bool expectedGameTexture = low.endsWith(QStringLiteral(".pvr")) ||
        low.endsWith(QStringLiteral(".tex")) || low.endsWith(QStringLiteral(".tex.png"));

    outImage = expectedGameTexture ? decodeGameTexture(input) : QImage();
    outIsPvr = !outImage.isNull();
    if (outImage.isNull())
        outImage.load(path);
    if (outImage.isNull() && !expectedGameTexture) {
        outImage = decodeGameTexture(input);
        outIsPvr = !outImage.isNull();
    }

    return !outImage.isNull();
}

void RubyTextureProvider::applyChannelFilter(QImage& img, int channel) {
    if (channel <= 0 || img.isNull()) return;
    img = img.convertToFormat(QImage::Format_RGBA8888);
    for (int y = 0; y < img.height(); ++y) {
        auto* scanline = reinterpret_cast<uint32_t*>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            uint32_t pixel = scanline[x];
            // Format_RGBA8888 in memory: byte 0=R, 1=G, 2=B, 3=A
            uint8_t r = pixel & 0xFF;
            uint8_t g = (pixel >> 8) & 0xFF;
            uint8_t b = (pixel >> 16) & 0xFF;
            uint8_t a = (pixel >> 24) & 0xFF;

            uint8_t v = 0;
            if (channel == 1) v = a;      // Alpha
            else if (channel == 2) v = r; // Red
            else if (channel == 3) v = g; // Green
            else if (channel == 4) v = b; // Blue

            scanline[x] = (0xFF000000) | (v << 16) | (v << 8) | v;
        }
    }
}

QImage RubyTextureProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize) {
    QString cleanPath = id;
    int ch = 0;
    int qidx = cleanPath.indexOf('?');
    if (qidx != -1) {
        QUrlQuery query(cleanPath.mid(qidx + 1));
        ch = query.queryItemValue(QStringLiteral("ch")).toInt();
        cleanPath = cleanPath.left(qidx);
    }

    QImage img;
    bool isPvr = false;

    // Check if image is currently loaded in active texture bridge (supports real-time rotate/flip/undo)
    if (m_bridge && m_bridge->filePath() == cleanPath && !m_bridge->currentImage().isNull()) {
        img = m_bridge->currentImage();
        isPvr = m_bridge->isPvr();
    } else {
        if (!decodeImage(cleanPath, img, isPvr)) {
            return QImage();
        }
    }

    if (ch > 0) {
        applyChannelFilter(img, ch);
    }

    if (size) {
        *size = img.size();
    }

    if (requestedSize.isValid() && requestedSize != img.size()) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    return img;
}


// ─── RubyTextureBridge Implementation ──────────────────────────────────────

RubyTextureBridge::RubyTextureBridge(QObject* parent)
    : QObject(parent)
{
}

QString RubyTextureBridge::fileName() const {
    return QFileInfo(m_path).fileName();
}

bool RubyTextureBridge::loadTexture(const QString& path) {
    QImage img;
    bool isPvr = false;
    if (!RubyTextureProvider::decodeImage(path, img, isPvr)) {
        return false;
    }

    m_path = path;
    m_original = img.convertToFormat(QImage::Format_RGBA8888);
    m_isPvr = isPvr;
    m_channel = 0;
    m_undoStack.clear();
    m_fileSizeKb = static_cast<int>(QFileInfo(path).size() / 1024);

    emit textureChanged();
    emit channelChanged();
    return true;
}

void RubyTextureBridge::setChannel(int ch) {
    if (m_channel != ch) {
        m_channel = ch;
        emit channelChanged();
    }
}

void RubyTextureBridge::rotateLeft() {
    if (m_original.isNull()) return;
    m_undoStack.push_back(m_original);
    QTransform t;
    t.rotate(-90);
    m_original = m_original.transformed(t);
    emit textureChanged();
}

void RubyTextureBridge::rotateRight() {
    if (m_original.isNull()) return;
    m_undoStack.push_back(m_original);
    QTransform t;
    t.rotate(90);
    m_original = m_original.transformed(t);
    emit textureChanged();
}

void RubyTextureBridge::flipHorizontal() {
    if (m_original.isNull()) return;
    m_undoStack.push_back(m_original);
    m_original = m_original.mirrored(true, false);
    emit textureChanged();
}

void RubyTextureBridge::flipVertical() {
    if (m_original.isNull()) return;
    m_undoStack.push_back(m_original);
    m_original = m_original.mirrored(false, true);
    emit textureChanged();
}

void RubyTextureBridge::undo() {
    if (m_undoStack.isEmpty()) return;
    m_original = m_undoStack.takeLast();
    emit textureChanged();
}

bool RubyTextureBridge::exportPng(const QString& destPath) {
    if (m_original.isNull()) return false;
    QString target = destPath;
    if (target.isEmpty()) {
        target = m_path + QStringLiteral(".png");
    }
    QSaveFile out(target);
    return out.open(QIODevice::WriteOnly) && m_original.save(&out, "PNG") && out.commit();
}

bool RubyTextureBridge::exportPvr(int outW, int outH, const QString& destPath) {
    if (m_original.isNull()) return false;
    if (outW <= 0) outW = m_original.width();
    if (outH <= 0) outH = m_original.height();

    QString target = destPath;
    if (target.isEmpty()) {
        QFileInfo fi(m_path);
        QString base = fi.completeBaseName();
        if (base.endsWith(QStringLiteral(".pvr"), Qt::CaseInsensitive))
            base.chop(4);
        target = fi.dir().filePath(base + QStringLiteral(".pvr"));
    }

    const quint64 dataSize = quint64(outW) * quint64(outH) * 4;
    if (outW > 8192 || outH > 8192 || dataSize > std::numeric_limits<quint32>::max())
        return false;
    const QImage img = m_original.scaled(outW, outH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
        .convertToFormat(QImage::Format_RGBA8888_Premultiplied);
    if (img.isNull())
        return false;

    QSaveFile out(target);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    QDataStream header(&out);
    header.setByteOrder(QDataStream::LittleEndian);
    // PVR v2, RGBA8888, one surface and zero additional mip levels.
    header << quint32(52) << quint32(outH) << quint32(outW) << quint32(0)
           << quint32(0x12) << quint32(dataSize) << quint32(32)
           << quint32(0x000000ff) << quint32(0x0000ff00)
           << quint32(0x00ff0000) << quint32(0xff000000)
           << quint32(0x21525650) << quint32(1);
    if (header.status() != QDataStream::Ok)
        return false;

    const qint64 rowSize = qint64(outW) * 4;
    for (int y = img.height() - 1; y >= 0; --y) {
        if (out.write(reinterpret_cast<const char*>(img.constScanLine(y)), rowSize) != rowSize)
            return false;
    }
    return out.commit();
}

} // namespace ruby::android
