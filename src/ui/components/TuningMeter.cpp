#include "ui/components/TuningMeter.h"

#include "dsp/PitchUtils.h"
#include "ui/LookAndFeel.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace novapitch
{

namespace
{
juce::String u8 (const char* text) { return juce::String::fromUTF8 (text); }
constexpr float kInTuneCents = 5.0f;
constexpr int kHoldFrames = 12; // keep the last note visible ~0.4 s after voicing ends
} // namespace

TuningMeter::TuningMeter() : accent (Palette::defaultAccent)
{
    setOpaque (false);
    display = makeDisplay();
}

void TuningMeter::setPitch (float newHz, float newConfidence, float a4Hz)
{
    confidence = newConfidence;

    if (newHz > 0.0f && std::isfinite (newHz))
    {
        const float midi = dsp::hzToMidi (newHz, a4Hz);
        const int nearest = static_cast<int> (std::lround (midi));
        const float cents = dsp::centsFromNearestNote (midi);

        // Jump the needle when the note changes; smooth it otherwise.
        if (nearest != noteNumber || framesSinceVoiced > kHoldFrames)
            displayedCents = cents;

        noteNumber = nearest;
        targetCents = cents;
        hz = newHz;
        voiced = true;
        framesSinceVoiced = 0;
    }
    else
    {
        ++framesSinceVoiced;
        voiced = framesSinceVoiced <= kHoldFrames && noteNumber >= 0;
    }

    displayedCents += 0.45f * (targetCents - displayedCents);
    ++updates;
    updateDisplay();
}

void TuningMeter::setTarget (float newTargetMidi, float newCorrectionCents, bool isCorrecting)
{
    targetMidi = newTargetMidi;
    correctionCents = newCorrectionCents;
    correcting = isCorrecting;
    updateDisplay();
}

TuningMeter::Display TuningMeter::makeDisplay() const
{
    Display d;
    d.voiced = voiced;
    d.active = voiced && framesSinceVoiced == 0;
    d.inTune = d.active && std::abs (displayedCents) <= kInTuneCents;
    d.correcting = correcting;

    if (voiced && targetMidi >= 0.0f)
    {
        const auto targetName = juce::String (dsp::midiNoteName (static_cast<int> (std::lround (targetMidi))));
        d.caption = correcting
            ? u8 ("Objetivo ") + targetName + u8 ("  ·  corrección ")
                  + (correctionCents >= 0.0f ? "+" : u8 ("−")) + juce::String (std::abs (correctionCents), 1) + u8 (" ¢")
            : u8 ("Objetivo ") + targetName + u8 ("  ·  nota ignorada");
    }

    d.note = voiced ? juce::String (dsp::midiNoteName (noteNumber)) : u8 ("—");
    d.hz = voiced ? juce::String (hz, 1) + " Hz" : u8 ("sin señal afinable");
    const auto sign = displayedCents > 0.05f ? "+" : (displayedCents < -0.05f ? u8 ("−") : juce::String());
    d.cents = voiced ? sign + juce::String (std::abs (displayedCents), 1) + u8 (" ¢") : u8 ("—");
    d.status = ! voiced ? juce::String() : (d.inTune ? u8 ("afinado") : (displayedCents > 0 ? u8 ("alto") : u8 ("bajo")));
    d.needleCents = voiced ? displayedCents : 0.0f;
    d.confidence = juce::jlimit (0.0f, 1.0f, confidence);
    return d;
}

void TuningMeter::updateDisplay()
{
    auto next = makeDisplay();
    // Texts and states exactly; the needle and the confidence bar are continuous:
    // steps below 0.001 cent / 0.0001 move them far less than a pixel, even at 200 %.
    const bool changed = next.voiced != display.voiced || next.active != display.active || next.inTune != display.inTune
                         || next.correcting != display.correcting || next.caption != display.caption
                         || next.note != display.note || next.hz != display.hz || next.cents != display.cents
                         || next.status != display.status
                         || std::abs (next.needleCents - display.needleCents) > 0.001f
                         || std::abs (next.confidence - display.confidence) > 1.0e-4f;
    if (! changed)
        return; // nothing on screen would change (e.g. host stopped, needle settled)
    const auto old = std::exchange (display, std::move (next));
    const auto& d = display;
    const auto l = getLayout();
    auto dirty = [this] (juce::Rectangle<float> r) { repaint (r.getSmallestIntegerContainer().expanded (2)); };

    const bool state = d.voiced != old.voiced || d.active != old.active || d.inTune != old.inTune;
    if (d.caption != old.caption || d.correcting != old.correcting)
        dirty (l.caption);
    if (state || d.note != old.note)
        dirty (l.note);
    if (state || d.cents != old.cents)
        dirty (l.cents);
    if (state || d.hz != old.hz || d.status != old.status)
        dirty (l.below);
    if (state)
        dirty (l.scale);
    else if (d.voiced) // the needle and the bar between it and the centre
    {
        const float a = l.xFor (old.needleCents), b = l.xFor (d.needleCents), zero = l.xFor (0.0f);
        dirty (l.scale.withLeft (std::min ({ a, b, zero }) - 2.0f).withRight (std::max ({ a, b, zero }) + 2.0f));
    }
    if (! juce::exactlyEqual (d.confidence, old.confidence)) // any step: small ones would add up
        dirty (l.confidenceBar);
}

TuningMeter::Layout TuningMeter::getLayout() const
{
    Layout l;
    auto area = getLocalBounds().toFloat().reduced (20.0f, 14.0f);
    l.caption = area.removeFromTop (18.0f);
    auto top = area.removeFromTop (106.0f);
    l.baseline = top.getY() + 74.0f;
    l.below = top.removeFromBottom (24.0f);
    l.note = top.removeFromLeft (top.getWidth() * 0.5f).withTrimmedLeft (-4.0f);
    l.cents = top;
    area.removeFromTop (6.0f);
    l.scale = area.removeFromTop (24.0f);
    l.labels = area.removeFromTop (18.0f);
    l.confidenceBar = area.removeFromTop (16.0f);
    l.confidenceLabel = l.confidenceBar.removeFromLeft (70.0f);
    l.confidenceBar = l.confidenceBar.withSizeKeepingCentre (l.confidenceBar.getWidth(), 3.0f);
    return l;
}

float TuningMeter::Layout::xFor (float c) const
{
    return juce::jmap (juce::jlimit (-50.0f, 50.0f, c), -50.0f, 50.0f, scale.getX(), scale.getRight());
}

void TuningMeter::paint (juce::Graphics& g)
{
    ++paints;
    const auto& d = display;
    const auto l = getLayout();
    auto touched = [&g] (juce::Rectangle<float> r) { return g.clipRegionIntersects (r.getSmallestIntegerContainer()); };
    drawGlass (g, getLocalBounds().toFloat());

    const auto valueColour = ! d.voiced ? Palette::textMuted : (d.inTune ? Palette::ok : Palette::textPrimary);

    // Caption + target -------------------------------------------------------
    g.setFont (uiFont (14.0f));
    g.setColour (Palette::textMuted);
    g.drawText (u8 ("Nota detectada"), l.caption, juce::Justification::centredLeft);

    if (d.caption.isNotEmpty())
    {
        g.setColour (d.correcting ? accent : Palette::textMuted);
        g.setFont (uiFigures (14.0f, true));
        g.drawText (d.caption, l.caption, juce::Justification::centredRight);
    }

    // Note + Hz + cents -----------------------------------------------------
    if (touched (l.note))
    {
        // Letter large, octave small on the same baseline.
        const auto letter = d.voiced ? d.note.retainCharacters ("ABCDEFG#") : d.note;
        const auto octave = d.voiced ? d.note.fromFirstOccurrenceOf (letter, false, false) : juce::String();
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (d.voiced ? uiFont (94.0f, true) : uiFont (50.0f), letter, l.note.getX(), l.baseline);
        if (octave.isNotEmpty())
            glyphs.addLineOfText (uiFont (42.0f), octave, glyphs.getBoundingBox (0, -1, true).getRight() + 3.0f, l.baseline);
        g.setColour (d.active ? Palette::textPrimary : Palette::textMuted);
        glyphs.draw (g);
    }
    if (touched (l.cents))
    {
        juce::GlyphArrangement glyphs;
        glyphs.addJustifiedText (uiFigures (50.0f), d.cents, l.cents.getX(), l.baseline, l.cents.getWidth(), juce::Justification::right);
        g.setColour (valueColour);
        glyphs.draw (g);
    }
    g.setFont (uiFigures (16.0f));
    g.setColour (Palette::textMuted);
    g.drawText (d.hz, l.below, juce::Justification::centredLeft);
    g.setColour (d.inTune ? Palette::ok : Palette::textMuted);
    g.drawText (d.status, l.below, juce::Justification::centredRight);

    // Cents ruler: a mark every 5 cents ---------------------------------------
    const auto& scale = l.scale;
    const float x0 = scale.getX(), x1 = scale.getRight(), bottom = scale.getBottom();

    g.setColour (Palette::ok.withAlpha (d.inTune ? 0.30f : 0.16f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (l.xFor (-kInTuneCents), scale.getY() + 4.0f, l.xFor (kInTuneCents), bottom));
    g.setFont (uiFigures (12.0f));
    for (int c = -50; c <= 50; c += 5)
    {
        const float x = l.xFor (static_cast<float> (c));
        const bool major = c % 25 == 0;
        g.setColour (Palette::textMuted.withAlpha (major ? 0.8f : 0.35f));
        const float h = major ? 12.0f : 7.0f;
        g.fillRect (static_cast<float> (juce::roundToInt (x)) - (c == 50 ? 1.0f : 0.0f), bottom - h, 1.0f, h);
        if (major)
        {
            const auto label = (c > 0 ? "+" : (c < 0 ? u8 ("−") : juce::String())) + juce::String (std::abs (c));
            const auto box = juce::Rectangle<float> (40.0f, 14.0f).withCentre ({ x, l.labels.getCentreY() });
            g.setColour (Palette::textMuted.withAlpha (0.8f));
            // The end labels line up with the ends of the ruler.
            g.drawText (label, c == -50 ? box.withX (x0) : (c == 50 ? box.withRightX (x1) : box),
                        c == -50 ? juce::Justification::centredLeft : (c == 50 ? juce::Justification::centredRight : juce::Justification::centred));
        }
    }

    if (d.voiced)
    {
        const float x = l.xFor (d.needleCents), zero = l.xFor (0.0f);
        const auto needleColour = (d.inTune ? Palette::ok : accent).withMultipliedAlpha (d.active ? 1.0f : 0.4f);
        g.setColour (needleColour.withMultipliedAlpha (0.35f)); // distance to the note
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (x, zero), bottom - 4.0f, juce::jmax (x, zero), bottom));
        g.setColour (needleColour);
        g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (x - 1.5f, scale.getY(), x + 1.5f, bottom + 1.0f), 1.5f);
    }

    // Confidence ------------------------------------------------------------
    g.setFont (uiFont (13.0f));
    g.setColour (Palette::textMuted);
    g.drawText (u8 ("Confianza"), l.confidenceLabel, juce::Justification::centredLeft);
    g.setColour (Palette::grid);
    g.fillRect (l.confidenceBar);
    g.setColour (Palette::textMuted);
    g.fillRect (l.confidenceBar.withWidth (l.confidenceBar.getWidth() * d.confidence));
}

} // namespace novapitch
