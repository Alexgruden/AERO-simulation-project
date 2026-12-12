#ifndef CAN_MESSAGES_H
#define CAN_MESSAGES_H

/**
 * @file can_messages.h
 * @brief CAN message IDs. 0x1__ = TSMCU sends, 0x2__ = Pac-Man,
 *  0x3__ = inverter, 0x7__ = simulator, plus 0x6B0 from last year
 *
 * PLACEHOLDERS: every ID and byte layout below is TBD until the DBC file is written and agreed
 * with Pac-Man's firmware writer and the team. Only kBmsPackStatus comes from last year's code.
 */

#include <cstdint>

namespace can_id {
    // Sent by the TSMCU
    /** @brief Byte 0 state, byte 1 rolling counter, bytes 2-3 fault flags (high byte first). */
    constexpr uint32_t kTsmcuHeartbeat = 0x100;
    /** @brief Byte 0: 1 = precharge and keep the main contactors closed. */
    constexpr uint32_t kPrechargeRequest = 0x101;
    /** @brief Placeholder: the real messages come from the DTI HV550 CAN manual. */
    constexpr uint32_t kInverterCommand = 0x102;

    // Received by the TSMCU
    /** @brief Byte 0: bit 0 loop closed, bit 1 precharge done, bit 2 main contactors closed. */
    constexpr uint32_t kPacManStatus = 0x200;
    /** @brief Orion BMS II pack current, voltage and state of charge (used by last year's code). */
    constexpr uint32_t kBmsPackStatus = 0x6B0;
    /** @brief Placeholder: from the DTI HV550 CAN manual. */
    constexpr uint32_t kInverterStatus = 0x300;

    //  Simulation only
    /** @brief Bytes 0-1 pedal 0, 2-3 pedal 1, 4-5 front brake, 6-7 rear brake, in mV, high byte first.
     */
    constexpr uint32_t kSimAnalogInputs = 0x700;
    /** @brief Byte 0: bit 0 start, bit 1 BMS fault, bit 2 insulation fault, bit 3 Vicor fault. */
    constexpr uint32_t kSimDigitalInputs = 0x701;
}  // namespace can_id

#endif // CAN_MESSAGES_H
