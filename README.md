# OnStepX Encoder Bridge

# Important Note

This is an Serial interface Encoder Bridge for OnStepX.

# Installing the board Platform for your hardware
Before you can flash the firmware on your ESP8266 or ESP32 device, you need to install the ESP8266 OR ESP32
platform for the Arduino IDE.  If using an Arduino M0 or Teensy you don't need to perform this step.  For the
Teensy's you instead need to install the Teensyduino.exe package to add support to the Arduino IDE.

Under the menu File->Preferences open the dialog and add this line in the additional "Boards Manager" area:
  http://arduino.esp8266.com/stable/package_esp8266com_index.json,https://dl.espressif.com/dl/package_esp32_index.json


Then, from the "Tools, Boards, Boards Manager" menu select and install the ESP8266, ESP32, etc. as required.  

# Flashing The Encoder Bridge
The exact flashing procedure depends on which device you will be using.

In the Arduino IDE, pick your device from "Tools, Boards" menu.

Most devices have a USB port you plug into then a virtual serial port appears, direct the Arduino IDE to use that serial port and upload.  Be sure the device is not electrically connected to anything but the USB cable when it is plugged in.

# Using the EncoderBridge (EB)
EncoderBridge tracks Axis1 and optionally Axis2 encoders and returns their counts
to OnStepX. Send `1` or `2` at `SERIAL_BAUD` to request the corresponding enabled
axis. Each reply is a signed decimal count followed by CR/LF. An `E` suffix
marks failed encoder initialization, an unavailable absolute reading, or an
exceeded error threshold. A disabled axis does not reply. Warning counts remain
inside the encoder driver; the bridge does not send a separate `W` suffix.

In OnStepX, select `AXISn_ENCODER SERIAL_BRIDGE` and configure `SERIAL_ENCODER`
(for example, `Serial2`), `SERIAL_ENCODER_BAUD` to match the bridge, and
`SERIAL_ENCODER_RX` / `SERIAL_ENCODER_TX` where supported. Disable any command
channel using that same UART.

Debug output defaults to OFF to keep the encoder link clean. To enable it,
select a different `SERIAL_DEBUG` port from `SERIAL_ONSTEP`; a shared port is
rejected at compile time. The classic ESP32's RX=1/TX=3 routing is intentional
for compatibility with existing bridge hardware. Pinmap assignments are retained;
check them against the actual board. The inherited C3 map includes GPIO22 and
GPIO23, which do not exist on C3 and are rejected when the affected configuration
is enabled. C3 and newer ESP32 pinmap rework is deferred.

Once this is all setup the OnStepX EncoderBridge acts like any other encoder type.

# Saved encoder settings

Storage is selected after the HAL and pinmap load. `NV_DRIVER` defaults to
`NV_DEFAULT`, which uses the pinmap's default, then the HAL's default, then an
external ZS-042 AT24C32 EEPROM. Add an explicit `NV_DRIVER` to `Config.h` to
override this selection; `OFF` runs with settings in RAM only.

EncoderBridge mounts its own versioned NV volume with a 512-byte `KV` partition
and stores the settings under `ENCODER_SETTINGS`. A blank or incompatible volume
is formatted and initialized from the configured defaults. Storage I/O failures
are reported without formatting. The main loop services NV and encoder tasks.

This format replaces the old key and fixed byte address. Existing saved offsets
are reset on the first boot after upgrading. To retain them, set
`AXIS1_ENCODER_ORIGIN` / `AXIS2_ENCODER_ORIGIN` in `Config.h` before upgrading;
otherwise, send `:SO#` at the desired zero position after upgrading. That command
updates absolute origins or zeros incremental counts in RAM, and attempts
to commit them to storage before returning to normal operation. Check debug
output for save failures. Changing between KV16 and KV32 also resets settings.

Absolute zeroing requires a fresh valid frame and calculates the origin in native
encoder counts, including when resolution division is enabled. A failed frame
leaves the current origin and index unchanged. Single-turn encoders must remain
within the permitted +/- half-turn range; crossing that boundary is unsupported.

The files under `src/correct` are unused experimental correction routines. They
are not part of the active encoder path and need further work before enabling.

