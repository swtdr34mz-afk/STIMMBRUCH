# Notes for working on STIMMBRUCH

- Start with HANDOFF.md. List the open PRs first; if one covers the topic, build on its branch.
- Notes only under `## Unreleased` in CHANGES.md, never touch VERSION. Open the PR and stop: `automerge` does the rest.
  `hold` keeps a PR from merging, `test` builds Windows only (a version to listen to).
- `dsp/Tuner.h` (tunes) and `dsp/KeyEar.h` (hears keys) are the engine and are shared with D4WN (`third_party/stimmbruch` there): change it here first, then copy it over. No JUCE in it.
- `fx/` comes from the D4WN COLLECTION (KORNKREIS's copy). Here it is ahead by `Param::topText`, `Host::held`, `Engine::maxLatency()` / `prefer()`
  and a latency that may change while it runs (MODE).
- Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests` (a singer made of numbers, tests/singer.h).
  The panel: `cmake -B build -DFX_SNAPSHOT=ON`, target `FxShot`, `xvfb-run FxShot out.png [scale] [program] [pro 0/1]`; SING=voice.f32 sings a file.
- A change of the sound: `bench/` (sweep.py, vib.py, harm.py, real.py) measures it against Praat, WORLD and the same voice really sung there.
- The pictures in `res/` are renders: `tools/design/all.sh OUT`, then `tools/design/assets.py OUT res`. `grid.py` and `ui/Layout.h` hold the same numbers.
- Never change parameter ids or ranges after a release. No personal names in public texts.
