// SPDX-FileCopyrightText: 2026 PALIMPSEST contributors
// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Plugin.h"
using namespace juce;
using namespace fr;
static_assert(std::atomic<float>::is_always_lock_free && std::atomic<int>::is_always_lock_free);
Fracture::Fracture()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", AudioChannelSet::stereo(), true)
                         .withOutput("Output", AudioChannelSet::stereo(), true)) {
    for (int i = 0; i < Count; ++i) {
        auto &s = specs[i];
        ParameterID id{s.id, 1};
        float def = programs[0][i];
        if (i == Algo)
            params[i] = new AudioParameterChoice(id, s.name, StringArray(algorithms, 4), int(def));
        else if (i >= Match)
            params[i] = new AudioParameterBool(id, s.name, def > .5f);
        else {
            NormalisableRange<float> range(s.lo, s.hi, s.step);
            if (i == Rate)
                range.setSkewForCentre(.4f);
            if (i == Attack || i == Release)
                range.setSkewForCentre(500);
            auto attr = AudioParameterFloatAttributes().withLabel(s.unit).withStringFromValueFunction(
                [i](float x, int) {
                    return String(x, i == Rate ? 2 : specs[i].step == 1 ? 0 : 1);
                });
            params[i] = new AudioParameterFloat(id, s.name, range, def, attr);
        }
        addParameter(params[i]);
        other[i].store(def);
    }
}
Params Fracture::values() const noexcept {
    Params a{};
    a[Algo] = float(static_cast<AudioParameterChoice *>(params[Algo])->getIndex());
    for (int i = 1; i < Count; ++i)
        a[i] = i >= Match ? float(static_cast<AudioParameterBool *>(params[i])->get())
                          : static_cast<AudioParameterFloat *>(params[i])->get();
    return a;
}
bool Fracture::isBusesLayoutSupported(const BusesLayout &b) const {
    auto in = b.getMainInputChannelSet();
    return in == b.getMainOutputChannelSet() &&
           (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
}
void Fracture::prepareToPlay(double fs, int) {
    engine.prepare(fs, values());
    setLatencySamples(engine.latency());
}
void Fracture::reset() {
    engine.prepare(getSampleRate(), values());
}
void Fracture::run(AudioBuffer<float> &b, Params a) {
    ScopedNoDenormals denormals;
    if (b.getNumChannels() < 1)
        return;
    engine.process(b.getWritePointer(0), b.getNumChannels() > 1 ? b.getWritePointer(1) : nullptr,
                   b.getNumSamples(), a);
    activity.store(engine.activity, std::memory_order_relaxed);
}
void Fracture::processBlock(AudioBuffer<float> &b, MidiBuffer &) {
    run(b, values());
}
void Fracture::processBlockBypassed(AudioBuffer<float> &b, MidiBuffer &) {
    auto a = values();
    a[Bypass] = 1;
    run(b, a);
}
void Fracture::change(int i, float v, bool single) {
    auto &par = *params[i];
    if (single)
        par.beginChangeGesture();
    par.setValueNotifyingHost(par.convertTo0to1(v));
    if (single)
        par.endChangeGesture();
}
void Fracture::recall(int i, bool gesture) {
    if (i < 0 || i >= programCount)
        return;
    program.store(i);
    for (int j = 0; j < Bypass; ++j)
        change(j, programs[i][j], gesture);
}
void Fracture::copyBank() {
    auto a = values();
    for (int i = 0; i < Bypass; ++i)
        other[i] = a[i];
    otherProgram = program.load();
}
void Fracture::swapBank() {
    auto a = values();
    program = otherProgram.exchange(program.load());
    for (int i = 0; i < Bypass; ++i)
        change(i, other[i].exchange(a[i]));
    bankB = !bankB.load();
}
void Fracture::getStateInformation(MemoryBlock &dest) {
    XmlElement xml("FRACTURE");
    xml.setAttribute("version", 1);
    xml.setAttribute("B", bankB.load());
    xml.setAttribute("base", getCurrentProgram());
    xml.setAttribute("other", otherProgram.load());
    auto a = values();
    for (int i = 0; i < Count; ++i) {
        xml.setAttribute(specs[i].id, double(a[i]));
        xml.setAttribute(String("alt_") + specs[i].id, double(other[i].load()));
    }
    copyXmlToBinary(xml, dest);
}
void Fracture::setStateInformation(const void *data, int n) {
    auto xml = getXmlFromBinary(data, n);
    if (!xml || !xml->hasTagName("FRACTURE") || xml->getIntAttribute("version") != 1)
        return;
    program = jlimit(0, programCount - 1, xml->getIntAttribute("base"));
    otherProgram = jlimit(0, programCount - 1, xml->getIntAttribute("other"));
    bankB = xml->getBoolAttribute("B");
    for (int i = 0; i < Count; ++i) {
        auto read = [&](String key, int index) {
            float def = programs[index][i];
            float v = float(xml->getDoubleAttribute(key, def));
            return std::isfinite(v) ? jlimit(specs[i].lo, specs[i].hi, v) : def;
        };
        other[i] = read(String("alt_") + specs[i].id, otherProgram.load());
        change(i, read(specs[i].id, program.load()), false);
    }
}
AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
    return new Fracture();
}
