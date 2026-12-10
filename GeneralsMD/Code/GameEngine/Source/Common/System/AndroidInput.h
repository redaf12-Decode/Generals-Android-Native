#pragma once

#include <cstdint>

struct AndroidTouchEvent {
    int action;
    float x;
    float y;
    int pointerId;
    uint32_t time;
};

extern "C" void AndroidInputPushTouch(int action, float x, float y, int pointerId, uint32_t time);
extern "C" bool AndroidInputPopTouch(AndroidTouchEvent* event);
