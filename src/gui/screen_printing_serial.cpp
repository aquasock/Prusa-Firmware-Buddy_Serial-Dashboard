#include "screen_printing_serial.hpp"
#include "config.h"
#include "marlin_client.hpp"
#include "filament.hpp"
#include "i18n.h"
#include "ScreenHandler.hpp"
#include "odometer.hpp"
#include "config_features.h"
#include "screen_menu_tune.hpp"
#include "time_tools.hpp"
#include <common/m117_message.hpp>
#include <serial_printing.hpp>
#include <inttypes.h>

#if ENABLED(CRASH_RECOVERY)
    #include "../Marlin/src/feature/prusa/crash_recovery.hpp"
#endif

// Keep the serial dashboard inside the 138 px area originally occupied by
// the serial-printing image. The stock header, buttons, and footer stay intact.

// namespace
namespace {

constexpr uint16_t dashboard_height = 138;
constexpr uint16_t dashboard_margin = 16;

// WindowM117Text adds another 6 px of internal padding, giving the text
// an effective 16 px margin from each side of the display.
constexpr uint16_t m117_side_margin = 10;
constexpr uint16_t m117_y_offset = 0;
constexpr uint16_t m117_height = 74;

constexpr uint16_t progress_bar_y_offset = 76;
constexpr uint16_t progress_bar_height = 8;

// The bottom area contains elapsed time, progress percentage,
// remaining time, and estimated completion time.
constexpr uint16_t status_y_offset = 86;
constexpr uint16_t status_height = 51;

constexpr uint16_t progress_percent_y_offset = 84;
constexpr uint16_t progress_percent_height = 53;

constexpr uint16_t side_status_width = 136;
constexpr uint16_t progress_column_width = 160;

constexpr uint16_t left_status_x = dashboard_margin;
constexpr uint16_t progress_column_x = 160;
constexpr uint16_t right_status_x = GuiDefaults::ScreenWidth - dashboard_margin - side_status_width;

constexpr uint16_t elapsed_label_width = 64;
constexpr uint16_t elapsed_value_width = side_status_width - elapsed_label_width;

constexpr uint16_t remaining_label_width = 82;
constexpr uint16_t remaining_value_width = side_status_width - remaining_label_width;

constexpr uint16_t right_status_row_height = status_height / 2;

constexpr uint16_t eta_label_width = 36;
constexpr uint16_t eta_value_width = side_status_width - eta_label_width;

constexpr uint16_t left_status_row_height = status_height / 2;

constexpr uint16_t layer_label_width = 48;
constexpr uint16_t layer_value_width = side_status_width - layer_label_width;

static_assert(
    status_y_offset + status_height <= dashboard_height,
    "Serial dashboard exceeds the original serial-printing image area");

} // namespace

