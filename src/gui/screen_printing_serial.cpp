#include "screen_printing_serial.hpp"
#include "config.h"
#include "marlin_client.hpp"
#include "filament.hpp"
#include "i18n.h"
#include "ScreenHandler.hpp"
#include "odometer.hpp"
#include "config_features.h"
#include "screen_menu_tune.hpp"
#include <common/m117_message.hpp>
#include <serial_printing.hpp>

#if ENABLED(CRASH_RECOVERY)
    #include "../Marlin/src/feature/prusa/crash_recovery.hpp"
#endif

// Keep the serial dashboard inside the 138 px area originally occupied by
// the serial-printing image. The stock header, buttons, and footer stay intact.

// namespace
namespace {

constexpr uint16_t dashboard_side_margin = 4;
constexpr uint16_t dashboard_height = 138;

constexpr uint16_t m117_y_offset = 0;
constexpr uint16_t m117_height = 52;

constexpr uint16_t progress_percent_y_offset = 54;
constexpr uint16_t progress_percent_height = 24;

constexpr uint16_t progress_bar_side_margin = 10;
constexpr uint16_t progress_bar_y_offset = 80;
constexpr uint16_t progress_bar_height = 8;

constexpr uint16_t time_label_y_offset = 92;
constexpr uint16_t time_label_height = 16;

constexpr uint16_t time_value_y_offset = 109;
constexpr uint16_t time_value_height = 24;

constexpr uint16_t time_column_side_margin = 10;
constexpr uint16_t time_column_gap = 10;
constexpr uint16_t time_column_width = (GuiDefaults::ScreenWidth - 2 * time_column_side_margin - time_column_gap) / 2;

constexpr uint16_t left_time_column_x = time_column_side_margin;
constexpr uint16_t right_time_column_x = left_time_column_x + time_column_width + time_column_gap;

static_assert(
    time_value_y_offset + time_value_height <= dashboard_height,
    "Serial dashboard exceeds the original serial-printing image area");

} // namespace

screen_printing_serial_data_t::screen_printing_serial_data_t()
    : ScreenPrintingModel(_(caption))

    , m117_text(
          this,
          Rect16(
              dashboard_side_margin,
              GuiDefaults::RectScreenBody.Top() + m117_y_offset,
              GuiDefaults::ScreenWidth - 2 * dashboard_side_margin,
              m117_height))

    , progress_percent(
          this,
          Rect16(
              dashboard_side_margin,
              GuiDefaults::RectScreenBody.Top() + progress_percent_y_offset,
              GuiDefaults::ScreenWidth - 2 * dashboard_side_margin,
              progress_percent_height))

    , print_progress(
          this,
          Rect16(
              progress_bar_side_margin,
              GuiDefaults::RectScreenBody.Top() + progress_bar_y_offset,
              GuiDefaults::ScreenWidth - 2 * progress_bar_side_margin,
              progress_bar_height))

    , elapsed_label(
          this,
          Rect16(
              left_time_column_x,
              GuiDefaults::RectScreenBody.Top() + time_label_y_offset,
              time_column_width,
              time_label_height),
          is_multiline::no)

    , elapsed_value(
          this,
          Rect16(
              left_time_column_x,
              GuiDefaults::RectScreenBody.Top() + time_value_y_offset,
              time_column_width,
              time_value_height),
          is_multiline::no)

    , remaining_label(
          this,
          Rect16(
              right_time_column_x,
              GuiDefaults::RectScreenBody.Top() + time_label_y_offset,
              time_column_width,
              time_label_height),
          is_multiline::no)

    , remaining_value(
          this,
          Rect16(
              right_time_column_x,
              GuiDefaults::RectScreenBody.Top() + time_value_y_offset,
              time_column_width,
              time_value_height),
          is_multiline::no)

    , last_tick(0)
    , connection(connection_state_t::connected)
    , last_state(marlin_server::State::Aborted) {
    ClrMenuTimeoutClose();
    SetOnSerialClose();

    strlcpy(
        m117_text_buffer.data(),
        "SERIAL PRINTING",
        m117_text_buffer.size());

    m117_text.SetText(
        m117_text_buffer.data());

    elapsed_label.SetText(_("Elapsed"));
    elapsed_label.set_font(Font::small);
    elapsed_label.SetAlignment(Align_t::Center());

    elapsed_value.set_font(Font::normal);
    elapsed_value.SetAlignment(Align_t::Center());

    remaining_label.SetText(_("Remaining"));
    remaining_label.set_font(Font::small);
    remaining_label.SetAlignment(Align_t::Center());

    remaining_value.set_font(Font::normal);
    remaining_value.SetAlignment(Align_t::Center());

    strlcpy(elapsed_text.data(), "--:--", elapsed_text.size());
    strlcpy(remaining_text.data(), "--:--", remaining_text.size());

    elapsed_value.SetText(string_view_utf8::MakeRAM(elapsed_text.data()));
    remaining_value.SetText(string_view_utf8::MakeRAM(remaining_text.data()));
    SetButtonIconAndLabel(BtnSocket::Right, BtnRes::Disconnect, LabelRes::Stop);
}

