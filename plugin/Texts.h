/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "RETUNE", u8"How fast a note is pulled right. NATURAL keeps every slide, HARD sits on the note at once." },
    { "AMOUNT", u8"How far towards the note. Half way often sounds like a better singer, not like a tuner." },
    { "VIBRATO", u8"Your own vibrato: NONE is a robot, 100 % as you sang it (even with HARD), 200 % twice as wide." },
    { "THROAT", u8"The size of the singer, not the note. Left: bigger. Right: smaller. STUDIO only." },
    { "LEAD", u8"The level of your own voice." },
    { "HARMONY", u8"The level of the other voices. Pick them in the display, under the note." },
    { "HUMAN", u8"The harmony comes a little late and a little off, as people do." },
    { "WIDTH", u8"How far the harmony stands to the left and right." },
    { "KEY", u8"The key of the song. AUTO listens to what you sing and finds it." },
    { "SCALE", u8"Which notes exist. Click a key in the display to leave one out." },
    { "MODE", u8"STUDIO looks ahead and sounds best (the DAW makes the delay good). LIVE is under a millisecond late, for singing along." },
    { "MIDI", u8"TUNE TO KEYS: your voice goes to the keys you hold. HARMONY: the keys are the other voices." },
    { "VOICE", u8"One voice of the harmony, counted in the scale. Click for the list, or turn the wheel." },
    { "NOTE", u8"Click: this note is left out. Click again: it is back." },
    { "DISPLAY", u8"The crack is what you sang, the gold is what comes out. Wheel: closer, down to cents. Shift + wheel: time." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"A voice tuner that can be gentle or a robot, and sings along with you. One voice at a time, as dry as you can record it.", u8"" },
    { 'H', u8"In tune in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it as the first effect on the voice (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Pick KEY and SCALE, or leave AUTO and sing for a while." },
    { 'R', u8"STEP 3", u8"RETUNE to the right: tighter. All the way: HARD. VIBRATO on NONE makes it the robot." },
    { 'H', u8"STUDIO and LIVE", u8"" },
    { 'P', u8"STUDIO knows where a note is going before you get there, so nothing flickers between two notes. It is about 170 ms late and your DAW makes that good. LIVE is under a millisecond late: for singing with headphones on. In LIVE the harmony comes a little later than you, and THROAT rests.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"The harmony counts in the scale: a third is always the right third. DOUBLE is a second you.", u8"" },
    { 'P', u8"Right-click anything for MIDI Learn. Double-click a knob: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
