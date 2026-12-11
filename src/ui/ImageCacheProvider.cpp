#include "ui/ImageCacheProvider.h"

#include "storage/Storage.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QQuickImageResponse>
#include <QQuickTextureFactory>
#include <QSaveFile>
#include <QTimer>
#include <QUrl>

namespace
{
constexpr int TransferTimeoutMilliseconds = 15000;

class CachedImageResponse final : public QQuickImageResponse
{
public:
    CachedImageResponse(const QString &remoteUrl, const QSize &requestedSize)
        : m_requestedSize(requestedSize)
    {
        const QString digest = QString::fromLatin1(QCryptographicHash::hash(remoteUrl.toUtf8(), QCryptographicHash::Sha256).toHex());
        const QString extension = QFileInfo(QUrl(remoteUrl).path()).suffix();
        const QString directory = Storage::cacheDirectory() + QStringLiteral("/images");
        QDir().mkpath(directory);
        m_cachePath = directory + QLatin1Char('/') + digest + (extension.isEmpty() ? QString() : QLatin1Char('.') + extension);

        if (QFileInfo::exists(m_cachePath)) {
            QTimer::singleShot(0, this, [this]() { loadFromCache(); });
            return;
        }
        fetch(remoteUrl);
    }

    QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    QString errorString() const override
    {
        return m_errorString;
    }

private:
    void fetch(const QString &remoteUrl)
    {
        thread_local QNetworkAccessManager threadNetwork;
        QNetworkRequest request{QUrl(remoteUrl)};
        request.setTransferTimeout(TransferTimeoutMilliseconds);
        QNetworkReply *reply = threadNetwork.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) {
                fail(reply->errorString());
                return;
            }
            const QByteArray bytes = reply->readAll();
            QSaveFile file(m_cachePath);
            if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
                fail(QStringLiteral("Could not write image cache"));
                return;
            }
            loadFromCache();
        });
    }

    void loadFromCache()
    {
        QImage image(m_cachePath);
        if (image.isNull()) {
            fail(QStringLiteral("Image could not be decoded"));
            return;
        }
        if (m_requestedSize.isValid()) {
            image = image.scaled(m_requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        m_image = image;
        emit finished();
    }

    void fail(const QString &message)
    {
        m_errorString = message;
        m_image = QImage();
        emit finished();
    }

    QString m_cachePath;
    QSize m_requestedSize;
    QImage m_image;
    QString m_errorString;
};
}

ImageCacheProvider::ImageCacheProvider() = default;

QQuickImageResponse *ImageCacheProvider::requestImageResponse(const QString &id, const QSize &requestedSize)
{
    const QString remoteUrl = QUrl::fromPercentEncoding(id.toUtf8());
    return new CachedImageResponse(remoteUrl, requestedSize);
}
