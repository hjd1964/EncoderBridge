#pragma once

#define EB_ENCODER_SUPPORTED(e) ((e) == OFF || (e) == AB || (e) == AB_ESP32 || \
  (e) == CW_CCW || (e) == PULSE_DIR || (e) == AS37_H39B_B || \
  (e) == JTW_24BIT || (e) == JTW_26BIT || (e) == LIKA_ASC85)

#if !EB_ENCODER_SUPPORTED(AXIS1_ENCODER) || !EB_ENCODER_SUPPORTED(AXIS2_ENCODER)
  #error "Unsupported AXIS1_ENCODER or AXIS2_ENCODER selection"
#endif
#undef EB_ENCODER_SUPPORTED

#if (AXIS1_ENCODER_REVERSE != OFF && AXIS1_ENCODER_REVERSE != ON) || \
    (AXIS2_ENCODER_REVERSE != OFF && AXIS2_ENCODER_REVERSE != ON)
  #error "AXISn_ENCODER_REVERSE must be OFF or ON"
#endif
#if SERIAL_SWAP != OFF && SERIAL_SWAP != ON
  #error "SERIAL_SWAP must be OFF or ON"
#endif
#if SERIAL_SWAP == ON && !defined(ESP32) && !defined(ESP8266)
  #error "SERIAL_SWAP is supported only on ESP32/ESP8266"
#endif
#if defined(ESP32) && SERIAL_SWAP == ON && (!defined(SERIAL_SWAPPED_RX) || !defined(SERIAL_SWAPPED_TX))
  #error "Define SERIAL_SWAPPED_RX and SERIAL_SWAPPED_TX for this ESP32 target"
#endif
#if SERIAL_BAUD <= 0
  #error "SERIAL_BAUD must be positive"
#endif
#if DEBUG != OFF && DEBUG != ON && DEBUG != VERBOSE && DEBUG != PROFILER
  #error "DEBUG must be OFF, ON, VERBOSE, or PROFILER"
#endif
#if DEBUG != OFF
  #if SERIAL_DEBUG_BAUD <= 0
    #error "SERIAL_DEBUG_BAUD must be positive"
  #endif
  static_assert(static_cast<const void *>(&SERIAL_DEBUG) != static_cast<const void *>(&SERIAL_ONSTEP),
                "SERIAL_DEBUG must differ from SERIAL_ONSTEP to keep encoder replies clean");
#endif

#if AXIS1_ENCODER == AB_ESP32 || AXIS2_ENCODER == AB_ESP32
  #if !defined(ESP32) || !defined(SOC_PCNT_SUPPORTED) || !SOC_PCNT_SUPPORTED
    #error "AB_ESP32 requires ESP32 PCNT hardware; use AB on this target"
  #endif
#endif

#if AXIS1_ENCODER != OFF
  #if !defined(AXIS1_ENCODER_A_PIN) || !defined(AXIS1_ENCODER_B_PIN)
    #error "Define AXIS1_ENCODER_A_PIN and AXIS1_ENCODER_B_PIN for this board"
  #else
    static_assert(AXIS1_ENCODER_A_PIN >= 0 && AXIS1_ENCODER_B_PIN >= 0 &&
                  AXIS1_ENCODER_A_PIN != AXIS1_ENCODER_B_PIN, "Axis1 needs two distinct encoder pins");
  #endif
#endif
#if AXIS2_ENCODER != OFF
  #if !defined(AXIS2_ENCODER_A_PIN) || !defined(AXIS2_ENCODER_B_PIN)
    #error "Define AXIS2_ENCODER_A_PIN and AXIS2_ENCODER_B_PIN for this board"
  #else
    static_assert(AXIS2_ENCODER_A_PIN >= 0 && AXIS2_ENCODER_B_PIN >= 0 &&
                  AXIS2_ENCODER_A_PIN != AXIS2_ENCODER_B_PIN, "Axis2 needs two distinct encoder pins");
  #endif
#endif
#if AXIS1_ENCODER != OFF && AXIS2_ENCODER != OFF && \
    defined(AXIS1_ENCODER_A_PIN) && defined(AXIS1_ENCODER_B_PIN) && \
    defined(AXIS2_ENCODER_A_PIN) && defined(AXIS2_ENCODER_B_PIN)
  static_assert(AXIS1_ENCODER_A_PIN != AXIS2_ENCODER_A_PIN && AXIS1_ENCODER_A_PIN != AXIS2_ENCODER_B_PIN &&
                AXIS1_ENCODER_B_PIN != AXIS2_ENCODER_A_PIN && AXIS1_ENCODER_B_PIN != AXIS2_ENCODER_B_PIN,
                "Axes must not share encoder pins");
#endif

#if defined(ESP32)
  #include <driver/gpio.h>
  #if SERIAL_SWAP == ON
    static_assert(GPIO_IS_VALID_GPIO(SERIAL_SWAPPED_RX) && GPIO_IS_VALID_OUTPUT_GPIO(SERIAL_SWAPPED_TX),
                  "Invalid ESP32 swapped serial pins");
  #else
    static_assert(GPIO_IS_VALID_GPIO(SERIAL_RX) && GPIO_IS_VALID_OUTPUT_GPIO(SERIAL_TX),
                  "Invalid ESP32 serial pins");
  #endif
  #if AXIS1_ENCODER != OFF && defined(AXIS1_ENCODER_A_PIN) && defined(AXIS1_ENCODER_B_PIN)
    static_assert(GPIO_IS_VALID_GPIO(AXIS1_ENCODER_A_PIN) && GPIO_IS_VALID_GPIO(AXIS1_ENCODER_B_PIN),
                  "Invalid ESP32 Axis1 encoder pins");
    #if AXIS1_ENCODER >= AS37_H39B_B
      static_assert(GPIO_IS_VALID_OUTPUT_GPIO(AXIS1_ENCODER_A_PIN), "Axis1 BiSS-C clock pin must support output");
    #endif
  #endif
  #if AXIS2_ENCODER != OFF && defined(AXIS2_ENCODER_A_PIN) && defined(AXIS2_ENCODER_B_PIN)
    static_assert(GPIO_IS_VALID_GPIO(AXIS2_ENCODER_A_PIN) && GPIO_IS_VALID_GPIO(AXIS2_ENCODER_B_PIN),
                  "Invalid ESP32 Axis2 encoder pins");
    #if AXIS2_ENCODER >= AS37_H39B_B
      static_assert(GPIO_IS_VALID_OUTPUT_GPIO(AXIS2_ENCODER_A_PIN), "Axis2 BiSS-C clock pin must support output");
    #endif
  #endif
#endif
