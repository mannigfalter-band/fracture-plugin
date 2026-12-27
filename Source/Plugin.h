// SPDX-FileCopyrightText: 2026 PALIMPSEST contributors
// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#pragma once
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
class Fracture final : public juce::AudioProcessor {
  public:
    Fracture();
    const juce::String getName() const override { return "FRACTURE"; }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor *createEditor() override;
    int getNumPrograms() override { return fr::programCount; }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram(int i) override { recall(i, false); }
    const juce::String getProgramName(int i) override {
        return i >= 0 && i < fr::programCount ? fr::names[i] : "";
    }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorParameter *getBypassParameter() const override { return params[fr::Bypass]; }
    std::array<juce::RangedAudioParameter *, fr::Count> params{};
    fr::Params values() const noexcept;
    void recall(int, bool);
    void change(int, float, bool = true);
    void swapBank();
    void copyBank();
    std::atomic<bool> bankB{false};
    std::atomic<float> activity{0};

  private:
    void run(juce::AudioBuffer<float> &, fr::Params);
    std::array<std::atomic<float>, fr::Count> other{};
    std::atomic<int> program{0}, otherProgram{0};
    fr::Engine engine;
};
