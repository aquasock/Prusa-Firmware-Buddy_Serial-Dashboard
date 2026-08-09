/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2019 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * Based on Sprinter and grbl.
 * Copyright (c) 2011 Camiel Gubbels / Erik van der Zalm
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "../gcode.h"
#include "../../lcd/ultralcd.h"

#include <common/m117_message.hpp>
#include <charconv>
#include <cstring>

/** \addtogroup G-Codes
 * @{
 */

/**
 *### M117: Set LCD Status Message <a href="https://reprap.org/wiki/G-code#M117:_Display_Message">M117: Display Message</a>
 *
 *#### Usage
 *
 *    M117 [string]
 *
 *#### Parameters
 *
 * - `[string]` - Message string.
 *
 *#### Examples
 *
 *    M117 Hello World ; Displays on LCD the message "Hello World"
 */

namespace {

    bool parse_metadata_value(
        const char *text,
        const char *prefix,
        uint32_t &value) {

        const size_t prefix_length = std::strlen(prefix);

        if (std::strncmp(text, prefix, prefix_length) != 0) {
            return false;
        }

        const char *first = text + prefix_length;
        const char *last = first + std::strlen(first);

        if (first == last) {
            return false;
        }

        const auto result = std::from_chars(first, last, value);

        return result.ec == std::errc {}
        && result.ptr == last
        && value > 0;
        }

} // namespace

void GcodeSuite::M117() {
    if (!parser.string_arg || !parser.string_arg[0]) {
        m117_message::clear();
        return;
    }

    uint32_t value;

    if (parse_metadata_value(
        parser.string_arg,
        "SD_TOTAL_LAYERS ",
        value)) {
        m117_message::set_total_layers(value);
    return;
        }

        if (parse_metadata_value(
            parser.string_arg,
            "SD_LAYER ",
            value)) {
            m117_message::set_current_layer(value);
        return;
            }

            m117_message::set(parser.string_arg);
}

/** @}*/
