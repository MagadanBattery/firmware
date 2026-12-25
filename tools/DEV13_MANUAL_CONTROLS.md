# DEV13 — Manual controls

- Touch-scroll snap wheel 10–60 whole minutes, no editable number input/keyboard zoom; negative and out-of-range choices cannot come from the wheel.
- Rotary dial 0–100% **of the existing manual PWM ceiling**: 100% = 64/256 (25% actual PWM), 50% = 12.5%, 0% = zero. The actual three applied PWM values and requested duty are distinct. No change to the manual ceiling, source/reserve rules, BMS profile, weather advice, OTA or hardware protection.
- Start remains a deliberate timed command. When a session is active, dial changes are a local draft until the user presses Apply. An adjustment requires an existing active session; it does not extend/restart the timer, enable AUTO or persist across reboot. Omitted power on the legacy HTTP/serial start path defaults to the prior limit.
- Smooth manual increases and ordinary knob decreases are stepped per zone. Temperature/electrical/measurement/driver faults, protective cutbacks, emergency stop, timer expiry and OTA keep their immediate shutdown behavior. No use of outdoor temperature as a control input.
- The illuminated Start button differentiates pending, acknowledged/waiting, applied PWM, zero target, rejection and offline. Zone markers respond to applied PWM only, not inferred mat temperature or verified current. Reduced-motion styling supported.
- Regression tests cover wheel bounds, dial angle and scaling, UI acknowledgement, actual PWM markers, live adjustment, invalid setpoint, thermal cutback and fault/grace shutdown. Hardware and iPhone interaction still require field verification.
