# DEV7 recovery candidate

Build 8 (DEV7 recovery revision 2) is an unsigned candidate until firmware CI passes and the operator reviews the changes. No OTA release is automatically published.

- A PWM lease deadline still forces all channels low; only a genuine driver failure latches the driver. A new measured and requalified permit is required after a deadline, with a zero-start ramp.
- Manual STOP remains persistent. OTA no longer writes that preference; it owns a temporary interlock. Earlier builds already wrote STOP, and a previous intentional STOP cannot be distinguished from an old OTA STOP, so build 7 does not silently clear it.
- Requalify after loss of source, data, OTA, manual mode or loop deadline. Real thermal faults, invalid/stale sensors, BMS/voltage/source and MOS safety checks remain.
- BLE queue allocation and discovery get retry paths; stale frame recovery requests telemetry again, then existing reconnect. I2C bus reinitialization is limited to one attempt per 10 s after repeated failures; environmental sensor rediscovery.
- A measured ambient or independent ESP32-S3 die temperature <= -20 C plus unavailable BMS/INA data is labeled cold recovery. The chip sensor uses overlapping low/normal ranges and does not measure the cells. All measurements missing is not proof of cold; no inferred temperature authorizes heating. Live raw cell readings are labeled when correction is unavailable.
- The trial boot requires a live web/AP initialization, functioning fail-off PWM driver, zero PWM and running application loop. Missing peripheral data no longer forces rollback (it still blocks heating independently). OTA signature verification and normal rollback remain. This can accept a bootable image with missing INA/BMS; verify actual peripheral operation on the device.
- This is not a heater bypass. DS18B20 is retired in this branch and independent mat cutouts are assumed by the existing firmware; confirm the real hardware before operating. An independent cold-start heater needs verified external power and independent local temperature protection.
- Host regression includes a -37 C cold start, missing sensors, recovered readings, expired control lease, loop gap, OTA hold, manual STOP, and real overtemperature latch. ESP32 hardware cold-chamber testing remains necessary.
