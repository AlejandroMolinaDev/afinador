#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace novapitch
{

/** Real-time tuning meter: detected note, frequency and a cents scale
    (-50..+50) with a smoothed needle. Message thread only.
    Repaints only the parts that change (it is called at the UI frame rate, also
    while the host is stopped). */
class TuningMeter final : public juce::Component
{
public:
    TuningMeter();

    /** Updates the display (called at the UI frame rate). hz <= 0 means unvoiced. */
    void setPitch (float hz, float confidence, float a4Hz);
    /** Target note (MIDI, relative to A4 reference; < 0 = none) and applied correction. */
    void setTarget (float targetMidi, float correctionCents, bool correcting);
    void setAccent (juce::Colour c) { accent = c; repaint(); }

    void paint (juce::Graphics&) override;

private:
    /** Everything paint() draws, at the precision it is drawn. */
    struct Display
    {
        bool voiced = false, active = false, inTune = false, correcting = false;
        juce::String caption, note, hz, cents, status;
        float needleCents = 0.0f; // drawn when voiced
        float confidence = 0.0f;  // 0..1
    };
    Display makeDisplay() const;
    /** Where each part is drawn: only the parts that change are repainted. */
    struct Layout
    {
        juce::Rectangle<float> caption, note, cents, below, scale, labels, confidenceBar, confidenceLabel;
        float baseline = 0.0f;
        float xFor (float cents) const; // on the ruler
    };
    Layout getLayout() const;
    void updateDisplay();

    juce::Colour accent;
    bool voiced = false;
    float hz = 0.0f;
    float confidence = 0.0f;
    int noteNumber = -1;
    float targetCents = 0.0f;
    float displayedCents = 0.0f;
    int framesSinceVoiced = 1000;
    float targetMidi = -1.0f;
    float correctionCents = 0.0f;
    bool correcting = false;

    Display display; // what is on screen (or about to be)
    int updates = 0, paints = 0; // UI tests: repaints follow changes, not the timer

    friend struct UiTestAccess;
};

} // namespace novapitch
