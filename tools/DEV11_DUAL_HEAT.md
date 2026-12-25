# DEV11 dual automatic modes and manual feedback

The JK controller settings are not written or changed.

* AUTO, confirmed absence of external power: frost demand starts below 0 C and
  ends at +10 C (conservative compensated control minimum); heat from battery
  stops at 60% SOC, and the reserve is kept until external power is confirmed,
  no net discharge is observed and SOC rises above 60%. Battery-powered PWM is
  capped at 25%, and LF105 discharge below -20 C is not permitted.
* AUTO, confirmed external voltage: charge-preheat demand starts below +7 C or
  if charge MOS is off below +10 C, and ends when the reported minimum reaches
  +10 C. A new demand uses measured BMS temperature, not an estimated offset;
  the positive offset still constrains hottest-cell duty. If actual current
  is discharging or uncertain, the battery reserve and power cap still apply.
  No cold-charge MOS is commanded by this firmware.
* Manual timer 10..60 minutes: explicit single-click request with JSON
  acknowledgement, no auto-demand or charging-current requirement. The first
  low-duty PWM step follows live safety qualification; temporary missing
  voltage/SOC waits rather than silently ending the timer. Actual reserve,
  low voltage, high temperature, unknown temperature, stale data and driver
  protection stay enforced. No blind heater permit (pads have no independent
  thermal cutoffs). The pre-existing persistent AUTO OFF behavior after manual
  timer remains unchanged.
* The web monitor now includes MANUAL, CHIP TEMP, CHARGE SAFETY, RECOVERY and
  HEAT MODE records, plus live cell voltage diagnostics and start rejection
  reasons. Device credentials remain filtered.
* Host regressions include the reported 6.2..6.9 C state (individual cell
  voltages simulated in the absence of their measured values), separate frost
  and external charge preheat, the 60% reserve and net-discharge guard,
  manual timing, sensor recovery, low power caps and cold-discharge protection.

This is an unsigned USB/SmartOTA candidate until hardware testing and deliberate
signing/publishing; do not assume the ESP32 can physically block BMS charging.
