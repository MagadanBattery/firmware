# DEV18 — heater request and independent hardware protection

Base: DEV17 commit a246c9e9350a786a8d7cdbe341b1f2704432ad76.

Owner confirmed that each heater has an independently functioning +45 C
KSD9700 cutoff and that the power wiring, mats, modules and cutoffs
are rated for the specified 16 V and actual load. This is the owner's
confirmation, not an instrumented verification performed by the developer.

## Active conditions

- Manual: explicit start/stop, RAM-only 10–60 minute timer, absolute requested
  0–100% duty. No BMS temperature, SOC, Bluetooth, offset, DS18B20 or
  external-source requirement. Start retains persistent AUTO OFF to prevent
  unexpected restart after a reboot; an NVS write failure refuses that action.
- AUTO: both fresh INA bus channels >=13.6 V, fresh valid BMS SOC >20%,
  fresh SHT40 temperature <+15 C. AHT20 may still be displayed, not used
  for AUTO. Linear hardware PWM from -50 C=100% to +15 C=0%; no 25% floor.
  The curve's -50 C endpoint is mathematical, not a certification of SHT40
  accuracy below its specified -40 C operating minimum.
- Third INA channel, humidity, and temperature correction are diagnostic
  only; failure of their individual readouts does not invalidate a valid
  CH1/CH2 voltage or SHT40 temperature word.
- Separate heater bus ceiling: >16 V at either INA bus channel, or no
  trustworthy voltage measurement, turns PWM off. No upper charging setpoint
  is changed; BMS charge/discharge protections remain independent of ESP32.
- Controller software lease/watchdog is maximum 10 s, shorter only for
  manual timer expiry. Normal STOP, OTA and live invalid conditions shut
  down on evaluation without waiting for watchdog. The 50 ms periodic
  software watchdog is not hardware protection against a shorted MOSFET.
- No FROST and no calendar automatic start. No persisted heater fault
  latch, 60% reserve, BMS-temperature recovery wait or BMS temperature
  power cap. Old NVS latch is ignored, not overwritten, for rollback.
- Legacy enum/string codes and constant false status fields remain only
  for compatibility with recorded history / existing UI, not executable
  conditions. The controller-reset command remains a restart with PWM off.

## Verification and prerequisites

The test suite checks masks 0..15, stale/lost Bluetooth, BMS sensor and
offset errors, SOC boundaries, source transitions, SHT40-only AUTO, true
16 V ceiling, watchdog grant and manual timer, OTA/STOP, exact PWM,
and diagnostics. No BMS settings or OTA-signing code is modified.

Unsigned candidate for supervised bench validation only. Before unattended
vehicle use, independently confirm that the BMS enforces the applicable
cell specification, including cell voltage and charging/discharging
temperature limits even during generator interference. A mat thermostat
does not protect a cold cell from out-of-spec discharge or charging.
Verify physical switching/voltage ratings, fuses, thermal response at
maximum instantaneous voltage/current, and actual watchdog shutoff on
the target ESP32. No live hardware test is represented by host or CI tests.
