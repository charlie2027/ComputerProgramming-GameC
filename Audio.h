/**
 * @file Audio.h
 * @brief 音效模組介面 - 由 SkinAudio 實作
 * @author GameLogic（介面定義）
 *
 * 分工：
 * - SkinAudio：實作音效播放、背景音樂
 */

#ifndef AUDIO_H
#define AUDIO_H

/**
 * @brief 音效類型列舉
 * @author SkinAudio
 */
typedef enum {
    SOUND_CAR_HIT = 0,   /**< 被汽車撞到 */
    SOUND_TRAIN_HIT,     /**< 被火車撞到 */
    SOUND_DROWN,         /**< 掉入水中 */
    SOUND_WIN,           /**< 抵達終點 */
    SOUND_GAMEOVER,      /**< 遊戲結束 */
    SOUND_MOVE           /**< 玩家移動 */
} SoundType;

/**
 * @brief 初始化音效系統
 * @author SkinAudio
 */
void AudioInit(void);

/**
 * @brief 播放音效
 * @param soundType  音效類型（見 SoundType 列舉）
 * @author SkinAudio
 */
void AudioPlay(SoundType soundType);

/**
 * @brief 關閉音效系統
 * @author SkinAudio
 */
void AudioShutdown(void);

#endif /* AUDIO_H */