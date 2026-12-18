
#define COBJMACROS

#include "video_player.h"

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include <objbase.h>
#include <stdlib.h>
#include <wchar.h>
#include <string.h>

/* Release a Media Foundation COM interface safely. */
#define SAFE_RELEASE(p) \
    do { \
        if ((p) != NULL) { \
            (p)->lpVtbl->Release(p); \
            (p) = NULL; \
        } \
    } while (0)

/* Initialize Media Foundation and COM. */
bool VideoPlayer_Initialize(VideoPlayer *player)
{
    if (player == NULL) {
        return false;
    }

    ZeroMemory(player, sizeof(VideoPlayer));

    HRESULT result = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    if (FAILED(result) && result != RPC_E_CHANGED_MODE) {
        return false;
    }

    player->comInitialized = SUCCEEDED(result);

    result = MFStartup(MF_VERSION, MFSTARTUP_FULL);

    if (FAILED(result)) {
        if (player->comInitialized) {
            CoUninitialize();
        }

        ZeroMemory(player, sizeof(VideoPlayer));
        return false;
    }

    player->initialized = true;
    player->loop = true;

    return true;
}

/* Open an MP4 and configure RGB32 video output. */

bool VideoPlayer_Load(VideoPlayer *player, const wchar_t *filePath)
{
    if (player == NULL ||
        !player->initialized ||
        filePath == NULL ||
        filePath[0] == L'\0') {
        return false;
    }

    size_t pathLength = wcslen(filePath);

    if (pathLength >= MAX_PATH) {
        return false;
    }

    VideoPlayer_Stop(player);

    HRESULT result;
    const wchar_t *stage = L"Unknown stage";
    IMFMediaType *mediaType = NULL;

    stage = L"Opening video file";

IMFAttributes *readerAttributes = NULL;

result = MFCreateAttributes(&readerAttributes, 1);

if (FAILED(result)) {
    goto failure;
}

result = IMFAttributes_SetUINT32(
    readerAttributes,
    &MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,
    TRUE
);

if (SUCCEEDED(result)) {
    result = MFCreateSourceReaderFromURL(
        filePath,
        readerAttributes,
        &player->sourceReader
    );
}

SAFE_RELEASE(readerAttributes);

if (FAILED(result)) {
    goto failure;
}

    if (FAILED(result)) {
        goto failure;
    }

    stage = L"Creating media type";

    result = MFCreateMediaType(&mediaType);

    if (FAILED(result)) {
        goto failure;
    }

    stage = L"Setting video stream type";

    result = IMFMediaType_SetGUID(
        mediaType,
        &MF_MT_MAJOR_TYPE,
        &MFMediaType_Video
    );

    if (FAILED(result)) {
        goto failure;
    }

    stage = L"Setting RGB32 output format";

    result = IMFMediaType_SetGUID(
        mediaType,
        &MF_MT_SUBTYPE,
        &MFVideoFormat_RGB32
    );

    if (FAILED(result)) {
        goto failure;
    }

    stage = L"Configuring Source Reader";

    result = IMFSourceReader_SetCurrentMediaType(
        player->sourceReader,
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        NULL,
        mediaType
    );

    if (FAILED(result)) {
        goto failure;
    }

    SAFE_RELEASE(mediaType);

    stage = L"Retrieving current media type";

    result = IMFSourceReader_GetCurrentMediaType(
        player->sourceReader,
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        &mediaType
    );

    if (FAILED(result)) {
        goto failure;
    }

    stage = L"Reading video dimensions";

    UINT64 frameSize = 0;

    result = IMFAttributes_GetUINT64(
        (IMFAttributes *)mediaType,
        &MF_MT_FRAME_SIZE,
        &frameSize
    );

    if (FAILED(result)) {
        goto failure;
    }

    player->videoWidth = (UINT32)(frameSize >> 32);
    player->videoHeight = (UINT32)(frameSize & 0xFFFFFFFFULL);

    UINT32 defaultStride = 0;

    HRESULT strideResult = IMFAttributes_GetUINT32(
        (IMFAttributes *)mediaType,
        &MF_MT_DEFAULT_STRIDE,
        &defaultStride
    );

    if (SUCCEEDED(strideResult)) {
        player->frameStride = (LONG)defaultStride;
    } else {
        player->frameStride = (LONG)(player->videoWidth * 4);
    }

    SAFE_RELEASE(mediaType);

    wcscpy_s(player->filePath, MAX_PATH, filePath);

    player->loaded = true;
    player->playing = false;

    return true;

failure:
    SAFE_RELEASE(mediaType);

    wchar_t errorMessage[512];

    wsprintfW(
        errorMessage,
        L"Video loading failed.\n\nStage: %s\nHRESULT: 0x%08lX",
        stage,
        (unsigned long)result
    );

    VideoPlayer_Stop(player);

    MessageBoxW(
        NULL,
        errorMessage,
        L"Running Wallpaper - Decoder Diagnostic",
        MB_OK | MB_ICONERROR
    );

    return false;
}


