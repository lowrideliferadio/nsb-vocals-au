#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace {
const juce::Colour kBgOuter     (0xff0c0e12);
const juce::Colour kChassisDark (0xff15181e);
const juce::Colour kPanelRecess (0xff0f1217);
const juce::Colour kSteelBorder (0xff2e3440);
const juce::Colour kSteelHi     (0xff464f5e);
const juce::Colour kAmber       (0xfff0a030);
const juce::Colour kEmerald     (0xff00e599);
const juce::Colour kCrimson     (0xffff3b3b);
const juce::Colour kTextBright  (0xffeef1f6);
const juce::Colour kTextDim     (0xff8a94a6);
} // namespace

// ============================================================================
// NSBHwLookAndFeel (Strict 0px Square Corners + Machined Knurled Knobs)
// ============================================================================
NSBHwLookAndFeel::NSBHwLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, kPanelRecess);
    setColour(juce::ComboBox::outlineColourId, kSteelBorder);
    setColour(juce::ComboBox::textColourId, kTextBright);
    setColour(juce::ComboBox::arrowColourId, kAmber);
    setColour(juce::PopupMenu::backgroundColourId, kChassisDark);
    setColour(juce::PopupMenu::textColourId, kTextBright);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAmber);
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

void NSBHwLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider&)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float radius = std::min(width, height) * 0.44f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // 1. Engraved outer tick marks around dial
    constexpr int numTicks = 21;
    for (int i = 0; i < numTicks; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        bool major = (i % 5 == 0);
        float r0 = radius + 4.0f;
        float r1 = radius + (major ? 10.0f : 7.0f);
        bool lit = (t <= sliderPos + 0.001f);
        g.setColour(lit ? kAmber.withAlpha(major ? 0.95f : 0.72f)
                        : kSteelHi.withAlpha(major ? 0.75f : 0.42f));
        g.drawLine(cx + std::cos(a) * r0, cy + std::sin(a) * r0,
                   cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   major ? 1.8f : 1.1f);
    }

    // 2. Glowing amber value arc
    juce::Path bgArc, valArc;
    bgArc.addCentredArc(cx, cy, radius + 1.5f, radius + 1.5f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff232830));
    g.strokePath(bgArc, juce::PathStrokeType(2.5f));

    if (sliderPos > 0.001f) {
        valArc.addCentredArc(cx, cy, radius + 1.5f, radius + 1.5f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(kAmber.withAlpha(0.28f));
        g.strokePath(valArc, juce::PathStrokeType(5.0f));
        g.setColour(kAmber);
        g.strokePath(valArc, juce::PathStrokeType(2.5f));
    }

    // 3. Cast hardware drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(cx - radius + 2.0f, cy - radius + 4.0f, radius * 2.0f, radius * 2.0f);

    // 4. Outer knurled dark-aluminum grip ring
    juce::ColourGradient outerGrad(juce::Colour(0xff3a404c), cx - radius * 0.5f, cy - radius * 0.6f,
                                   juce::Colour(0xff101318), cx + radius * 0.6f, cy + radius * 0.7f, false);
    g.setGradientFill(outerGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Knurling notches around rim
    constexpr int numKnurls = 28;
    for (int i = 0; i < numKnurls; ++i) {
        float ka = juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(numKnurls);
        g.setColour((i % 2 == 0) ? juce::Colours::black.withAlpha(0.45f)
                                 : juce::Colours::white.withAlpha(0.08f));
        g.drawLine(cx + std::cos(ka) * (radius * 0.80f), cy + std::sin(ka) * (radius * 0.80f),
                   cx + std::cos(ka) * (radius * 0.98f), cy + std::sin(ka) * (radius * 0.98f), 1.2f);
    }

    // 5. Inner brushed aluminum machined cap
    const float capR = radius * 0.76f;
    juce::ColourGradient capGrad(juce::Colour(0xff2d333d), cx - capR * 0.5f, cy - capR * 0.5f,
                                 juce::Colour(0xff171a20), cx + capR * 0.6f, cy + capR * 0.6f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    g.setColour(juce::Colour(0xff525b6b).withAlpha(0.55f));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // 6. Glowing amber indicator pointer notch
    const float ptrAngle = angle - juce::MathConstants<float>::halfPi;
    const float px0 = cx + std::cos(ptrAngle) * (capR * 0.25f);
    const float py0 = cy + std::sin(ptrAngle) * (capR * 0.25f);
    const float px1 = cx + std::cos(ptrAngle) * (capR * 0.90f);
    const float py1 = cy + std::sin(ptrAngle) * (capR * 0.90f);

    g.setColour(kAmber.withAlpha(0.35f));
    g.drawLine(px0, py0, px1, py1, 5.0f);
    g.setColour(kAmber);
    g.drawLine(px0, py0, px1, py1, 2.4f);
}

void NSBHwLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox&)
{
    g.setColour(kPanelRecess);
    g.fillRect(0, 0, width, height);
    g.setColour(kSteelBorder);
    g.drawRect(0, 0, width, height, 1);

    // Sharp right-side arrow triangle
    juce::Path arrow;
    const float ax = static_cast<float>(width - 15);
    const float ay = static_cast<float>(height) * 0.5f;
    arrow.addTriangle(ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.5f);
    g.setColour(kAmber);
    g.fillPath(arrow);
}

void NSBHwLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(kChassisDark);
    g.setColour(kSteelHi);
    g.drawRect(0, 0, width, height, 1);
}

void NSBHwLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted,
                                         bool isTicked, bool, const juce::String& text,
                                         const juce::String&, const juce::Drawable*,
                                         const juce::Colour*)
{
    if (isSeparator) {
        g.setColour(kSteelBorder);
        g.fillRect(area.reduced(4, 0).withHeight(1));
        return;
    }
    if (isHighlighted && isActive) {
        g.setColour(kAmber);
        g.fillRect(area);
        g.setColour(juce::Colours::black);
    } else {
        g.setColour(isTicked ? kAmber : kTextBright);
    }
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText(text, area.reduced(10, 0), juce::Justification::centredLeft, true);
}

// ============================================================================
// AnalogVUMeter (Warm-Amber Backlit Glass Window + Ballistic Pivoting Needle)
// ============================================================================
AnalogVUMeter::AnalogVUMeter(Mode m, juce::String titleText)
    : mode(m), title(std::move(titleText))
{
    currentNorm = (mode == Mode::GainReduction) ? 1.0f : 0.0f;
    targetNorm  = currentNorm;
}

void AnalogVUMeter::setValueDb(float db)
{
    if (mode == Mode::GainReduction) {
        // GR: 0 dB rests on the right (0 VU = 0.78), 16+ dB swings left toward 0.05
        float clamped = std::clamp(db, 0.0f, 18.0f);
        targetNorm = 0.78f - (clamped / 18.0f) * 0.73f;
    } else {
        // Output VU: -20 dB -> 0.05, 0 dB -> 0.78, +3 dB -> 0.96
        float clamped = std::clamp(db, -24.0f, 3.0f);
        if (clamped <= 0.0f)
            targetNorm = 0.05f + ((clamped + 24.0f) / 24.0f) * 0.73f;
        else
            targetNorm = 0.78f + (clamped / 3.0f) * 0.18f;
    }

    // Authentic VU needle ballistics (faster attack, smooth damped return)
    float speed = (mode == Mode::GainReduction)
                      ? ((targetNorm < currentNorm) ? 0.38f : 0.14f)
                      : ((targetNorm > currentNorm) ? 0.35f : 0.14f);
    currentNorm += (targetNorm - currentNorm) * speed;
    repaint();
}

