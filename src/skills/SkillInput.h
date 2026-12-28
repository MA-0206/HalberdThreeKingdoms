#ifndef SKILLINPUT_H
#define SKILLINPUT_H

#include <vector>

struct SkillKeyInput {
    std::vector<bool> slotPressed;
};

struct SkillSlotState {
    bool isPressed = false;
    bool wasPressed = false;
    bool isBuffered = false;
};

#endif // SKILLINPUT_H
