# DEV16 working patch — modular skin and heater timers
Not a release yet. Existing manual/automatic safety controller, thresholds, PWM scale and driver remain unchanged.

- `src/app/SkinPage.h`: independent CSS asset served as /skin.css. Magadan glass sheet and previously approved gauge and ice-to-fire button. Skin registry (/api/skins) and switcher (/skins.js) can load additional approved CSS assets, preserve selected skin per browser, and display a selector when more than one exists. Future skins can replace presentation without modifying controller code.
- `src/app/TimersPage.h`: independent JS UI served as /timers.js, two modes (10–60 minute now timer, four schedule slots). Clock wheels, weekdays, per-slot power and duration.
- `src/core/HeatSchedule.h`: pure fixed UTC+11 calendar, 4 validated slots, one-shot or repeating, no catch-up on missed starts, no extension/queue for overlapping sessions. Persists last consumed local day.
- `src/app/HeatScheduleService.h`: NVS configuration and explicit arming after clock verification; after boot, schedule stays paused until user reactivates it. No browser connection required after arming. Existing safety and manual timer path always applies. Ordinary stop cancels current heat; emergency stop and serial HEAT OFF pause future scheduled starts too. Pause does not stop already active timer; use heat stop for that.
- GET/POST /api/timers: existing dashboard authentication, mutations require token; saves and arming separately confirmed. Invalid/corrupt config never starts heating. Scheduled starts are consumed before attempting activation, including skipped conflicts.

Host tests: test_heat_schedule.cpp, test_timers_ui.js, test_manual_ui.js, test_weather_ui.js. ESP32 build and on-device/iPhone tests pending.
