/**
 * @file control_task.cpp
 * @brief runs the state machine at a fixed rate and sends the TSMCU's CAN messages (REQ_TASK_001, REQ_SYS_001, REQ_SYS_004).
 */

#include <Arduino.h>

#include "can_messages.h"
#include "shared_data.h"
#include "state_machine.h"
#include "tasks.h"
#include "twai_init.h"

namespace {

/** @brief Time since a board was last heard, or kNeverHeard if it hasn't been yet. */
uint32_t AgeMs(const BoardStatus& board, uint32_t now_ms) {
    return board.heard ? now_ms - board.last_heard_ms : kNeverHeard; // Shorthand
}


}