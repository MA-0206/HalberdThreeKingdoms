#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QHash>
#include <vector>
#include <QTimer>
#include "miniaudio.h"

struct SfxSlot{
    ma_sound sound{};
    ma_decoder decoder{};
    bool isPlaying = false;
    bool inited = false;
    QString currentBgmPath;
    QByteArray bgmData;
};

class SoundManager : public QObject
{
    Q_OBJECT
public:
    static SoundManager& getInstance(){
        static SoundManager instance;
        return instance;
    }

    void init();
    void deInit();
    void loadCharacterSfx(const QString& characterName);
    void setBgmVolume(qreal vol);
    void setSfxVolume(qreal vol);
private:
    SoundManager() = default;

    void CleanupSfx();
    void monitor();
    void audioInit();
    void loadGeneralSfx();
    void playSfx(const QString& path);
    void playBgm(const QString& path);
    QByteArray readFile(const QString& path);

    const QString SFX_AUDIO_PATH_PREFIX = ":/assets/audio/sfx/";

    // engine
    ma_engine m_engine{};
    bool m_engineInited = false;
    bool m_deIniting = false;

    qreal m_masterBgmVolume = 0.7;
    qreal m_masterSfxVolume = 1.0;

    QTimer* m_cleanupTimer;
    std::vector<SfxSlot*>m_sfxSlots;
    QHash<QString, QByteArray> m_sfxPool;
    QHash<QString, qreal>m_sfxBaseVolumes;
    QHash<QString, qreal>m_bgmBaseVolumes;
};

#endif // SOUNDMANAGER_H
