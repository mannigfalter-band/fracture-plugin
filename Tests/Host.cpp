// SPDX-FileCopyrightText: 2026 PALIMPSEST contributors
// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Plugin.h"
#include <juce_audio_processors/juce_audio_processors.h>
#if JUCE_MAC
#include <AudioToolbox/AudioToolbox.h>
#include <dlfcn.h>
#endif
#include <fstream>
#include <iostream>

using namespace juce;
static void check(bool ok, const String &what) {
    if (!ok) {
        std::cerr << "FAIL " << what << std::endl;
        std::exit(1);
    }
}
int main(int argc, char **argv) {
    ScopedJuceInitialiser_GUI gui;
    check(argc == 2, "host_check /absolute/path/to/bundle");
    if (String(argv[1]) == "--preview") {
        Fracture original;
        original.prepareToPlay(48000, 64);
        std::unique_ptr<AudioProcessorEditor> view(original.createEditorAndMakeActive());
        auto save = [&](String path) {
            auto snap = view->createComponentSnapshot(view->getLocalBounds());
            auto output = File::getCurrentWorkingDirectory().getChildFile(path);
            output.deleteFile();
            FileOutputStream stream(output);
            check(PNGImageFormat().writeImageToStream(snap, stream), "preview");
        };
        save("Docs/Editor.png");
        bool bound = false;
        for (auto *panel : view->getChildren())
            for (auto *child : panel->getChildren()) {
                if (auto *k = dynamic_cast<Slider *>(child); k && k->getName() == "DEPTH") {
                    k->setValue(73., sendNotificationSync);
                    bound = std::abs(original.values()[fr::Depth] - 73) < .01f;
                }
                if (auto *b = dynamic_cast<TextButton *>(child); b && b->getButtonText() == "ADVANCED")
                    b->onClick();
            }
        check(bound && view->getHeight() == 580, "binding & advanced");
        save("Docs/Advanced.png");
        for (int i = 0; i < fr::programCount; ++i) {
            original.setCurrentProgram(i);
            original.copyBank();
            original.swapBank();
            original.change(fr::Depth, 13.2f);
            MemoryBlock saved;
            original.getStateInformation(saved);
            original.setCurrentProgram((i + 1) % fr::programCount);
            original.setStateInformation(saved.getData(), int(saved.getSize()));
            check(std::abs(original.values()[fr::Depth] - 13.2f) < .001f, "modified state");
            original.swapBank();
            check(original.getCurrentProgram() == i && original.getProgramName(i) == fr::names[i], "base");
            for (int k = 0; k < fr::Count; ++k)
                check(std::abs(original.values()[k] - fr::programs[i][k]) < .001f, fr::specs[k].name);
        }
        return 0;
    }
    File bundle(argv[1]);

    String id = bundle.getFullPathName();
    std::unique_ptr<AudioPluginFormat> format;
#if JUCE_MAC
    if (bundle.hasFileExtension("component")) {
        // Process-local registration. No installation or change to the user's AU database.
        auto path = bundle.getChildFile("Contents/MacOS/FRACTURE").getFullPathName();
        auto handle = dlopen(path.toRawUTF8(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            std::cerr << dlerror() << std::endl;
            return 1;
        }
        auto factory = reinterpret_cast<AudioComponentFactoryFunction>(dlsym(handle, "FRACTUREAUFactory"));
        AudioComponentDescription desc{'aufx', 'Frct', 'Mnft', 0, 0};
        check(factory && AudioComponentRegister(&desc, CFSTR("MANNIGFALTER: FRACTURE"), 512, factory),
              "AU factory");
        format = std::make_unique<AudioUnitPluginFormat>();
        id = "AudioUnit:Effects/aufx,Frct,Mnft";
    } else
#endif
        format = std::make_unique<VST3PluginFormat>();
    OwnedArray<PluginDescription> types;
    format->findAllTypesForFile(types, id);
    check(!types.isEmpty(), "discovery " + id);
    String error;
    auto fx = format->createInstanceFromDescription(*types[0], 48000, 64, error);
    check(fx != nullptr, "open " + error);
    check(fx->getTotalNumInputChannels() == 2 && fx->getTotalNumOutputChannels() == 2, "stereo");

    std::cout << format->getName() << " " << fx->getName() << " parameters: ";
    AudioProcessorParameter *mix = nullptr;
    for (auto *p : fx->getParameters()) {
        auto name = p->getName(64);
        std::cout << name << " ";
        if (name == "MIX")
            mix = p;
    }
    std::cout << std::endl;
    check(mix && fx->getParameters().size() >= fr::Count, "parameters");
    for (auto &spec : fr::specs) {
        bool found = false;
        for (auto *param : fx->getParameters())
            if (param->getName(64) == spec.name)
                found = param->isAutomatable();
        check(found, "automatable " + String(spec.name));
    }
    fx->prepareToPlay(48000, 64);
    check(fx->getLatencySamples() == 96, "latency " + String(fx->getLatencySamples()));
    mix->setValueNotifyingHost(.73f);
    MemoryBlock state;
    fx->getStateInformation(state);
    mix->setValueNotifyingHost(.1f);
    fx->setStateInformation(state.getData(), int(state.getSize()));
    check(std::abs(mix->getValue() - .73f) < .002f, "state restore " + String(mix->getValue()));
    // Compare each binary against its offline core, including live parameter smoothing.
    fr::Engine reference;
    fx->reset();
    auto initial = fr::programs[0];
    initial[fr::Mix] = 73;
    reference.prepare(48000, initial);
    juce::AudioBuffer<float> signal(2, 64);
    MidiBuffer empty;
    double errorEnergy = 0, total = 0;
    for (const auto &cfg : fr::programs) {
        for (int i = 0; i < fr::Count; ++i) {
            auto &spec = fr::specs[i];
            NormalisableRange<float> range(spec.lo, spec.hi, spec.step);
            if (i == fr::Rate)
                range.setSkewForCentre(.4f);
            if (i == fr::Attack || i == fr::Release)
                range.setSkewForCentre(500);
            for (auto *param : fx->getParameters())
                if (param->getName(64) == spec.name)
                    param->setValueNotifyingHost(range.convertTo0to1(cfg[i]));
        }
        for (int j = 0; j < 250; ++j) {
            float a[64], b[64];
            for (int i = 0; i < 64; ++i) {
                a[i] = .21f * std::sin((j * 64 + i) * .047f);
                b[i] = .23f * std::cos((j * 64 + i) * .028f);
                signal.setSample(0, i, a[i]);
                signal.setSample(1, i, b[i]);
            }
            fx->processBlock(signal, empty);
            reference.process(a, b, 64, cfg);
            for (int i = 0; i < 64; ++i) {
                errorEnergy +=
                    std::pow(signal.getSample(0, i) - a[i], 2) + std::pow(signal.getSample(1, i) - b[i], 2);
                total += a[i] * a[i] + b[i] * b[i];
            }
        }
    }
    std::cout << "Binary vs core, relative RMS " << std::sqrt(errorEnergy / total) << std::endl;
    check(errorEnergy < 1.e-5 * total, "offline parity");
    mix->setValueNotifyingHost(1);
    juce::AudioBuffer<float> audio(2, 64);
    MidiBuffer midi;
    double energy = 0;
    for (int n = 0; n < 3000; ++n) {
        for (int i = 0; i < 64; i++)
            for (int c = 0; c < 2; ++c)
                audio.setSample(c, i, float(.18 * std::sin((n * 64 + i) * .037 + c)));
        fx->processBlock(audio, midi);
        if (n > 1500)
            for (int c = 0; c < 2; ++c)
                energy += audio.getRMSLevel(c, 0, 64);
    }
    check(energy > 1 && std::isfinite(energy), "wet signal");
    std::cout << "stereo, state, wet audio OK; avg RMS " << energy / 2998 << std::endl;
    std::unique_ptr<AudioProcessorEditor> editor(fx->createEditorAndMakeActive());
    check(editor && editor->getWidth() > 300, "editor");
    std::cout << "editor " << editor->getWidth() << "x" << editor->getHeight() << std::endl;
    editor.reset();
    std::cout << "editor released" << std::endl;
    fx->releaseResources();
    std::cout << "audio released" << std::endl;
    auto layout = fx->getBusesLayout();
    layout.inputBuses.getReference(0) = layout.outputBuses.getReference(0) = AudioChannelSet::mono();
    check(fx->setBusesLayout(layout), "mono layout");
    fx->prepareToPlay(96000, 128);
    juce::AudioBuffer<float> mono(1, 128);
    mono.clear();
    mono.setSample(0, 0, .2f);
    fx->processBlock(mono, midi);
    mono.clear();
    fx->processBlock(mono, midi);
    check(mono.getMagnitude(0, 128) > .001f, "mono audio");
    fx->releaseResources();
    fx.reset();
    std::cout << "instance released" << std::endl;
    format.reset();
    std::cout << "host OK" << std::endl;
}
