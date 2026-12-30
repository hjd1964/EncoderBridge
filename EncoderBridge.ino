// Encoder Serial Bridge

// Firmware version ----------------------------------------------------------------------------------------------------------------
#define FirmwareName                "EncoderBridge"
#define FirmwareVersionMajor        1
#define FirmwareVersionMinor        2      // minor version 00 to 99
#define FirmwareVersionPatch        "h"    // for example major.minor patch: 10.03c

#include "src/Common.h"
#include "src/Bridge.h"
#include "src/Serial.h"

#include "src/lib/nv/Nv.h"
#include "src/lib/encoder/Encoder.h"
#include "src/lib/tasks/OnTask.h"

#if AXIS1_ENCODER == AB
  Quadrature encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == AB_ESP32
  QuadratureEsp32 encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == CW_CCW
  CwCcw encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == PULSE_DIR
  PulseDir encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == AS37_H39B_B
  As37h39bb encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == JTW_24BIT
  Jtw24 encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == JTW_26BIT
  Jtw26 encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#elif AXIS1_ENCODER == LIKA_ASC85
  LikaAsc85 encAxis1(1, AXIS1_ENCODER_A_PIN, AXIS1_ENCODER_B_PIN);
#endif

#if AXIS2_ENCODER == AB
  Quadrature encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == AB_ESP32
  QuadratureEsp32 encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == CW_CCW
  CwCcw encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == PULSE_DIR
  PulseDir encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == AS37_H39B_B
  As37h39bb encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == JTW_24BIT
  Jtw24 encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == JTW_26BIT
  Jtw26 encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#elif AXIS2_ENCODER == LIKA_ASC85
  LikaAsc85 encAxis2(2, AXIS2_ENCODER_A_PIN, AXIS2_ENCODER_B_PIN);
#endif

#define EncoderSettingsSize 72
typedef struct EncoderAxis {
  int32_t zero;
  uint32_t index;
  int32_t diffTo;
  double ticksPerDeg;
  int16_t reverse;
} EncoderAxis;

typedef struct EncoderSettings {
    bool autoSync;
    EncoderAxis axis1;
    EncoderAxis axis2;
} EncoderSettings;

static_assert(sizeof(EncoderSettings) <= EncoderSettingsSize, "EncoderSettings exceeds its NV record size");

EncoderSettings settings = {
  false,
  {(int32_t)(AXIS1_ENCODER_ORIGIN == 0 ? ENCODER_ORIGIN_UNSET : AXIS1_ENCODER_ORIGIN), 0, 0, 0, AXIS1_ENCODER_REVERSE},
  {(int32_t)(AXIS2_ENCODER_ORIGIN == 0 ? ENCODER_ORIGIN_UNSET : AXIS2_ENCODER_ORIGIN), 0, 0, 0, AXIS2_ENCODER_REVERSE}
};

bool nvSettingsReady = false;

bool flushEncoderSettings() {
  auto &device = nv().active();
  if (device.commit() != NvDevice::IoStatus::Ok) return false;
  // Drain cached EEPROM/FRAM writes while keeping encoder tasks running.
  const uint32_t startMs = millis();
  while (!device.commitDone() && (uint32_t)(millis() - startMs) < 10000UL) {
    nv().poll();
    tasks.yield();
  }
  return device.commitDone();
}

bool saveEncoderSettings() {
  if (!nvSettingsReady) return false;
  if (nv().kv().put(NV_ENCODER_SETTINGS_KEY, settings) != KvPartition::Status::Ok) return false;
  return flushEncoderSettings();
}

