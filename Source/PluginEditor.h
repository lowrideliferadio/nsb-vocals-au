#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// ============================================================================
// Sharp 0px Square-Cornered Boutique Rack LookAndFeel
// ============================================================================
class NSBHwLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NSBHwLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu, const juce::String& text,
                           const juce::String& shortcutKeyText, const juce::Drawable* icon,
                           const juce::Colour* textColourToUse) override;
};

// ============================================================================
// Warm-Amber Backlit Analog VU Needle Meter (0px Square Bezel)
// ============================================================================
class AnalogVUMeter : public juce::Component
{
public:
    enum class Mode { GainReduction, OutputLevel };

    AnalogVUMeter(Mode m, juce::String titleText);
    void setValueDb(float db);
    void paint(juce::Graphics& g) override;

private:
    Mode mode;
    juce::String title;
    float currentNorm = 0.0f; // 0..1 needle position
    float targetNorm  = 0.0f;
};

// ============================================================================
// Tall 28-Segment LED Bargraph Light Meter with Peak Hold (0px Square Cells)
// ============================================================================
class SegmentedLEDMeter : public juce::Component
{
public:
    explicit SegmentedLEDMeter(juce::String labelText);
    void setLevelDb(float db);
    void paint(juce::Graphics& g) override;

private:
    juce::String label;
    float levelDb = -60.0f;
    float peakHoldDb = -60.0f;
    int peakHoldFrames = 0;
};

// ============================================================================
// Illuminated Square Hardware Push-Button Switch (0px Corners)
// ============================================================================
class HardwareToggleButton : public juce::ToggleButton
{
public:
    HardwareToggleButton(const juce::String& text, juce::Colour glowColour);
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour accent;
};

// ============================================================================
// Main N.S.B Vocals Boutique Hardware Rack Editor (920 x 520 px)
// ============================================================================
class NSBVocalsAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit NSBVocalsAudioProcessorEditor(NSBVocalsAudioProcessor& p);
    ~NSBVocalsAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawRackEarsAndScrews(juce::Graphics& g);
    void drawActivityLED(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& label,
                         float intensity, juce::Colour colour);

    NSBVocalsAudioProcessor& processorRef;
    NSBHwLookAndFeel hwLnf;
    juce::Image nsbzLogo;

    // Header controls
    juce::ComboBox presetBox;
    HardwareToggleButton autoButton { "AUTO MODE", juce::Colour(0xff00e599) };
    HardwareToggleButton bypassButton { "BYPASS", juce::Colour(0xffff3b3b) };

    // Dual backlit VU meters
    AnalogVUMeter vuGR  { AnalogVUMeter::Mode::GainReduction, "GAIN REDUCTION" };
    AnalogVUMeter vuOut { AnalogVUMeter::Mode::OutputLevel,   "OUTPUT LEVEL" };

    // Dual segmented LED light meters
    SegmentedLEDMeter ledIn  { "IN" };
    SegmentedLEDMeter ledOut { "OUT" };

    // 6 machined rotary knobs + digital readouts
    struct KnobSlot {
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    KnobSlot kClean, kGate, kDeEss, kComp, kEcho, kOut;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    // Cached telemetry for LED strip & LCD readout
    float uiAutoLocked = 0.0f;
    float uiGateOpen   = 0.0f;
    float uiDeMudDb    = 0.0f;
    float uiDeEssDb    = 0.0f;
    float uiCompGrDb   = 0.0f;
    float uiEchoDb     = -60.0f;
    float uiNoiseDb    = -55.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NSBVocalsAudioProcessorEditor)
};
