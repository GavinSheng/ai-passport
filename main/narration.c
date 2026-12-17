#include "narration.h"
#include "tangshi_data.h"
#include "bsp_audio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "opus.h"
#include <stdatomic.h>

extern const uint8_t poems_start[] asm("_binary_poems_bin_start");
extern const uint8_t poems_end[] asm("_binary_poems_bin_end");
typedef struct { narration_action_t action; size_t index; } command_t;
static QueueHandle_t commands;
static _Atomic narration_status_t status;

static bool start_clip(size_t index, narration_clip_t *clip, OpusDecoder **decoder) {
    if (!narration_clip(poems_start, poems_end - poems_start, g_tangshi_poem_count, index, clip))
        return false;
    if (!*decoder) *decoder = opus_decoder_create(16000, 1, NULL);
    if (!*decoder || opus_decoder_ctl(*decoder, OPUS_RESET_STATE) != OPUS_OK ||
        bsp_audio_init() != ESP_OK || bsp_audio_wake() != ESP_OK ||
        bsp_audio_set_format(16000, 16, 1) != ESP_OK) return false;
    bsp_audio_set_volume(65);
    return true;
}

// Application lifetime. Only this task touches the decoder and audio hardware.
static void play_task(void *arg) {
    OpusDecoder *decoder = NULL;
    narration_clip_t clip = {0};
    command_t cmd;
    int16_t pcm[640];
    for (;;) {
        narration_status_t current = status;
        if (xQueueReceive(commands, &cmd, current == READING ? 0 : portMAX_DELAY)) {
            narration_status_t next = narration_transition(current, cmd.action);
            if (next == READING && (current != PAUSED || cmd.action == RESTART) &&
                !start_clip(cmd.index, &clip, &decoder)) {
                ESP_LOGE("voice", "Cannot start poem %u", (unsigned)cmd.index);
                next = AUDIO_ERROR;
            }
            status = next;
        } else if (current == READING) {
            int n = opus_decode(decoder, clip.next, clip.packet, pcm, 640, 0);
            if (n != 640 || bsp_audio_write(pcm, sizeof(pcm)) != ESP_OK) {
                ESP_LOGE("voice", "Playback failed (samples=%d)", n);
                status = AUDIO_ERROR;
            } else {
                clip.next += clip.packet;
                if (clip.next == clip.end) status = SILENT;
            }
        }
        if (status == SILENT || status == AUDIO_ERROR) {
            // Drain the six 240-sample DMA buffers before suspending the codec.
            vTaskDelay(pdMS_TO_TICKS(100));
            if (bsp_audio_sleep() != ESP_OK) status = AUDIO_ERROR;
            if (decoder) opus_decoder_destroy(decoder);
            decoder = NULL;
            ESP_LOGI("voice", "Stack reserve %u", (unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
    }
}

void narration_init(void) {
    commands = xQueueCreate(6, sizeof(command_t));
    if (!commands || xTaskCreate(play_task, "poem_audio", 32768, NULL, 6, NULL) != pdPASS) {
        if (commands) vQueueDelete(commands);
        commands = NULL;
        status = AUDIO_ERROR;
    }
}

void narration_request(narration_action_t action, size_t index) {
    if (!commands) return;
    command_t cmd = {action, index};
    if (action == STOP) xQueueReset(commands);
    (void)xQueueSend(commands, &cmd, 0);
}

narration_status_t narration_status(void) { return status; }
