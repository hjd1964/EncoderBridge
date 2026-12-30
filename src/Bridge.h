// Encoder operations shared by the serial command handlers.
#pragma once

#include <stdint.h>
#include "lib/encoder/EncoderConstants.h"

namespace bridge {

// Interpret the stored origin bits without an out-of-range signed conversion.
inline int32_t signedCount(uint32_t value) {
  if (value <= INT32_MAX) return (int32_t)value;
  return -1 - (int32_t)(UINT32_MAX - value);
}

template <typename EncoderType>
bool initEncoder(EncoderType &encoder, uint32_t origin) {
  if (!encoder.init() || !encoder.ready) return false;
  encoder.restoreOriginNative(signedCount(origin));
  return encoder.origin == (encoder.isAbsolute() && origin == (uint32_t)ENCODER_ORIGIN_UNSET ? 0U : origin);
}

template <typename EncoderType, typename SerialType>
void sendCount(EncoderType &encoder, SerialType &serial, bool reverse, uint32_t origin) {
  // Unset or rejected absolute origins must report unavailable; :SO# can establish them.
  const bool available = encoder.ready && (!encoder.isAbsolute() || (origin != (uint32_t)ENCODER_ORIGIN_UNSET && encoder.origin == origin));
  int32_t count = available ? encoder.read() : 0;
  const bool invalid = !available || encoder.errorThresholdExceeded() ||
                       count == ENCODER_POSITION_INVALID;
  // Preserve the invalid-position marker before direction reversal.
  if (reverse && count != ENCODER_POSITION_INVALID) count = -count;
  serial.print(count);
  if (invalid) serial.println("E"); else serial.println();
}

template <typename EncoderType, typename OriginType>
bool zeroEncoder(EncoderType &encoder, OriginType &origin) {
  if (!encoder.ready) return false;
  if (encoder.isAbsolute()) {
    // The absolute driver validates a fresh frame before changing coordinates.
    if (!encoder.zeroAtCurrentPosition()) return false;
    origin = (OriginType)signedCount(encoder.origin);
    return true;
  }
  if (encoder.errorThresholdExceeded()) return false;
  encoder.write(0);
  origin = 0;
  return true;
}

} // namespace bridge
