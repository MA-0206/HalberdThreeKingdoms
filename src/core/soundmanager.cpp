#include "soundmanager.h"
#include "eventbus.h"
#include <QFile>
#include <QDebug>

void SoundManager::init()
{
    ma_engine_config config = ma_engine_config_init();

    if(m_engineInited) ma_engine_uninit(&m_engine);

    if(ma_engine_init(nullptr, &m_engine) != MA_SUCCESS)
    {
        qDebug()<<"nimiaudio engine init is failed!";
        return;
    }
    m_engineInited = true;

    for(int i = 0; i<20; ++i)
    {
        SfxSlot* slot = new SfxSlot();
        slot->inited = false;
        slot->isPlaying = false;
        m_sfxSlots.push_back(slot);
    }

    m_cleanupTimer = new QTimer(this);
    connect(m_cleanupTimer, &QTimer::timeout, this, &SoundManager::CleanupSfx);
    m_cleanupTimer->start(100);
    monitor();
    audioInit();
    loadGeneralSfx();
}

void SoundManager::CleanupSfx()
{
    for(SfxSlot* slot: m_sfxSlots)
    {
        if(slot->isPlaying)
        {
            if(ma_sound_at_end(&slot->sound))
            {
                slot->isPlaying = false;
            }
        }
    }
}

void SoundManager::monitor()
{
    EventBus::getInstance().subscribe(EventType::PlaySfx, [this](void* data){
        if(m_deIniting) return;
        if(data)
        {
            soundEventData* sfxData = static_cast<soundEventData*>(data);
            QString path = SFX_AUDIO_PATH_PREFIX + sfxData->ownerName + "/" + sfxData->actionName;
            playSfx(path);
        }
    });

    EventBus::getInstance().subscribe(EventType::PlayBgm, [this](void* data){
        if(m_deIniting) return;
        if(data)
        {
            QString* path = static_cast<QString*>(data);
            qDebug() << "【SoundManager收到BGM事件】准备播放:" << *path;
            playBgm(*path);
        }
    });
}

void SoundManager::audioInit()
{
    m_bgmBaseVolumes[":/assets/audio/bgm/startGame"] = 0.4;
    m_bgmBaseVolumes[":/assets/audio/bgm/town_main"] = 0.9;
    m_bgmBaseVolumes[":/assets/audio/bgm/level_1"] = 0.8;

    m_sfxBaseVolumes[":/assets/audio/sfx/general/damage"] = 1.0;

    m_sfxBaseVolumes[":/assets/audio/sfx/liubei/attack1"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/liubei/attack2"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/liubei/attack3"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/liubei/hurt"] = 1.0;

    m_sfxBaseVolumes[":/assets/audio/sfx/guanyu/attack1"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/guanyu/attack2"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/guanyu/attack3"] = 1.0;
    m_sfxBaseVolumes[":/assets/audio/sfx/guanyu/hurt"] = 1.0;
}

QByteArray SoundManager::readFile(const QString& path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug()<<"the file open failed!";
        return QByteArray();
    }
    return file.readAll();
}

void SoundManager::loadGeneralSfx()
{
    QStringList actions = {"damage"};
    for(const QString& action : actions)
    {
        QString path = SFX_AUDIO_PATH_PREFIX +"general/" + action;
        QByteArray data = readFile(path);
        if(!data.isEmpty())
        {
            m_sfxPool[path] = data;
        }
    }
}

void SoundManager::loadCharacterSfx(const QString& characterName)
{
    QStringList actions = {"attack1", "attack2", "attack3",
                           "hurt"};
    for(const QString& action : actions){
        QString sfxPath = SFX_AUDIO_PATH_PREFIX + characterName + "/" + action;
        QByteArray data = readFile(sfxPath);
        if(!data.isEmpty())
        {
            m_sfxPool[sfxPath] = data;
        }
    }
    qDebug()<<"the sfx loading successed:" <<characterName;
}

