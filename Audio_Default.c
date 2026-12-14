/**
 * @file Audio_Default.c
 * @brief 預設音效實作 - 簡易測試用，整合時由 SkinAudio 替換
 * @author GameLogic（預設實作）
 *
 * 注意：此檔案僅供 GameLogic 分支獨立測試使用。
 * 整合時請刪除本檔案，改用 SkinAudio 分支的 Audio.c。
 */

#include "Audio.h"
#include <stdio.h>

/**
 * @brief 初始化音效系統
 * @author GameLogic（預設實作）
 */
void AudioInit(void)
{
    /* 預設實作：不初始化任何音效 */
}

/**
 * @brief 播放音效
 * @param soundType  音效類型（見 SoundType 列舉）
 * @author GameLogic（預設實作）
 */
void AudioPlay(SoundType soundType)
{
    /* 預設實作：僅在主控台輸出提示 */
    switch (soundType) {
        case SOUND_CAR_HIT:
            printf("[音效] 被汽車撞到！\n");
            break;
        case SOUND_TRAIN_HIT:
            printf("[音效] 被火車撞到！\n");
            break;
        case SOUND_DROWN:
            printf("[音效] 掉入水中！\n");
            break;
        case SOUND_WIN:
            printf("[音效] 抵達終點！\n");
            break;
        case SOUND_GAMEOVER:
            printf("[音效] 遊戲結束！\n");
            break;
        case SOUND_MOVE:
            /* 移動音效通常不輸出 */
            break;
    }
}

/**
 * @brief 關閉音效系統
 * @author GameLogic（預設實作）
 */
void AudioShutdown(void)
{
    /* 預設實作：不處理 */
}