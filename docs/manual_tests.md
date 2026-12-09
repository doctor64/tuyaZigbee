# Manual test plan

Manual verification for the switch firmware and its zigbee2mqtt converter.
Run these on a real ZBWS01A (`Fixed_ZBWS01A_TS0041`) after any change touching
the device config cluster (`0x6464`), LED feedback, battery-check scheduling or
the converter.

## Version under test

Fill this in before starting:

- Firmware `FILE_VERSION`: `0x10033003`
- OTA image: `6464-03a1-10033003-switch.zigbee`
- Git commit: `git rev-parse --short HEAD` → `<short hash>` (current HEAD: `90500c8`)
- Full commit: `git rev-parse HEAD` → `<full hash>`
- Working tree: clean / dirty (`git status --porcelain`; if dirty, list the files)
- Converter source: same commit, unless `Fixed_ZBWS01A_TS0041.mjs` is loaded from elsewhere
- zigbee2mqtt / zhc version:

## Setup

- ZBWS01A flashed with the current `switch.bin` / `switch.zigbee`.
- Zigbee2MQTT 2.14.x (zhc 26.132.x) with `advanced.enable_external_js: true`
  and `converters/Fixed_ZBWS01A_TS0041.mjs` in `external_converters/`.
- Optional: USB-UART on `DEBUG_INFO_TX_PIN` (PB1), 1 Mbaud 8N1, to see the
  firmware log. Relevant lines: `battery check every <n> ms`.
- Optional: current meter for sleep-current checks.
- At least one light bound to SW1 for the action tests.

## How to read and write the device config

Via MQTT (`zigbee2mqtt/<friendly_name>/set`):

- Write: `{"battery_check_rate": 60000}`, `{"led_feedback": false}`
- Read: `{"battery_check_rate": ""}`, `{"led_feedback": ""}`

Via the z2m Dev console: endpoint `1`, cluster `0x6464`, attributes
`0x0000` (bitmap32 flags) and `0x0001` (uint32 interval in ms). If the cluster
is not in the dropdown, type the numeric ID.

Defaults: flags `0x0001` (LED feedback on), interval `5000` ms.

## A. Boot, join and regression

- [ ] **A1 — Fresh join.** Erase the device, join z2m, let the interview finish.
      Device is recognised as `Fixed ZBWS01A TS0041`; the Dev console shows
      cluster `0x6464` on endpoint 1.
- [ ] **A2 — Standard Poll Control only.** Read `genPollCtrl` attributes. Only
      standard attributes (`0x0000`…`0x0006`, `0xFFFD`) are present; reading
      `0x6400` returns `UNSUPPORTED_ATTRIBUTE`.
- [ ] **A3 — Actions.** Single, double, triple, long press and release on SW1
      produce `single`, `double`, `triple`, `hold`, `release` in z2m.
- [ ] **A4 — Battery report.** Single click on the Net Key sends a battery
      report; `battery`/`voltage` update in z2m.
- [ ] **A5 — OTA (optional).** OTA from the previous firmware to the current
      one; after the update the device rejoins and cluster `0x6464` is present.

## B. Device config attributes

- [ ] **B1 — Defaults.** After `configure`, read `0x0000` = `1` and `0x0001` =
      `5000`; z2m shows `led_feedback: true` and `battery_check_rate: 5000`.
- [ ] **B2 — Set interval.** Write `battery_check_rate = 60000`. Read back
      `60000`; firmware log shows `battery check every 60000 ms`; battery
      reports are spaced roughly 60 s apart.
- [ ] **B3 — Lower clamp.** Write `battery_check_rate = 0` (and separately
      `1000`). Read back `5000`; log shows `battery check every 5000 ms`; the
      device still sleeps (no busy loop).
- [ ] **B4 — Upper clamp.** Write `battery_check_rate = 86400001`. Read back
      `86400000`.
- [ ] **B5 — Disable LED.** Write `led_feedback = false`. Read back
      `led_feedback: false`; SW1 feedback stops (see C2).
- [ ] **B6 — Enable LED.** Write `led_feedback = true`. Read back `true`; SW1
      feedback returns.
