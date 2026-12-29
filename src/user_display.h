// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
class UserDisplay {
public:
    void hide() { digit_ = 0; }
    bool prefix(uint32_t now, uint8_t digit, uint32_t clicks) {
        if (digit != digit_ || clicks != clicks_) {
            entering_ = digit_ == 0;
            digit_ = digit;
            clicks_ = clicks;
            since_ = now;
        }
        const uint32_t elapsed = now - since_;
        if (elapsed < 1000)
            return entering_ && elapsed < 100;
        return (elapsed - 1000) % 1500 < 300;
    }

private:
    uint32_t since_ = 0, clicks_ = 0;
    uint8_t digit_ = 0;
    bool entering_ = false;
};
