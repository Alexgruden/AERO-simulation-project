#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

/**
 * @file state_machine.h
 * @brief Tractive system startup sequence (rulebook EV7.8, Figure 41)
 */

#include <cstdint>

/**
 * @enum SystemState
 * @brief Represents the different states of the system.
 * 
 * The states include:
 * State = 0 - kTractiveSystemOff: The system is checking for faults and Ensuring responses from each board.
 * State = 1 - kPrecharge: The system is precharging and ensuring that the system is ready to drive. Timeout on precharge triggers state reset.
 * State = 2 - kReadyToDrive: The system closes main contactors. The system is ready to drive and waits for driver input. 
 * State = 3 - kDrive: The start button will enable the inverter. The system is in drive mode and the driver can control the vehicle. 
 */
enum class SystemState : uint8_t {
    kTractiveSystemOff = 0,
    kPrecharge = 1,
    kReadyToDrive = 2,
    kDrive = 3
};

// Timing constants which can be changed regardless of the logic they use.

/** @brief How long Pac-Man has to report precharge done (REQ_SS1_003). */
constexpr uint32_t kPrechargeTimeoutMs = 3500;
/** @brief How long the ready-to-drive buzzer sounds (REQ_SS3_002, rules allow 1-3 s, EV9.4). */
constexpr uint32_t kBuzzerDurationMs = 2000;
/** @brief How long a board can go unheard before it counts as a fault (REQ_SYS_003). TBD. */
constexpr uint32_t kBoardTimeoutMs = 500;
/** @brief Message age used for a board that has not been heard from since boot. */
constexpr uint32_t kNeverHeard = UINT32_MAX;


/**
 * @brief Bit flags for each kind of fault (REQ_SYS_003).
 *
 * The flags are combined into one uint16_t so the heartbeat can report exactly what is wrong.
 */
namespace fault {
    constexpr uint16_t kNone = 0; // All bits off, no faults active
    constexpr uint16_t kBms = 1u << 0; //< BMS fault line active
    constexpr uint16_t kInsulation = 1u << 1; //< Insulation monitoring device fault line active
    constexpr uint16_t kVicor = 1u << 2; //< Vicor fault line active (states 2 and 3 only)
    constexpr uint16_t kPacManTimeout = 1u << 3; //< Pac-Man not heard within kBoardTimeoutMs
    constexpr uint16_t kBmsTimeout = 1u << 4; //< BMS not heard within kBoardTimeoutMs
    constexpr uint16_t kInverterTimeout = 1u << 5; //< Inverter not heard within kBoardTimeoutMs
    constexpr uint16_t kLoopOpen = 1u << 6; //< Pac-Man reports the shutdown loop open
    constexpr uint16_t kContactorsOpen = 1u << 7; //< Pac-Man reports the main contactors open
    constexpr uint16_t kPrechargeTimeout = 1u << 8; //< Precharge did not finish in time
}  // namespace fault


/**
 * @brief All info the state machine needs to decide the next state, gathered by the tasks.
 */
struct StateMachineInputs {
    uint32_t now_ms = 0;  // Time since boot in milliseconds.

    // Fault lines
    bool bms_fault = false; // BMS fault line
    bool insulation_fault = false; // Insulation monitoring device fault line
    bool vicor_fault = false; // Vicor fault line

    // Time since each board was last heard on CAN
    uint32_t pacman_age_ms = kNeverHeard;
    uint32_t bms_age_ms = kNeverHeard;
    uint32_t inverter_age_ms = kNeverHeard;

    // Latest Pac-Man status.
    bool loop_closed = false; // Shutdown loop closed (tractive system master switch on)
    bool precharge_done = false; // Precharge finished
    bool contactors_closed = false; // Main contactors closed

    bool start_button = false;  // Start button level: true = pressed
};

/**
 * @brief What the rest of the firmware should do this cycle.
 */
struct StateMachineOutputs {
    SystemState state = SystemState::kTractiveSystemOff;
    bool request_tractive_system = false; // Requestion Pac-Man to precharge and keep contactors closed (states 1-3). Over Can
    bool buzzer_on = false; //Drive RTD_BUZZER high when reaching state 3
    bool inverter_enabled = false;  // Send the inverter enable. When false, send zero torque with the inverter disabled (REQ_SYS_004).
    uint16_t faults = fault::kNone;  ///< Active fault flags this cycle (for the heartbeat)
};

/**
 * @brief The tractive system state machine (Figure 41).
 *
 * Call Update() once per control cycle. Starts in kTractiveSystemOff (REQ_BOOT_006).
 */
class StateMachine {
   public:
    /**
     * @brief Runs one cycle: checks faults, moves to the next state if needed, returns outputs.
     * @param in The latest inputs gathered by the tasks.
     * @return What the firmware should do this cycle.
     */
    StateMachineOutputs Update(const StateMachineInputs& in);

    /** @brief The current state. */
    SystemState state() const { return state_; }

   private:
    void EnterState(SystemState next, uint32_t now_ms);
    uint16_t CheckFaults(const StateMachineInputs& in) const;

    // REQ_BOOT_006
    // All members of the class below use_ as a postfix to indicated that they will stay alive as long as the state machine is alive. 
    // They are not reset when the state machine transitions to a new state. This is google style guide for naming class members.
    SystemState state_ = SystemState::kTractiveSystemOff;  
    uint32_t state_entry_ms_ = 0;

    // Starts as "pressed" so a button that is stuck or held at power-up has to be released before
    // it can count as a press (EV7.7: the start action can't be left "on").
    bool start_was_pressed_ = true;

    // Draft decision (not yet in requirements.md): after a precharge timeout, wait for the shutdown
    // loop to open and close again before retrying, so a failing precharge isn't retried forever.
    bool precharge_locked_out_ = false;

    // Draft decision (not yet in requirements.md): after a Vicor fault, wait for the shutdown
    // loop to open and close again before retrying, so a failing Vicor isn't retried forever.
    bool vicor_locked_out_ = false;  // set by a Vicor fault, cleared when the shutdown loop opens
};

#endif // STATE_MACHINE_H
