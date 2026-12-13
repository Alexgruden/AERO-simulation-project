/**
 * @file can_rx_task.cpp
 * @brief CAN Receive task: stores the latest values the boards last heard from each (REQ_TASK_002).
 */

#include <Arduino.h>

#include "can_messages.h"
#include "shared_data.h"
#include "tasks.h"
#include "twai_init.h"

namespace {

#ifdef SIMULATION_MODE
/** @brief Reads a 2-byte value, high byte first (TBD in the DBC). */
uint16_t ReadU16(const uint8_t* bytes) {
    return static_cast<uint16_t>((static_cast<uint16_t>(bytes[0]) << 8) | bytes[1]);
}
#endif

}  // namespace