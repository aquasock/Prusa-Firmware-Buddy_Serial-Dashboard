#include "window_m117_text.hpp"

#include "hack_font.hpp"

#include "display.hpp"

#include <guiconfig/GuiDefaults.hpp>

#include <algorithm>
#include <array>
#include <cstring>

namespace {

constexpr uint16_t horizontal_padding = 2;
constexpr uint16_t vertical_padding = 2;

struct Line {
    size_t start = 0;
    size_t length = 0;
};

} // namespace

WindowM117Text::WindowM117Text(
    window_t *parent,
    Rect16 rect)
    : window_t(parent, rect) {
    text_[0] = '\0';
}

void WindowM117Text::SetText(const char *text) {
    if (text == nullptr) {
        text_[0] = '\0';
    } else {
        std::strncpy(
            text_.data(),
            text,
            text_.size() - 1);

        text_.back() = '\0';
    }

    Invalidate();
}

void WindowM117Text::unconditionalDraw() {
    using namespace m117_hack_font;

    const Rect16 rect = GetRect();

    display::fill_rect(
        rect,
        GuiDefaults::ColorBack);

    if (text_[0] == '\0') {
        return;
    }

    if (
        rect.Width() <= horizontal_padding * 2
        || rect.Height() <= vertical_padding * 2) {
        return;
    }

    const uint16_t usable_width = rect.Width() - horizontal_padding * 2;

    const uint16_t usable_height = rect.Height() - vertical_padding * 2;

    const size_t max_columns = usable_width / glyph_width;

    const size_t max_rows = usable_height / glyph_height;

    if (max_columns == 0 || max_rows == 0) {
        return;
    }

    // Keep M117 rendering fixed-column and limited to two physical lines.
    // Hard wrapping preserves spacing used by host-generated status text.
    std::array<Line, 2> lines {};

    const size_t allowed_rows = std::min<size_t>(
        2,
        std::min(max_rows, lines.size()));

    const size_t text_length = std::strlen(text_.data());

    size_t position = 0;
    size_t line_count = 0;

    while (
        position < text_length
        && line_count < allowed_rows) {
        const size_t start = position;
        size_t count = 0;

        while (
            position < text_length
            && count < max_columns
            && text_[position] != '\n') {
            ++position;
            ++count;
        }

        lines[line_count++] = {
            start,
            count
        };

        if (
            position < text_length
            && text_[position] == '\n') {
            ++position;
        }
    }

    if (line_count == 0) {
        return;
    }

    const uint16_t start_y = rect.Top() + vertical_padding;

    for (
        size_t line_index = 0;
        line_index < line_count;
        ++line_index) {
        const Line &line = lines[line_index];

        const uint16_t start_x = rect.Left() + horizontal_padding;

        for (
            size_t char_index = 0;
            char_index < line.length;
            ++char_index) {
            const auto &glyph_data = glyph(
                text_[line.start
                    + char_index]);

            const uint16_t glyph_x = start_x
                + static_cast<uint16_t>(
                    char_index * glyph_width);

            const uint16_t glyph_y = start_y
                + static_cast<uint16_t>(
                    line_index * glyph_height);

            for (
                uint8_t y = 0;
                y < glyph_height;
                ++y) {
                const uint16_t row = glyph_data[y];

                for (
                    uint8_t x = 0;
                    x < glyph_width;
                    ++x) {
                    if (!(row & (1u << x))) {
                        continue;
                    }

                    const uint16_t px = glyph_x + x;

                    const uint16_t py = glyph_y + y;

                    if (
                        px < rect.Left() + rect.Width()
                        && py < rect.Top() + rect.Height()) {
                        display::set_pixel(
                            point_ui16_t {
                                px,
                                py },
                            GuiDefaults::ColorText);
                    }
                }
            }
        }
    }
}
