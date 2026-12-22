#include <stdio.h>
#include <cstring>

#include "3dsemu.h"
#include "3dsgpu.h"
#include "3dssound.h"
#include "3dsopt.h"
#include "3dsmain.h"
#include "3dsasync.h"
#include "3dsinterface.h"

#define LEFT_CHANNEL        10
#define RIGHT_CHANNEL       11
#define SAMPLEBUFFER_SIZE   44100
#define NUM_NDSP_BUFFERS    16
#define MAX_SAMPLES_PER_BUF 2048

SSND3DS snd3DS;

int debugSoundCounter = 0;

int csndTicksPerSecond = 267951600;
int snd3dsSampleRate = 44100;
int snd3dsSamplesPerLoop = 735;
bool snd3dsIsStereo = true;
bool snd3dsSpawnMixingThread = true;
int snd3dsMinLoopBuffer = 1;
int snd3dsMaxLoopBuffer = 2;

static ndspWaveBuf ndspBufs[NUM_NDSP_BUFFERS];
static short *ndspAudioPool = NULL;
static int ndspBufIndex = 0;
static short mixTempLeft[MAX_SAMPLES_PER_BUF];
static short mixTempRight[MAX_SAMPLES_PER_BUF];

int snd3dsComputeSamplesPerLoop(int idealSampleRate, int loopsPerSecond)
{
    return idealSampleRate / loopsPerSecond;
}

int snd3dsComputeSampleRate(int idealSampleRate, int loopsPerSecond)
{
    return (idealSampleRate / loopsPerSecond) * loopsPerSecond;
}

u64 snd3dsGetSamplePosition()
{
    u64 delta = (svcGetSystemTick() - snd3DS.startTick);
    u64 samplePosition = delta * snd3dsSampleRate / csndTicksPerSecond;
    snd3DS.samplePosition = samplePosition;
    return samplePosition;
}

int blockCount = 0;

static void snd3dsMixSamplesNDSP()
{
    int count = snd3dsSamplesPerLoop;
    if (count > MAX_SAMPLES_PER_BUF)
        count = MAX_SAMPLES_PER_BUF;

    ndspWaveBuf *wb = &ndspBufs[ndspBufIndex];
    while (wb->status != NDSP_WBUF_FREE && wb->status != NDSP_WBUF_DONE)
    {
        if (!snd3DS.isPlaying || snd3DS.terminateMixingThread)
            return;
        svcSleepThread(500000);
    }

    t3dsStartTiming(44, "Mix");
    impl3dsGenerateSoundSamples(count);
    t3dsEndTiming(44);

    if (!snd3DS.isPlaying)
        return;

    impl3dsOutputSoundSamples(count, mixTempLeft, mixTempRight);

    short *dst = &ndspAudioPool[ndspBufIndex * MAX_SAMPLES_PER_BUF * 2];
    u32 byteSize = 0;

    if (snd3dsIsStereo)
    {
        for (int i = 0; i < count; i++)
        {
            dst[i * 2]     = mixTempLeft[i];
            dst[i * 2 + 1] = mixTempRight[i];
        }
        byteSize = count * 2 * sizeof(short);
    }
    else
    {
        memcpy(dst, mixTempLeft, count * sizeof(short));
        byteSize = count * sizeof(short);
    }

    memset(wb, 0, sizeof(ndspWaveBuf));
    wb->data_vaddr = dst;
    wb->nsamples = count;
    wb->looping = false;

    DSP_FlushDataCache(dst, byteSize);
    ndspChnWaveBufAdd(0, wb);

    ndspBufIndex = (ndspBufIndex + 1) % NUM_NDSP_BUFFERS;
}

