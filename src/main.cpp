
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

void setup() {
    // REQ_BOOT_001: dangerous outputs low before anything else.
    pin_init_dangerous();

    // REQ_BOOT_008: the lamp check must start within 1 s of power-up. The I/O task turns it off.
    pinMode(PIN_LAMP_CHECK, OUTPUT);
    digitalWrite(PIN_LAMP_CHECK, HIGH);

    // REQ_BOOT_002
    pin_init_safe();

    Serial.begin(115200);
    shared::Init();

    // REQ_BOOT_003, REQ_BOOT_004: CAN @ 500 kbit/s.
    const esp_err_t can_status = can_init();

    // REQ_BOOT_007. The I/O task always runs, so the lamp check finishes and the outputs stay at values even if CAN fails.
    StartTask(io_task, "io", task_config::kIoPriority);

    if (can_status != ESP_OK) {
        // REQ_BOOT_005: stay in state 0 with outputs safe. 
        /** TODO: Show how fault is shown if can doesnt initialize */
        Serial.printf("CAN init failed (%s); staying in state 0\n", esp_err_to_name(can_status));
        return;
    }

    StartTask(control_task, "control", task_config::kControlPriority);
    StartTask(can_rx_task, "can_rx", task_config::kCanRxPriority);
    StartTask(supervisor_task, "supervisor", task_config::kSupervisorPriority);
}

void loop() {
    // Everything runs in the setup tasks, nothing to do in loop, so delete loop
    vTaskDelete(nullptr);
}