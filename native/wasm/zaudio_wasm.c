#include <stdint.h>
#include <stddef.h>
#include <string.h>

void zaudio_overlap_add_stereo(int64_t accPtr, int64_t weightPtr, int64_t srcPtr, int64_t startFrame, int64_t copyFrames, int64_t segLen, int64_t overlap, int64_t isFirst, int64_t isLast, int64_t accumWeight) {
    if (!accPtr || !weightPtr || !srcPtr || copyFrames <= 0) return;
    float *acc = (float *)(uintptr_t)accPtr;
    float *wt = (float *)(uintptr_t)weightPtr;
    const float *src = (const float *)(uintptr_t)srcPtr;
    float invOv = overlap > 0 ? 1.0f / (float)overlap : 1.0f;
    for (int64_t i = 0; i < copyFrames; ++i) {
        float w = 1.0f;
        if (!isFirst && i < overlap) w = (float)i * invOv;
        else if (!isLast && i >= segLen - overlap) w = (float)(segLen - 1 - i) * invOv;
        int64_t df = startFrame + i;
        if (accumWeight) wt[df] += w;
        acc[df * 2] += src[i * 2] * w;
        acc[df * 2 + 1] += src[i * 2 + 1] * w;
    }
}

void zaudio_normalize_stereo(int64_t accPtr, int64_t weightPtr, int64_t totalFrames) {
    if (!accPtr || !weightPtr || totalFrames <= 0) return;
    float *acc = (float *)(uintptr_t)accPtr;
    const float *wt = (const float *)(uintptr_t)weightPtr;
    for (int64_t i = 0; i < totalFrames; ++i) {
        float ws = wt[i];
        if (ws > 0.0001f && ws != 1.0f) {
            float inv = 1.0f / ws;
            acc[i * 2] *= inv;
            acc[i * 2 + 1] *= inv;
        }
    }
}

void zaudio_deinterleave_stereo(int64_t dstPtr, int64_t srcPtr, int64_t startFrame, int64_t copyFrames, int64_t segLen) {
    if (!dstPtr || !srcPtr || copyFrames <= 0 || segLen <= 0) return;
    float *dst = (float *)(uintptr_t)dstPtr;
    const float *src = (const float *)(uintptr_t)srcPtr + startFrame * 2;
    for (int64_t i = 0; i < copyFrames; ++i) {
        dst[i] = src[i * 2];
        dst[segLen + i] = src[i * 2 + 1];
    }
}

void zaudio_copy_f32_inplace(int64_t dstPtr, int64_t srcPtr, int64_t count) {
    if (!dstPtr || !srcPtr || count <= 0) return;
    float *dst = (float *)(uintptr_t)dstPtr;
    const float *src = (const float *)(uintptr_t)srcPtr;
    if (count > 1) {
        memcpy(dst + 1, src + 1, (size_t)(count - 1) * sizeof(float));
    }
    /* Release fence ensures payload writes are visible before sequence/header slot 0 is published. */
    __atomic_thread_fence(__ATOMIC_RELEASE);
    dst[0] = src[0];
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

void zaudio_pick_and_decode(const char *accept) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.pickAndDecode(UTF8ToString($0)); }, accept);
}
int64_t zaudio_poll_decoded_frames(void) {
    return (int64_t)EM_ASM_INT({ return window.__zaudio ? window.__zaudio.pendingFrames : 0; });
}
void zaudio_copy_decoded_pcm(int64_t dstPtr, int64_t numFloats) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.copyDecodedPcm($0, $1); }, (int)dstPtr, (int)numFloats);
}
void zaudio_mixer_load_track(int64_t idx, int64_t ptr, int64_t frames, int64_t sr) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.loadTrack($0, $1, $2, $3); }, (int)idx, (int)ptr, (int)frames, (int)sr);
}
void zaudio_mixer_set_playing(int64_t playing) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.setPlaying($0 !== 0); }, (int)playing);
}
void zaudio_mixer_seek(double sec) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.seek($0); }, sec);
}
void zaudio_mixer_set_track(int64_t idx, int64_t muted, int64_t solo, int64_t volPct) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.setTrack($0, $1 !== 0, $2 !== 0, $3); }, (int)idx, (int)muted, (int)solo, (int)volPct);
}
void zaudio_mixer_set_master_volume(int64_t volPct) {
    EM_ASM({ if (window.__zaudio) window.__zaudio.setMasterVolume($0); }, (int)volPct);
}
double zaudio_mixer_current_time(void) {
    return EM_ASM_DOUBLE({ return window.__zaudio ? window.__zaudio.currentTime() : 0; });
}
int64_t zaudio_mixer_is_playing(void) {
    return (int64_t)EM_ASM_INT({ return (window.__zaudio && window.__zaudio.isPlaying()) ? 1 : 0; });
}
int64_t zaudio_mixer_get_master_volume(void) {
    return (int64_t)EM_ASM_INT({ return window.__zaudio ? window.__zaudio.getMasterVolume() : 100; });
}
int64_t zaudio_mixer_get_track_volume(int64_t idx) {
    return (int64_t)EM_ASM_INT({ return window.__zaudio ? window.__zaudio.getTrackVolume($0) : 100; }, (int)idx);
}
int64_t zaudio_mixer_get_track_muted(int64_t idx) {
    return (int64_t)EM_ASM_INT({ return window.__zaudio ? window.__zaudio.getTrackMuted($0) : 0; }, (int)idx);
}
int64_t zaudio_mixer_get_track_solo(int64_t idx) {
    return (int64_t)EM_ASM_INT({ return window.__zaudio ? window.__zaudio.getTrackSolo($0) : 0; }, (int)idx);
}
#else
void zaudio_pick_and_decode(const char *a) { (void)a; }
int64_t zaudio_poll_decoded_frames(void) { return 0; }
void zaudio_copy_decoded_pcm(int64_t a, int64_t b) { (void)a; (void)b; }
void zaudio_mixer_load_track(int64_t a, int64_t b, int64_t c, int64_t d) { (void)a; (void)b; (void)c; (void)d; }
void zaudio_mixer_set_playing(int64_t a) { (void)a; }
void zaudio_mixer_seek(double a) { (void)a; }
void zaudio_mixer_set_track(int64_t a, int64_t b, int64_t c, int64_t d) { (void)a; (void)b; (void)c; (void)d; }
void zaudio_mixer_set_master_volume(int64_t a) { (void)a; }
double zaudio_mixer_current_time(void) { return 0.0; }
int64_t zaudio_mixer_is_playing(void) { return 0; }
int64_t zaudio_mixer_get_master_volume(void) { return 100; }
int64_t zaudio_mixer_get_track_volume(int64_t idx) { (void)idx; return 100; }
int64_t zaudio_mixer_get_track_muted(int64_t idx) { (void)idx; return 0; }
int64_t zaudio_mixer_get_track_solo(int64_t idx) { (void)idx; return 0; }
#endif