void AnalogVUMeter::paint(juce::Graphics& g)
{
    auto b = getLocalBounds();

    // Recessed 0px square dark hardware bezel
    g.setColour(juce::Colour(0xff090b0e));
    g.fillRect(b);
    g.setColour(kSteelBorder);
    g.drawRect(b, 1);
    g.setColour(juce::Colour(0xff040507));
    g.drawRect(b.reduced(1), 2);

    auto glass = b.reduced(5);

    // Warm-amber backlit vintage VU bulb gradient
    juce::ColourGradient bulbGrad(
        juce::Colour(0xfff5cb7c), glass.getCentreX() * 1.0f, glass.getY() + glass.getHeight() * 0.36f,
        juce::Colour(0xff4a2d0d), static_cast<float>(glass.getX()), static_cast<float>(glass.getBottom()), true);
    bulbGrad.addColour(0.55, juce::Colour(0xffc98f3c));
    g.setGradientFill(bulbGrad);
    g.fillRect(glass);

    // Subtle inner top/side shadow vignette
    g.setColour(juce::Colours::black.withAlpha(0.32f));
    g.drawRect(glass, 2);

    // Scale geometry
    const float pivotX = glass.getCentreX() * 1.0f;
    const float pivotY = glass.getBottom() + glass.getHeight() * 0.30f;
    const float arcR   = glass.getHeight() * 0.98f;
    const float startAng = -0.68f; // radians from straight up (-39 deg)
    const float endAng   =  0.68f; // (+39 deg)
    const float zeroAng  = startAng + 0.78f * (endAng - startAng);

    // Main black scale arc (-20 to 0)
    juce::Path blackArc;
    blackArc.addCentredArc(pivotX, pivotY, arcR, arcR, 0.0f, startAng, zeroAng, true);
    g.setColour(juce::Colour(0xff1c140a));
    g.strokePath(blackArc, juce::PathStrokeType(2.2f));

    // Red overload arc (0 to +3)
    juce::Path redArc;
    redArc.addCentredArc(pivotX, pivotY, arcR, arcR, 0.0f, zeroAng, endAng, true);
    g.setColour(juce::Colour(0xffb81d18));
    g.strokePath(redArc, juce::PathStrokeType(3.6f));

    // Printed scale ticks & numbers
    struct TickMark { float norm; const char* text; bool isRed; };
    const TickMark grTicks[] = {
        { 0.06f, "-16", false }, { 0.22f, "-12", false }, { 0.38f, "-8", false },
        { 0.54f, "-4",  false }, { 0.66f, "-2",  false }, { 0.78f, "0",  true  },
        { 0.92f, "+2",  true  }
    };
    const TickMark outTicks[] = {
        { 0.06f, "-20", false }, { 0.24f, "-10", false }, { 0.40f, "-7", false },
        { 0.54f, "-5",  false }, { 0.66f, "-3",  false }, { 0.78f, "0",  true  },
        { 0.92f, "+3",  true  }
    };
    const TickMark* ticks = (mode == Mode::GainReduction) ? grTicks : outTicks;

    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    for (int i = 0; i < 7; ++i) {
        float a = startAng + ticks[i].norm * (endAng - startAng) - juce::MathConstants<float>::halfPi;
        float x0 = pivotX + std::cos(a) * (arcR - 5.0f);
        float y0 = pivotY + std::sin(a) * (arcR - 5.0f);
        float x1 = pivotX + std::cos(a) * (arcR + 6.0f);
        float y1 = pivotY + std::sin(a) * (arcR + 6.0f);
        g.setColour(ticks[i].isRed ? juce::Colour(0xffb81d18) : juce::Colour(0xff1c140a));
        g.drawLine(x0, y0, x1, y1, 1.6f);

        float lx = pivotX + std::cos(a) * (arcR + 15.0f);
        float ly = pivotY + std::sin(a) * (arcR + 15.0f);
        g.drawText(ticks[i].text, static_cast<int>(lx - 14), static_cast<int>(ly - 6), 28, 12,
                   juce::Justification::centred, false);
    }

    // VU emblem & title printed on meter face
    g.setColour(juce::Colour(0xff23170b).withAlpha(0.88f));
    g.setFont(juce::Font(juce::FontOptions(18.0f).withStyle("Bold")));
    g.drawText("VU", glass.withTrimmedTop(glass.getHeight() / 2 - 4).withHeight(22),
               juce::Justification::centred, false);

    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(title, glass.withTrimmedTop(glass.getHeight() - 20).withHeight(14),
               juce::Justification::centred, false);

    // Clip needle inside glass window
    g.saveState();
    g.reduceClipRegion(glass);

    const float needleAng = startAng + std::clamp(currentNorm, 0.02f, 0.98f) * (endAng - startAng)
                            - juce::MathConstants<float>::halfPi;
    const float nx = pivotX + std::cos(needleAng) * (arcR + 5.0f);
    const float ny = pivotY + std::sin(needleAng) * (arcR + 5.0f);

    // Needle drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.28f));
    g.drawLine(pivotX + 2.0f, pivotY + 2.0f, nx + 2.0f, ny + 2.0f, 2.2f);
    // Needle body
    g.setColour(juce::Colour(0xff140d06));
    g.drawLine(pivotX, pivotY, nx, ny, 2.0f);
    // Red needle tip accent
    const float tipX0 = pivotX + std::cos(needleAng) * (arcR - 14.0f);
    const float tipY0 = pivotY + std::sin(needleAng) * (arcR - 14.0f);
    g.setColour(juce::Colour(0xffc9241a));
    g.drawLine(tipX0, tipY0, nx, ny, 2.0f);

    // Bottom pivot cap cover
    g.setColour(juce::Colour(0xff12151a));
    g.fillRect(glass.getCentreX() - 24, glass.getBottom() - 8, 48, 10);

    // Subtle glass glare reflection streak across top
    juce::ColourGradient glare(juce::Colours::white.withAlpha(0.16f), static_cast<float>(glass.getX()), static_cast<float>(glass.getY()),
                               juce::Colours::white.withAlpha(0.0f), static_cast<float>(glass.getX()), glass.getY() + glass.getHeight() * 0.42f, false);
    g.setGradientFill(glare);
    g.fillRect(glass.getX(), glass.getY(), glass.getWidth(), static_cast<int>(glass.getHeight() * 0.42f));

    g.restoreState();
}

