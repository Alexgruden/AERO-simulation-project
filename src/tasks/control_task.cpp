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

// Anonymous namespace to prevent external linkage of helper functions.
namespace {

    /** @brief Time since a board was last heard, or kNeverHeard if it hasn't been yet. */
    uint32_t AgeMs(const BoardStatus& board, uint32_t now_ms) {
        return board.heard ? now_ms - board.last_heard_ms : kNeverHeard; // Shorthand
    }

    /** @brief Gathers info for the state machine to run the state machine from other tasks */
    StateMachineInputs BuildInputs(uint32_t now_ms) {
        const CanData can = shared::GetCan();
        const PinData pins = shared::GetPins();

        StateMachineInputs in;
        in.now_ms = now_ms;
        in.bms_fault = pins.bms_fault;
        in.insulation_fault = pins.insulation_fault;
        in.vicor_fault = pins.vicor_fault;
        in.pacman_age_ms = AgeMs(can.pacman, now_ms);
        in.bms_age_ms = AgeMs(can.bms, now_ms);
        in.inverter_age_ms = AgeMs(can.inverter, now_ms);
        in.loop_closed = can.loop_closed;
        in.precharge_done = can.precharge_done;
        in.contactors_closed = can.contactors_closed;
        in.start_button = pins.start_button;
        return in;
    }

    // 0 ms timeout so a full transmit queue can never halt the 10 ms tasks cycle.
    /** TODO: Change once can check in is resolved and the message list is defined */

    /** @brief REQ_SYS_001: state, rolling counter and fault flags. Layout TBD in the DBC. */
    void SendHeartbeat(const StateMachineOutputs& out, uint8_t counter) {
        CanFrame frame = {};
        frame.id = can_id::kTsmcuHeartbeat;
        frame.dlc = 4;
        frame.data[0] = static_cast<uint8_t>(out.state);
        frame.data[1] = counter;
        frame.data[2] = static_cast<uint8_t>(out.faults >> 8);    // high byte first
        frame.data[3] = static_cast<uint8_t>(out.faults & 0xFF);  // low byte
        can_send(frame, 0);
    }

    /** @brief REQ_SS1_002: ask Pac-Man to precharge and keep the main contactors closed. */
    void SendPrechargeRequest(bool request) {
        CanFrame frame = {};
        frame.id = can_id::kPrechargeRequest;
        frame.dlc = 1;
        frame.data[0] = request ? 1 : 0;
        can_send(frame, 0);
    }

    /**
     * @brief Inverter enable and torque command (REQ_SYS_004).
     * TODO: get real IDs and layout from the inverter CAN manual.
     */
    void SendInverterCommand(bool enabled, int16_t torque) {
        CanFrame frame = {};
        frame.id = can_id::kInverterCommand;
        frame.dlc = 3;
        frame.data[0] = enabled ? 1 : 0;
        frame.data[1] = static_cast<uint8_t>(static_cast<uint16_t>(torque) >> 8);
        frame.data[2] = static_cast<uint8_t>(static_cast<uint16_t>(torque) & 0xFF);
        can_send(frame, 0);
    }
}

void control_task(void* params) {
    // No params passed to the function directly, but the function signature requires a void pointer for FreeRTOS task creation.
    (void)params;

    StateMachine state_machine; // REQ_BOOT_006: starts in state 0
    uint8_t heartbeat_counter = 0;
    uint32_t cycles_since_heartbeat = 0;
    constexpr uint32_t kCyclesPerHeartbeat =
        task_config::kHeartbeatPeriodMs / task_config::kControlPeriodMs;

    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        // Fixed rate: wakes every kControlPeriodMs, however long the last cycle took.
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(task_config::kControlPeriodMs));
        const uint32_t now_ms = millis();

        const StateMachineOutputs out = state_machine.Update(BuildInputs(now_ms));
        shared::SetOutputs(out); // the I/O task drives the buzzer from this

        SendPrechargeRequest(out.request_tractive_system);

        // REQ_SYS_004: zero torque unless the inverter is enabled.
        /** TODO: torque from the pedal checks module (REQ_SS3_003, REQ_SS3_005). Zero until then. */
        const int16_t pedal_torque = 0;
        SendInverterCommand(out.inverter_enabled, out.inverter_enabled ? pedal_torque : 0);

        // REQ_SYS_001: heartbeat in every state.
        if (++cycles_since_heartbeat >= kCyclesPerHeartbeat) {
            cycles_since_heartbeat = 0;
            SendHeartbeat(out, heartbeat_counter++);
        }

        shared::CheckIn(TaskId::kControl, now_ms);
    }
}