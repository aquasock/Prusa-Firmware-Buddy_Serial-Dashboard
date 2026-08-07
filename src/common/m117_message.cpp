#include "m117_message.hpp"

#include <freertos/mutex.hpp>

#include <cstring>
#include <mutex>

namespace {

freertos::Mutex message_mutex;
m117_message::Snapshot current_message;

} // namespace

namespace m117_message {

void set(const char *text) {
    if (text == nullptr) {
        clear();
        return;
    }

    std::scoped_lock lock(message_mutex);

    std::strncpy(
        current_message.text.data(),
        text,
        current_message.text.size() - 1);

    current_message.text.back() = '\0';

    ++current_message.revision;
}

void clear() {
    std::scoped_lock lock(message_mutex);

    current_message.text[0] = '\0';
    ++current_message.revision;
}

Snapshot get() {
    std::scoped_lock lock(message_mutex);
    return current_message;
}

} // namespace m117_message