// ============================================================================
// SegmentedLEDMeter (28 Crisp 0px Square LED Light Cells + Peak Hold)
// ============================================================================
SegmentedLEDMeter::SegmentedLEDMeter(juce::String labelText) : label(std::move(labelText)) {}

void SegmentedLEDMeter::setLevelDb(float db)
{
    levelDb = std::clamp(db, -60.0f, 0.0f);
    if (levelDb >= peakHoldDb) {
        peakHoldDb = levelDb;
        peakHoldFrames = 36;
    } else if (peakHoldFrames > 0) {
        --peakHoldFrames;
    } else {
        peakHoldDb = std::max(levelDb, peakHoldDb - 0.85f);
    }
    repaint();
}

void SegmentedLEDMeter::paint(juce::Graphics& g)
{
    auto b = getLocalBounds();
    auto labelArea = b.removeFromTop(18);
    g.setColour(kTextDim);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText(label, labelArea, juce::Justification::centred, false);

    auto meterBox = b.reduced(2, 0);
    g.setColour(juce::Colour(0xff080a0d));
    g.fillRect(meterBox);
    g.setColour(kSteelBorder);
    g.drawRect(meterBox, 1);

    auto inner = meterBox.reduced(4);
    constexpr int numSegs = 28;
    const float gap = 2.0f;
    const float segH = (static_cast<float>(inner.getHeight()) - gap * (numSegs - 1)) / static_cast<float>(numSegs);

    auto dbToSeg = [&](float db) {
        float norm = std::clamp((db + 54.0f) / 54.0f, 0.0f, 1.0f);
        return static_cast<int>(std::round(norm * numSegs));
    };

    const int litSegs = dbToSeg(levelDb);
    const int peakSeg = dbToSeg(peakHoldDb) - 1;

    for (int i = 0; i < numSegs; ++i) {
        // i = 0 is bottom, i = numSegs - 1 is top
        float segY = static_cast<float>(inner.getBottom()) - (i + 1) * segH - i * gap;
        juce::Rectangle<float> cell(static_cast<float>(inner.getX()), segY,
                                    static_cast<float>(inner.getWidth()), std::max(2.0f, segH));

        juce::Colour onCol = kEmerald;
        if (i >= 24)      onCol = kCrimson;
        else if (i >= 18) onCol = kAmber;

        bool isLit = (i < litSegs) || (i == peakSeg && peakHoldDb > -52.0f);
        if (isLit) {
            g.setColour(onCol.withAlpha(0.28f));
            g.fillRect(cell.expanded(1.5f, 1.0f));
            g.setColour(onCol);
            g.fillRect(cell);
        } else {
            g.setColour(onCol.withMultipliedAlpha(0.12f).darker(0.55f));
            g.fillRect(cell);
        }
    }
}

// ============================================================================
// HardwareToggleButton (Illuminated 0px Square Push-Button Switch)
// ============================================================================
HardwareToggleButton::HardwareToggleButton(const juce::String& text, juce::Colour glowColour)
    : juce::ToggleButton(text), accent(glowColour)
{
    setClickingTogglesState(true);
}

