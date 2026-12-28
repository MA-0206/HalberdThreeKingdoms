#include "effectitem.h"

EffectItem::EffectItem(const EffectConfig& config)
    :m_config(config)
{
    initFromConfig();
}

void EffectItem::initFromConfig()
{
    m_animator.addAnimation(m_config.animName,(EFFECT_PATH + m_config.animName),m_config.totalFrames,
                            m_config.rows, m_config.cols, m_config.tickRate);
    m_animator.play(m_config.animName);

    int frameWidth = m_animator.getFrameWidth();
    int frameHeight = m_animator.getFrameHeight();

    if(m_config.anchor == "foot")
    {
        setOffset(-frameWidth/2, -frameHeight);
    }else if(m_config.anchor == "center"){
        setOffset(-frameWidth/2, -frameHeight/2);
    }

    setZValue(m_config.zValue);
    setScale(m_config.scale);

    QPixmap currentPix = m_animator.getCurrentPixmap();
    if(!currentPix.isNull())
    {
        setPixmap(currentPix);
    }
}

void EffectItem::tick()
{
    m_animator.update();

    QPixmap currentPix = m_animator.getCurrentPixmap();
    if(!currentPix.isNull())
    {
        setPixmap(currentPix);
    }
}

bool EffectItem::isFinished() const
{
    return m_animator.isFinshed();
}
