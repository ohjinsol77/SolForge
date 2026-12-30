# SolForge Touch Keyboard firmware

This Arduino sketch targets the ESP32-S3 based ESP32-4827S043C / JC4827W543C capacitive-touch display.

On power-up the firmware initializes the display and touch controller, then shows the touch UI:

- 3 × 2 cards, each 148 × 96 pixels, with 9 px top spacing
- Fixed bottom page tabs; horizontal dragging moves only the button area
- Immediate press feedback, 120 ms release feedback, 180 ms eased page settling
- Optional 600 ms secondary action, or 150 ms repeat for a volume-only tap
- Vertical movement, multiple contacts, and moving off a button cancel the tap
- The first touch after screen-off only wakes the screen

Required Arduino packages:

- ESP32 platform 3.3.7
- U8g2 2.36.19
- NimBLE-Arduino 2.3.6
- AnimatedGIF 2.2.3 (vendored under `libraries/`, no manual install needed)

New browser settings contain 19 px bold antialiased button/page labels and tintable
32 px icon masks rendered at 40 px. The masks use 4-bit alpha, stay in memory-mapped flash, and
blend with the active theme at runtime. Color app logos retain their embedded
RGB565 assets. Long names use ellipsis rather than shrinking below legible size.
Labels and icons are generated only for the configured buttons; a larger full
CJK font is not needed. The browser uses system fonts, so exact glyph shapes
can vary by the computer used to configure the device.

Legacy settings and onboard settings screens use a firmware-embedded 16 px bitmap generated from NAVER
NanumGothicCoding 2.5 Bold for cleaner strokes on the 480 × 272 panel. It
contains all 11,172 modern Hangul syllables,
all 94 assigned Hangul Compatibility Jamo characters (including standalone
inputs such as `ㅅㄷㄴㅅ`), and printable ASCII. The source font is distributed
by NAVER under the SIL Open Font License 1.1.

Regenerate the header with `scripts/generate-touch-keyboard-font.py` and the
official U8g2 `bdfconv` tool when the source font or raster settings change.


Compile with:

```powershell
arduino-cli compile --fqbn "esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=cdc,UploadMode=cdc,FlashMode=dio,PSRAM=opi,FlashSize=4M,PartitionScheme=huge_app,UploadSpeed=921600" --build-property compiler.cpp.extra_flags=-DU8G2_FONT_SUPPORT --libraries firmware/SolForge_Touch_Keyboard/libraries firmware/SolForge_Touch_Keyboard
```

The generated bootloader, partition table, boot app, and app binaries are published under `assets/firmware/grand-koleos-touch-keyboard/` for the browser uploader.

## Wireless setup

For an existing board, select **Keep board settings** in the USB uploader.
Leave it unchecked for the first installation. Firmware updates still use USB.
Park, open page 3 → Settings → Wireless setup, scan the Wi-Fi QR code,
and stay connected despite the no-internet warning. If the captive portal
doesn't open, browse to http://192.168.4.1 in Safari or Chrome. Only one
station can connect. Setup is local HTTP over the temporary password-protected
hotspot. Keep the QR code private. A new password is generated each session.

The phone loads the current board layout. Edit shortcuts, holds, labels,
icons, themes, display preferences and OBD choices. Open OBD on the board
first to remember an adapter and its supported readings. Auto-connect
only targets that adapter when opening OBD. Backups contain the layout,
display options and reading preferences, excluding Wi-Fi credentials and
the paired adapter address. Keep .sfkb files private. Import, undo and
defaults change the draft until Save & apply. Discard or five minutes of
inactivity rolls back display previews. Only the settings UI accepts input
during setup. Exit OBD before starting Wi-Fi.

Run `node scripts/build-wireless.mjs` before compiling after changes to the
mobile editor, sensor catalog or shared USB encoder. The generated gzip
header is checked by `node scripts/build-wireless.mjs --check`.
The 44 KiB USB image at partition offset 0 remains intact. Three rotating
slots at offsets 0x10000, 0x20000 and 0x30000 are reserved in the same
unmounted data partition. Never format it as a filesystem. A verified body
precedes its commit record. Boot selects the newest valid record matching
the USB image. Full USB uploads create a new image identity. The checksum
detects corruption, not hostile modifications. Use trusted backups only.

Test with `npx playwright test tests/wireless.spec.js --output=test-results/wireless`
and `python3 tests/check_touch_firmware.py test-results/wireless/*/mobile-*.bin`.
Hardware checks still required: scan QR on Android/iOS, preview then cancel,
save and power cycle, restore a file, verify HID and BLE after repeated
sessions and compare free internal heap before and after each cycle.