void HardwareToggleButton::paintButton(juce::Graphics& g, bool isHover, bool)
{
    auto b = getLocalBounds();
    const bool on = getToggleState();

    // Sharp 0px outer bezel
    g.setColour(on ? accent.withAlpha(0.22f) : juce::Colour(0xff101318));
    g.fillRect(b);

    // Subtle top bevel highlight
    g.setColour(on ? accent : (isHover ? kSteelHi : kSteelBorder));
    g.drawRect(b, on ? 2 : 1);

    // Square LED indicator on left side of button
    auto led = juce::Rectangle<int>(b.getX() + 10, b.getCentreY() - 4, 8, 8);
    if (on) {
        g.setColour(accent.withAlpha(0.35f));
        g.fillRect(led.expanded(3));
        g.setColour(accent);
        g.fillRect(led);
    } else {
        g.setColour(juce::Colour(0xff2a303a));
        g.fillRect(led);
    }

    g.setColour(on ? kTextBright : kTextDim);
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText(getButtonText(), b.withTrimmedLeft(24), juce::Justification::centredLeft, false);
}

// ============================================================================
// Main Editor (920 x 520 px Boutique Rack Chassis)
// ============================================================================
NSBVocalsAudioProcessorEditor::NSBVocalsAudioProcessorEditor(NSBVocalsAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setLookAndFeel(&hwLnf);
    setSize(920, 520);
    setResizable(false, false);

    nsbzLogo = juce::ImageCache::getFromMemory(BinaryData::nsbz_logo_png, BinaryData::nsbz_logo_pngSize);

    // Preset selector
    presetBox.addItemList(NSBVocalsAudioProcessor::getPresetNames(), 1);
    presetBox.setSelectedItemIndex(processorRef.getCurrentPresetIndex(), juce::dontSendNotification);
    presetBox.onChange = [this] {
        int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0) processorRef.applyPreset(idx);
    };
    addAndMakeVisible(presetBox);

    addAndMakeVisible(autoButton);
    addAndMakeVisible(bypassButton);
    autoAttach   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "autoMode", autoButton);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "bypass", bypassButton);

    addAndMakeVisible(vuGR);
    addAndMakeVisible(vuOut);
    addAndMakeVisible(ledIn);
    addAndMakeVisible(ledOut);

    auto initKnob = [&](KnobSlot& slot, const juce::String& paramId, const juce::String& title, bool isDb) {
        slot.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slot.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slot.slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                        juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible(slot.slider);

        slot.titleLabel.setText(title, juce::dontSendNotification);
        slot.titleLabel.setJustificationType(juce::Justification::centred);
        slot.titleLabel.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        slot.titleLabel.setColour(juce::Label::textColourId, kTextBright);
        addAndMakeVisible(slot.titleLabel);

        slot.valueLabel.setJustificationType(juce::Justification::centred);
        slot.valueLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        slot.valueLabel.setColour(juce::Label::backgroundColourId, kPanelRecess);
        slot.valueLabel.setColour(juce::Label::outlineColourId, kSteelBorder);
        slot.valueLabel.setColour(juce::Label::textColourId, kAmber);
        addAndMakeVisible(slot.valueLabel);

        slot.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processorRef.apvts, paramId, slot.slider);

        auto updateTxt = [&slot, isDb]() {
            double v = slot.slider.getValue();
            if (isDb) {
                juce::String sign = (v > 0.05) ? "+" : "";
                slot.valueLabel.setText(sign + juce::String(v, 1) + " dB", juce::dontSendNotification);
            } else {
                slot.valueLabel.setText(juce::String(static_cast<int>(std::round(v))) + "%", juce::dontSendNotification);
            }
        };
        slot.slider.onValueChange = updateTxt;
        updateTxt();
    };

    initKnob(kClean, "clean", "CLEAN",  false);
    initKnob(kGate,  "gate",  "GATE",   false);
    initKnob(kDeEss, "deEss", "DE-ESS", false);
    initKnob(kComp,  "comp",  "COMP",   false);
    initKnob(kEcho,  "echo",  "ECHO",   false);
    initKnob(kOut,   "outDb", "OUT",    true);

    startTimerHz(30);
}

