# DEV10: phone-forwarded SmartOTA
- First install DEV10 through USB or a compatible signed legacy OTA.
- iPhone/Safari fetches the published signed bundle over its own internet connection, then posts it to the local AP. It does not configure station Wi-Fi on ESP32.
- iOS may not route Internet requests via cellular while connected to a local AP; download the .mbota file using cellular in Safari and select it in the local /update page after reconnecting.
- MBOTA1 CR LF (8 bytes), LE uint32 manifest length (1..8192), original signed smartota-v2.json, exact firmware bytes. Device validates RSA signature, target, version, byte count, SHA-256, inactive slot, and boot trial before accepting new firmware. Authorized transfer is sequential, bounded, and times out. Previous rollback target is invalidated on overwrite; active firmware remains intact on incomplete or invalid transfer.
- Only a deliberately published signed release may update the phone feed. CI candidates remain unsigned.
- Cold-charge status uses fresh BMS telemetry and individual plausible cell temperatures. Ambient/ESP32 temperature indicates uncertainty, not cell temperature. ESP32 warnings do not switch the BMS charge MOSFET. Verify cold-charge protection on the actual BMS before connecting the charging source.
- No changes to DEV9 heater protection, 60% reserve, or timed manual heating.