/* Decode the next video frame into an RGB32 buffer. */
bool VideoPlayer_ReadFrame(VideoPlayer *player)
{
    if (player == NULL ||
        !player->initialized ||
        !player->loaded ||
        !player->playing ||
        player->sourceReader == NULL) {
        return false;
    }

    IMFSample *sample = NULL;
    DWORD streamIndex = 0;
    DWORD flags = 0;
    LONGLONG timestamp = 0;
    LONGLONG sampleDuration = 0;

    HRESULT result;

    do {
        SAFE_RELEASE(sample);

        result = IMFSourceReader_ReadSample(
            player->sourceReader,
            MF_SOURCE_READER_FIRST_VIDEO_STREAM,
            0,
            &streamIndex,
            &flags,
            &timestamp,
            &sample
        );

        if (FAILED(result)) {
            SAFE_RELEASE(sample);
            return false;
        }

if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {

    SAFE_RELEASE(sample);

    if (!player->loop) {
        player->playing = false;
        return false;
    }

    PROPVARIANT position;
    PropVariantInit(&position);

    position.vt = VT_I8;
    position.hVal.QuadPart = 0;

    HRESULT seekResult = IMFSourceReader_SetCurrentPosition(
        player->sourceReader,
        &GUID_NULL,
        &position
    );

    PropVariantClear(&position);

    if (FAILED(seekResult)) {
        player->playing = false;
        return false;
    }

    continue;
}

    } while (sample == NULL);

    if (FAILED(IMFSample_GetSampleDuration(
    sample,
    &sampleDuration
    ))) {
    sampleDuration = 0;
}
    IMFMediaBuffer *buffer = NULL;

    result = IMFSample_ConvertToContiguousBuffer(
        sample,
        &buffer
    );

    SAFE_RELEASE(sample);

    if (FAILED(result)) {
        SAFE_RELEASE(buffer);
        return false;
    }

    BYTE *sourceData = NULL;
    DWORD maxLength = 0;
    DWORD currentLength = 0;

    result = IMFMediaBuffer_Lock(
        buffer,
        &sourceData,
        &maxLength,
        &currentLength
    );

    if (FAILED(result)) {
        SAFE_RELEASE(buffer);
        return false;
    }

    if (currentLength == 0) {
        IMFMediaBuffer_Unlock(buffer);
        SAFE_RELEASE(buffer);
        return false;
    }

if (currentLength > player->frameBufferCapacity) {

    BYTE *resizedBuffer = NULL;

    if (player->frameBuffer == NULL) {
        resizedBuffer = (BYTE *)HeapAlloc(
            GetProcessHeap(),
            0,
            currentLength
        );
    } else {
        resizedBuffer = (BYTE *)HeapReAlloc(
            GetProcessHeap(),
            0,
            player->frameBuffer,
            currentLength
        );
    }

    if (resizedBuffer == NULL) {
        IMFMediaBuffer_Unlock(buffer);
        SAFE_RELEASE(buffer);
        return false;
    }

    player->frameBuffer = resizedBuffer;
    player->frameBufferCapacity = currentLength;
}

    memcpy(
        player->frameBuffer,
        sourceData,
        currentLength
    );

    IMFMediaBuffer_Unlock(buffer);
    SAFE_RELEASE(buffer);

    player->frameBufferSize = currentLength;
    player->frameTimestamp = timestamp;
    player->frameDuration = sampleDuration;

    return true;
}

/* Start or resume playback state. */
bool VideoPlayer_Play(VideoPlayer *player)
{
    if (player == NULL ||
        !player->initialized ||
        !player->loaded) {
        return false;
    }

    player->playing = true;
    return true;
}

/* Pause playback. */
void VideoPlayer_Pause(VideoPlayer *player)
{
    if (player == NULL || !player->initialized) {
        return;
    }

    player->playing = false;
}

/* Release video resources. */
void VideoPlayer_Stop(VideoPlayer *player)
{
    if (player == NULL) {
        return;
    }

    player->playing = false;
    player->loaded = false;

    SAFE_RELEASE(player->sourceReader);

    if (player->frameBuffer != NULL) {
        HeapFree(
            GetProcessHeap(),
            0,
            player->frameBuffer
        );

        player->frameBuffer = NULL;
        player->frameBufferCapacity = 0;
        player->frameStride = 0;
    }

    player->frameBufferSize = 0;
    player->videoWidth = 0;
    player->videoHeight = 0;
    player->frameTimestamp = 0;
    player->frameDuration = 0;

    player->filePath[0] = L'\0';
}

/* Shut down Media Foundation and COM. */
void VideoPlayer_Shutdown(VideoPlayer *player)
{
    if (player == NULL || !player->initialized) {
        return;
    }

    VideoPlayer_Stop(player);

    MFShutdown();

    if (player->comInitialized) {
        CoUninitialize();
    }

    ZeroMemory(player, sizeof(VideoPlayer));
}