void snd3dsMixSamples()
{
    if (snd3DS.audioType == 2)
    {
        if (snd3DS.isPlaying)
            snd3dsMixSamplesNDSP();
        return;
    }

    #define MIN_FORWARD_BLOCKS 8
    #define MAX_FORWARD_BLOCKS 16

    t3dsStartTiming(44, "Mix");
    bool generateSound = false;
    if (snd3DS.isPlaying)
    {
        impl3dsGenerateSoundSamples(snd3dsSamplesPerLoop);
        generateSound = true;
    }
    t3dsEndTiming(44);

    t3dsStartTiming(41, "Mix-Timing");
    long generateAtSamplePosition = 0;
    while (true)
    {
        s64 nowSamplePosition = snd3dsGetSamplePosition();
        s64 deltaTimeAhead = snd3DS.upToSamplePosition - nowSamplePosition;
        long blocksAhead = deltaTimeAhead / snd3dsSamplesPerLoop;

        if (blocksAhead < snd3dsMinLoopBuffer)
        {
            generateAtSamplePosition =
                ((u64)((nowSamplePosition + snd3dsSamplesPerLoop - 1) / snd3dsSamplesPerLoop)) * snd3dsSamplesPerLoop +
                MIN_FORWARD_BLOCKS * snd3dsSamplesPerLoop;
            break;
        }
        else if (blocksAhead < snd3dsMaxLoopBuffer)
        {
            generateAtSamplePosition = snd3DS.upToSamplePosition;
            break;
        }

        svcSleepThread(100000);
    }

    snd3DS.startSamplePosition = generateAtSamplePosition;
    snd3DS.upToSamplePosition = generateAtSamplePosition + snd3dsSamplesPerLoop;
    t3dsEndTiming(41);

    t3dsStartTiming(42, "Mix-ApplyMstVol");
    int p = generateAtSamplePosition % snd3dsSampleRate;

    if (snd3DS.audioType == 1)
    {
        if (generateSound)
        {
            impl3dsOutputSoundSamples(snd3dsSamplesPerLoop, &snd3DS.leftBuffer[p], &snd3DS.rightBuffer[p]);
        }
        else
        {
            for (int i = 0; i < snd3dsSamplesPerLoop; i++)
            {
                snd3DS.leftBuffer[p + i] = 0;
                snd3DS.rightBuffer[p + i] = 0;
            }
        }
    }
    t3dsEndTiming(42);

    t3dsStartTiming(43, "Mix-Flush");
    blockCount++;
    if (blockCount % MIN_FORWARD_BLOCKS == 0 && snd3DS.isPlaying)
        CSND_FlushDataCache(snd3DS.fullBuffers, SAMPLEBUFFER_SIZE * 2 * 2);
    t3dsEndTiming(43);
}

void snd3dsMixingThread(void *p)
{
    snd3DS.upToSamplePosition = snd3dsGetSamplePosition();
    snd3DS.startSamplePosition = snd3DS.upToSamplePosition;

    while (!snd3DS.terminateMixingThread)
    {
        if (!emulator.isReal3DS)
            svcSleepThread(100000 * 1);

        if (snd3DS.isPlaying)
            snd3dsMixSamples();
        else
            svcSleepThread(1000000);
    }
    snd3DS.terminateMixingThread = -1;
    svcExitThread();
}

