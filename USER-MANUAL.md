# Talko 2 S.A.M. 1.1

S.A.M. 1.1 includes five banks for your own English phrases and phonemes. The ten factory banks stay in their original order. Turn past bank 9 to find U1 through U5.

## Your first phrase

1. Open [the bank editor](https://deladriere.github.io/Talko_SAM/GUI/) in desktop Chrome or Edge. Use a USB data cable. Close any serial monitor or Visual Console that has the port open.
2. Click **Connect Talko** and select **Talko 2 S.A.M. 1.1**. Choose U1 and any of the ten SOUND slots.
3. Choose **English text** and type `Hello human.` Click **Preview on Talko**. You hear it through the module's audio output, with your current voice and controls. Preview interrupts playback and clears the waiting queue. **Stop** interrupts the voice too.
4. To fine-tune the sound, click **Edit as phonemes**. This replaces the draft text with SAM's pronunciation. You can also choose **SAM phonemes** and enter `/HEH4LOW WER4LD.` directly. Use the keyboard to insert sounds at the cursor. **More** includes stress digits 1–8 and pauses. The input mode buttons alone change how the typed characters are interpreted.
5. When playback finishes, click **Save bank**. The editor checks all ten saved slots. Wait for the verification message. You can now disconnect the computer.
6. On the panel, select U1 and the corresponding SOUND position. Press SPEAK or send a gate. The editor and panel have independent bank selections.

Each slot holds one line of up to 96 ASCII characters. English supports letters, digits, spaces, apostrophes, hyphens, commas, periods, exclamation marks and question marks. SAM expands words to sounds. The limit is 64 symbols after conversion, counting spaces and punctuation. In `/HEH4LOW` (hello), the slash belongs to `/H` and the `4` stresses `EH`. SAM holds `EH4` longer and pitches it higher than `EH`. Choose a stress digit under **More**, from `1` (highest pitch) to `8` (lowest), or leave it out for normal pronunciation. Split longer sentences across slots. A blank slot is silent.

## Banks and backups

- The display flashes **U** on entry, shows the bank number immediately as you turn, then flashes U periodically. SOUND or CV selects 01 at the left through 10 at the right.
- When you open the editor, U1 offers ten suggestions in amber. Connecting to a populated U1 replaces suggestions with your saved phrases and keeps any edits. Choose **Hide suggestions** to remove the amber phrases. The same button changes to **Show suggestions**. It fills only empty, untouched U1 slots and preserves edits and saved phrases. **Save bank** includes the visible suggestions. Slot 10 says “Boom, Peng, Tschak” using `BUW4M, PEH4NX, CHAA4K.`.
- **Load examples** fills the selected draft with eight English and two phonetic examples. **Read bank** restores the saved version. An amber dot marks a draft change.
- **Paste lines** starts at slot 01. Use one phrase per line. Prefix a phoneme line with `/p ` including the space. Blank lines clear the corresponding slots.
- **Export** downloads the selected draft as JSON. **Import** loads a JSON bank into the selected draft. Only **Save bank** writes to Talko. Export valuable banks before changing firmware or erasing flash.
- If the editor reports a storage error, export your drafts. The firmware leaves unreadable banks alone. Other Talko firmware may share the same storage space.

## Playing

| Switch cue | Behaviour |
|---|---|
| S · Speak | Finish the phrase, then play the most recent waiting selection. |
| G · Gate | Retrigger on a new gate. Releasing SPEAK or closing the gate cuts speech. Delay and reverb can continue. |
| q · Queue | Play triggers in order. Up to 16 can wait. Further arrivals are ignored until space opens. |

Changing mode clears waiting triggers. The cue lasts about half a second, then your bank or effect reappears.

Turn PITCH and SPEED clockwise for higher and faster speech. Hold the encoder to show the current voice with a quickly blinking dot. Turn while holding for S.A.M., Elf, Robot, Stuffy, Little Old Lady or Alien. Release to return to the bank page. Tap the encoder to switch to effects, where the dot is steady. Turn to choose an effect and use FX to adjust it. Fully left is dry.

For **Chord**, turn the encoder one click past Growl (`G`) to `C`. Try a long vowel from bank 7. Start with FX fully left to hear the original voice. Turn clockwise to blend in a perfect fifth. An octave joins in about a third of the way up. PITCH moves all three voices together. The sampled consonants stay single.

**Reverb** (`r`) and **Delay** (`d`) fade to silence after speech. Turn FX fully left to clear the tail immediately.

Hold ERROR while speaking to loop a fragment. SPEED changes its length and PITCH changes the loop playback rate. In Chord, the loop includes the harmony captured when you pressed ERROR. The display flickers. Release ERROR to continue. See the [effects and voice tables](README.md) and [factory vocabulary](docs/VOCABULARY.md).

## Installation

Install S.A.M. 1.1 with the [Talko App Store](https://www.polaxis.be/talko-alternative-firmwares/). The manual download is [Talko_SAM-1.1.uf2](Talko_SAM-1.1.uf2). To install manually, hold BOOTSEL, press and release RESET, then release BOOTSEL. Copy the file to RPI-RP2. After restart the module announces “version one point one”. [Project repository](https://github.com/deladriere/Talko_SAM).
