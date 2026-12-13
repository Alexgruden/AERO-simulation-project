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