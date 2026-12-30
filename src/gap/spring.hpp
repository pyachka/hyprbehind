#pragma once
#include <algorithm>
#include <cmath>

namespace HyprBehind {

    struct Spring {
        float at = 0, goal = 0, speed = 0;
        void  step(float dt, float stiff, float damp) {
            for (float left = dt; left > 0; left -= .004f) {
                float d = std::min(left, .004f);
                speed += ((goal - at) * stiff - speed * damp) * d;
                at += speed * d;
            }
        }
        bool still() const {
            return std::abs(goal - at) < .0006f && std::abs(speed) < .004f;
        }
    };
}
