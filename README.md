# Talko S.A.M. 1.1

RP2040 firmware for Talko 2. Ten factory banks (161 entries), five
persistent ten-slot user banks, six voices, live effects and three trigger modes.

[User guide for 1.1](USER-MANUAL.md) · [Open the editor](https://deladriere.github.io/Talko_SAM/GUI/) ·
[Factory vocabulary](docs/VOCABULARY.md) · [Published manual](https://www.polaxis.be/talko-sam-user-manual/) ·
[Talko App Store](https://www.polaxis.be/talko-alternative-firmwares/)

[1.1 UF2](Talko_SAM-1.1.uf2) · [SHA-256](Talko_SAM-1.1.sha256) ·
[1.0.1 rollback](Talko_SAM-1.0.1.uf2)

Install with the [Talko App Store](https://www.polaxis.be/talko-alternative-firmwares/). For the editor, use desktop Chrome or Edge and a USB data cable. The editor also runs locally from `GUI/index.html`.

The firmware includes Arduino-Pico USB serial and its reset-to-BOOTSEL
handler for normal PlatformIO uploads. On macOS, look for the module's
`/dev/cu.usbmodem…` device. The first installation from early prototypes
must use BOOTSEL.

Open this folder in PlatformIO and run `pio run` to rebuild the UF2. The output
is `.pio/build/pico/firmware.uf2`. Use the Upload task or `pio run -t upload`
with the Talko serial port.

Talko prints the label of the entry being uttered over **USB serial**.
Connect a USB data cable, select Talko's serial port, and open PlatformIO
Monitor or another serial monitor at **115200 baud**. Each entry's label
appears on its own line when that phrase starts, for example `HELLO`, `A`,
or `IY`. Alphabet entries show letters; vowel and consonant entries show
phoneme labels. A queued trigger is reported when its phrase starts.
Close the serial monitor before connecting Visual Console to the same port.

The PlatformIO platform is pinned to commit
`4d1ad09d78445f16688627de0819646fd655910e`, which selects Arduino-Pico
4.7.0 (`b8864711cd7801b7062c10f6b84d67f90284723b`). This release was built
with PlatformIO Core 6.2.0 and the RP2040 GCC 14.2.0 toolchain.

For lip sync in Kraftor Visual Console, select **S.A.M.** under **Phoneme
model** in the 2D Mouth or 3D Head menu, then connect to Talko over Serial.
Console requests phoneme events on the same port. Try bank **7** for vowels
and diphthongs, bank **8** for consonants, or bank **3** for whole words.
The phoneme stream follows playback across the factory and user banks.

## Architecture

- `src/main.cpp` handles panel inputs on core 0, with GPIO 0 ERROR, 1 PWM audio,
  2 active-low gate, 3/4 encoder, 5–12 display, 13 select, 14/15 mode,
  16 RGB and 26–29 SOUND, FX, SPEED and PITCH. At startup, the display
  and speech give 1, point, 2 with one red, one blue and one green rear LED flash.
- `src/speech.cpp` copies each trigger's pronunciation, label and voice.
  Core 1 synthesizes into a 256-sample buffer. PWM consumes samples and
  phoneme IDs at 22,050 Hz. The ERROR history stores matching articulation.
  Console emits a label at speech start and STOP at completion or cutoff.
- `src/user_banks.cpp` validates English and SAM on core 0. Typed lines are
  limited to 96 ASCII characters, 64 symbols including spaces after
  conversion and 121 bytes of expanded codes. The renderer breaks continuous
  phonemes into bounded groups. `src/user_bank_storage.cpp` uses the 64 KiB
  LittleFS partition with separate /sam-U1.bank through /sam-U5.bank files.
  Each complete bank is written to a temporary file, read back and checked
  before rename. Flash writes require idle playback. Only erased flash is
  initialized. Free space depends on banks stored by other firmware.
- `GUI/index.html` runs directly in desktop Chrome or Edge. Web Serial sends
  `SAMU <command>` plus LF. Responses are RS, `SAMU OK ...` or `SAMU ERR ...`,
  US. Commands include INFO, STATUS, STOP, CHECK and PREVIEW with a typed
  value, READ U1 1, BEGIN U1, PUT U1 1 with a typed value, and SAVE U1.
  A typed value is T (English) or P (phonemes) followed immediately by hex
  ASCII or a dash for empty. Example: `SAMU PREVIEW T594553` speaks YES.
  Supply every slot 1–10 before SAVE. Disconnect cancels the draft.
  Console mouth frames use the distinct RS SAM US request.

| Control | Action |
|---|---|
| Encoder turn | Select 0–9, then U1–U5. U flashes for 100 ms on entry, then for 300 ms every 1.5 s after a second at rest. |
| SOUND | Choose an entry within the bank. |
| SPEAK or GATE IN | S keeps the latest pending trigger. G cuts on release. q plays up to 16 waiting triggers in order. Changing mode clears waiting triggers and shows its glyph for 550 ms. |
| SPEED and PITCH | Turn clockwise for faster speech or higher pitch. Both work during speech. The middle positions use the selected voice's original settings. Speed spans roughly ¼× to 4× on voiced sounds, and pitch spans roughly two octaves either side of the preset. |
| Encoder press and turn | Hold to show the current voice glyph with a fast blinking dot. Turn while holding to choose a voice. Press SPEAK or trigger GATE IN while still holding to hear the highlighted voice. Release to confirm your choice and return to the bank. |
| Encoder tap | Switch between banks and FX. The steady dot marks the FX page. Turn the encoder to select an effect, then use the FX knob to adjust it. The selected effect stays active when you return to banks. |
| ERROR held during speech | Loop recent speech. Turn SPEED to shorten or lengthen the loop and PITCH to change its playback rate. Both respond to movement from their positions when ERROR was pressed. Release to resume speech from the same point. The digit flickers during the stutter. |

A gate cutoff in the middle switch position stops the
voice and clears any pending trigger. Delay and reverb tails continue
to ring out after speech, including when the gate closes. The feedback calculation truncates towards zero so quiet negative samples decay fully. Turning FX
fully counterclockwise or changing effects clears the old tail. The encoder, knobs,
ERROR, and GATE wake the display from its five-minute Snake screensaver.

| FX glyph | Effect | FX knob |
|---|---|---|
| `-` | Off | Dry speech |
| `o` | Ring Mod / Dalek | Carrier frequency from 30 to 1200 Hz, with bypass at the bottom |
| `r` | Reverb | Wet level and decay |
| `d` | Delay | Echo time from 40 to 700 ms, with bypass at the bottom |
| `E` | Error / Glitch | Off below noon. In a narrow band at noon, the effect has an even chance to stutter or play normally every 80 ms. Past noon, turn clockwise to make stutter bursts more frequent. |
| `S` | Saturation / Distortion | Drive into clipping |
| `G` | Growl | Blend the voiced buzz into noise shaped by the vowel formants |
| `C` | Chord | Blend a perfect fifth above the voice, adding an octave from about 30% of the knob travel |

Chord follows Kanabot's interval and gain settings. S.A.M. generates formants
directly, so `render.c` uses separate phase resets for the two added voices and
reinforces their fundamentals using the vowel amplitude. Sampled consonants
remain single. ERROR replays the harmony already captured in its audio loop.


| Bank | Contents | Entries |
|---|---|---:|
| 0 | Zero through nine | 10 |
| 1 | Alphabet A–Z | 26 |
| 2 | NATO alphabet | 26 |
| 3 | Single words | 16 |
| 4 | Commands | 12 |
| 5 | Computer status | 12 |
| 6 | Radio calls | 12 |
| 7 | Vowels and diphthongs | 17 |
| 8 | Consonants | 18 |
| 9 | Vocal percussion | 12 |

| Glyph | Preset | Speed | Pitch | Mouth | Throat |
|---|---|---:|---:|---:|---:|
| `S` | S.A.M. | 72 | 64 | 128 | 128 |
| `E` | Elf | 72 | 64 | 160 | 110 |
| `r` | Robot | 92 | 60 | 190 | 190 |
| `t` | Stuffy | 82 | 72 | 105 | 110 |
| `L` | Little Old Lady | 82 | 32 | 145 | 145 |
| `A` | Alien | 100 | 64 | 200 | 150 |

The seven-segment `S` looks like `5`. The blinking dot identifies voice selection.
Mouth and Throat are set by the voice preset. A power cycle starts at bank 0
with the original S.A.M. voice.

## S.A.M. source and license

The engine is adapted from [ESP8266SAM 1.1.0](https://github.com/earlephilhower/ESP8266SAM/tree/bb3e2559387dc89b43cc1a6c37abaa02eb8410d1)
by **Earle F. Philhower, III**, based on [Sebastian Macke's C adaptation
of S.A.M.](https://github.com/s-macke/SAM), originally published by
**Don't Ask Software**.

The Talko adaptation by **Jean-Luc Deladrière / Polaxis** adds RP2040 PWM
audio, the panel interface and banks, live pitch and speed, gate cancellation,
stutter, effects, and playback-aligned phoneme events. It also includes
parser bounds fixes. The reciter checks expansion bounds and the original lookup tables are retained.
See [third-party notices](THIRD_PARTY_NOTICES.md) for the modified-file list,
the Pico WS2812 helper attribution, and framework notices.

**Licensing remains unresolved for the reverse-engineered S.A.M. engine.**
Upstream does not grant a clear redistribution license. This repository
does not assign a blanket open-source license to that engine. Its original
[upstream README and license statement](lib/ESP8266SAM/UPSTREAM.md) are
preserved unchanged; attribution alone does not resolve redistribution rights.

## Verification

Run `python3 tests/run_host_checks.py` with Clang. AddressSanitizer and
UndefinedBehaviorSanitizer cover 8,694 factory renders (Off, Growl and Chord), dry FX, gate tails,
USB backpressure, queue order and overflow, bank transactions, custom
pronunciations, 500 randomized sequences and simulated pin transitions.

The 1.1 firmware was tested on a Talko 2. A populated U5 survived a firmware
reload. Desktop Chrome tests exercised import, export, the phoneme keyboard,
suggestions and validation. A USB serial bridge connected the browser tests
to the module for preview, conversion, stop, bank writes and read-back.
A Yamaha MG-XU captured the hardware output. Host tests simulate panel
transitions and do not measure analog output or real-time scheduling.
See the [release notes](CHANGELOG.md).
