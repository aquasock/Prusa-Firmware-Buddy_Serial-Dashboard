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

screen_printing_serial_data_t::screen_printing_serial_data_t()
    : ScreenPrintingModel(_(caption))

    , m117_text(
          this,
          Rect16(
              4,
              GuiDefaults::RectScreenBody.Top(),
              GuiDefaults::ScreenWidth - 8,
              52))

    , progress_percent(
          this,
          Rect16(
              4,
              GuiDefaults::RectScreenBody.Top() + 54,
              GuiDefaults::ScreenWidth - 8,
              24))

    , print_progress(
          this,
          Rect16(
              10,
              GuiDefaults::RectScreenBody.Top() + 80,
              GuiDefaults::ScreenWidth - 20,
              8))

    , elapsed_label(
          this,
          Rect16(
              10,
              GuiDefaults::RectScreenBody.Top() + 92,
              (GuiDefaults::ScreenWidth / 2) - 15,
              16),
          is_multiline::no)

    , elapsed_value(
          this,
          Rect16(
              10,
              GuiDefaults::RectScreenBody.Top() + 109,
              (GuiDefaults::ScreenWidth / 2) - 15,
              24),
          is_multiline::no)

    , remaining_label(
          this,
          Rect16(
              GuiDefaults::ScreenWidth / 2 + 5,
              GuiDefaults::RectScreenBody.Top() + 92,
              (GuiDefaults::ScreenWidth / 2) - 15,
              16),
          is_multiline::no)

    , remaining_value(
          this,
          Rect16(
              GuiDefaults::ScreenWidth / 2 + 5,
              GuiDefaults::RectScreenBody.Top() + 109,
              (GuiDefaults::ScreenWidth / 2) - 15,
              24),
          is_multiline::no)

    , last_tick(0)
    , connection(connection_state_t::connected)
    , last_state(marlin_server::State::Aborted) {
    ClrMenuTimeoutClose();
    SetOnSerialClose();

    // Default text before the first M117 arrives.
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

    strlcpy(
        elapsed_text.data(),
        "--:--",
        elapsed_text.size());

    strlcpy(
        remaining_text.data(),
        "--:--",
        remaining_text.size());

    elapsed_value.SetText(
        string_view_utf8::MakeRAM(
            elapsed_text.data()));

    remaining_value.SetText(
        string_view_utf8::MakeRAM(
            remaining_text.data()));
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

            m117_text.SetText(
                m117_text_buffer.data());
        }

        const uint32_t elapsed = marlin_vars().print_duration.get();

        if (elapsed != last_elapsed_time) {
            last_elapsed_time = elapsed;

            PrintTime::print_formatted_duration(
                elapsed,
                elapsed_text,
                true);

            elapsed_value.SetText(
                string_view_utf8::MakeRAM(
                    elapsed_text.data()));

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
                string_view_utf8::MakeRAM(
                    remaining_text.data()));

            remaining_value.Invalidate();
        }
    }

    ScreenPrintingModel::windowEvent(
        sender,
        event,
        param);
    const uint32_t elapsed = marlin_vars().print_duration.get();

    if (elapsed != last_elapsed_time) {
        last_elapsed_time = elapsed;

        PrintTime::print_formatted_duration(
            elapsed,
            elapsed_text,
            true);

        elapsed_value.SetText(
            string_view_utf8::MakeRAM(
                elapsed_text.data()));

        elapsed_value.Invalidate();
    }
}

void screen_printing_serial_data_t::tuneAction() {
    Screens::Access()->Open(ScreenFactory::Screen<ScreenMenuTune>);
}

void screen_printing_serial_data_t::pauseAction() {
    // pause or resume button, depenging on what state we are in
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
