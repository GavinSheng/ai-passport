#include "narration.h"

static uint32_t read32(const uint8_t *p) {
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Little-endian packet size, poem count, count+1 byte offsets, then 40 ms CBR frames.
bool narration_clip(const uint8_t *data, size_t size, size_t count, size_t index,
                    narration_clip_t *clip) {
    if (index >= count || size < 12 || count > (size - 12) / 4 || read32(data + 4) != count)
        return false;
    size_t header = 12 + 4 * count;
    size_t packet = read32(data);
    size_t start = read32(data + 8 + 4 * index);
    size_t end = read32(data + 12 + 4 * index);
    if (packet < 30 || packet > 60 || start >= end || end > size - header ||
        start % packet || end % packet)
        return false;
    *clip = (narration_clip_t){data + header + start, data + header + end, packet};
    return true;
}

narration_status_t narration_transition(narration_status_t status, narration_action_t action) {
    if (action == STOP) return SILENT;
    if (action == TOGGLE && status == READING) return PAUSED;
    return READING;
}
