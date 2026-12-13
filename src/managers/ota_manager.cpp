#include "ota_manager.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include "core/secret.h"

namespace
{
    // volatile: written by the OTA task (callbacks below), read by the main/UI task
    volatile ota_manager::OtaState ota_state = ota_manager::OtaState::IDLE;
    volatile uint8_t ota_progress = 0;

    void onStartAction()
    {
        String type = (ArduinoOTA.getCommand() == U_FLASH) ? "firmware" : "filesystem";
        Serial.println("OTA start: " + type);

        ota_progress = 0;
        ota_state = ota_manager::OtaState::IN_PROGRESS; // The UI sees this and shows the OTA page
        // IMPORTANT!!! : reset all system to default
    }

    void onProgressAction(const unsigned int progress, const unsigned int total)
    {
        static uint8_t lastPercent = 255;
        const uint8_t percent = progress * 100 / total;

        ota_progress = percent; // Updated on every callback so the bar moves smoothly

        if (percent != lastPercent) // Serial output stays throttled to one line per percent
        {
            lastPercent = percent;
            Serial.printf("OTA progress: %u%%\n", percent);
        }
    }

    void onEndAction()
    {
        Serial.println("\nOTA finished, rebooting...");
        ota_progress = 100;
        ota_state = ota_manager::OtaState::SUCCESS;

        // ArduinoOTA reboots right after this callback. Wait briefly so the main task
        // has time to draw the "Update complete!" screen first.
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    void onErrorAction(const ota_error_t error)
    {
        Serial.printf("OTA error[%u]: ", error);
        if (error == OTA_AUTH_ERROR)
            Serial.println("Auth failed");
        else if (error == OTA_BEGIN_ERROR)
            Serial.println("Begin failed");
        else if (error == OTA_CONNECT_ERROR)
            Serial.println("Connect failed");
        else if (error == OTA_RECEIVE_ERROR)
            Serial.println("Receive failed");
        else if (error == OTA_END_ERROR)
            Serial.println("End failed");

        ota_state = ota_manager::OtaState::FAILED; // The UI sees this and returns to the previous page
    }
}

namespace ota_manager
{
    void initialize()
    {
        ArduinoOTA.setPassword(secret::OTA_PASSWORD);

        ArduinoOTA.onStart([]()
                           { onStartAction(); });

        ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                              { onProgressAction(progress, total); });

        ArduinoOTA.onEnd([]()
                         { onEndAction(); });

        ArduinoOTA.onError([](ota_error_t error)
                           { onErrorAction(error); });

        ArduinoOTA.begin();
        Serial.println("OTA ready");
    }

    void handle()
    {
        ArduinoOTA.handle(); // polling to the network on port 3232 (UDP packet event)
    }

    OtaState get_ota_state()
    {
        return ota_state;
    }

    uint8_t get_ota_progress()
    {
        return ota_progress;
    }

    const bool get_ota_flag()
    {
        return ota_state == OtaState::IN_PROGRESS; // Same meaning as the old is_ota_mode
    }
}