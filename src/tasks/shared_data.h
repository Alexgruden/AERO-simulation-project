#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

/**
 * @file shared_data.h
 * @brief Data passed between the FreeRTOS tasks.
 *
 * Every struct here has exactly one task that writes it. That task keeps its own copy and
 * publishes the whole struct with a Set function, other tasks take a copy with a Get function.
 * A mutex makes each copy all-or-nothing, so a reader never sees half of an update.
 */

#include <Arduino.h> // brings in FreeRTOS (SemaphoreHandle_t)

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "state_machine.h"

/** @brief When a board was last heard on CAN. */
struct BoardStatus {
    bool heard = false; // False until the board's first message arrives
    uint32_t last_heard_ms = 0; // millis() when its last message arrived
};

/** @brief Latest values from CAN. Tasks allowed to alter struct: CAN Receive task (REQ_TASK_002). */
struct CanData {
    BoardStatus pacman;
    BoardStatus bms;
    BoardStatus inverter;
    bool loop_closed = false; // shutdown loop closed from pacman
    bool precharge_done = false; // precharge finished from pacman 
    bool contactors_closed = false; // main contactors closed from pacman
};

/**
 * @brief Latest input readings.
 * Tasks allowed to alter struct: I/O task, or the CAN Receive task when built with SIMULATION_MODE.
 */
struct PinData {
    bool bms_fault = false; // true = fault active (active low)
    bool insulation_fault = false; // true = fault active
    bool vicor_fault = false; // true = fault active
    bool start_button = false; // true = pressed
    // _mv means millivolts, the raw ADC reading converted to voltage
    uint16_t pedal_0_mv = 0;
    uint16_t pedal_1_mv = 0;
    uint16_t front_brake_mv = 0;
    uint16_t rear_brake_mv = 0;
};

/** @brief The tasks the supervisor watches (REQ_TASK_004). */
enum class TaskId : uint8_t { kControl = 0, kCanRx = 1, kIo = 2, kCount = 3 };

#endif // STATE_MACHINE_H
