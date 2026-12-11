#pragma once

#include <QQuickAsyncImageProvider>

class ImageCacheProvider final : public QQuickAsyncImageProvider
{
public:
    ImageCacheProvider();

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;
};
