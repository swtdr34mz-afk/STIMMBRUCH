/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (STIMMBRUCH) */
/* A picture of the editor without a window, after a singer sang into the plugin as in a host; and the checks of the panel:
 * every control answers inside its own edge, state goes out and in, MODE tells the host its delay, nothing clicks when switched.
 *   FxShot out.png [scale] [program] [pro 0/1]      SING=file.f32 (48 kHz mono) sings that; SCALE=n KEY=n ZOOM=n LENGTH=n */
#include "FxEditor.h"
#include "../tests/singer.h"
static int bad = 0;
static void check(bool ok, const juce::String &what) { if (!ok) bad++; std::printf("%s%s\n", ok ? "ok   " : "FAIL ", what.toRawUTF8()); }
struct Song {           /* a phrase in A minor, a little off as people are: scoops, a drifting long note with vibrato, breaths */
    Singer s; double t = 0; std::vector<float> file; size_t at = 0; double pitch = 57;
    Song() { if (const auto *f = std::getenv("SING")) { juce::MemoryBlock m; juce::File::getCurrentWorkingDirectory().getChildFile(f).loadFileAsData(m); file.assign((const float *)m.getData(), (const float *)m.getData() + m.getSize() / 4); } }
    float next()
    {
        if (!file.empty()) { const float x = file[at]; at = (at + 1) % file.size(); return x; }
        static const double n[][4] = {{57, 0.42, -0.35, 0}, {60, 0.36, 0.28, 0}, {62, 0.30, -0.22, 0}, {64, 1.30, -0.30, 0.42}, {62, 0.34, 0.33, 0}, {60, 0.40, -0.25, 0}, {59, 0.36, 0.24, 0}, {57, 1.25, 0.22, 0.38}};
        double u = std::fmod(t, 5.03), len = 0; int i = 0; for (; i < 7 && u >= n[i][1]; i++) u -= n[i][1]; len = n[i][1];
        const double want = n[i][0] + n[i][2] * (1 - 0.25 * u / len) - 0.9 * std::exp(-u / 0.035) + n[i][3] * std::min(1.0, std::max(0.0, (u - 0.35) / 0.4)) * std::sin(6.2831853 * 5.6 * u) + 0.05 * std::sin(t * 31) + 0.04 * std::sin(t * 17.3);
        pitch += (want - pitch) * 0.0016; const bool rest = i == 7 && u > 0.95; const double g = rest ? 0 : std::min(1.0, u / 0.02 + (i > 0 && i != 4 ? 0.75 : 0)) * (0.55 + 0.45 * std::sin(3.14159 * std::min(1.0, u / len + 0.12)));
        s.form = i % 3 == 0 ? Singer::AH : i % 3 == 1 ? Singer::OH : Singer::AH; t += 1 / 48000.0; return s.next(pitch, (float)g * 0.55f);
    }
};
static void run(FxProcessor &p, Song &song, int blocks, int n = 512, bool off = false)
{
    juce::AudioBuffer<float> b(2, n); juce::MidiBuffer m; for (int k = 0; k < blocks; k++) { for (int i = 0; i < n; i++) { const float x = song.next(); b.setSample(0, i, x); b.setSample(1, i, x); } if (off) p.processBlockBypassed(b, m); else p.processBlock(b, m); }
}
static void checks()
{
    const auto start = [](FxProcessor &p) { p.setPlayConfigDetails(2, 2, 48000, 512); p.prepareToPlay(48000, 512); };
    { FxProcessor p; start(p); juce::String lost; for (size_t i = 0; i < p.spec.params.size(); i++) { auto *q = p.param((int)i); if (std::abs(q->convertFrom0to1(q->getValue()) - p.spec.params[i].def) > 1e-3f) lost << p.spec.params[i].id << " "; } check(lost.isEmpty() && p.getProgramName(0) == "INIT" && p.spec.presets.size() == 4, "a new one starts on INIT, three SIGNATURE sounds " + lost); }
    { FxProcessor p; start(p); juce::String lost; juce::AudioBuffer<float> b(2, 512); b.clear(); for (size_t i = 0; i < p.spec.params.size(); i++) { auto *q = p.param((int)i); p.midiLearn.learn(q->getParameterIndex()); const float want = q->getValue() > 0.5f ? 0.0f : 1.0f; juce::MidiBuffer m; m.addEvent(juce::MidiMessage::controllerEvent(1, 21, (int)(want * 127)), 0); p.processBlock(b, m); juce::Thread::sleep(60); juce::Timer::callPendingTimersSynchronously(); if (std::abs(q->getValue() - want) > 0.02f) lost << p.spec.params[i].id << " "; p.midiLearn.forget(q->getParameterIndex()); } check(lost.isEmpty(), "MIDI Learn on every control " + lost); }
    { FxProcessor p; start(p); const int studio = p.getLatencySamples(); Song s; run(p, s, 40); p.param(stimm::MODE)->setValueNotifyingHost(1); run(p, s, 10); juce::MessageManager::getInstance()->runDispatchLoopUntil(60); const int live = p.getLatencySamples(); p.param(stimm::MODE)->setValueNotifyingHost(0); run(p, s, 10); juce::MessageManager::getInstance()->runDispatchLoopUntil(60); check(studio > 7000 && live < 48 && p.getLatencySamples() == studio, "MODE tells the host its delay: " + juce::String(studio) + " / " + juce::String(live)); }
    { FxProcessor p; start(p); p.param(0)->setValueNotifyingHost(0.83f); p.param(stimm::V2)->setValueNotifyingHost(1); p.uiPro = true; juce::MemoryBlock st; p.getStateInformation(st); FxProcessor q; start(q); q.setStateInformation(st.getData(), (int)st.getSize()); bool ok = q.uiPro; for (size_t i = 0; i < p.spec.params.size(); i++) ok = ok && std::abs(p.param((int)i)->getValue() - q.param((int)i)->getValue()) < 1e-4f; check(ok, "state goes out and in"); }
    { FxProcessor p; start(p); p.param(0)->setValueNotifyingHost(0.31f); const bool w = p.writePreset("SB TEST"); FxProcessor q; int at = -1; for (int i = 0; i < q.programCount(); i++) if (q.getProgramName(i) == "SB TEST") at = i; if (at >= 0) q.setCurrentProgram(at); check(w && at >= 4 && std::abs(q.param(0)->getValue() - 0.31f) < 0.002f, "an own preset is written and read again"); FxProcessor::presetFolder().getChildFile("SB TEST.d4fx").deleteFile(); }
    { FxProcessor p; start(p); bool ok = true; for (int i = 0; i < 4; i++) { p.setCurrentProgram(i); juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; for (int k = 0; k < 60; k++) { b.clear(); p.processBlock(b, m); ok = ok && b.getMagnitude(0, 512) < 1e-6f; } } check(ok, "no program sounds by itself"); }
}
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (!std::getenv("SING")) checks();
    const auto num = [](const char *n, double d) { const auto *v = std::getenv(n); return v ? std::atof(v) : d; };
    FxProcessor p; p.setPlayConfigDetails(2, 2, 48000, 512); p.prepareToPlay(48000, 512); p.setCurrentProgram(argc > 3 ? std::atoi(argv[3]) : 0); p.uiPro = argc > 4 && std::atoi(argv[4]) != 0;
    const auto put = [&](int i, double v) { if (v >= 0) p.param(i)->setValueNotifyingHost(p.param(i)->convertTo0to1((float)v)); }; put(stimm::KEY, num("KEY", 10)); put(stimm::SCALE, num("SCALE", 1)); put(stimm::RETUNE, num("RETUNE", -1)); put(stimm::VIBRATO, num("VIBRATO", -1)); put(stimm::NOTE + 8, num("MUTE", -1));
    Song song; std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor()); std::printf("first window %d x %d\n", ed->getWidth(), ed->getHeight()); check(ed->getWidth() <= FxEditor::W, "the first window is not larger than 100 %"); ed->setVisible(true); ed->setSize(FxEditor::W, FxEditor::H); auto *e = dynamic_cast<FxEditor *>(ed.get());
    for (auto *c : ed->getChildren()) if (auto *w = dynamic_cast<FxWindow *>(c)) w->scope.zoom((float)num("ZOOM", 0), 0);
    const int frames = (int)(num("LENGTH", 7.4) * 31.25); for (int i = 0; i < frames; i++) { const auto from = juce::Time::getMillisecondCounterHiRes(); run(p, song, 3); e->refresh(); const int left = 32 - (int)(juce::Time::getMillisecondCounterHiRes() - from); if (left > 0) juce::Thread::sleep(left); }
    const auto edges = [&] {        /* just inside every edge of a control the click must reach that control, and no control may lie outside */
        juce::String lost; for (auto *c : ed->getChildren()) {
            if (!c->isVisible() || c->getTitle().isEmpty()) continue; if (!ed->getLocalBounds().contains(c->getBounds().reduced(c->getWidth() / 5, c->getHeight() / 5))) lost << "outside: " << c->getTitle() << " "; if (c->getTitle() == "Display") continue;
            const auto m = c->getBounds().getCentre(); for (auto d : {juce::Point<int>(1, 0), {-1, 0}, {0, 1}, {0, -1}}) { juce::Point<int> last = m; for (auto q = m; c->getBounds().contains(q) && c->hitTest(q.x - c->getX(), q.y - c->getY()); q += d) last = q; last -= d * 2; if (ed->getComponentAt(last) != c) lost << c->getTitle() << " "; } } return lost; };
    for (bool pro : {false, true}) { const bool had = p.uiPro; e->setPro(pro); const auto l = edges(); check(l.isEmpty(), juce::String(pro ? "PRO: " : "") + "every control answers inside its own edge " + l); e->setPro(had); }
    const float s = argc > 2 ? (float)std::atof(argv[2]) : 1; auto im = ed->createComponentSnapshot(ed->getLocalBounds(), false, s); juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shot.png")); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o);
    { const double a = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 60; i++) { run(p, song, 1); e->refresh(); ed->createComponentSnapshot(ed->getLocalBounds()); } std::printf("a frame of everything: %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - a) / 60); }
    std::printf(bad ? "%d FAILED\n" : "panel ok\n", bad); return bad ? 1 : 0;
}