bool initEncoderSettings() {
  if (!nv().init()) return false;

  auto &volume = nv().volume();
  // KV16 and KV32 have different on-device layouts.
  const uint16_t storageVersion = NV_ENCODER_STORAGE_VERSION * 2 + (NV_USE_KV32 == ON);
  const auto mountStatus = volume.mount("EncoderBridge", storageVersion);
  if (mountStatus == NvVolume::Status::Unformatted) {
    VLF("MSG: NV, formatting EncoderBridge settings volume");
    if (volume.formatBegin("EncoderBridge", storageVersion) != NvVolume::Status::Ok ||
        !volume.formatAddPartition("KV", 512) ||
        volume.formatCommit() != NvVolume::Status::Ok ||
        volume.mount("EncoderBridge", storageVersion) != NvVolume::Status::Ok) return false;
  } else if (mountStatus != NvVolume::Status::Ok) {
    return false;
  }

  if (nv().kv().init(volume, "KV") != KvPartition::Status::Ok) return false;
  const auto settingsStatus = nv().kv().get(NV_ENCODER_SETTINGS_KEY, settings);
  if (settingsStatus == KvPartition::Status::Ok) return true;
  if (settingsStatus != KvPartition::Status::NotFound && settingsStatus != KvPartition::Status::Corrupt) return false;

  VLF("MSG: NV, writing default encoder settings");
  if (nv().kv().put(NV_ENCODER_SETTINGS_KEY, settings) != KvPartition::Status::Ok) return false;
  return flushEncoderSettings();
}

void setup() {
  #if DEBUG != OFF
    SERIAL_DEBUG.begin(SERIAL_DEBUG_BAUD);
  #endif

  delay(2000);

  VLF("");
  VF("MSG: EncoderBridge, version "); V(FirmwareVersionMajor); V("."); V(FirmwareVersionMinor); VL(FirmwareVersionPatch);

  // start low level hardware
  VLF("MSG: Setup, HAL initalize");
  HAL_INIT();
  nvSettingsReady = initEncoderSettings();
  #if NV_DRIVER != OFF
    if (!nvSettingsReady) { DLF("WRN: NV, settings storage unavailable"); }
  #endif

  #if AXIS1_ENCODER != OFF
    if (!bridge::initEncoder(encAxis1, settings.axis1.zero)) { DLF("ERR: Encoder Axis1 initialization failed"); }
  #endif

  #if AXIS2_ENCODER != OFF
    if (!bridge::initEncoder(encAxis2, settings.axis2.zero)) { DLF("ERR: Encoder Axis2 initialization failed"); }
  #endif

  beginOnStepSerial(SERIAL_ONSTEP);
}

void loop() {
  tasks.yield();

  static char c3 = -1;
  static char c2 = -1;
  static char c1 = -1;
  static char c = -1;

  if (SERIAL_ONSTEP.available()) {
    c3 = c2;
    c2 = c1;
    c1 = c;
    c = SERIAL_ONSTEP.read();

    #if AXIS1_ENCODER != OFF
      if (c == '1') {
        bridge::sendCount(encAxis1, SERIAL_ONSTEP, AXIS1_ENCODER_REVERSE == ON, settings.axis1.zero);
      }
    #endif

    #if AXIS2_ENCODER != OFF
      if (c == '2') {
        bridge::sendCount(encAxis2, SERIAL_ONSTEP, AXIS2_ENCODER_REVERSE == ON, settings.axis2.zero);
      }
    #endif

    if (c3 == ':' && c2 == 'S' && c1 == 'O' && c == '#') {
      bool changed = false;
      #if AXIS1_ENCODER != OFF
        if (bridge::zeroEncoder(encAxis1, settings.axis1.zero)) changed = true;
        else { DLF("ERR: Encoder Axis1 zero failed"); }
      #endif

      #if AXIS2_ENCODER != OFF
        if (bridge::zeroEncoder(encAxis2, settings.axis2.zero)) changed = true;
        else { DLF("ERR: Encoder Axis2 zero failed"); }
      #endif

      #if NV_DRIVER != OFF
        if (changed && !saveEncoderSettings()) { DLF("ERR: NV, failed to save encoder settings"); }
      #else
        (void)changed;
      #endif
    }

  }
}