Result snd3dsPlaySound(int chn, u32 flags, u32 sampleRate, float vol, float pan, void* data0, void* data1, u32 size)
{
    u32 paddr0 = 0, paddr1 = 0;
    int encoding = (flags >> 12) & 3;
    int loopMode = (flags >> 10) & 3;

    if (!loopMode) flags |= SOUND_ONE_SHOT;

    if (encoding != CSND_ENCODING_PSG)
    {
        if (data0) paddr0 = osConvertVirtToPhys(data0);
        if (data1) paddr1 = osConvertVirtToPhys(data1);

        if (data0 && encoding == CSND_ENCODING_ADPCM)
        {
            int adpcmSample = ((s16*)data0)[-2];
            int adpcmIndex = ((u8*)data0)[-2];
            CSND_SetAdpcmState(chn, 0, adpcmSample, adpcmIndex);
        }
    }

    u32 timer = CSND_TIMER(sampleRate);
    if (timer < 0x0042) timer = 0x0042;
    else if (timer > 0xFFFF) timer = 0xFFFF;
    flags &= ~0xFFFF001F;
    flags |= SOUND_ENABLE | SOUND_CHANNEL(chn) | (timer << 16);

    csndTicksPerSecond = (uint64)timer * 4 * sampleRate;

    u32 volumes = CSND_VOL(vol, pan);
    CSND_SetChnRegs(flags, paddr0, paddr1, size, volumes, volumes);

    if (loopMode == CSND_LOOPMODE_NORMAL && paddr1 > paddr0)
    {
        size -= paddr1 - paddr0;
        CSND_SetBlock(chn, 1, paddr1, size);
    }
    CSND_SetPlayState(chn, 1);
    return 0;
}


