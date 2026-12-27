# Measuring the sound

`g++ -O3 -std=c++17 cli.cpp -o cli`, `pip install numpy scipy soundfile praat-parselmouth pyworld`, then

- `python3 base.py ./cli` how well the pitch is heard, and a flat voice tuned against the same voice really sung there
- `python3 sweep.py ./cli` the spectrum and the roughness as two numbers (27.12.: 1.5 dB, 0.11; the engine D4WN had before: 3.4 dB, 0.37)
- `python3 vib.py` VIBRATO 0 / 100 / 200 %, STUDIO and LIVE
- `python3 harm.py` the harmony alone, against the note really sung
- `python3 real.py DIR name ...` real voices: held against Praat and WORLD

## keys/ - the ear for the key (dsp/KeyEar.h)
`python3 mk.py` writes songs with known keys, `g++ -O3 -std=c++17 live.cpp -o live` (as a plugin hears it) and `ahead.cpp` (as D4WN does: the whole song known) print what they hear.
`python3 score.py ./live test`, `python3 off.py ./ahead test`. Tune with train/, believe test/. Right means: the same seven notes (A minor = C major). 28.12.2026, test/: live 86 % of the time,
a change settles after about 5 s (the keys differ by one note only: 9 s); ahead 98.6 % of the beats, 72 of 78 changes on their beat, 96 to 98 % when the bars of four lie elsewhere.
Not tried: finished rap and trap beats. Classical music with many foreign notes makes the live ear waver.
