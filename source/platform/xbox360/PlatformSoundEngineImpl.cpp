#include "game/client/audio/PlatformSoundEngineImpl.hpp"

PlatformSoundEngineImpl::PlatformSoundEngineImpl()
    : m_pSoundBank(nullptr),
      m_pDigitalDriver(nullptr),
      m_pStream(nullptr),
      m_pStreamDRC(nullptr)
{
}

PlatformSoundEngineImpl::~PlatformSoundEngineImpl()
{
    shutdown();
}

void PlatformSoundEngineImpl::init(char*, SoundBankLoadedCallback soundBankLoaded)
{
    if (soundBankLoaded != nullptr)
        soundBankLoaded();
}

void PlatformSoundEngineImpl::tick(void*, float, float, float, float, float, float,
                                   ConfigureSoundCallback, UpdateSoundCallback, RouteToDRCCallback,
                                   bool* systemMusicPlaying)
{
    if (systemMusicPlaying != nullptr)
        *systemMusicPlaying = false;
}

void PlatformSoundEngineImpl::startSound(void*, int, char*)
{
}

bool PlatformSoundEngineImpl::openStream(char*)
{
    return false;
}

void PlatformSoundEngineImpl::startStream(void*, ConfigureSoundCallback)
{
}

void PlatformSoundEngineImpl::setStreamVol(float)
{
}

void PlatformSoundEngineImpl::stopStream()
{
}

void PlatformSoundEngineImpl::updateStreamPos(void*, UpdateSoundCallback)
{
}

bool PlatformSoundEngineImpl::isStreamComplete()
{
    return true;
}

void PlatformSoundEngineImpl::shutdown()
{
    m_pSoundBank = nullptr;
    m_pDigitalDriver = nullptr;
    m_pStream = nullptr;
    m_pStreamDRC = nullptr;
}