screen_printing_serial_data_t::screen_printing_serial_data_t()
    : ScreenPrintingModel(_(caption))

    , m117_text(
          this,
          Rect16(
              m117_side_margin,
              GuiDefaults::RectScreenBody.Top() + m117_y_offset,
              GuiDefaults::ScreenWidth - 2 * m117_side_margin,
              m117_height))

    , progress_percent(
          this,
          Rect16(
              progress_column_x,
              GuiDefaults::RectScreenBody.Top() + progress_percent_y_offset,
              progress_column_width,
              progress_percent_height))

    , print_progress(
          this,
          Rect16(
              dashboard_margin,
              GuiDefaults::RectScreenBody.Top() + progress_bar_y_offset,
              GuiDefaults::ScreenWidth - 2 * dashboard_margin,
              progress_bar_height))

    , elapsed_label(
          this,
          Rect16(
              left_status_x,
              GuiDefaults::RectScreenBody.Top() + status_y_offset,
              elapsed_label_width,
              left_status_row_height),
          is_multiline::no)

    , elapsed_value(
          this,
          Rect16(
              left_status_x + elapsed_label_width,
              GuiDefaults::RectScreenBody.Top() + status_y_offset,
              elapsed_value_width,
              left_status_row_height),
          is_multiline::no)

    , layer_label(
          this,
          Rect16(
              left_status_x,
              GuiDefaults::RectScreenBody.Top()
                  + status_y_offset
                  + left_status_row_height,
              layer_label_width,
              status_height - left_status_row_height),
          is_multiline::no)

    , layer_value(
          this,
          Rect16(
              left_status_x + layer_label_width,
              GuiDefaults::RectScreenBody.Top()
                  + status_y_offset
                  + left_status_row_height,
              layer_value_width,
              status_height - left_status_row_height),
          is_multiline::no)

    , remaining_label(
          this,
          Rect16(
              right_status_x,
              GuiDefaults::RectScreenBody.Top() + status_y_offset,
              remaining_label_width,
              right_status_row_height),
          is_multiline::no)

    , remaining_value(
          this,
          Rect16(
              right_status_x + remaining_label_width,
              GuiDefaults::RectScreenBody.Top() + status_y_offset,
              remaining_value_width,
              right_status_row_height),
          is_multiline::no)

    , eta_label(
          this,
          Rect16(
              right_status_x,
              GuiDefaults::RectScreenBody.Top() + status_y_offset + right_status_row_height,
              eta_label_width,
              status_height - right_status_row_height),
          is_multiline::no)

    , eta_value(
          this,
          Rect16(
              right_status_x + eta_label_width,
              GuiDefaults::RectScreenBody.Top() + status_y_offset + right_status_row_height,
              eta_value_width,
              status_height - right_status_row_height),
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

    eta_label.SetText(_("ETA"));
    eta_label.set_font(Font::small);
    eta_label.SetAlignment(Align_t::Center());

    eta_value.set_font(Font::small);
    eta_value.SetAlignment(Align_t::Center());

    progress_percent.set_font(Font::large);
    progress_percent.SetAlignment(Align_t::Center());

    strlcpy(elapsed_text.data(), "--:--", elapsed_text.size());
    strlcpy(remaining_text.data(), "--:--", remaining_text.size());
    strlcpy(eta_text.data(), "--:--", eta_text.size());
    strlcpy(layer_text.data(), "--/--", layer_text.size());

    elapsed_value.SetText(string_view_utf8::MakeRAM(elapsed_text.data()));
    remaining_value.SetText(string_view_utf8::MakeRAM(remaining_text.data()));
    eta_value.SetText(string_view_utf8::MakeRAM(eta_text.data()));
    layer_value.SetText(
        string_view_utf8::MakeRAM(layer_text.data()));

    layer_label.SetText(_("Layer"));
    layer_label.set_font(Font::small);
    layer_label.SetAlignment(Align_t::Center());

    layer_value.set_font(Font::small);
    layer_value.SetAlignment(Align_t::Center());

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

        if (snapshot.metadata_revision != layer_metadata_revision) {
            layer_metadata_revision = snapshot.metadata_revision;

            if (
                snapshot.current_layer > 0
                && snapshot.total_layers > 0) {

                snprintf(
                    layer_text.data(),
                    layer_text.size(),
                    "%" PRIu32 "/%" PRIu32,
                    snapshot.current_layer,
                    snapshot.total_layers);

            } else if (snapshot.total_layers > 0) {

                snprintf(
                    layer_text.data(),
                    layer_text.size(),
                    "--/%" PRIu32,
                    snapshot.total_layers);

            } else {
                strlcpy(
                    layer_text.data(),
                    "--/--",
                    layer_text.size());
            }

            layer_value.SetText(
                string_view_utf8::MakeRAM(layer_text.data()));

            layer_value.Invalidate();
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

            elapsed_value.Invalidate();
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

            remaining_value.Invalidate();
        }

        const time_t print_end_time = marlin_vars().print_end_time.get();

        if (print_end_time != last_print_end_time) {
            last_print_end_time = print_end_time;

            if (print_end_time != marlin_server::TIMESTAMP_INVALID) {
                time_t local_end_time = print_end_time
                    + time_tools::calculate_total_timezone_offset_minutes() * 60;

                struct tm end_tm;
                localtime_r(&local_end_time, &end_tm);

                const char *format = time_tools::get_time_format() == time_tools::TimeFormat::_24h
                    ? "%H:%M"
                    : "%I:%M %p";

                strftime(
                    eta_text.data(),
                    eta_text.size(),
                    format,
                    &end_tm);
            } else {
                strlcpy(
                    eta_text.data(),
                    "--:--",
                    eta_text.size());
            }

            eta_value.SetText(
                string_view_utf8::MakeRAM(eta_text.data()));

            eta_value.Invalidate();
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
