// SPDX-FileCopyrightText: 2026 PALIMPSEST contributors
// SPDX-FileCopyrightText: 2026 FRACTURE contributors
// SPDX-License-Identifier: AGPL-3.0-only

#include "Plugin.h"
using namespace juce;
using namespace fr;
namespace {
const Colour ink(0xff161817), panel(0xff222523), rule(0xff414942), ivory(0xffe6deca), brass(0xffd2ac70),
    sage(0xff8ebeb1), quiet(0xffa4aba0);
struct Finish final : LookAndFeel_V4 {
    Finish() {
        setColour(Slider::textBoxTextColourId, ivory);
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(ComboBox::backgroundColourId, ink);
        setColour(ComboBox::outlineColourId, rule);
        setColour(ComboBox::textColourId, ivory);
        setColour(ComboBox::arrowColourId, sage);
        setColour(PopupMenu::backgroundColourId, panel);
        setColour(PopupMenu::textColourId, ivory);
        setColour(PopupMenu::highlightedBackgroundColourId, rule);
        setColour(TextButton::buttonColourId, panel);
        setColour(TextButton::buttonOnColourId, sage);
        setColour(TextButton::textColourOnId, ink);
        setColour(TextButton::textColourOffId, ivory);
    }
    void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float value, float a, float b,
                          Slider &s) override {
        const float cx = x + w * .5f, cy = y + h * .5f, r = jmin(w, h) * .47f;
        const float angle = a + (b - a) * value;
        auto mark = [&](float t, float from, float to, float thick) {
            g.drawLine(cx + std::sin(t) * from, cy - std::cos(t) * from, cx + std::sin(t) * to,
                       cy - std::cos(t) * to, thick);
        };
        const auto accent =
            s.getName() == "ALGORITHM" || s.getName() == "DEPTH" || s.getName() == "SHAPE" ? brass : sage;
        g.setColour(rule);
        for (int j = 0; j <= 24; ++j)
            mark(a + (b - a) * j / 24, r * .92f, r * (j % 6 ? 1.f : 1.04f), 1.2f);
        Path arc;
        arc.addCentredArc(cx, cy, r * .84f, r * .84f, 0, s.getName() == "TONE" ? (a + b) * .5f : a, angle,
                          true);
        g.setColour(accent);
        g.strokePath(arc, PathStrokeType(2.4f, PathStrokeType::curved, PathStrokeType::rounded));
        const auto face = Rectangle<float>(2 * r * .704f, 2 * r * .704f).withCentre({cx, cy});
        g.setColour(Colours::black.withAlpha(.46f));
        g.fillEllipse(face.translated(0, 3));
        g.setGradientFill(ColourGradient(Colour(0xff484943), cx, cy - r, ink, cx, cy + r, false));
        g.fillEllipse(face);
        g.setColour(rule);
        g.drawEllipse(face, 1);
        g.setColour(ivory);
        mark(angle, r * .28f, r * .68f, 2.4f);
    }
};
class Panel final : public Component, private Timer {
    Fracture &proc;
    Finish finish;
    Slider knobs[Match];
    bool dragging[Match]{}, pressing = false;
    TextButton flags[Count - Match], bank{"A / B"}, copy{"A > B"};
    ComboBox menu;
    TooltipWindow tips{this, 600};
    Params values{};
    float trace[112]{};
    void timerCallback() override {
        values = proc.values();
        for (int i = 0; i < Match; ++i)
            if (!dragging[i])
                knobs[i].setValue(values[i], dontSendNotification);
        for (int i = Match; i < Count; ++i)
            flags[i - Match].setToggleState(values[i] > .5f, dontSendNotification);
        menu.setSelectedId(proc.getCurrentProgram() + 1, dontSendNotification);
        bank.setButtonText(proc.bankB ? "B  /  a" : "A  /  b");
        copy.setButtonText(proc.bankB ? "B > A" : "A > B");
        std::move(trace + 1, trace + 112, trace);
        trace[111] = std::sqrt(unit(proc.activity.load()));
        repaint();
    }

