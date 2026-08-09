// screen_printing_serial.hpp
#pragma once
#include "ScreenPrintingModel.hpp"
#include "gui.hpp"
#include "window_header.hpp"
#include "status_footer.hpp"
#include "window_text.hpp"
#include "print_time_module.hpp"
#include "m117/window_m117_text.hpp"
#include "window_print_progress.hpp"
#include <common/m117_message.hpp>
#include <array>
#include <cstdint>
#include <ctime>

class screen_printing_serial_data_t : public ScreenPrintingModel {
    static constexpr const char *caption = N_("Serial Dashboard v0.4.0");

    WindowM117Text m117_text;
    WindowNumbPrintProgress progress_percent;
    WindowPrintProgress print_progress;

    window_text_t elapsed_label;
    window_text_t elapsed_value;

    window_text_t layer_label;
    window_text_t layer_value;

    window_text_t remaining_label;
    window_text_t remaining_value;

    window_text_t eta_label;
    window_text_t eta_value;

    std::array<
        char,
        m117_message::buffer_size>
        m117_text_buffer {};

    std::array<char, 24> elapsed_text {};
    std::array<char, 24> remaining_text {};
    std::array<char, 16> eta_text {};
    std::array<char, 24> layer_text {};

    uint32_t m117_revision = 0;

    uint32_t last_elapsed_time = UINT32_MAX;
    uint32_t last_remaining_time = UINT32_MAX;
    time_t last_print_end_time = marlin_server::TIMESTAMP_INVALID;
    uint32_t layer_metadata_revision = UINT32_MAX;

    int last_tick;

    enum class connection_state_t { connected,
        disconnect,
        disconnect_ask,
        disconnecting,
        disconnected };
    connection_state_t connection;

    marlin_server::State last_state;

public:
    screen_printing_serial_data_t();

protected:
    virtual void windowEvent(window_t *sender, GUI_event_t event, void *param) override;

private:
    virtual void stopAction() override;
    virtual void pauseAction() override;
    virtual void tuneAction() override;
};
