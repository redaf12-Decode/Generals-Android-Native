#include "AndroidInput.h"

#include <deque>
#include <mutex>

namespace {

std::mutex gTouchMutex;
std::deque<AndroidTouchEvent> gTouchEvents;

}  // namespace

extern "C" void AndroidInputPushTouch(int action, float x, float y, int pointerId, uint32_t time) {
    std::lock_guard<std::mutex> lock(gTouchMutex);
    if (gTouchEvents.size() < 256) {
        gTouchEvents.push_back({action, x, y, pointerId, time});
    }
}

extern "C" bool AndroidInputPopTouch(AndroidTouchEvent* event) {
    std::lock_guard<std::mutex> lock(gTouchMutex);
    if (gTouchEvents.empty()) {
        return false;
    }
    *event = gTouchEvents.front();
    gTouchEvents.pop_front();
    return true;
}
