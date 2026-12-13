#pragma once
#include <Arduino.h>

namespace ota_manager
{
    enum class OtaState : uint8_t
    {
        IDLE,        // No update running
        IN_PROGRESS, // Firmware is being received
        SUCCESS,     // Update finished, the board is about to reboot
        FAILED,      // Update aborted with an error
    };

    void initialize();
    void handle();

    OtaState get_ota_state();   // Current state (safe to call from any task)
    uint8_t get_ota_progress(); // 0-100, meaningful while IN_PROGRESS
    const bool get_ota_flag();  // true while an update is running (kept for compatibility)
}