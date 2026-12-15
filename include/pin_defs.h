#pragma once

/**
 * @file pin_defs.h
 * @brief Tractive system pin definitions
 */

#if defined(BOARD_CLASS_ESP32)
// --- Class bench: regular ESP32 dev board (no GPIO above 39, GPIO6-11 are flash) ---
#define PIN_CAN_TX          18
#define PIN_CAN_RX          19
#define PIN_WATCHDOG_INPUT  23
#define PIN_WATCHDOG_OUTPUT 22
#define PIN_PEDAL_0         32 // not read in SIMULATION_MODE
#define PIN_PEDAL_1         33 // not read in SIMULATION_MODE
#define PIN_F_BRAKE         34 // input-only pin, not read in SIMULATION_MODE
#define PIN_R_BRAKE         35 // input-only pin, not read in SIMULATION_MODE
#define PIN_RTD_BUZZER      25
#define PIN_VICOR_ENABLE    26
#define PIN_BRAKE_LIGHT     27
#define PIN_LAMP_CHECK      2  // onboard LED on most dev boards, so the lamp check is visible
#define PIN_FAULT_BMS       13
#define PIN_FAULT_IMD       14
#define PIN_FAULT_VICOR     4
#define PIN_START_BUTTON    21

#else

// --- CAN Bus Pins ---
#define PIN_CAN_TX          41
#define PIN_CAN_RX          42

// --- Watchdog Pins ---
#define PIN_WATCHDOG_INPUT  5
#define PIN_WATCHDOG_OUTPUT 4

// --- Analog Input Pins ---
#define PIN_PEDAL_0         45 // TODO: check with george to confirm which pins are used for the pedal sensors
#define PIN_PEDAL_1         46 // TODO: check with george to confirm which pins are used for the pedal sensors
#define PIN_F_BRAKE         6
#define PIN_R_BRAKE         7

// --- Output Pins ---
#define PIN_RTD_BUZZER      14
#define PIN_VICOR_ENABLE    13
#define PIN_BRAKE_LIGHT     37 // TODO: check with george to confirm which pin is used for the brake light
#define PIN_LAMP_CHECK      36 /** TODO: TBD upon board revision */

// --- FAULT input pins---
#define PIN_FAULT_BMS       15
#define PIN_FAULT_IMD       16
#define PIN_FAULT_VICOR     12

// --- State Machine Inputs ---
#define PIN_START_BUTTON    8

#endif  // BOARD_CLASS_ESP32