void SoundManager::playSfx(const QString& path)
{
    // qDebug() << "【SoundManager】准备播放音效:" << path;
    if(!m_engineInited || !m_sfxPool.contains(path))
    {
        qDebug()<< "the sfx path is error:"<< path;
        return;
    }
    SfxSlot* availableSlot = nullptr;
    for(int i = 1; i< (int)m_sfxSlots.size(); ++i)
    {
        if(!m_sfxSlots[i]->isPlaying)
        {
            availableSlot = m_sfxSlots[i];
            break;
        }
    }
    if(!availableSlot)
    {
        qDebug()<<"the m_sfxPoolSlots is fulled the sound was throw" << path;
        return;
    }
    if(availableSlot->inited)
    {
        ma_sound_uninit(&availableSlot->sound);
        ma_decoder_uninit(&availableSlot->decoder);
        availableSlot->inited = false;
        availableSlot->isPlaying = false;
    }

    QByteArray& data = m_sfxPool[path];

    // Initialize the sound
    if(ma_decoder_init_memory(data.constData(), data.size(), nullptr,
                               &availableSlot->decoder)!= MA_SUCCESS)
    {
        qDebug()<<"the playSfx decoder inited failed"<< path;
        return;
    }
    if(ma_sound_init_from_data_source(&m_engine, &availableSlot->decoder,0,
                                       nullptr, &availableSlot->sound)!= MA_SUCCESS)
    {
        ma_decoder_uninit(&availableSlot->decoder);
        qDebug()<<"the playSfx sound inited failed"<< path;
        return;
    }

    availableSlot->inited = true;
    availableSlot->isPlaying = true;
    ma_sound_set_looping(&availableSlot->sound,MA_FALSE);

    qreal baseVol = m_sfxBaseVolumes.value(path,0.2);
    qreal finalVol = baseVol * m_masterSfxVolume;
    ma_sound_set_volume(&availableSlot->sound, finalVol);

    ma_sound_start(&availableSlot->sound);
}

void SoundManager::playBgm(const QString& path)
{
    if(!m_engineInited) return;

    SfxSlot* bgmSlot = m_sfxSlots[0];
    if(bgmSlot->currentBgmPath == path && ma_sound_is_playing(&bgmSlot->sound)) return;
    bgmSlot->currentBgmPath = path;
    if(bgmSlot->inited)
    {
        ma_sound_stop(&bgmSlot->sound);
        ma_sound_uninit(&bgmSlot->sound);
        ma_decoder_uninit(&bgmSlot->decoder);
        bgmSlot->inited = false;
    }

    bgmSlot->bgmData = readFile(path);
    if(bgmSlot->bgmData.isEmpty()) return;

    if(ma_decoder_init_memory(bgmSlot->bgmData.constData(), bgmSlot->bgmData.size(),
                               nullptr, &bgmSlot->decoder)!= MA_SUCCESS)
    {
        qDebug()<<"BGM Decoder initialization failed:" << path;
        return;
    }

    if(ma_sound_init_from_data_source(&m_engine, &bgmSlot->decoder, 0,
                                       nullptr, &bgmSlot->sound)!= MA_SUCCESS)
    {
        qDebug()<< "BGM Sound initialization failed:"<< path;
        return;
    }

    ma_sound_set_looping(&bgmSlot->sound, MA_TRUE);

    qreal baseVol = m_bgmBaseVolumes.value(path, 0.2);
    qreal finalVol = baseVol * m_masterBgmVolume;
    ma_sound_set_volume(&bgmSlot->sound, finalVol);

    ma_sound_start(&bgmSlot->sound);
    bgmSlot->inited = true;
    bgmSlot->isPlaying = true;
    qDebug()<< "the"<< path <<"BGM start Play!";
}

void SoundManager::deInit()
{
    m_deIniting = true;
    if(m_cleanupTimer) m_cleanupTimer->stop();

    for(SfxSlot* slot: m_sfxSlots)
    {
        if(slot->inited)
        {
            ma_sound_stop(&slot->sound);
            ma_sound_uninit(&slot->sound);
            ma_decoder_uninit(&slot->decoder);
            slot->inited = false;
            slot->isPlaying = false;
        }
        delete slot;
    }
    m_sfxSlots.clear();

    if(m_engineInited)
    {
        ma_engine_uninit(&m_engine);
        m_engineInited =  false;
    }
}

void SoundManager::setBgmVolume(qreal vol)
{
    m_masterBgmVolume = vol;

    if(m_sfxSlots[0]->inited && m_sfxSlots[0]->isPlaying)
    {
        QString path = m_sfxSlots[0]->currentBgmPath;
        qreal finalVol = m_masterBgmVolume * m_bgmBaseVolumes.value(path, 0.2);
        ma_sound_set_volume(&m_sfxSlots[0]->sound,finalVol);
    }
}

void SoundManager::setSfxVolume(qreal vol)
{
    m_masterSfxVolume = vol;
}
