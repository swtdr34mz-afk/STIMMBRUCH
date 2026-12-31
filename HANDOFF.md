# HANDOFF - STIMMBRUCH

A voice tuner with harmony, as a plugin of its own and built into D4WN: one engine (`dsp/Tuner.h`, `dsp/KeyEar.h`) for both. The look: a plate of black glazed
stoneware, broken and closed with gold (kintsugi). What was sung is the crack in the display, what comes out is the gold.

## State, 27.12.2026
- Engine, plugin, panel, tests and measuring tools are written. Not released yet: `hold` until the look and the sound are approved.
- Measured (bench/README.md): pitch to 0.35 cents (median, with vibrato), STUDIO 172 ms, LIVE 0.62 ms at 48 kHz, 1 to 2 % of one core,
  AMOUNT 0 leaves the voice untouched (-130 dB). Real voices, HARD: closer to the note than D4WN's old engine on every recording tried.
- The engine D4WN had could stick to the semitone below (a voice 40 cents flat); fixed by the note path, tested in tests/plugin_tests.cpp.

## How it works
- `find` candidates every ms on a slow copy, `decidePath` the best way through them (24 ms later), `measure` at the full rate. `notePath` a line of
  notes, `look` = 120 ms ahead (STUDIO). `fitWave` line + wave = centre + vibrato. `stretch` / `piece` lay the periods out, cut where the voice is quietest.
- LIVE: `liveThink` / `liveSample`, a reading head that leaps by whole periods. The harmony still comes from the periods, 48 ms after the lead. THROAT rests.
- Another MODE is another latency: `FxProcessor` tells the host (AsyncUpdater), the delayed dry signal follows.

- `dsp/KeyEar.h`, the ear for the key: which notes ring (narrow peaks only, overtones taken off), then the cheapest way through the 24 keys. `keysOf` for a song
  known ahead (D4WN: src/SongEar.h, `Session::feedVoices`), `KeyEar` live. Measured with bench/keys, numbers in bench/README.md. Not in the plugin yet.

## Decided 28.12.2026
- STIMMBRUCH is for D4WN only for now. No release of this plugin, no homepage card, no post, no second plugin for the key. PR #1 stays on `hold`, everything is kept for later.
- The engine is still changed here first, then copied to D4WN.

## Open (only when the plugin is wanted after all)
- The key from the beat in other DAWs. Proposed: a small second plugin on the beat or synth track that sends its key to every STIMMBRUCH (24 keys, live), not
  agreed yet. D4WN has it built in and knows the changes ahead.
- D4WN: the new engine is out since 12.7, with the night look. Its effects list hides this VST3, the built-in one is meant there.
- Not tried in a real DAW, on Windows or a Mac, or with a microphone in LIVE. The key ear not with finished rap and trap beats.
- Ideas, not agreed: follow a beat that is not at A = 440 (the ear hears it already), .scl files, drawing the line by hand (graph mode).
- `dsp/Bend.h` (BEND: leaps, stutters, hangs, speech chip) is in the engine and has its knob in D4WN only; the plugin has no knob for it yet. Its tests: D4WN tests/voice_test.cpp. `bench/cli ... bend=0.9 bpm=100` makes a file.
