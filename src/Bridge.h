// Encoder operations shared by the serial command handlers.
#pragma once

#include <stdint.h>

namespace bridge {

// Interpret the stored origin bits without an out-of-range signed conversion.
inline int32_t signedCount(uint32_t value) {
  if (value <= INT32_MAX) return (int32_t)value;
  return -1 - (int32_t)(UINT32_MAX - value);
}

template <typename EncoderType>
bool initEncoder(EncoderType &encoder, uint32_t origin) {
  if (!encoder.init() || !encoder.ready) return false;
  encoder.setOrigin(signedCount(origin));
  return encoder.origin == origin;
}

template <typename EncoderType, typename SerialType>
void sendCount(EncoderType &encoder, SerialType &serial, bool reverse, uint32_t origin) {
  // A rejected stored origin must produce a fault, while still allowing :SO# to recover.
  const bool available = encoder.ready && (!encoder.isAbsolute() || encoder.origin == origin);
  int32_t count = available ? encoder.read() : 0;
  const bool invalid = !available || encoder.errorThresholdExceeded() ||
                       (encoder.isAbsolute() && count == INT32_MAX);
  // Keep the two's-complement wrap value at INT32_MIN; signed negation would overflow.
  if (reverse && count != INT32_MIN) count = -count;
  serial.print(count);
  if (invalid) serial.println("E"); else serial.println();
}

template <typename EncoderType>
bool zeroEncoder(EncoderType &encoder, uint32_t &origin) {
  if (!encoder.ready) return false;
  if (encoder.isAbsolute()) {
    // The absolute driver validates a fresh frame before changing coordinates.
    if (!encoder.zeroAtCurrentPosition()) return false;
    origin = encoder.origin;
    return true;
  }
  if (encoder.errorThresholdExceeded()) return false;
  encoder.write(0);
  origin = 0;
  return true;
}

} // namespace bridge
