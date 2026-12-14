#include <unity.h>

#include <initializer_list>

#include "can_codec.h"

void setUp() {}
void tearDown() {}

// Helpers 

/** @brief A frame with the given ID and bytes. dlc is set to the number of bytes passed. */
static CanFrame MakeFrame(uint32_t id, std::initializer_list<uint8_t> bytes) {
    CanFrame frame = {};
    frame.id = id;
    for (uint8_t b : bytes) {
        frame.data[frame.dlc++] = b;
    }
    return frame;
}

// Sent by the TSMCU 
void test_REQ_SYS_001_heartbeat_layout() {
    StateMachineOutputs out;
    out.state = SystemState::kReadyToDrive;
    // High and low byte faults
    out.faults = fault::kBms | fault::kPrechargeTimeout;
    const CanFrame frame = EncodeHeartbeat(out, 7);
    TEST_ASSERT_EQUAL_HEX32(can_id::kTsmcuHeartbeat, frame.id);
    TEST_ASSERT_EQUAL_UINT8(4, frame.dlc);
    // State and rolling counter
    TEST_ASSERT_EQUAL_UINT8(2, frame.data[0]);
    TEST_ASSERT_EQUAL_UINT8(7, frame.data[1]);
    // Low and High Fault bytes
    TEST_ASSERT_EQUAL_HEX8(0x01, frame.data[2]);
    TEST_ASSERT_EQUAL_HEX8(0x01, frame.data[3]);
}

void test_REQ_SS1_002_precharge_request_byte() {
    const CanFrame on = EncodePrechargeRequest(true);
    TEST_ASSERT_EQUAL_HEX32(can_id::kPrechargeRequest, on.id);
    TEST_ASSERT_EQUAL_UINT8(1, on.dlc);
    TEST_ASSERT_EQUAL_UINT8(1, on.data[0]);
    TEST_ASSERT_EQUAL_UINT8(0, EncodePrechargeRequest(false).data[0]);
}

void test_REQ_SYS_004_inverter_command_disabled_is_zero() {
    const CanFrame frame = EncodeInverterCommand(false, 0);
    TEST_ASSERT_EQUAL_HEX32(can_id::kInverterCommand, frame.id);
    TEST_ASSERT_EQUAL_UINT8(0, frame.data[0]);
    TEST_ASSERT_EQUAL_UINT8(0, frame.data[1]);
    TEST_ASSERT_EQUAL_UINT8(0, frame.data[2]);
}

void test_REQ_SYS_004_inverter_command_negative_torque_high_byte_first() {
    const CanFrame frame = EncodeInverterCommand(true, -2);  // -2 is 0xFFFE
    TEST_ASSERT_EQUAL_UINT8(1, frame.data[0]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, frame.data[1]);
    TEST_ASSERT_EQUAL_HEX8(0xFE, frame.data[2]);
}

// Received by the TSMCU

void test_REQ_TASK_002_pacman_status_bits() {
    CanData can;
    TEST_ASSERT_TRUE(DecodeBoardFrame(MakeFrame(can_id::kPacManStatus, {0x05}), 123, can));
    TEST_ASSERT_TRUE(can.pacman.heard);
    TEST_ASSERT_EQUAL_UINT32(123, can.pacman.last_heard_ms);
    //Bits 0, 1, 2
    TEST_ASSERT_TRUE(can.loop_closed);
    TEST_ASSERT_FALSE(can.precharge_done);
    TEST_ASSERT_TRUE(can.contactors_closed);
}

void test_REQ_TASK_002_empty_pacman_frame_is_ignored() {
    CanData can;
    TEST_ASSERT_FALSE(DecodeBoardFrame(MakeFrame(can_id::kPacManStatus, {}), 123, can));
    TEST_ASSERT_FALSE(can.pacman.heard);
}

void test_REQ_TASK_002_bms_and_inverter_marked_heard() {
    CanData can;
    TEST_ASSERT_TRUE(DecodeBoardFrame(MakeFrame(can_id::kBmsPackStatus, {}), 200, can));
    TEST_ASSERT_TRUE(DecodeBoardFrame(MakeFrame(can_id::kInverterStatus, {}), 300, can));
    TEST_ASSERT_TRUE(can.bms.heard);
    TEST_ASSERT_EQUAL_UINT32(200, can.bms.last_heard_ms);
    TEST_ASSERT_TRUE(can.inverter.heard);
    TEST_ASSERT_EQUAL_UINT32(300, can.inverter.last_heard_ms);
}

void test_REQ_TASK_002_unknown_id_is_ignored() {
    CanData can;
    TEST_ASSERT_FALSE(DecodeBoardFrame(MakeFrame(0x7FF, {0xFF}), 123, can));
    TEST_ASSERT_FALSE(can.pacman.heard);
    TEST_ASSERT_FALSE(can.loop_closed);
}

void test_sim_analog_values_high_byte_first() {
    PinData pins;
    // Expected sensor readings in millivolts, high byte first:
    // 0x05DC = 1500, 0x0064 = 100, 0x0BB8 = 3000, 0x0000 = 0
    const CanFrame frame = MakeFrame(can_id::kSimAnalogInputs, {0x05, 0xDC, 0x00, 0x64, 0x0B, 0xB8, 0x00, 0x00});
    TEST_ASSERT_TRUE(DecodeSimFrame(frame, pins));
    TEST_ASSERT_EQUAL_UINT16(1500, pins.pedal_0_mv);
    TEST_ASSERT_EQUAL_UINT16(100, pins.pedal_1_mv);
    TEST_ASSERT_EQUAL_UINT16(3000, pins.front_brake_mv);
    TEST_ASSERT_EQUAL_UINT16(0, pins.rear_brake_mv);
}

void test_sim_analog_short_frame_is_ignored() {
    PinData pins;
    TEST_ASSERT_FALSE(DecodeSimFrame(MakeFrame(can_id::kSimAnalogInputs, {0x05, 0xDC}), pins));
    TEST_ASSERT_EQUAL_UINT16(0, pins.pedal_0_mv);
}

void test_sim_digital_bits() {
    PinData pins;
    TEST_ASSERT_TRUE(DecodeSimFrame(MakeFrame(can_id::kSimDigitalInputs, {0x09}), pins));
    // Bits 0, 1, 2, 3, 4
    TEST_ASSERT_TRUE(pins.start_button);
    TEST_ASSERT_FALSE(pins.bms_fault);
    TEST_ASSERT_FALSE(pins.insulation_fault);
    TEST_ASSERT_TRUE(pins.vicor_fault);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_REQ_SYS_001_heartbeat_layout);
    RUN_TEST(test_REQ_SS1_002_precharge_request_byte);
    RUN_TEST(test_REQ_SYS_004_inverter_command_disabled_is_zero);
    RUN_TEST(test_REQ_SYS_004_inverter_command_negative_torque_high_byte_first);
    RUN_TEST(test_REQ_TASK_002_pacman_status_bits);
    RUN_TEST(test_REQ_TASK_002_empty_pacman_frame_is_ignored);
    RUN_TEST(test_REQ_TASK_002_bms_and_inverter_marked_heard);
    RUN_TEST(test_REQ_TASK_002_unknown_id_is_ignored);
    RUN_TEST(test_sim_analog_values_high_byte_first);
    RUN_TEST(test_sim_analog_short_frame_is_ignored);
    RUN_TEST(test_sim_digital_bits);
    return UNITY_END();
}
