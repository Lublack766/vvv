/* Capa de plataforma para PS3 (PSL1GHT): video RSX, mandos, audio y salida al XMB. */
#include "common.h"
#include <malloc.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <audio/audio.h>
#include <sys/thread.h>
#include <sys/systime.h>

#define CB_SIZE   (1024 * 1024)
#define HOST_SIZE (32 * 1024 * 1024)

extern int appMain();

static gcmContextData* ctx = NULL;
static videoResolution vres;
static u32* gbuf[2];
static u32 goff[2];
static int curbuf = 0;
static volatile bool running = true;
static u32* lineBuf = NULL;
static int* xmap = NULL;
static void (*mixFn)(float*, int) = NULL;
static u32 audioPort = 0;
static sys_ppu_thread_t audioTid;
static bool audioOk = false;

static void sysCb(u64 status, u64 param, void* usrdata) {
    (void)param; (void)usrdata;
    if (status == SYSUTIL_EXIT_GAME) running = false;
}

static void waitFlip() {
    while (gcmGetFlipStatus() != 0) usleep(200);
    gcmResetFlipStatus();
}
static void doFlip(int id) {
    if (gcmSetFlip(ctx, id) == 0) { rsxFlushBuffer(ctx); gcmSetWaitFlip(ctx); }
}

bool plat_init() {
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sysCb, NULL);
    void* host = memalign(1024 * 1024, HOST_SIZE);
    gcmInitBody(&ctx, CB_SIZE, HOST_SIZE, host);
    videoState state;
    if (videoGetState(0, 0, &state) != 0) return false;
    videoGetResolution(state.displayMode.resolution, &vres);
    videoConfiguration vc;
    memset(&vc, 0, sizeof(vc));
    vc.resolution = state.displayMode.resolution;
    vc.format = VIDEO_BUFFER_FORMAT_XRGB;
    vc.pitch = vres.width * sizeof(u32);
    vc.aspect = state.displayMode.aspect;
    videoConfigure(0, &vc, NULL, 0);
    videoGetState(0, 0, &state);
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (int i = 0; i < 2; i++) {
        gbuf[i] = (u32*)rsxMemalign(64, vres.width * vres.height * 4);
        rsxAddressToOffset(gbuf[i], &goff[i]);
        gcmSetDisplayBuffer(i, goff[i], vres.width * 4, vres.width, vres.height);
        memset(gbuf[i], 0, vres.width * vres.height * 4);
    }
    gcmResetFlipStatus();
    doFlip(1);
    lineBuf = (u32*)memalign(128, vres.width * 4);
    xmap = (int*)malloc(vres.width * sizeof(int));
    for (u32 x = 0; x < vres.width; x++) xmap[x] = (int)((u64)x * SW / vres.width);
    ioPadInit(7);
    return true;
}

void plat_present(const u32* src) {
    waitFlip();
    u32* dst = gbuf[curbuf];
    int lastSy = -1;
    for (u32 y = 0; y < vres.height; y++) {
        int sy = (int)((u64)y * SH / vres.height);
        if (sy != lastSy) {
            const u32* row = src + sy * SW;
            for (u32 x = 0; x < vres.width; x++) lineBuf[x] = row[xmap[x]];
            lastSy = sy;
        }
        memcpy(dst + y * vres.width, lineBuf, vres.width * 4);
    }
    doFlip(curbuf);
    curbuf ^= 1;
}

void plat_poll(Pad* pads) {
    sysUtilCheckCallback();
    padInfo info;
    ioPadGetInfo(&info);
    for (int i = 0; i < 4; i++) {
        memset(&pads[i], 0, sizeof(Pad));
        if (!info.status[i]) continue;
        padData d;
        ioPadGetData(i, &d);
        Pad& p = pads[i];
        p.on = true;
        p.b[B_UP] = d.BTN_UP; p.b[B_DOWN] = d.BTN_DOWN; p.b[B_LEFT] = d.BTN_LEFT; p.b[B_RIGHT] = d.BTN_RIGHT;
        p.b[B_X] = d.BTN_CROSS; p.b[B_O] = d.BTN_CIRCLE; p.b[B_SQ] = d.BTN_SQUARE; p.b[B_TR] = d.BTN_TRIANGLE;
        p.b[B_L1] = d.BTN_L1; p.b[B_R1] = d.BTN_R1; p.b[B_L2] = d.BTN_L2; p.b[B_R2] = d.BTN_R2;
        p.b[B_START] = d.BTN_START; p.b[B_SELECT] = d.BTN_SELECT; p.b[B_L3] = d.BTN_L3; p.b[B_R3] = d.BTN_R3;
        float lx = (d.ANA_L_H - 128) / 128.0f, ly = (d.ANA_L_V - 128) / 128.0f;
        float rx = (d.ANA_R_H - 128) / 128.0f, ry = (d.ANA_R_V - 128) / 128.0f;
        p.lx = fabsf(lx) < 0.15f ? 0 : lx; p.ly = fabsf(ly) < 0.15f ? 0 : ly;
        p.rx = fabsf(rx) < 0.15f ? 0 : rx; p.ry = fabsf(ry) < 0.15f ? 0 : ry;
    }
}

bool plat_running() { return running; }
double plat_time() { return (double)sysGetSystemTime() / 1000000.0; }
const char* plat_dir() { return "/dev_hdd0/game/WBRL00001/USRDIR/"; }
void plat_mkdir(const char* path) { mkdir(path, 0777); }

static void audioThread(void* arg) {
    (void)arg;
    audioPortConfig cfg;
    audioGetPortConfig(audioPort, &cfg);
    const int FR = AUDIO_BLOCK_SAMPLES;
    u32 nb = (u32)cfg.numBlocks;
    u32 wr = 0;
    while (running) {
        u32 rd = (u32) * (volatile u64*)(u64)cfg.readIndex;
        u32 ahead = (wr + nb - rd) % nb;
        while (ahead < nb - 2) {
            float* buf = (float*)((u64)cfg.audioDataStart + (u64)wr * FR * 2 * sizeof(float));
            if (mixFn) mixFn(buf, FR); else memset(buf, 0, FR * 2 * sizeof(float));
            wr = (wr + 1) % nb; ahead++;
        }
        usleep(1500);
    }
    sysThreadExit(0);
}

void plat_audio_start(void (*mix)(float*, int)) {
    mixFn = mix;
    if (audioInit() != 0) return;
    audioPortParam params;
    params.numChannels = AUDIO_PORT_2CH;
    params.numBlocks = AUDIO_BLOCK_8;
    params.attrib = 0;
    params.level = 1.0f;
    if (audioPortOpen(&params, &audioPort) != 0) return;
    audioPortStart(audioPort);
    audioOk = true;
    sysThreadCreate(&audioTid, audioThread, NULL, 1500, 0x10000, THREAD_JOINABLE, (char*)"audio");
}

void plat_shutdown() {
    running = false;
    if (audioOk) { u64 ret; sysThreadJoin(audioTid, &ret); audioPortStop(audioPort); audioPortClose(audioPort); audioQuit(); }
    gcmSetWaitFlip(ctx);
    ioPadEnd();
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    return appMain();
}