NSBVocalsAudioProcessorEditor::~NSBVocalsAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void NSBVocalsAudioProcessorEditor::drawRackEarsAndScrews(juce::Graphics& g)
{
    const int earW = 24;
    const int h = getHeight();
    const int w = getWidth();

    // Left & right rack-mount ears (sharp 0px dark steel)
    g.setColour(juce::Colour(0xff0b0d11));
    g.fillRect(0, 0, earW, h);
    g.fillRect(w - earW, 0, earW, h);
    g.setColour(kSteelBorder);
    g.drawLine(static_cast<float>(earW), 0.0f, static_cast<float>(earW), static_cast<float>(h), 1.0f);
    g.drawLine(static_cast<float>(w - earW), 0.0f, static_cast<float>(w - earW), static_cast<float>(h), 1.0f);

    // 4 machined hex rack screws
    auto drawHexBolt = [&](float cx, float cy) {
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
        juce::ColourGradient boltGrad(juce::Colour(0xff4a5260), cx - 4.0f, cy - 4.0f,
                                      juce::Colour(0xff191d24), cx + 4.0f, cy + 4.0f, false);
        g.setGradientFill(boltGrad);
        g.fillEllipse(cx - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour(juce::Colour(0xff0b0d10));
        juce::Path hex;
        for (int i = 0; i < 6; ++i) {
            float a = juce::MathConstants<float>::twoPi * i / 6.0f;
            float hx = cx + std::cos(a) * 3.0f;
            float hy = cy + std::sin(a) * 3.0f;
            if (i == 0) hex.startNewSubPath(hx, hy);
            else        hex.lineTo(hx, hy);
        }
        hex.closeSubPath();
        g.fillPath(hex);
    };

    drawHexBolt(12.0f, 28.0f);
    drawHexBolt(12.0f, static_cast<float>(h - 28));
    drawHexBolt(static_cast<float>(w - 12), 28.0f);
    drawHexBolt(static_cast<float>(w - 12), static_cast<float>(h - 28));

    // Rack mounting slots
    g.setColour(juce::Colour(0xff050608));
    g.fillRect(6, 70, 12, 26);
    g.fillRect(6, h - 96, 12, 26);
    g.fillRect(w - 18, 70, 12, 26);
    g.fillRect(w - 18, h - 96, 12, 26);
}

void NSBVocalsAudioProcessorEditor::drawActivityLED(juce::Graphics& g, juce::Rectangle<int> area,
                                                    const juce::String& label, float intensity,
                                                    juce::Colour colour)
{
    intensity = std::clamp(intensity, 0.0f, 1.0f);
    auto led = juce::Rectangle<int>(area.getX() + 4, area.getCentreY() - 4, 8, 8);

    if (intensity > 0.05f) {
        g.setColour(colour.withAlpha(0.32f * intensity));
        g.fillRect(led.expanded(3));
        g.setColour(colour.withAlpha(0.35f + 0.65f * intensity));
        g.fillRect(led);
    } else {
        g.setColour(colour.withMultipliedAlpha(0.14f).darker(0.5f));
        g.fillRect(led);
    }
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawRect(led, 1);

    g.setColour(intensity > 0.15f ? kTextBright : kTextDim);
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText(label, area.withTrimmedLeft(16), juce::Justification::centredLeft, false);
}

void NSBVocalsAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBgOuter);

    // Main brushed gunmetal faceplate between rack ears
    auto face = getLocalBounds().reduced(24, 0);
    juce::ColourGradient faceGrad(juce::Colour(0xff1b1f26), 0.0f, 0.0f,
                                  juce::Colour(0xff111419), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(faceGrad);
    g.fillRect(face);

    // Subtle procedural horizontal brushed-metal grain lines
    for (int y = 0; y < getHeight(); y += 3) {
        g.setColour((y % 6 == 0) ? juce::Colours::white.withAlpha(0.018f)
                                 : juce::Colours::black.withAlpha(0.035f));
        g.fillRect(face.getX(), y, face.getWidth(), 1);
    }

    drawRackEarsAndScrews(g);

    // Top Header Bar (y: 0..76)
    auto header = juce::Rectangle<int>(24, 0, getWidth() - 48, 76);
    g.setColour(juce::Colour(0xff0f1217));
    g.fillRect(header);
    g.setColour(kAmber);
    g.fillRect(header.getX(), header.getBottom() - 2, header.getWidth(), 2);

    // Embed Dizzy's exact distressed Old English NSBZ logo in header!
    if (nsbzLogo.isValid()) {
        g.drawImageWithin(nsbzLogo, 38, 8, 108, 60, juce::RectanglePlacement::centred);
    }

    // Engraved "VOCALS" hardware lettering right beside the NSBZ logo
    g.setColour(kTextBright);
    g.setFont(juce::Font(juce::FontOptions(24.0f).withStyle("Bold")));
    g.drawText("VOCALS", 154, 16, 150, 28, juce::Justification::centredLeft, false);

    g.setColour(kAmber);
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText("INSTANT VOCAL CLEANUP // AU", 155, 44, 210, 14, juce::Justification::centredLeft, false);

    // Preset label above dropdown
    g.setColour(kTextDim);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("PRESET", 386, 13, 180, 12, juce::Justification::centredLeft, false);

    // ------------------------------------------------------------------------
    // Engraved Hardware Section Frames (Sharp 0px Square Borders)
    // ------------------------------------------------------------------------
    // 1. VU Meter Bay Frame (left/center upper)
    auto vuBay = juce::Rectangle<int>(40, 88, 692, 162);
    g.setColour(juce::Colour(0xff12151b));
    g.fillRect(vuBay);
    g.setColour(kSteelBorder);
    g.drawRect(vuBay, 1);

    // 2. Live Adaptive Telemetry & Activity LED Strip (y: 258..296)
    auto ledStrip = juce::Rectangle<int>(40, 258, 692, 38);
    g.setColour(kPanelRecess);
    g.fillRect(ledStrip);
    g.setColour(kSteelBorder);
    g.drawRect(ledStrip, 1);

    // 6 dedicated glowing square activity LEDs
    drawActivityLED(g, { 48,  262, 102, 30 }, "AUTO LOCK", uiAutoLocked, kEmerald);
    drawActivityLED(g, { 150, 262,  92, 30 }, "GATE OPEN", uiGateOpen,   kEmerald);
    drawActivityLED(g, { 242, 262,  78, 30 }, "DE-MUD",    uiDeMudDb / 7.0f, kAmber);
    drawActivityLED(g, { 320, 262,  78, 30 }, "DE-ESS",    uiDeEssDb / 6.0f, kAmber);
    drawActivityLED(g, { 398, 262,  82, 30 }, "COMP GR",   uiCompGrDb / 8.0f, kAmber);
    drawActivityLED(g, { 480, 262,  66, 30 }, "ECHO",      (uiEchoDb + 52.0f) / 40.0f, juce::Colour(0xff38bdf8));

    // Right side of telemetry strip: Noise floor & HPF readout
    g.setColour(kSteelBorder);
    g.fillRect(550, 264, 1, 26);
    g.setColour(kAmber);
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    juce::String telemTxt = "HPF 85Hz  |  FLOOR " + juce::String(static_cast<int>(std::round(uiNoiseDb))) + " dB";
    g.drawText(telemTxt, 558, 262, 168, 30, juce::Justification::centredRight, false);

    // 3. Knob Section Boxes: CLEANUP STAGE (left 3) & DYNAMICS & ECHO (right 3)
    auto cleanupBox = juce::Rectangle<int>(40, 306, 340, 198);
    auto dynBox     = juce::Rectangle<int>(392, 306, 340, 198);

    auto drawSectionBox = [&](juce::Rectangle<int> box, const juce::String& title) {
        g.setColour(juce::Colour(0xff13161c));
        g.fillRect(box);
        g.setColour(kSteelBorder);
        g.drawRect(box, 1);
        g.setColour(juce::Colour(0xff1b2029));
        g.fillRect(box.getX() + 1, box.getY() + 1, box.getWidth() - 2, 22);
        g.setColour(kAmber);
        g.fillRect(box.getX() + 1, box.getY() + 1, 3, 22);
        g.setColour(kTextDim);
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(title, box.getX() + 10, box.getY() + 1, box.getWidth() - 16, 22,
                   juce::Justification::centredLeft, false);
    };
    drawSectionBox(cleanupBox, "CLEANUP STAGE");
    drawSectionBox(dynBox,     "DYNAMICS & ECHO");

    // 4. Right Metering Bay Frame (x: 744..882, y: 88..504)
    auto meterBay = juce::Rectangle<int>(744, 88, 138, 416);
    g.setColour(juce::Colour(0xff12151b));
    g.fillRect(meterBay);
    g.setColour(kSteelBorder);
    g.drawRect(meterBay, 1);

    g.setColour(juce::Colour(0xff1b2029));
    g.fillRect(meterBay.getX() + 1, meterBay.getY() + 1, meterBay.getWidth() - 2, 22);
    g.setColour(kEmerald);
    g.fillRect(meterBay.getX() + 1, meterBay.getY() + 1, 3, 22);
    g.setColour(kTextDim);
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("LIGHT METERS", meterBay.getX() + 10, meterBay.getY() + 1, meterBay.getWidth() - 14, 22,
               juce::Justification::centredLeft, false);

    // Center dB scale ticks between IN and OUT LED bars
    const int scaleTop = 136;
    const int scaleH   = 356;
    const char* dbLabels[] = { "0", "-6", "-12", "-24", "-36", "-48" };
    const float dbNorms[]  = { 1.0f, 0.88f, 0.77f, 0.55f, 0.33f, 0.11f };
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.setColour(kTextDim);
    for (int i = 0; i < 6; ++i) {
        int ly = scaleTop + static_cast<int>((1.0f - dbNorms[i]) * scaleH) - 6;
        g.drawText(dbLabels[i], 796, ly, 34, 12, juce::Justification::centred, false);
    }
}

