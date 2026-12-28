#ifndef ANIMATIONFRAMECACHE_H
#define ANIMATIONFRAMECACHE_H

#include <QPixmap>
#include <memory>
#include <QString>
#include <vector>

namespace AnimationFrameCache {

std::shared_ptr<const std::vector<QPixmap>> getFrames(
    const QString& sheetPath, int totalFrames, int rows, int cols);
}

#endif // ANIMATIONFRAMECACHE_H
