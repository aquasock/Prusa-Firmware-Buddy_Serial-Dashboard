#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace m117_message {

inline constexpr size_t max_text_length = 72;
inline constexpr size_t buffer_size = max_text_length + 1;

struct Snapshot {
    std::array<char, buffer_size> text {};
    uint32_t revision = 0;

    bool empty() const {
        return text[0] == '\0';
    }
};

/// Replace the current M117 text.
void set(const char *text);

/// Clear the current M117 text.
void clear();

/// Return a thread-safe copy of the current M117 state.
Snapshot get();

} // namespace m117_message
