/**
 * @file can_rx_task.cpp
 * @brief CAN Receive task: stores the latest values the boards last heard from each (REQ_TASK_002).
 */

#include <Arduino.h>

#include "can_messages.h"
#include "shared_data.h"
#include "tasks.h"
#include "twai_init.h"

namespace {

#ifdef SIMULATION_MODE
/** @brief Reads a 2-byte value, high byte first (TBD in the DBC). */
uint16_t ReadU16(const uint8_t* bytes) {
    return static_cast<uint16_t>((static_cast<uint16_t>(bytes[0]) << 8) | bytes[1]);
}
#endif

}  // namespace

void can_rx_task(void* params) {
    // No params passed to the function directly, but the function signature requires a void pointer for FreeRTOS task creation.
    (void)params;

    CanData can; // this task's own copy which is updated as a struct per each frame.
#ifdef SIMULATION_MODE
    PinData sim_pins;
#endif
    CanFrame frame;

    for (;;) {
        // Waits up to kCanRxWaitMs, so health polling and check-ins still run on a quiet bus.
        if (can_receive(frame, task_config::kCanRxWaitMs)) {
            const uint32_t now_ms = millis();
            bool can_changed = false;

            // TODO: wait for CAN database to recieve extended ID indicators 
            switch (frame.id) {
                case can_id::kPacManStatus:
                    if (frame.dlc >= 1) {
                        can.pacman = {true, now_ms};
                        // Bitflags in byte 0: bit 0 = loop closed, bit 1 = precharge done, bit 2 = main contactors
                        can.loop_closed = (frame.data[0] & 0x01) != 0;
                        can.precharge_done = (frame.data[0] & 0x02) != 0;
                        can.contactors_closed = (frame.data[0] & 0x04) != 0;
                        can_changed = true;
                    }
                    break;

                case can_id::kBmsPackStatus:
                    can.bms = {true, now_ms};  // TODO: Get BMS manual
                    can_changed = true;
                    break;

                case can_id::kInverterStatus:
                    can.inverter = {true, now_ms};  // TODO: Get Inverter Manual 
                    can_changed = true;
                    break;