void screen_printing_serial_data_t::windowEvent(window_t *sender, GUI_event_t event, void *param) {
    marlin_server::State state = marlin_vars().print_state;

    if (state != last_state) {
        switch (state) {
        case marlin_server::State::Paused:
            // print is paused -> show resume button
            SetButtonIconAndLabel(BtnSocket::Middle, BtnRes::Resume, LabelRes::Resume);
            EnableButton(BtnSocket::Middle);
            break;
        case marlin_server::State::Printing:
            // print is running -> show pause button
            SetButtonIconAndLabel(BtnSocket::Middle, BtnRes::Pause, LabelRes::Pause);
            EnableButton(BtnSocket::Middle);
            break;
        default:
            // Any other state means printer pausing or resuming, so just wait for this to finish
            DisableButton(BtnSocket::Middle);
            break;
        }

        last_state = state;
    }
    if (event == GUI_event_t::LOOP) {
        const auto snapshot = m117_message::get();

        if (snapshot.revision != m117_revision) {
            m117_revision = snapshot.revision;
            m117_text_buffer = snapshot.text;

            m117_text.SetText(m117_text_buffer.data());
        }

        const uint32_t elapsed = marlin_vars().print_duration.get();

        if (elapsed != last_elapsed_time) {
            last_elapsed_time = elapsed;

            PrintTime::print_formatted_duration(
                elapsed,
                elapsed_text,
                true);

            elapsed_value.SetText(
                string_view_utf8::MakeRAM(elapsed_text.data()));
        }

        const uint32_t remaining = marlin_vars().time_to_end.get();

        if (remaining != last_remaining_time) {
            last_remaining_time = remaining;

            if (
                remaining != marlin_server::TIME_TO_END_INVALID
                && remaining <= 60U * 60U * 24U * 365U) {
                PrintTime::print_formatted_duration(
                    remaining,
                    remaining_text);
            } else {
                strlcpy(
                    remaining_text.data(),
                    "--:--",
                    remaining_text.size());
            }

            remaining_value.SetText(
                string_view_utf8::MakeRAM(remaining_text.data()));
        }
    }

    ScreenPrintingModel::windowEvent(
        sender,
        event,
        param);
}

void screen_printing_serial_data_t::tuneAction() {
    Screens::Access()->Open(ScreenFactory::Screen<ScreenMenuTune>);
}

void screen_printing_serial_data_t::pauseAction() {
    // Pause or resume depending on the current print state.
    marlin_server::State state = marlin_vars().print_state;
    switch (state) {
    case marlin_server::State::Paused:
        marlin_client::print_resume();
        break;
    case marlin_server::State::Printing:
        marlin_client::print_pause();
        break;
    default:
        break;
    }
}

void screen_printing_serial_data_t::stopAction() {
    if (MsgBoxWarning(_("Are you sure to stop this printing?"), Responses_YesNo, 1)
        != Response::Yes) {
        return;
    }

    // abort print, disable button and wait for screen to close from marlin server
    marlin_client::print_abort();
    DisableButton(BtnSocket::Right);
}
