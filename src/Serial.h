// Start a UART with pin routing, or a native USB serial port with its own API.
#pragma once

#include "Common.h"

template <typename SerialType>
void beginOnStepSerial(SerialType &serial) {
  serial.begin(SERIAL_BAUD);
  #if defined(ESP8266) && SERIAL_SWAP == ON
    serial.swap();
  #endif
}

#if defined(ESP32)
inline void beginOnStepSerial(HardwareSerial &serial) {
  #if SERIAL_SWAP == ON
    serial.begin(SERIAL_BAUD, SERIAL_8N1, SERIAL_SWAPPED_RX, SERIAL_SWAPPED_TX);
  #else
    serial.begin(SERIAL_BAUD, SERIAL_8N1, SERIAL_RX, SERIAL_TX);
  #endif
}
#endif
