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