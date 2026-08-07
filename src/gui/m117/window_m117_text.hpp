#pragma once

#include "window.hpp"

#include <common/m117_message.hpp>

#include <array>
#include <cstddef>

class WindowM117Text final : public window_t {
public:
    explicit WindowM117Text(
        window_t *parent,
        Rect16 rect);

    void SetText(const char *text);

protected:
    void unconditionalDraw() override;

private:
    std::array<
        char,
        m117_message::buffer_size>
        text_ {};
};
