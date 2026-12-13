#pragma once
#include <stdint.h>

#define HAS_BISS_C
#define ON 1
#define OFF 0
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
#define IRAM_ATTR
#define ENCODER_ERROR_COUNT_THRESHOLD 20
#define ENCODER_VELOCITY OFF
#define DEBUG OFF
#define VF(x)
#define V(x)
#define VLF(x)
#define VL(x)
#define DF(x)
#define DLF(x)
#define D1(x)
#define DL1(x)
#define bitSet(value, bit) ((value) |= 1UL << (bit))

static uint32_t fakeNow = 100;
static int frameBits[64] = {};
static int frameLength = 0;
static int frameIndex = 0;

// Valid 24-bit frames use a zero CRC supplied by TestBiss::crc6().
// An absent ACK exercises the real failed-frame path.
inline void prepareFrame(uint32_t position, bool valid = true) {
  frameLength = 0;
  frameIndex = 0;
  if (!valid) return;
  frameBits[frameLength++] = 0;
  frameBits[frameLength++] = 1;
  frameBits[frameLength++] = 0;
  for (int bit = 23; bit >= 0; --bit) frameBits[frameLength++] = (position >> bit) & 1U;
  frameBits[frameLength++] = 1;
  frameBits[frameLength++] = 1;
  for (int bit = 0; bit < 6; ++bit) frameBits[frameLength++] = 0;
}

inline uint32_t millis() { return fakeNow; }
inline void pinModeEx2(int, int, int) {}
inline void pinMode(int, int) {}
inline void noInterrupts() {}
inline void interrupts() {}
inline void delayNanoseconds(uint32_t) {}
inline void digitalWriteF(int, int) {}
inline int digitalReadF(int) { return frameIndex < frameLength ? frameBits[frameIndex++] : HIGH; }

class Encoder {
public:
  virtual bool init() { return true; }
  virtual bool isAbsolute() const { return false; }
  bool ready = false;
  int32_t count = 0, index = 0;
  uint32_t origin = 0;
  int axis = 1;
  bool errorThresholdExceeded() { return error > ENCODER_ERROR_COUNT_THRESHOLD; }
protected:
  uint32_t error = 0, warn = 0;
};