void NSBVocalsAudioProcessorEditor::resized()
{
    // Header controls
    presetBox.setBounds(386, 28, 198, 32);
    autoButton.setBounds(598, 22, 146, 38);
    bypassButton.setBounds(756, 22, 122, 38);

    // Dual backlit VU meters inside vuBay (40, 88, 692, 162)
    vuGR.setBounds(50, 98, 330, 142);
    vuOut.setBounds(392, 98, 330, 142);

    // Dual tall segmented LED light meters inside meterBay (744, 88, 138, 416)
    ledIn.setBounds(754, 118, 42, 376);
    ledOut.setBounds(830, 118, 42, 376);

    // 6 machined rotary knobs (3 in CLEANUP STAGE, 3 in DYNAMICS & ECHO)
    auto layoutKnob = [](KnobSlot& k, int cx, int topY) {
        k.titleLabel.setBounds(cx - 46, topY, 92, 18);
        k.slider.setBounds(cx - 46, topY + 20, 92, 92);
        k.valueLabel.setBounds(cx - 34, topY + 118, 68, 22);
    };

    const int knobTop = 342;
    layoutKnob(kClean, 100, knobTop);
    layoutKnob(kGate,  210, knobTop);
    layoutKnob(kDeEss, 320, knobTop);

    layoutKnob(kComp,  452, knobTop);
    layoutKnob(kEcho,  562, knobTop);
    layoutKnob(kOut,   672, knobTop);
}

