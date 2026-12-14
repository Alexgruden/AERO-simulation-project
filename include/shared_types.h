#ifndef SHARED_TYPES_H
#define SHARED_TYPES_H

/**
 * @file shared_types.h
 * @brief Plain data types with no Arduino, FreeRTOS, or ESP-IDF for testing.
 */

#include <cstdint>
/** @brief independent of the ESP driver. */
struct CanFrame {
    uint32_t id; // 11-bit standard or 29-bit extended identifier
    uint8_t dlc; // Data length code: how many of the 8 data bytes are used (0-8)
    bool extended_id; // True for a 29-bit extended identifier
    uint8_t data[8]; // Payload bytes, DLC specifies how many are valid
};

/** @brief When a board was last heard on CAN. */
struct BoardStatus {
    bool heard = false; // False until the board's first message arrives
    uint32_t last_heard_ms = 0; // millis() when its last message arrived
};

/** @brief Latest values from CAN. Writer: CAN Receive task (REQ_TASK_002). */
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

#endif  // SHARED_TYPES_H
