#ifndef ANIMATOR_H
#define ANIMATOR_H

#include <QPixmap>
#include <QString>
#include <QMap>
#include <functional>

struct AnimationData {
    std::shared_ptr<const std::vector<QPixmap>> frames;
    int totalFrames;
    int rows;
    int cols;
    int frameWidth;
    int frameHeight;
    int tickRate;
};

class Animator
{
public:
    using FrameChangedCallback = std::function<void (int newFrame, int oldFrame)>;

    Animator();
    void addAnimation(const QString& name, const QString& sheetPath, int totalFrames, int rows,
                      int cols, int tickRate);
    void play(const QString& name);
    void update();
    const QPixmap getCurrentPixmap()const;
    bool isFinshed() const;
    int getFrameWidth() const;
    int getFrameHeight() const;
    int getCurrentFrame() const;

void setFrameChangedCallback(FrameChangedCallback callback){
    m_onFrameChanged = std::move(callback);
}
private:
    std::map<QString,AnimationData>animations;
    QString currentAnimation;
    int currentFrame;
    int timer;
    bool finshed;

    FrameChangedCallback m_onFrameChanged;
};

#endif // ANIMATOR_H
