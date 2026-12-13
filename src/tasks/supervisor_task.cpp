/**
 * @file supervisor_task.cpp
 * @brief Supervisor task: checks that every other task is still checking in (REQ_TASK_004).
 */

#include <Arduino.h>

#include "esp_log.h"
#include "pin_defs.h"
#include "shared_data.h"
#include "tasks.h"

namespace {

const char* kTag = "SUPERVISOR"; // 

const char* TaskName(TaskId id) {
    switch (id) {
        case TaskId::kControl:
            return "control";
        case TaskId::kCanRx:
            return "can_rx";
        case TaskId::kIo:
            return "io";
        default:
            return "unknown";
    }
}

}

void supervisor_task(void* params) {
    (void)params;  // unused

    bool watchdog_level = false;

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(task_config::kSupervisorPeriodMs));
        const uint32_t now_ms = millis();

        bool all_checked_in = true;
        for (uint8_t i = 0; i < static_cast<uint8_t>(TaskId::kCount); ++i) {
            const TaskId id = static_cast<TaskId>(i);
            const uint32_t silent_ms = now_ms - shared::LastCheckIn(id);
            if (silent_ms > task_config::kCheckInTimeoutMs) {
                all_checked_in = false;
                // Use ESP_LOGW to log a warning if a task has not checked in for too long.
                ESP_LOGW(kTag, "Task %s has not checked in for %lu ms", TaskName(id),
                         static_cast<unsigned long>(silent_ms));
            }
        }

        // External watchdog chip on this board revision (removed on the next one): only toggle
        // its input while every task is alive, so a stuck task makes its output go low.
        if (all_checked_in) {
            watchdog_level = !watchdog_level;
            digitalWrite(PIN_WATCHDOG_INPUT, watchdog_level ? HIGH : LOW);
        }

        /** TODO: (REQ_TASK_004): decide what the firmware does when a task stops checking in.
         * Consult the AERO team for decision
        */ 
    }
}
