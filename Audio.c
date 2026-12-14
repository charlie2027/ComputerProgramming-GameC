/**
 * @file Audio.c
 * @brief 音效模組實作 - 程式內產生簡短音效，不需要外部音效檔案
 * @author SkinAudio
 *
 * 分工：
 * - SkinAudio：實作音效播放
 * - 音效波形直接在記憶體中產生（正弦波），再載入為 Sound，可完全離線執行
 * - 完全依照 Audio.h 的介面實作，不更改 SoundType 列舉
 */

#include "Audio.h"
#include "raylib.h"
#include <stdlib.h>     /* malloc */
#include <string.h>     /* memset */
#include <math.h>       /* sinf：產生正弦波 */

/* ==================== 音效資源管理 ==================== */

/* 音效數量（SOUND_CAR_HIT ~ SOUND_MOVE 共六種） */
#define SOUND_COUNT (SOUND_MOVE + 1)

/* 音效快取：每種 SoundType 對應一個 Sound */
static Sound soundCache[SOUND_COUNT];

/* 記錄每種音效是否「成功載入」，避免播放或釋放未成功載入的音效 */
static bool soundLoaded[SOUND_COUNT];

/* 記錄音訊裝置是否初始化成功（無音效裝置時遊戲仍正常執行） */
static bool audioReady = false;

/* ==================== 靜態輔助函式 ==================== */

/**
 * @brief 產生頻率掃描的正弦波 Wave（16-bit PCM、44100 Hz）
 * @param startFreq  起始頻率（Hz）
 * @param endFreq    結束頻率（Hz）
 * @param duration   持續時間（秒）
 * @return 產生好的 Wave；若記憶體配置失敗則 frameCount 為 0
 * @author SkinAudio
 */
static Wave MakeSweepWave(float startFreq, float endFreq, float duration)
{
    Wave wave;
    memset(&wave, 0, sizeof(wave));

    int sampleCount = (int)(44100.0f * duration);
    if (sampleCount <= 0) return wave;

    wave.frameCount = (unsigned int)sampleCount;
    wave.sampleRate = 44100;
    wave.sampleSize = 16;                    /* 16-bit 取樣 */
    wave.channels = 1;                       /* 單聲道（LoadSoundFromWave 必要欄位） */
    wave.data = malloc(sampleCount * sizeof(short));
    if (wave.data == NULL) {                 /* 記憶體配置失敗：回傳空 Wave */
        memset(&wave, 0, sizeof(wave));
        return wave;
    }

    short *samples = (short *)wave.data;
    float phase = 0.0f;
    float fadeSamples = 44100.0f * 0.01f;    /* 10 毫秒淡入淡出，避免爆音 */

    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / sampleCount;
        float freq = startFreq + (endFreq - startFreq) * t;   /* 頻率線性掃描 */
        phase += 2.0f * PI * freq / 44100.0f;

        /* 淡入淡出封包 */
        float envelope = 1.0f;
        if (i < fadeSamples) {
            envelope = (float)i / fadeSamples;
        } else if (i > sampleCount - fadeSamples) {
            envelope = (float)(sampleCount - i) / fadeSamples;
        }

        samples[i] = (short)(sinf(phase) * envelope * 12000.0f);   /* 約 50% 音量 */
    }

    return wave;
}

/**
 * @brief 產生連音 Wave（數個音符接續播放，用於勝利/遊戲結束音效）
 * @param freqs         音符頻率陣列
 * @param noteCount     音符數量
 * @param noteDuration  每個音符的持續時間（秒）
 * @return 產生好的 Wave；若記憶體配置失敗則 frameCount 為 0
 * @author SkinAudio
 */
static Wave MakeArpeggioWave(const float *freqs, int noteCount, float noteDuration)
{
    Wave wave;
    memset(&wave, 0, sizeof(wave));

    int noteSamples = (int)(44100.0f * noteDuration);
    int sampleCount = noteSamples * noteCount;
    if (sampleCount <= 0 || noteCount <= 0) return wave;

    wave.frameCount = (unsigned int)sampleCount;
    wave.sampleRate = 44100;
    wave.sampleSize = 16;
    wave.channels = 1;                       /* 單聲道（LoadSoundFromWave 必要欄位） */
    wave.data = malloc(sampleCount * sizeof(short));
    if (wave.data == NULL) {
        memset(&wave, 0, sizeof(wave));
        return wave;
    }

    short *samples = (short *)wave.data;
    float fadeSamples = noteSamples / 8.0f;  /* 每個音符各自淡入淡出 */

    for (int n = 0; n < noteCount; n++) {
        float phase = 0.0f;
        for (int i = 0; i < noteSamples; i++) {
            phase += 2.0f * PI * freqs[n] / 44100.0f;

            float envelope = 1.0f;
            if (i < fadeSamples) {
                envelope = (float)i / fadeSamples;
            } else if (i > noteSamples - fadeSamples) {
                envelope = (float)(noteSamples - i) / fadeSamples;
            }

            samples[n * noteSamples + i] =
                (short)(sinf(phase) * envelope * 12000.0f);
        }
    }

    return wave;
}

