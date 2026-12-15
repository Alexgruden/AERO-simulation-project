// Simple CAN simulator for testing the TSMCU on the bench.
// This ESP32 pretends to be Pac-Man, the BMS, the inverter and the TSMCU's input pins.
// Commands in the serial monitor: s = start button, b = BMS fault, i = IMD fault,
// v = Vicor fault, l = shutdown loop open/closed

#include <Arduino.h>
#include "driver/twai.h"

#define CAN_TX 18
#define CAN_RX 19

// fake inputs to the TSMCU
bool startButton = false;
bool bmsFault = false;
bool imdFault = false;
bool vicorFault = false;
bool loopClosed = true;

// fake pac-man
bool prechargeRequested = false;
bool prechargeDone = false;
unsigned long requestTime = 0;

unsigned long startPressTime = 0;
unsigned long lastInputs = 0;
unsigned long lastBoards = 0;
int lastState = -1;

//function to send a CAN frame
void sendFrame(uint32_t id, uint8_t *data, uint8_t len) {
  twai_message_t msg = {};
  msg.identifier = id;
  msg.data_length_code = len;
  for (int i = 0; i < len; i++) {
    msg.data[i] = data[i];
  }
  twai_transmit(&msg, 0);
}

void setup() {
  Serial.begin(115200);

  // initialize the CAN bus
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)CAN_TX, (gpio_num_t)CAN_RX, TWAI_MODE_NORMAL);
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  // Error handling: if the CAN bus fails to start, print an error and halt the program
  if (twai_driver_install(&g, &t, &f) != ESP_OK || twai_start() != ESP_OK) {
    Serial.println("CAN failed to start, check wiring");
    while (true) {
      delay(1000);
    }
  }
  Serial.println("Simulator ready. s=start b=bms i=imd v=vicor l=loop");
}

void loop() {
  unsigned long now = millis();

  // keyboard commands
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 's') {
      startButton = true;
      startPressTime = now;
      Serial.println("start pressed");
    } else if (c == 'b') {
      bmsFault = !bmsFault;
      Serial.printf("BMS fault: %d\n", bmsFault);
    } else if (c == 'i') {
      imdFault = !imdFault;
      Serial.printf("IMD fault: %d\n", imdFault);
    } else if (c == 'v') {
      vicorFault = !vicorFault;
      Serial.printf("Vicor fault: %d\n", vicorFault);
    } else if (c == 'l') {
      loopClosed = !loopClosed;
      Serial.printf("Loop closed: %d\n", loopClosed);
    }
  }

  // let go of the start button after 200 ms
  if (startButton && now - startPressTime > 200) {
    startButton = false;
  }

  // read what the TSMCU sends
  twai_message_t rx;
  while (twai_receive(&rx, 0) == ESP_OK) {
    if (rx.identifier == 0x101) {  
      // precharge request
      bool req = (rx.data[0] == 1);
      if (req && !prechargeRequested) {
        requestTime = now;
      }
      prechargeRequested = req;
    } else if (rx.identifier == 0x100) {  
      // heartbeat
      if (rx.data[0] != lastState) {
        lastState = rx.data[0];
        Serial.printf("TSMCU state %d, faults 0x%02X%02X\n", rx.data[0], rx.data[2], rx.data[3]);
      }
    }
  }

  // pac-man finishes precharge 1 second after the TSMCU asks
  if (prechargeRequested && loopClosed) {
    if (!prechargeDone && now - requestTime > 1000) {
      prechargeDone = true;
      Serial.println("Pac-Man: precharge done, contactors closed");
    }
  } else {
    prechargeDone = false;
  }

  // input pins every 10 ms
  if (now - lastInputs >= 10) {
    lastInputs = now;

    uint8_t analog[8] = {0}; 
    // pedals and brakes, all 0 mV for now
    sendFrame(0x700, analog, 8);

    uint8_t digital[1];
    digital[0] = startButton | (bmsFault << 1) | (imdFault << 2) | (vicorFault << 3);
    sendFrame(0x701, digital, 1);
  }

  // other boards every 50 ms so the TSMCU doesn't time out
  if (now - lastBoards >= 50) {
    lastBoards = now;

    uint8_t pacman[1];
    pacman[0] = loopClosed | (prechargeDone << 1) | (prechargeDone << 2);
    sendFrame(0x200, pacman, 1);

    uint8_t empty[1] = {0};
    //BMS and inverter are just empty frames
    sendFrame(0x6B0, empty, 0);
    sendFrame(0x300, empty, 0);
}
}