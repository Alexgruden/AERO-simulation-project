#ifndef SHARED_DATA_H
#define SHARED_DATA_H

/**
 * @file shared_data.h
 * @brief Data passed between the FreeRTOS tasks.
 *
 * Every struct here has exactly one task that writes it. That task keeps its own copy and
 * publishes the whole struct with a Set function, other tasks take a copy with a Get function.
 * Each struct lives in a one-item FreeRTOS queue 
 */

#include <Arduino.h> // brings in FreeRTOS (QueueHandle_t)

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "state_machine.h"

#include "shared_types.h"  // BoardStatus, CanData, PinData, TaskId

namespace shared {

    // One mailbox per struct. "inline" (C++17) makes each one a single shared variable, even though
    // this header is included in many .cpp files.
    inline QueueHandle_t g_can_mailbox = nullptr; // Tasks allowed to alter struct: CAN Receive task
    inline QueueHandle_t g_pins_mailbox = nullptr; // Tasks allowed to alter struct: I/O task
    inline QueueHandle_t g_outputs_mailbox = nullptr; // Tasks allowed to alter struct: control task

    /** @brief Creates the mailboxes with a default value in each. Call once in setup(). */
    inline void Init() {
        g_can_mailbox = xQueueCreate(1, sizeof(CanData));
        g_pins_mailbox = xQueueCreate(1, sizeof(PinData));
        g_outputs_mailbox = xQueueCreate(1, sizeof(StateMachineOutputs));

        // Start each mailbox full, so a read before the first write still gets sensible defaults.
        const CanData can;
        const PinData pins;
        const StateMachineOutputs outputs;
        xQueueOverwrite(g_can_mailbox, &can);
        xQueueOverwrite(g_pins_mailbox, &pins);
        xQueueOverwrite(g_outputs_mailbox, &outputs);
    }

    inline std::atomic<uint32_t> g_check_in_ms[static_cast<size_t>(TaskId::kCount)];

    inline void SetCan(const CanData& data) { xQueueOverwrite(g_can_mailbox, &data); }
    inline CanData GetCan() {
        CanData copy;
        xQueuePeek(g_can_mailbox, &copy, 0);
        return copy;
    }

    inline void SetPins(const PinData& data) { xQueueOverwrite(g_pins_mailbox, &data); }
    inline PinData GetPins() {
        PinData copy;
        xQueuePeek(g_pins_mailbox, &copy, 0);
        return copy;
    }

    inline void SetOutputs(const StateMachineOutputs& data) {
        xQueueOverwrite(g_outputs_mailbox, &data);
    }
    inline StateMachineOutputs GetOutputs() {
        StateMachineOutputs copy;
        xQueuePeek(g_outputs_mailbox, &copy, 0);
        return copy;
    }

    /** @brief Records that a task just finished a loop (REQ_TASK_004). */
    inline void CheckIn(TaskId id, uint32_t now_ms) {
        g_check_in_ms[static_cast<size_t>(id)].store(now_ms);
    }

    /** @brief When a task last checked in. */
    inline uint32_t LastCheckIn(TaskId id) { return g_check_in_ms[static_cast<size_t>(id)].load(); }

} // namespace shared
#endif // SHARED_DATA_H
