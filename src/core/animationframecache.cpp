#include "animationframecache.h"

#include <map>

namespace AnimationFrameCache {

std::shared_ptr<const std::vector<QPixmap>> getFrames(
    const QString& sheetPath, int totalFrames, int rows, int cols)
{
    static std::map<std::string, std::shared_ptr<const std::vector<QPixmap>>> cache;

    std::string key = sheetPath.toStdString() + "|"
                      + std::to_string(totalFrames) + "|"
                      + std::to_string(rows) + "|"
                      + std::to_string(cols);

    auto found = cache.find(key);
    if(found != cache.end())
    {
        return found->second;
    }

    QPixmap sheet(sheetPath);
    int frameWidth = sheet.width()/cols;
    int frameHeight = sheet.height()/rows;

    auto frames = std::make_shared<std::vector<QPixmap>>();
    frames->resize(totalFrames);
    for(int frameIndex = 0; frameIndex < totalFrames; ++frameIndex)
    {
        int realCol = frameIndex % cols;
        int realRow = frameIndex / cols;
        (*frames)[frameIndex] = sheet.copy
                            (realCol * frameWidth, realRow * frameHeight,
                            frameWidth, frameHeight);
    }
    cache[key] = frames;
    return frames;
}

}