- [ ] **B7 — Reserved flag bits.** Directly write flags `0xFFFFFFFF`. Read back
      `0xFFFFFFFF`; only bit 0 changes behaviour. Write `1` afterwards.
- [ ] **B8 — Wrong type (optional).** Write attribute `0x0001` with type
      `uint8`. Device answers `INVALID_DATA_TYPE`; the stored value is
      unchanged.
- [ ] **B9 — Not reportable (optional).** Configure reporting on `0x0000` or
      `0x0001`. Device answers `UNREPORTABLE_ATTRIBUTE`.
- [ ] **B10 — Cluster revision.** Read `0xFFFD` on `0x6464` = `1`.

## C. LED feedback

- [ ] **C1 — Default behaviour.** With `led_feedback = true`: SW1 click blinks
      1/2/3 times, SW1 long press blinks fast, Net Key blinks while pressed.
- [ ] **C2 — SW1 muted.** With `led_feedback = false`: SW1 click/long press
      produce no LED but still send actions; no blink is left running.
- [ ] **C3 — Net Key always blinks.** With `led_feedback = false`: Net Key
      press, click and long press still blink.
- [ ] **C4 — Identify always blinks.** With `led_feedback = false`, send an
      Identify command; the LED blinks for the identify time.
- [ ] **C5 — Re-enable.** Set `led_feedback = true`; C1 works again.

## D. Sleep and power

- [ ] **D1 — Default interval.** With `5000` ms the device sleeps between
      checks and wakes on button press; record sleep current (optional).
- [ ] **D2 — Long interval.** With `3600000` ms the device wakes far less
      often; button actions still respond normally.
- [ ] **D3 — Clamped zero.** After writing `0`, confirm the interval is `5000`
      and current consumption is normal (the clamp prevents a wake storm).

## E. Persistence and reset

- [ ] **E1 — Battery change.** Set interval `120000` and
      `led_feedback = false`, remove the battery for ~10 s, reinsert and let the
      device rejoin. Both values are retained.
- [ ] **E2 — Deep-sleep wake.** Press a button after the device has slept;
      both values are unchanged (RAM retention).
- [ ] **E3 — Factory reset.** Hold Net Key for 5 s. After re-pairing, the device
      config is back to defaults (`5000`, LED enabled) because the factory reset
      erases the ZCL NV module.
- [ ] **E4 — z2m reconfigure.** Set non-default values, then use "Reconfigure
      device" in z2m. `configure` writes `5000` and enables `led_feedback`; the
      values read back match.

## F. zigbee2mqtt converter

- [ ] **F1 — Exposes.** `battery_check_rate` and `led_feedback` are present in
      the device exposes and populated after `configure`.
- [ ] **F2 — Set/read interval.** MQTT set and get of `battery_check_rate`
      work end to end.
- [ ] **F3 — Set/read LED.** MQTT set and get of `led_feedback` work end to
      end and change the LED behaviour.
- [ ] **F4 — No unknown-cluster warning.** With debug logging, a read/write of
      cluster `0x6464` produces no
      `No converter available ... cluster '25700'` message; the read response
      updates the exposed state.
- [ ] **F5 — Poll Control keys.** `checkin_rate`, `long_poll_rate`,
      `short_poll_rate`, `fast_poll_timeout` still read and write.
- [ ] **F6 — Battery reporting.** `battery` and `voltage` still report and
      update in z2m.
- [ ] **F7 — Actions.** The action list still matches the converter lookup.

## G. Negative and regression

- [ ] **G1 — Unknown attribute.** Write an undefined attribute on `0x6464`
      (e.g. `0x0010`). Device returns `UNSUPPORTED_ATTRIBUTE` and stays
      responsive.
- [ ] **G2 — Other targets.** `light` and `IASsensor` firmware still build and
      their converters are unchanged (build check, no hardware needed).
- [ ] **G3 — Repeated writes.** Write `battery_check_rate` and `led_feedback`
      several times; no crash, values remain consistent and NV is not corrupted.

## Results

| Date | Firmware | Git commit | Tester | Tests run | Passed | Failed / notes |
|---|---|---|---|---|---|---|
| | `0x10033003` | `<short hash>` | | | | |