void snd3dsStartPlaying()
{
    if (!snd3DS.isPlaying)
    {
        if (snd3DS.audioType == 2)
        {
            ndspChnReset(0);
            ndspChnInitParams(0);
            ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
            ndspChnSetRate(0, (float)snd3dsSampleRate);
            ndspChnSetFormat(0, snd3dsIsStereo ? NDSP_FORMAT_STEREO_PCM16 : NDSP_FORMAT_MONO_PCM16);

            float mix[12] = { 1.0f, 1.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
            ndspChnSetMix(0, mix);

            ndspBufIndex = 0;
            for (int i = 0; i < NUM_NDSP_BUFFERS; i++)
            {
                memset(&ndspBufs[i], 0, sizeof(ndspWaveBuf));
                ndspBufs[i].status = NDSP_WBUF_FREE;
            }

            snd3DS.isPlaying = true;
            return;
        }

        for (int i = 0; i < SAMPLEBUFFER_SIZE; i++)
        {
            snd3DS.leftBuffer[i] = 0;
            snd3DS.rightBuffer[i] = 0;
        }
        CSND_FlushDataCache(snd3DS.fullBuffers, SAMPLEBUFFER_SIZE * 2 * 2);

        if (snd3dsIsStereo)
        {
            snd3dsPlaySound(LEFT_CHANNEL, SOUND_REPEAT | SOUND_FORMAT_16BIT, snd3dsSampleRate, 1.0f, -1.0f, (u32*)snd3DS.leftBuffer, (u32*)snd3DS.leftBuffer, snd3dsSampleRate * 2);
            snd3dsPlaySound(RIGHT_CHANNEL, SOUND_REPEAT | SOUND_FORMAT_16BIT, snd3dsSampleRate, 1.0f, 1.0f, (u32*)snd3DS.rightBuffer, (u32*)snd3DS.rightBuffer, snd3dsSampleRate * 2);
        }
        else
        {
            snd3dsPlaySound(LEFT_CHANNEL, SOUND_REPEAT | SOUND_FORMAT_16BIT, snd3dsSampleRate, 1.0f, 0, (u32*)snd3DS.leftBuffer, (u32*)snd3DS.leftBuffer, snd3dsSampleRate * 2);
        }

        csndExecCmds(true);
        snd3DS.startTick = svcGetSystemTick();
        snd3DS.upToSamplePosition = snd3dsGetSamplePosition();
        snd3DS.isPlaying = true;
    }
}

void snd3dsStopPlaying()
{
    if (snd3DS.isPlaying)
    {
        snd3DS.isPlaying = false;
        if (snd3DS.audioType == 2)
        {
            ndspChnWaveBufClear(0);
            return;
        }
        CSND_SetPlayState(LEFT_CHANNEL, 0);
        CSND_SetPlayState(RIGHT_CHANNEL, 0);
        csndExecCmds(true);
    }
}

void snd3dsSetSampleRate(
    bool isStereo,
    int idealSampleRate,
    int loopsPerSecond,
    bool spawnMixingThread,
    int minLoopBuffer,
    int maxLoopBuffer)
{
    snd3dsIsStereo = isStereo;
    if (idealSampleRate > 44100)
        idealSampleRate = 44100;
    snd3dsSampleRate = snd3dsComputeSampleRate(idealSampleRate, loopsPerSecond);
    snd3dsSamplesPerLoop = snd3dsComputeSamplesPerLoop(idealSampleRate, loopsPerSecond);
    snd3dsSpawnMixingThread = spawnMixingThread;
    snd3dsMinLoopBuffer = minLoopBuffer;
    snd3dsMaxLoopBuffer = maxLoopBuffer;
}

bool snd3dsInitialize()
{
    snd3DS.isPlaying = false;
    snd3DS.audioType = 0;

    Result ret = ndspInit();
    if (!R_FAILED(ret))
    {
        snd3DS.audioType = 2;
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspSetMasterVol(1.0f);
    }
    else
    {
        ret = csndInit();
        if (!R_FAILED(ret))
        {
            snd3DS.audioType = 1;
        }
        else
        {
            printf("Unable to initialize 3DS NDSP or CSND service\n");
            return false;
        }
    }

    snd3DS.fullBuffers = (short *)linearAlloc(SAMPLEBUFFER_SIZE * 2 * 2);
    ndspAudioPool = (short *)linearAlloc(NUM_NDSP_BUFFERS * MAX_SAMPLES_PER_BUF * 2 * sizeof(short));
    if (!snd3DS.fullBuffers || !ndspAudioPool)
    {
        printf("Unable to allocate sound buffers\n");
        snd3dsFinalize();
        return false;
    }

    snd3DS.leftBuffer = &snd3DS.fullBuffers[0];
    snd3DS.rightBuffer = &snd3DS.fullBuffers[SAMPLEBUFFER_SIZE];
    memset(snd3DS.fullBuffers, 0, SAMPLEBUFFER_SIZE * 2 * 2);
    memset(ndspAudioPool, 0, NUM_NDSP_BUFFERS * MAX_SAMPLES_PER_BUF * 2 * sizeof(short));

    snd3DS.terminateMixingThread = false;

    if (emulator.isReal3DS)
    {
#ifdef LIBCTRU_1_0_0
        aptOpenSession();
        APT_SetAppCpuTimeLimit(30);
        aptCloseSession();
#else
        APT_SetAppCpuTimeLimit(30);
#endif

        snd3DS.mixingThreadHandle = NULL;
        if (snd3dsSpawnMixingThread)
        {
            ret = svcCreateThread(&snd3DS.mixingThreadHandle, snd3dsMixingThread, 0,
                (u32*)(snd3DS.mixingThreadStack + 0x4000), 0x18, 1);
            if (ret)
            {
                printf("Unable to start Mix thread: %x\n", ret);
                snd3dsFinalize();
                return false;
            }
        }
    }

    return true;
}

void snd3dsFinalize()
{
    snd3DS.terminateMixingThread = true;

    if (snd3DS.mixingThreadHandle)
    {
        svcWaitSynchronization(snd3DS.mixingThreadHandle, 1000 * 1000000);
        svcCloseHandle(snd3DS.mixingThreadHandle);
        snd3DS.mixingThreadHandle = NULL;
    }

    if (snd3DS.audioType == 1)
    {
        snd3dsStopPlaying();
        csndExit();
    }
    else if (snd3DS.audioType == 2)
    {
        snd3dsStopPlaying();
        ndspExit();
    }

    if (snd3DS.fullBuffers)
    {
        linearFree(snd3DS.fullBuffers);
        snd3DS.fullBuffers = NULL;
    }
    if (ndspAudioPool)
    {
        linearFree(ndspAudioPool);
        ndspAudioPool = NULL;
    }
}