## OBD over Bluetooth LE

This build targets the capacitive ESP32-S3 board with 8 MB octal PSRAM.
The framebuffer uses PSRAM. If unavailable, BLE stays disabled to protect the
keyboard. Page 3, bottom center now opens OBD even with an older settings
image. Move any previous shortcut from that slot before upgrading.

While parked, put the car in READY, disconnect phone diagnostics, open OBD
and select the KONNWEI adapter by name and address. BLE serial discovery
supports FFF0, FFE0, 18F0 and Nordic UART services with writable and notifying
or indicating characteristics. Classic-only SPP adapters are incompatible.
The adapter's exact GATT layout and ECU responses require in-car verification.

The firmware checks 0100, 0120 and 0140 as indicated by the preceding bitmap.
If no listed PID is advertised, it tries five standard Monjaro engine readings
individually (010D, 010C, 0105, 0104, 0111). This does not import a proprietary
Car Scanner profile. No traction SOC, coding or fault clearing is implemented.
The checklist shows up to 16 supported readings. Save one to six in NVS
under gk/obdMask. Only those selected are polled. Missing or stale values
show --. Back cancels edits or exits OBD. Home and screen timeout end the
session. Set a longer display timeout if needed.

## Device settings

The last button on the third page is the fixed Settings button. Tapping it opens a settings screen with back and home navigation:

- brightness: 10 PWM backlight levels, applied immediately;
- button theme: Classic Navy, Soft Light, Obsidian Glow, or Graphite Amber, applied immediately;
- auto screen off: 10s, 30s, 1m, 3m, 5m, 10m, or off; the first touch wakes the backlight and restarts the timer;
- screen orientation: normal or 180-degree rotation, with matching touch-coordinate rotation;
- reboot: confirmation prompt before `ESP.restart()`.

Brightness, button theme, auto-off, and screen-orientation values are stored in NVS (namespace `gk`) and survive reboots. The firmware never sends HID key reports for the fixed Settings button.

## Browser-generated settings

The reserved word at offset 12 carries an upload token with a 0x54 prefix
and a two-bit theme index. The interaction checksum covers this word.
The board applies each new token once, then retains local theme changes.
Older images with a zero reserved word retain the NVS preference.


The SolForge page generates a 44 KiB settings image and writes it to the start of the `spiffs` partition at `0x310000`. The original 1,216-byte v2 block remains compatible with existing settings and contains:

- three UTF-8 page names;
- the display label, selected icon ID, and keyboard codes for all 18 buttons;
- one optional consumer-control usage per button for mute and volume controls;
- an FNV-1a checksum checked by the firmware during startup.

If the settings block is missing or invalid, the firmware uses its built-in page names and empty shortcuts.

At offset 1,216, the optional interaction block contains a 16-byte header,
18 × 12-byte hold actions, 21 × 1,536-byte label masks and 18 × 512-byte icon
masks. Its magic is `0x31584B47`, version is 1, and payload size is 41,688.
The checksum is the XOR of FNV-1a over the complete original v2 block and
FNV-1a over the interaction block from offset 12 to its end (language + payload).
This binds names, shortcuts and images together. Invalid extensions fall back
to tap-only v2 behavior. The language flag selects Korean (0) or English (1)
for onboard settings. Fixed Settings never sends HID reports.

The extension ends at byte 42,920; the remaining settings image is zero padding.
No filesystem is mounted over this raw partition. The browser rejects older
firmware manifests that do not advertise interaction version 1 and size 45,056.
HID reports are released on a non-blocking timer; there is no global post-tap
cooldown. This device sends commands, not confirmation of vehicle state.

After compiling with `--build-path /tmp/solforge-touch-build`, refresh the shipped
binaries and manifest together:

```sh
python3 scripts/package-touch-keyboard.py --build-dir /tmp/solforge-touch-build \
  --boot-app /path/to/esp32/tools/partitions/boot_app0.bin \
  --version 2026.09.14-smooth-touch-actions
```

Verification (serve `dist` at localhost:4173 for browser tests):

```sh
npm run build
npm run check
npx playwright test tests/touch-keyboard.spec.js --workers=1
python3 tests/check_touch_firmware.py
# Optional: also validate an encoder fixture produced by the browser tests.
python3 tests/check_touch_firmware.py /path/to/settings-ko.bin
```

The host test runs the sketch's actual input and config functions with mocked
USB, flash and clock, under address/undefined-behavior sanitizers. Frame rate,
physical touch timing and target vehicle HID compatibility still need a board.
