#include "page_manager.h"
#include "pages/i_page.h"
#include "sensor_manager.h"
#include "ota_manager.h"
#include "pages/landing_page.h"
#include "pages/menu_page.h"
#include "pages/live_monitoring_page.h"
#include "pages/template_page.h"
#include "pages/configuration_mode_page.h"
#include "pages/network_configuration_page.h"
#include "pages/setting_page.h"
#include "pages/network_status_page.h"
#include "pages/ota_page.h"

namespace
{
    Adafruit_SSD1306 *display_ptr = nullptr;
    pages::IPage *current_page = nullptr;
    pages::PageId current_id = pages::PageId::LANDING;  // page on screen right now
    pages::PageId previous_id = pages::PageId::LANDING; // page that was on screen before it
    long last_encoder_position = 0;

    pages::IPage *page_for(pages::PageId id)
    {
        switch (id)
        {
        case pages::PageId::LANDING:
            return &pages::landing_page;

        case pages::PageId::MENU:
            return &pages::menu_page;

        case pages::PageId::LIVE_MONITORING:
            return &pages::live_monitoring_page;

        case pages::PageId::TEMPLATE:
            return &pages::template_page;

        case pages::PageId::NETWORK_CONFIGURATION:
            return &pages::network_configuration_page;

        case pages::PageId::CONFIGURATION_MODE:
            return &pages::configuration_mode_page;

        case pages::PageId::SETTING:
            return &pages::setting_page;

        case pages::PageId::NETWORK_STATUS:
            return &pages::network_status_page;

        case pages::PageId::OTA:
            return &pages::ota_page;
        }
        return &pages::landing_page;
    }

    // Some pages only make sense when entered from their parent (Configuration Mode needs
    // the access point started by Network Configuration, which its onExit() already stopped).
    pages::PageId restorable(pages::PageId id)
    {
        if (id == pages::PageId::CONFIGURATION_MODE)
            return pages::PageId::NETWORK_CONFIGURATION;
        return id;
    }
}

namespace page_manager
{
    void initialize(Adafruit_SSD1306 &display)
    {
        display_ptr = &display;

        navigateTo(pages::PageId::LANDING);
    }

    void update()
    {
        if (current_page == nullptr || display_ptr == nullptr)
        {
            return;
        }

        // An OTA update takes over the screen from whichever page is open.
        if (current_id != pages::PageId::OTA &&
            ota_manager::get_ota_state() == ota_manager::OtaState::IN_PROGRESS)
        {
            navigateTo(pages::PageId::OTA);
            return;
        }

        const long position = sensor_manager::getEncoderPosition();
        const long delta = position - last_encoder_position;
        last_encoder_position = position;

        const bool button_pressed = sensor_manager::wasEncoderButtonPressed();

        current_page->update(*display_ptr, delta, button_pressed);
    }

    void navigateTo(pages::PageId id)
    {
        if (current_page != nullptr)
        {
            current_page->onExit();
            previous_id = current_id; // remember where we came from
        }

        sensor_manager::setEncoderPosition(0);
        last_encoder_position = 0;

        current_id = id;
        current_page = page_for(id);
        current_page->onEnter(*display_ptr);
    }

    void navigateBack()
    {
        navigateTo(restorable(previous_id));
    }
}