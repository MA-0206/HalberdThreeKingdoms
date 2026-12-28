#include "animator.h"
#include "animationframecache.h"
#include <QDebug>

Animator::Animator():currentFrame(0),timer(0),finshed(false) {}


void Animator::addAnimation(const QString& name, const QString& sheetPath, int totalFrames, int rows,
                            int cols, int tickRate)
{
    auto frames = AnimationFrameCache::getFrames(sheetPath, totalFrames, rows, cols);

    AnimationData data;
    data.frames = frames;
    data.totalFrames = totalFrames;
    data.rows = rows;
    data.cols = cols;
    data.tickRate = tickRate;

    if(!data.frames->empty())
    {
        data.frameWidth = (*frames)[0].width();
        data.frameHeight = (*frames)[0].height();
    }else{
        data.frameWidth = 0;
        data.frameHeight = 0;
    }

    animations[name] = std::move(data);

    // qDebug()<<"sheet:"<<sheet;
    // qDebug()<<"totalFrames:"<<totalFrames;
    // qDebug()<<"rows:"<<rows;
    // qDebug()<<"cols:"<<cols;
    // qDebug()<<"frameWidth:"<<sheet.width()/cols;
    // qDebug()<<"frameHeight:"<<sheet.height()/rows;
    // qDebug()<<"tickRate:"<<tickRate;
    // qDebug()<<"sheet:"<<sheet;
}

// Play the animation
void Animator::play(const QString& name)
{
    if(currentAnimation == name && !finshed)
    {
        return;
    }
    auto found = animations.find(name);
    if(found != animations.end())
    {
        currentAnimation = name;
        currentFrame = 0;
        timer = 0;
        finshed = false;

        if(m_onFrameChanged)
        {
            m_onFrameChanged(0, -1);
        }
    }
}

void Animator::update()
{
    if(currentAnimation.isNull() || finshed)
    {
        // qDebug()<<"current animation is null or the animaton is play finshed";
        return;
    }

    const AnimationData& data = animations[currentAnimation];
    int oldFrame = currentFrame;
    timer++;
    if(timer >= data.tickRate)
    {
        timer = 0;
        currentFrame++;
        if(currentFrame >= data.totalFrames)
        {
            currentFrame = 0;
            finshed = true;
        }
    }

    if(currentFrame != oldFrame && m_onFrameChanged)
    {
        m_onFrameChanged(currentFrame, oldFrame);
    }
}

// Obtain the original sprite image
const QPixmap Animator::getCurrentPixmap()const
{
    static const QPixmap emptyPix;

    auto found = animations.find(currentAnimation);
    if(found == animations.end())
    {
        qDebug()<<"Animator:getCurrentPixmap:have no this animation:"<< currentAnimation;
        return emptyPix;
    }

    const AnimationData& data = found->second;
    if(data.frames == nullptr || data.frames->empty())
    {
        qDebug()<<"Animator:getCurrentPixmap:frames empty for animation:"<<currentAnimation;
        return emptyPix;
    }
    return (*data.frames)[currentFrame];
}

int Animator::getFrameWidth() const
{
    auto found = animations.find(currentAnimation);
    if(found == animations.end())
    {
        qDebug()<<"have no the getFrameWidth";
        return 0;
    }
    return found->second.frameWidth;
}

int Animator::getFrameHeight() const
{
    auto found = animations.find(currentAnimation);
    if(found == animations.end())
    {
        qDebug()<<"have no the getFrameHeight";
        return 0;
    }
    return found->second.frameHeight;
}

int Animator::getCurrentFrame() const
{
    auto found = animations.find(currentAnimation);
    if(found == animations.end())
    {
        qDebug()<<"have no the getCurrentFrame";
        return 0;
    }
    return currentFrame;
}

bool Animator::isFinshed() const
{
    return finshed;
}