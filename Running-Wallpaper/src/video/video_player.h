
#ifndef VIDEO_PLAYER_H
#define VIDEO_PLAYER_H

#include <windows.h>
#include <stdbool.h>
#include <mfidl.h>
#include <mfreadwrite.h>

typedef struct VideoPlayer {
    bool initialized;
    bool loaded;
    bool playing;
    bool loop;
    bool comInitialized;

    wchar_t filePath[MAX_PATH];

    IMFSourceReader *sourceReader;

    UINT32 videoHeight;
    UINT32 videoWidth;

    LONG frameStride;

    DWORD frameBufferSize;
    BYTE *frameBuffer;
    DWORD frameBufferCapacity;

    LONGLONG frameTimestamp;
    LONGLONG frameDuration;

} VideoPlayer;

/* Initialize Media Foundation. */
bool VideoPlayer_Initialize(VideoPlayer *player);

/* Open and prepare an MP4 file. */
bool VideoPlayer_Load(VideoPlayer *player, const wchar_t *filePath);

/* Decode the next video frame. */
bool VideoPlayer_ReadFrame(VideoPlayer *player);

/* Start or resume playback state. */
bool VideoPlayer_Play(VideoPlayer *player);

/* Pause playback. */
void VideoPlayer_Pause(VideoPlayer *player);

/* Stop playback and release video resources. */
void VideoPlayer_Stop(VideoPlayer *player);

/* Shut down Media Foundation. */
void VideoPlayer_Shutdown(VideoPlayer *player);

#endif
