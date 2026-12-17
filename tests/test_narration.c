#include "narration.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    uint8_t pack[140] = {40,0,0,0, 2,0,0,0, 0,0,0,0, 40,0,0,0, 120};
    narration_clip_t clip;
    assert(narration_clip(pack, sizeof pack, 2, 0, &clip));
    assert(clip.next == pack + 20 && clip.end == pack + 60 && clip.packet == 40);
    assert(narration_clip(pack, sizeof pack, 2, 1, &clip));
    assert(clip.next == pack + 60 && clip.end == pack + 140);
    assert(!narration_clip(pack, 139, 2, 1, &clip));
    assert(!narration_clip(pack, 8, 2, 0, &clip));
    assert(!narration_clip(pack, sizeof pack, 2, 2, &clip));
    assert(!narration_clip(pack, sizeof pack, 1, 0, &clip));
    pack[12] = 39;
    assert(!narration_clip(pack, sizeof pack, 2, 1, &clip));
    pack[12] = 120;
    assert(!narration_clip(pack, sizeof pack, 2, 1, &clip));
    pack[0] = 0;
    assert(!narration_clip(pack, sizeof pack, 2, 0, &clip));
    assert(narration_transition(SILENT, TOGGLE) == READING);
    assert(narration_transition(READING, TOGGLE) == PAUSED);
    assert(narration_transition(PAUSED, TOGGLE) == READING);
    assert(narration_transition(AUDIO_ERROR, TOGGLE) == READING);
    for (int state = SILENT; state <= AUDIO_ERROR; state++) {
        assert(narration_transition(state, STOP) == SILENT);
        assert(narration_transition(state, RESTART) == READING);
    }
    puts("Narration tests: PASS");
}
