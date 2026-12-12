#ifndef TASKS_H
#define TASKS_H

/**
 * @file tasks.h
 * @brief The four FreeRTOS tasks and their timing (REQ_TASK_001 - REQ_TASK_004).
 *
 * Each task function is a FreeRTOS entry point: it runs forever and never returns.
 * main.cpp creates them in setup() (REQ_BOOT_007).
 */

#include <cstdint>

/** @brief Runs the state machine every kControlPeriodMs and sends the TSMCU's CAN messages. */
void control_task(void* params);

/** @brief Receives CAN frames and records the latest values from each board. */
void can_rx_task(void* params);

/** @brief Reads the input pins and drives the output pins. */
void io_task(void* params);

/** @brief Checks that every other task is still checking in. */
void supervisor_task(void* params);

namespace task_config {

// --- Periods ---
constexpr uint32_t kControlPeriodMs = 10; // From  REQ_TASK_001 (TBD)
constexpr uint32_t kHeartbeatPeriodMs = 100; // From REQ_SYS_001 (TBD)
constexpr uint32_t kIoPeriodMs = 5; // Faster than control, so inputs are always fresh
constexpr uint32_t kCanRxWaitMs = 10; // Longest can_receive() waits for a frame
constexpr uint32_t kSupervisorPeriodMs = 100; // Under the external watchdog's ~200 ms timeout
constexpr uint32_t kCheckInTimeoutMs = 100; // A task silent this long counts as stuck (TBD)

// --- Priorities: a higher number runs first ---
constexpr uint32_t kControlPriority = 5;
constexpr uint32_t kCanRxPriority = 4;
constexpr uint32_t kIoPriority = 3;
constexpr uint32_t kSupervisorPriority = 1;

/** @brief Stack size per task. On the ESP32 FreeRTOS counts this in bytes, not words. */
constexpr uint32_t kStackBytes = 4096;

/** @brief Core 1, the same core as Arduino's loop. Core 0 is left to the system. */
constexpr int kAppCore = 1;

}  // namespace task_config

#endif // TASKS_H
