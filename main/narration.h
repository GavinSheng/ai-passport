#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { SILENT, READING, PAUSED, AUDIO_ERROR } narration_status_t;
typedef enum { TOGGLE, RESTART, STOP } narration_action_t;
typedef struct {
    const uint8_t *next;
    const uint8_t *end;
    size_t packet;
} narration_clip_t;

bool narration_clip(const uint8_t *data, size_t size, size_t count, size_t index,
                    narration_clip_t *clip);
narration_status_t narration_transition(narration_status_t status, narration_action_t action);

void narration_init(void);
void narration_request(narration_action_t action, size_t index);
narration_status_t narration_status(void);