  public:
    TextButton advanced{"ADVANCED"};
    explicit Panel(Fracture &f) : proc(f) {
        setLookAndFeel(&finish);
        const char *help[] = {"Wave Sampler / Texture / Noise FM / Phase Distortion",
                              "Intensity or sampling difference",
                              "Virtual clock, crossover or modulator centre",
                              "Interpolation, polarity, resonance or through zero",
                              "Wet tilt, neutral at 50%",
                              "Parallel blend",
                              "Stereo offset and random independence",
                              "Organic frequency drift",
                              "Pre effect",
                              "Post effect",
                              "0 Hz disables bass protection",
                              "Preserve attacks",
                              "Weight the release of notes",
                              "Time for effect to bloom",
                              "Decay detector recovery",
                              "Respond to spectral complexity",
                              "Random drift speed",
                              "Shared random source at 100%"};
        for (int i = 0; i < Match; ++i) {
            auto &k = knobs[i];
            auto &spec = specs[i];
            k.setName(spec.name);
            k.setTooltip(help[i]);
            k.setSliderStyle(i < 8 ? Slider::RotaryHorizontalVerticalDrag : Slider::LinearHorizontal);
            k.setTextBoxStyle(i < 8 ? Slider::NoTextBox : Slider::TextBoxRight, false, 74, 22);
            k.setNormalisableRange(NormalisableRange<double>(spec.lo, spec.hi, spec.step,
                                                             proc.params[i]->getNormalisableRange().skew));
            k.setDoubleClickReturnValue(true, programs[0][i]);
            k.setTextValueSuffix(String(" ") + spec.unit);
            k.setNumDecimalPlacesToDisplay(i == Rate ? 2 : spec.step == 1 ? 0 : 1);
            k.setColour(Slider::trackColourId, sage);
            k.setColour(Slider::thumbColourId, ivory);
            k.setColour(Slider::backgroundColourId, rule);
            k.onDragStart = [this, i] {
                dragging[i] = true;
                proc.params[i]->beginChangeGesture();
            };
            k.onDragEnd = [this, i] {
                dragging[i] = false;
                proc.params[i]->endChangeGesture();
            };
            k.onValueChange = [this, i] { proc.change(i, float(knobs[i].getValue()), !dragging[i]); };
            addAndMakeVisible(k);
            if (i < 8)
                k.setBounds(16 + i * 116, 149, 116, 112);
            else if (i < 10)
                k.setBounds(20 + (i - 8) * 202, 353, 184, 30);
            else
                k.setBounds(22 + (i - 10) % 4 * 232, 457 + (i - 10) / 4 * 76, 218, 30);
        }
        for (int i = Match; i < Count; ++i) {
            auto &b = flags[i - Match];
            b.setButtonText(i == Gate ? "HOLD" : String(specs[i].name).toUpperCase());
            addAndMakeVisible(b);
            if (i != Gate)
                b.onClick = [this, i] { proc.change(i, 1 - proc.values()[i]); };
            else
                b.onStateChange = [this, &b] {
                    if (pressing != b.isDown()) {
                        pressing = b.isDown();
                        proc.change(Gate, pressing ? 1 : 0);
                    }
                };
        }
        flags[0].setBounds(420, 348, 110, 34);
        flags[1].setBounds(538, 348, 120, 34);
        flags[2].setBounds(837, 28, 101, 36);
        flags[3].setBounds(668, 348, 104, 34);
        flags[4].setBounds(779, 348, 64, 34);
        advanced.setBounds(851, 348, 91, 34);
        addAndMakeVisible(advanced);
        addAndMakeVisible(menu);
        menu.setBounds(446, 28, 226, 36);
        for (int i = 0; i < programCount; ++i) {
            if (i % 4 == 0)
                menu.addSectionHeading(i == 0 ? "PIANO" : i == 4 ? "GUITAR" : "LAYERS");
            menu.addItem(names[i], i + 1);
        }
        menu.onChange = [this] { proc.recall(menu.getSelectedId() - 1, true); };
        bank.setBounds(683, 28, 65, 36);
        copy.setBounds(753, 28, 65, 36);
        bank.setTooltip("Switch between A and B");
        copy.setTooltip("Copy current sound to the other slot");
        bank.onClick = [this] { proc.swapBank(); };
        copy.onClick = [this] { proc.copyBank(); };
        addAndMakeVisible(bank);
        addAndMakeVisible(copy);
        timerCallback();
        startTimerHz(30);
    }
    ~Panel() override {
        stopTimer();
        if (pressing)
            proc.change(Gate, 0);
        setLookAndFeel(nullptr);
    }
    void paint(Graphics &g) override {
        g.fillAll(ink);
        auto label = [&](String text, int x, int y, int w, float size, Colour colour, bool centre = false) {
            g.setColour(colour);
            g.setFont(FontOptions(size, Font::bold));
            g.drawText(text, x, y, w, 24, centre ? Justification::centred : Justification::centredLeft);
        };
        Colour rust(0xffda915f);
        g.setColour(Colour(0xff101312));
        g.fillRect(0, 0, 960, 93);
        for (int i = 0; i < 9; ++i) {
            float x = 26 + 5 * i, y = 42 + float((i * 13) % 18);
            g.setColour(i % 3 == 0 ? rust : brass);
            g.drawLine(x, 21, x, y - 5, 2);
            g.setColour(sage);
            g.drawLine(x + 3, y, x + 3, 70, 2);
        }
        label("M A N N I G F A L T E R", 90, 14, 215, 12, brass);
        label("FRACTURE", 88, 40, 204, 33, ivory);
        label("SIGNAL  /  DELTA", 298, 13, 135, 11, sage);
        for (int i = 0; i < 112; ++i) {
            float h = .6f + trace[i] * 17;
            g.setColour(i % 4 ? brass : sage);
            g.drawVerticalLine(299 + i, 55 - h, 55 + h);
        }
        g.setColour(rule);
        for (int y : {92, 316, 404})
            g.drawHorizontalLine(y, 20, 940);
        int alg = std::clamp(int(values[Algo]), 0, 3);
        const char *voicing[][2] = {{"Clock", "Interpolation"},
                                    {"Crossover", "Polarity"},
                                    {"Centre", "Resonance"},
                                    {"Centre", "Through zero"}};
        for (int i = 0; i < 8; ++i) {
            int x = 16 + i * 116;
            label(specs[i].name, x, 112, 116, 14, ivory, true);
            String v = i ? String(values[i], 1) + " %" : String(algorithms[alg]);
            label(v, x, 262, 116, i ? 16 : 14, i == 0 ? rust : sage, true);
            if (i == 2 || i == 3)
                label(voicing[alg][i - 2], x, 285, 116, 12, quiet, true);
        }
        for (int i = 8; i < 10; ++i)
            label(String(specs[i].name).toUpperCase(), 22 + (i - 8) * 202, 326, 150, 12, brass);
        if (getHeight() > 410) {
            g.setColour(panel);
            g.fillRect(0, 405, 960, 175);
            for (int i = 10; i < Match; ++i)
                label(String(specs[i].name).toUpperCase(), 26 + (i - 10) % 4 * 232, 432 + (i - 10) / 4 * 76,
                      210, 13, ivory);
        }
    }
};
class Editor final : public AudioProcessorEditor {
    Panel contents;
    bool open = false;
    void layout(float scale) {
        int h = open ? 580 : 406;
        setResizeLimits(816, int(.85 * h), 1632, int(1.7 * h));
        getConstrainer()->setFixedAspectRatio(960. / h);
        setSize(roundToInt(960 * scale), roundToInt(h * scale));
        resized();
    }

  public:
    explicit Editor(Fracture &p) : AudioProcessorEditor(p), contents(p) {
        addAndMakeVisible(contents);
        setResizable(true, true);
        contents.advanced.onClick = [this] {
            open = !open;
            contents.advanced.setToggleState(open, dontSendNotification);
            layout(getWidth() / 960.f);
        };
        layout(1);
    }
    void resized() override {
        contents.setBounds(0, 0, 960, open ? 580 : 406);
        contents.setTransform(
            AffineTransform::scale(getWidth() / 960.f, getHeight() / (open ? 580.f : 406.f)));
    }
};
} // namespace
AudioProcessorEditor *Fracture::createEditor() {
    return new Editor(*this);
}
