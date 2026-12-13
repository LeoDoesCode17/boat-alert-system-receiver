#pragma once
#include "i_page.h"

namespace pages
{
    // Shown automatically by the PageManager while an OTA update is running.
    // It is driven entirely by ota_manager's state, so there is nothing to press:
    //   IN_PROGRESS -> percentage + progress bar
    //   SUCCESS     -> "Update complete!" (the board reboots right after)
    //   FAILED      -> "FAILED" for a moment, then back to the page that was open before
    class OtaPage : public IPage
    {
    public:
        void onEnter(Adafruit_SSD1306 &display) override;
        void onExit() override;
        void update(Adafruit_SSD1306 &display, long encoder_delta, bool button_pressed) override;

    private:
        void draw(Adafruit_SSD1306 &display, uint8_t state, uint8_t progress);

        // What is on screen right now, so we only redraw when something changes.
        uint8_t _shownState = 0xFF;
        uint8_t _shownProgress = 0xFF;
        unsigned long _failedAtMs = 0; // when the FAILED screen appeared
    };

    extern OtaPage ota_page;
}