/**
 * @brief 將 Wave 載入為 Sound 並存入快取
 * @param soundType  音效類型（SoundType）
 * @param wave       已產生的 Wave
 * @return 載入成功回傳 true，否則回傳 false
 * @author SkinAudio
 *
 * 使用 IsSoundValid() 檢查載入結果（Sound 結構沒有 id 成員），
 * 只有成功時才把 soundLoaded[] 旗標設為 true。
 */
static bool LoadSoundToCache(SoundType soundType, Wave wave)
{
    soundLoaded[soundType] = false;

    /* Wave 產生失敗（例如記憶體不足）：不載入 */
    if (wave.data == NULL || wave.frameCount == 0) return false;

    soundCache[soundType] = LoadSoundFromWave(wave);
    UnloadWave(wave);    /* 載入後暫時的 Wave 不再需要，立即釋放 */

    /* 檢查 Sound 是否有效，有效才標記為已載入 */
    if (IsSoundValid(soundCache[soundType])) {
        soundLoaded[soundType] = true;
        return true;
    }
    return false;
}

/* ==================== Audio.h 宣告的三個函式 ==================== */

/**
 * @brief 初始化音效系統（初始化音訊裝置並產生所有音效）
 * @author SkinAudio
 *
 * 音效全部在程式中產生，不需要下載音效檔案。
 * 若電腦沒有可用的音效裝置，audioReady 保持 false，
 * 不載入任何音效，遊戲仍可正常執行。
 */
void AudioInit(void)
{
    /* 初始化音訊裝置 */
    InitAudioDevice();
    audioReady = IsAudioDeviceReady();

    /* 沒有可用音效裝置：直接返回，遊戲繼續正常執行 */
    if (!audioReady) return;

    /* 產生並載入五種音效（SOUND_MOVE 不載入，保留相容性但不播放） */
    LoadSoundToCache(SOUND_CAR_HIT,   MakeSweepWave(220.0f, 220.0f, 0.30f));   /* 汽車喇叭 */
    LoadSoundToCache(SOUND_TRAIN_HIT, MakeSweepWave(150.0f, 60.0f, 0.50f));    /* 火車撞擊 */
    LoadSoundToCache(SOUND_DROWN,     MakeSweepWave(500.0f, 80.0f, 0.45f));    /* 溺水落水 */

    float winNotes[] = { 523.0f, 659.0f, 784.0f };    /* C-E-G 上升連音 */
    LoadSoundToCache(SOUND_WIN, MakeArpeggioWave(winNotes, 3, 0.15f));

    float overNotes[] = { 392.0f, 330.0f, 262.0f };   /* G-E-C 下降連音 */
    LoadSoundToCache(SOUND_GAMEOVER, MakeArpeggioWave(overNotes, 3, 0.20f));
}

/**
 * @brief 播放音效
 * @param soundType  音效類型（見 SoundType 列舉）
 * @author SkinAudio
 *
 * 只播放「已成功載入」的音效；
 * SOUND_MOVE 保留相容性但不播放任何聲音。
 */
void AudioPlay(SoundType soundType)
{
    /* 範圍檢查：避免超出 SoundType 列舉範圍 */
    if (soundType < SOUND_CAR_HIT || soundType > SOUND_MOVE) return;

    /* 未成功載入的音效不播放（包含 SOUND_MOVE 與載入失敗的情況） */
    if (!soundLoaded[soundType]) return;

    /* 雙重檢查 Sound 有效性，確保不播放無效資源 */
    if (!IsSoundValid(soundCache[soundType])) return;

    PlaySound(soundCache[soundType]);
}

/**
 * @brief 關閉音效系統（釋放音效資源並關閉音訊裝置）
 * @author SkinAudio
 *
 * 只釋放成功載入的音效，避免釋放未載入的資源；
 * 音訊裝置只在初始化成功時才關閉。
 */
void AudioShutdown(void)
{
    /* 釋放所有成功載入的音效 */
    for (int i = 0; i < SOUND_COUNT; i++) {
        if (soundLoaded[i]) {
            UnloadSound(soundCache[i]);
            soundLoaded[i] = false;
        }
    }

    /* 關閉音訊裝置（僅在初始化成功時） */
    if (audioReady) {
        CloseAudioDevice();
        audioReady = false;
    }
}