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

    uint32_t current_layer = 0;
    uint32_t total_layers = 0;
    uint32_t metadata_revision = 0;

    bool empty() const {
        return text[0] == '\0';
    }
};

/// Replace the current M117 text.
void set(const char *text);

/// Clear the current M117 text.
void clear();

/// Set the current layer reported by the host.
void set_current_layer(uint32_t layer);

/// Set total layer count and reset current layer.
void set_total_layers(uint32_t layers);

/// Clear host-provided layer metadata.
void clear_layer_metadata();

/// Return a thread-safe copy of the current M117 state.
Snapshot get();

} // namespace m117_message
