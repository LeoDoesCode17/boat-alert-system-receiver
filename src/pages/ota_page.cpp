#include "ota_page.h"
#include "ui_widgets.h"
#include "managers/page_manager.h"
#include "managers/ota_manager.h"
#include <stdio.h>

namespace pages
{
    OtaPage ota_page;

    namespace
    {
        using ota_manager::OtaState;

        // How long the FAILED screen stays up before returning to the previous page.
        constexpr unsigned long FAILED_SCREEN_MS = 2000;

        // Layout (128x64): header y=0..9
        constexpr int16_t PERCENT_Y = 16; // text size 2 (16px tall)
        constexpr int16_t BAR_X = 4;
        constexpr int16_t BAR_Y = 38;
        constexpr int16_t BAR_W = 120;
        constexpr int16_t BAR_H = 10;
        constexpr int16_t FOOTER_Y = 54;

        // Big percentage + progress bar (shared by the in-progress and success screens)
        void drawProgressBody(Adafruit_SSD1306 &display, uint8_t percent)
        {
            if (percent > 100)
                percent = 100;

            char text[8];
            snprintf(text, sizeof(text), "%u%%", percent);

            display.setTextSize(2);
            widgets::drawCentered(display, text, 0, display.width(), PERCENT_Y);

            display.drawRect(BAR_X, BAR_Y, BAR_W, BAR_H, SSD1306_WHITE);
            const int16_t fill = static_cast<int16_t>((BAR_W - 4) * percent / 100);
            if (fill > 0)
            {
                display.fillRect(BAR_X + 2, BAR_Y + 2, fill, BAR_H - 4, SSD1306_WHITE);
            }
        }
    } // namespace

    void OtaPage::onEnter(Adafruit_SSD1306 &display)
    {
        _failedAtMs = 0;
        draw(display, static_cast<uint8_t>(ota_manager::get_ota_state()), ota_manager::get_ota_progress());
    }

    void OtaPage::onExit()
    {
        return;
    }

    void OtaPage::update(Adafruit_SSD1306 &display, long encoder_delta, bool button_pressed)
    {
        // Input is ignored on purpose: an update in progress can't be cancelled from here.
        // The OTA callbacks run in another task, so just follow the state they publish.
        const OtaState state = ota_manager::get_ota_state();
        const uint8_t progress = ota_manager::get_ota_progress();
        const uint8_t stateValue = static_cast<uint8_t>(state);

        switch (state)
        {
        case OtaState::IN_PROGRESS:
            if (stateValue != _shownState || progress != _shownProgress)
            {
                draw(display, stateValue, progress); // redraw only when the percentage changes
            }
            break;

        case OtaState::SUCCESS:
            if (stateValue != _shownState)
            {
                draw(display, stateValue, 100);
            }
            break; // the board reboots by itself

        case OtaState::FAILED:
            if (stateValue != _shownState)
            {
                _failedAtMs = millis();
                draw(display, stateValue, progress);
            }
            else if (millis() - _failedAtMs >= FAILED_SCREEN_MS)
            {
                page_manager::navigateBack(); // back to the page open before the update started
            }
            break;

        case OtaState::IDLE: // nothing is running (any more): don't stay on this page
            page_manager::navigateBack();
            break;
        }
    }

    void OtaPage::draw(Adafruit_SSD1306 &display, uint8_t state, uint8_t progress)
    {
        _shownState = state;
        _shownProgress = progress;

        display.clearDisplay();
        widgets::drawHeader(display, "FIRMWARE UPDATE");
        display.setTextColor(SSD1306_WHITE);

        switch (static_cast<OtaState>(state))
        {
        case OtaState::FAILED:
            display.setTextSize(2);
            widgets::drawCentered(display, "FAILED", 0, display.width(), 20);
            display.setTextSize(1);
            widgets::drawCentered(display, "Going back...", 0, display.width(), 46);
            break;

        case OtaState::SUCCESS:
            drawProgressBody(display, 100);
            display.setTextSize(1);
            widgets::drawCentered(display, "Update complete!", 0, display.width(), FOOTER_Y);
            break;

        default: // IN_PROGRESS (and IDLE, which never stays on screen)
            drawProgressBody(display, progress);
            display.setTextSize(1);
            widgets::drawCentered(display, "Do not power off", 0, display.width(), FOOTER_Y);
            break;
        }

        display.display();
    }
}