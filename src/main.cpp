
/**
 * @file main.cpp
 * @brief Boot sequence (REQ_BOOT_001 - REQ_BOOT_008). All runtime work happens in the tasks.
 */
 
#include <Arduino.h>
 
#include "pin_defs.h"
#include "pin_init.h"
#include "tasks/shared_data.h"
#include "tasks/tasks.h"
#include "twai_init.h"
 
namespace {
 
/** @brief Creates one task on the application core. Assist by only needing task function name and priority */
void StartTask(TaskFunction_t function, const char* name, uint32_t priority) {
    xTaskCreatePinnedToCore(function, name, task_config::kStackBytes, nullptr, priority, nullptr, task_config::kAppCore);
}
 
}  // namespace