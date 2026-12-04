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
    // bool bgmInited = false;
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
private:
    SoundManager() = default;

    void monitor();
    void CleanupSfx();
    void playSfx(const QString& path);
    void playBgm(const QString& path);
    QByteArray readFile(const QString& path);

    const QString SFX_AUDIO_PATH_PREFIX = ":/assets/audio/sfx/";

    // engine
    ma_engine m_engine{};
    bool m_engineInited = false;
    bool m_deIniting = false;

    // SFX
    QTimer* m_cleanupTimer;
    std::vector<SfxSlot*>m_sfxSlots;
    QHash<QString, QByteArray> m_sfxPool;

    // BGM
    // QByteArray m_bgmData;
    // ma_decoder m_bgmDecoder{};
    // ma_sound m_bgmSound{};
    // QString m_currentBgmPath;
    // bool m_bgmInited = false;
};

#endif // SOUNDMANAGER_H
