// Bissc.host.cpp/.h are prepared from production sources by prepare-bissc-tests.ps1.
// Only Arduino includes are substituted; the driver and bitbang logic are unchanged.
#if defined(_MSC_VER)
  #pragma warning(push)
  #pragma warning(disable: 4458) // Driver output parameters share the inherited count name.
#endif
#include "Bissc.host.cpp"
#if defined(_MSC_VER)
  #pragma warning(pop)
#endif
#define main runBridgeTests
#include "Bridge.test.cpp"
#undef main

class TestBiss : public Bissc {
public:
  TestBiss() { encoderBits = 24; maPin = 0; sloPin = 1; }
  int32_t cachedCount() const { return lastValidCount; }
  uint32_t cachedTime() const { return lastValidTime; }
  int32_t trackedTurns() const { return countTurns; }
  int32_t previousSingleCount() const { return lastCountSingleTurn; }
  bool firstReading() const { return firstCall; }
protected:
  uint8_t crc6(uint64_t) override { return 0; }
};

int main() {
  const int bridgeResult = runBridgeTests();
  if (bridgeResult) return bridgeResult;
  static_assert(BISSC_SINGLE_TURN == ON && BISSC_SINGLE_TURN_STRICT == ON,
                "These tests preserve the default strict single-turn configuration");
  constexpr int32_t half = 1 << 23;
  constexpr int32_t rawOffset = 4001; // Includes a remainder with divisors 2, 4, and 8.
  #ifdef BISSC_RESOLUTION_DIVISOR
    constexpr int32_t divisor = BISSC_RESOLUTION_DIVISOR;
  #else
    constexpr int32_t divisor = 1;
  #endif

  bridge::AbsoluteEncoder<TestBiss> encoder;
  uint32_t savedOrigin = 100;
  prepareFrame(half + rawOffset);
  assert(bridge::initEncoder(encoder, savedOrigin));
  prepareFrame(half + rawOffset);
  assert(encoder.read() == (rawOffset + 100) / divisor);
  encoder.index = 12;
  const int32_t cachedCount = encoder.cachedCount();
  const uint32_t cachedTime = encoder.cachedTime();
  const int32_t previousSingleCount = encoder.previousSingleCount();

  // Failure must preserve coordinates and the recovery cache within the valid range.
  prepareFrame(0, false);
  assert(!bridge::zeroEncoder(encoder, savedOrigin));
  assert(savedOrigin == 100 && encoder.origin == 100 && encoder.index == 12);
  assert(encoder.cachedCount() == cachedCount && encoder.cachedTime() == cachedTime);
  assert(encoder.previousSingleCount() == previousSingleCount && !encoder.firstReading());
  assert(encoder.trackedTurns() == 0);
  prepareFrame(half + rawOffset);
  frameBits[frameLength - 1] = 1; // A complete frame with a bad CRC must also leave state alone.
  assert(!bridge::zeroEncoder(encoder, savedOrigin));
  assert(savedOrigin == 100 && encoder.origin == 100 && encoder.index == 12);
  assert(encoder.cachedCount() == cachedCount && encoder.cachedTime() == cachedTime);

  prepareFrame(half + rawOffset);
  assert(bridge::zeroEncoder(encoder, savedOrigin));
  assert(savedOrigin == (uint32_t)-rawOffset && encoder.index == 0);
  assert(encoder.cachedCount() == INT32_MAX);
  // An immediate failed read must not revive the count from before zeroing.
  prepareFrame(0, false);
  SerialMock failedReply;
  bridge::sendCount(encoder, failedReply, false, savedOrigin);
  assert(failedReply.output == "2147483647E\r\n");
  prepareFrame(half + rawOffset);
  assert(encoder.read() == 0);
  fakeNow += 3;
  prepareFrame(half + rawOffset + 100);
  assert(encoder.read() == 100 / divisor && encoder.trackedTurns() == 0);

  // Native position zero needs exactly +half as its origin, still within the limit.
  prepareFrame(0);
  assert(bridge::zeroEncoder(encoder, savedOrigin));
  assert(savedOrigin == (uint32_t)half);
  prepareFrame(0);
  assert(encoder.read() == 0 && encoder.trackedTurns() == 0);
  const int32_t endpointCache = encoder.cachedCount();
  encoder.setOrigin(half + 1);
  assert(encoder.origin == (uint32_t)half && encoder.cachedCount() == endpointCache);
  encoder.setOrigin(-half - 1);
  assert(encoder.origin == (uint32_t)half && encoder.cachedCount() == endpointCache);

  // Direct origin changes also discard old-coordinate cache data without consuming I/O.
  prepareFrame(half);
  encoder.setOrigin(0);
  assert(frameIndex == 0 && encoder.cachedCount() == INT32_MAX);
  prepareFrame(0, false);
  assert(encoder.read() == INT32_MAX);
  prepareFrame(half);
  assert(encoder.read() == 0);

  prepareFrame(2U * half - 1U);
  assert(bridge::zeroEncoder(encoder, savedOrigin));
  assert(savedOrigin == (uint32_t)(1 - half));
  prepareFrame(2U * half - 1U);
  assert(encoder.read() == 0);
  fakeNow += 3;
  prepareFrame(2U * half - 101U);
  assert(encoder.read() == -100 / divisor && encoder.trackedTurns() == 0);
  return 0;
}
