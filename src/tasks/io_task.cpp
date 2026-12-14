/**
 * @file io_task.cpp
 * @brief I/O task: reads the input pins and drives the output pins (REQ_TASK_003).
 */
 
#include <Arduino.h>
 
#include "pin_defs.h"
#include "shared_data.h"
#include "tasks.h"
 
namespace { // For simulation mode, this namespace is empty; otherwise it contains the ReadPins()
    /** @brief How long the lamp check stays on (REQ_BOOT_008, rules allow 2-3 s, EV9.3). */
    constexpr uint32_t kLampCheckDurationMs = 2500;

    #ifndef SIMULATION_MODE
    /** @brief Reads every input pin once. */
    PinData ReadPins() {
        PinData pins;

        // Fault lines are active low: LOW means a fault (REQ_SYS_003).
        pins.bms_fault = digitalRead(PIN_FAULT_BMS) == LOW;
        pins.insulation_fault = digitalRead(PIN_FAULT_IMD) == LOW;
        pins.vicor_fault = digitalRead(PIN_FAULT_VICOR) == LOW;

        // The start button reads HIGH when pressed.
        pins.start_button = digitalRead(PIN_START_BUTTON) == HIGH;

        // TODO: the pedal pins have no ADC on this board revision (fixed on the next one).
        // Read them with analogReadMilliVolts() once they move; zero until then.
        pins.pedal_0_mv = 0;
        pins.pedal_1_mv = 0;
        pins.front_brake_mv = analogReadMilliVolts(PIN_F_BRAKE);
        pins.rear_brake_mv = analogReadMilliVolts(PIN_R_BRAKE);
        return pins;
    }
    #endif
}  // namespace

void io_task(void* params) {
    // No params passed to the function directly, but the function signature requires a void pointer for FreeRTOS task creation.
    (void)params;

    // setup() turned the lamp check on just before this task started.
    const uint32_t lamp_check_start_ms = millis();

    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(task_config::kIoPeriodMs));
        const uint32_t now_ms = millis();

#ifndef SIMULATION_MODE // No Sim mode: the simulator sends the pin readings over CAN, so this task doesn't read them. 
        shared::SetPins(ReadPins()); 
#endif

        const StateMachineOutputs out = shared::GetOutputs();

        // REQ_SS3_002: ready-to-drive buzzer.
        digitalWrite(PIN_RTD_BUZZER, out.buzzer_on ? HIGH : LOW);

        // REQ_BOOT_008: lamp check off after kLampCheckDurationMs.
        const bool lamp_check_on = (now_ms - lamp_check_start_ms) < kLampCheckDurationMs;
        digitalWrite(PIN_LAMP_CHECK, lamp_check_on ? HIGH : LOW);

        /** TODO: Breaklight pin and function TBD */

        shared::CheckIn(TaskId::kIo, now_ms);
    }
}