void NSBVocalsAudioProcessorEditor::timerCallback()
{
    auto& t = processorRef.getTelemetry();
    const float inPk   = t.inputPeakDb.load(std::memory_order_relaxed);
    const float outPk  = t.outputPeakDb.load(std::memory_order_relaxed);
    const float outRms = t.outputRmsDb.load(std::memory_order_relaxed);
    const float grDb   = t.gainReductionDb.load(std::memory_order_relaxed);

    ledIn.setLevelDb(inPk);
    ledOut.setLevelDb(outPk);

    vuGR.setValueDb(grDb);
    // Calibrate Output VU so -14 dBFS RMS ≈ 0 VU studio standard (+14 offset)
    vuOut.setValueDb(outRms + 12.0f);

    uiAutoLocked = t.autoLocked.load(std::memory_order_relaxed);
    uiGateOpen   = t.gateOpen.load(std::memory_order_relaxed);
    uiDeMudDb    = t.deMudCutDb.load(std::memory_order_relaxed);
    uiDeEssDb    = t.deEssGrDb.load(std::memory_order_relaxed);
    uiCompGrDb   = grDb;
    uiEchoDb     = t.echoLevelDb.load(std::memory_order_relaxed);
    uiNoiseDb    = t.noiseFloorDb.load(std::memory_order_relaxed);

    // Repaint only the activity LED strip at 30 Hz
    repaint(40, 258, 692, 38);
}
