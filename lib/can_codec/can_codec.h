#ifndef CAN_CODEC_H
#define CAN_CODEC_H

/**
 * @file can_codec.h
 * @brief Packs the TSMCU's CAN frames and unpacks the frames it receives (encode/decode).
 * Removes dependencies to allow for unit testing on native
 */

#include <cstdint>

#include "can_messages.h"
#include "shared_types.h"
#include "state_machine.h"

// control task

/** @brief REQ_SYS_001: state, rolling counter and fault flags (high byte first). */
inline CanFrame EncodeHeartbeat(const StateMachineOutputs& out, uint8_t counter) {
    CanFrame frame = {};
    frame.id = can_id::kTsmcuHeartbeat;
    frame.dlc = 4;
    frame.data[0] = static_cast<uint8_t>(out.state);
    frame.data[1] = counter;
    frame.data[2] = static_cast<uint8_t>(out.faults >> 8);    // high byte
    frame.data[3] = static_cast<uint8_t>(out.faults & 0xFF);  // low byte
    return frame;
}

/** @brief REQ_SS1_002: 1 = precharge and keep the main contactors closed. */
inline CanFrame EncodePrechargeRequest(bool request) {
    CanFrame frame = {};
    frame.id = can_id::kPrechargeRequest;
    frame.dlc = 1;
    frame.data[0] = request ? 1 : 0;
    return frame;
}

/** @brief REQ_SYS_004: inverter enable and torque. Placeholder layout until the inverter manual. */
inline CanFrame EncodeInverterCommand(bool enabled, int16_t torque) {
    CanFrame frame = {};
    frame.id = can_id::kInverterCommand;
    frame.dlc = 3;
    frame.data[0] = enabled ? 1 : 0;
    frame.data[1] = static_cast<uint8_t>(static_cast<uint16_t>(torque) >> 8);
    frame.data[2] = static_cast<uint8_t>(static_cast<uint16_t>(torque) & 0xFF);
    return frame;
}

// CAN Receive task

/** @brief Updates CAN, returns true if anything changed. */
inline bool DecodeBoardFrame(const CanFrame& frame, uint32_t now_ms, CanData& can) {
    switch (frame.id) {
        case can_id::kPacManStatus:
            if (frame.dlc < 1) return false;
            can.pacman = {true, now_ms};
            // Bit flags in byte 0: bit 0 loop closed, bit 1 precharge done, bit 2 main contactors
            can.loop_closed = (frame.data[0] & 0x01) != 0;
            can.precharge_done = (frame.data[0] & 0x02) != 0;
            can.contactors_closed = (frame.data[0] & 0x04) != 0;
            return true;

        case can_id::kBmsPackStatus:
            can.bms = {true, now_ms};  /** TODO: decode once we have the BMS manual */ 
            return true;

        case can_id::kInverterStatus:
            can.inverter = {true, now_ms};  /** TODO: decode once we have the inverter manual */
            return true;

        default:
            return false; // not a message the TSMCU uses, fall back 
    }
}

/** @brief Reads a 2-byte value, high byte first (TBD in the can message list). */
inline uint16_t ReadU16(const uint8_t* bytes) {
    return static_cast<uint16_t>((static_cast<uint16_t>(bytes[0]) << 8) | bytes[1]);
}

/** @brief Updates pins from a simulator frame. Returns true if anything changed. */
inline bool DecodeSimFrame(const CanFrame& frame, PinData& pins) {
    switch (frame.id) {
        case can_id::kSimAnalogInputs:
            if (frame.dlc < 8) return false;
            pins.pedal_0_mv = ReadU16(&frame.data[0]);
            pins.pedal_1_mv = ReadU16(&frame.data[2]);
            pins.front_brake_mv = ReadU16(&frame.data[4]);
            pins.rear_brake_mv = ReadU16(&frame.data[6]);
            return true;

        case can_id::kSimDigitalInputs:
            if (frame.dlc < 1) return false;
            pins.start_button = (frame.data[0] & 0x01) != 0;
            pins.bms_fault = (frame.data[0] & 0x02) != 0;
            pins.insulation_fault = (frame.data[0] & 0x04) != 0;
            pins.vicor_fault = (frame.data[0] & 0x08) != 0;
            return true;

        default:
            return false;
    }
}


// SIMULATION FUNCTIONS

/** @brief Writes a 2-byte value, high byte first. */
inline void WriteU16(uint8_t* bytes, uint16_t value) {
    bytes[0] = static_cast<uint8_t>(value >> 8);
    bytes[1] = static_cast<uint8_t>(value & 0xFF);
}

/** @brief Pedal and brake readings in mV, 2 bytes each */
inline CanFrame EncodeSimAnalog(const PinData& pins) {
    CanFrame frame = {};
    frame.id = can_id::kSimAnalogInputs;
    frame.dlc = 8;
    WriteU16(&frame.data[0], pins.pedal_0_mv);
    WriteU16(&frame.data[2], pins.pedal_1_mv);
    WriteU16(&frame.data[4], pins.front_brake_mv);
    WriteU16(&frame.data[6], pins.rear_brake_mv);
    return frame;
}

/** @brief Start button and fault lines in byte 0. */
inline CanFrame EncodeSimDigital(const PinData& pins) {
    CanFrame frame = {};
    frame.id = can_id::kSimDigitalInputs;
    frame.dlc = 1;
    frame.data[0] = (pins.start_button ? 0x01 : 0) | (pins.bms_fault ? 0x02 : 0) | (pins.insulation_fault ? 0x04 : 0) | (pins.vicor_fault ? 0x08 : 0);
    return frame;
}

/** @brief Pac-Man's status bits (what DecodeBoardFrame reads). */
inline CanFrame EncodePacManStatus(bool loop_closed, bool precharge_done, bool contactors_closed) {
    CanFrame frame = {};
    frame.id = can_id::kPacManStatus;
    frame.dlc = 1;
    frame.data[0] = (loop_closed ? 0x01 : 0) | (precharge_done ? 0x02 : 0) | (contactors_closed ? 0x04 : 0);
    return frame;
}

/** @brief An empty frame that only says "this board is alive" (stand-in for the BMS and inverter). */
inline CanFrame EncodeAlive(uint32_t id) {
    CanFrame frame = {};
    frame.id = id;
    frame.dlc = 0;
    return frame;
}

/** @brief The TSMCU heartbeat, unpacked. */
struct Heartbeat {
    uint8_t state = 0;
    uint8_t counter = 0;
    uint16_t faults = 0;
};

/** @brief Reads a TSMCU heartbeat. Returns false for any other frame. */
inline bool DecodeHeartbeat(const CanFrame& frame, Heartbeat& out) {
    if (frame.id != can_id::kTsmcuHeartbeat || frame.dlc < 4) return false;
    out.state = frame.data[0];
    out.counter = frame.data[1];
    out.faults = ReadU16(&frame.data[2]);
    return true;
}

/** @brief Reads the TSMCU's precharge request. Returns false for any other frame. */
inline bool DecodePrechargeRequest(const CanFrame& frame, bool& request) {
    if (frame.id != can_id::kPrechargeRequest || frame.dlc < 1) return false;
    request = frame.data[0] != 0;
    return true;
}

#endif  // CAN_CODEC_H
