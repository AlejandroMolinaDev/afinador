#include "ui/components/TuningMeter.h"

#include "dsp/PitchUtils.h"
#include "ui/LookAndFeel.h"

#include <cmath>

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
            ? u8 ("OBJETIVO ") + targetName + u8 ("  ·  corrección ")
                  + (correctionCents >= 0.0f ? "+" : u8 ("−")) + juce::String (std::abs (correctionCents), 1) + u8 (" ¢")
            : u8 ("OBJETIVO ") + targetName + u8 ("  ·  nota ignorada");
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
    display = std::move (next);
    repaint();
}

void TuningMeter::paint (juce::Graphics& g)
{
    ++paints;
    const auto& d = display;
    auto area = getLocalBounds().toFloat();
    g.setColour (Palette::panel);
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (Palette::panelOutline);
    g.drawRoundedRectangle (area.reduced (0.5f), 10.0f, 1.0f);

    area = area.reduced (18.0f, 14.0f);
    const auto valueColour = ! d.voiced ? Palette::textMuted : (d.inTune ? Palette::ok : Palette::textPrimary);

    // Caption + target -------------------------------------------------------
    auto caption = area.removeFromTop (16.0f);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (Palette::textMuted);
    g.drawText (u8 ("NOTA DETECTADA"), caption, juce::Justification::centredLeft);

    if (d.caption.isNotEmpty())
    {
        g.setColour (d.correcting ? accent : Palette::textMuted);
        g.drawText (d.caption, caption, juce::Justification::centredRight);
    }

    // Note + Hz + cents -----------------------------------------------------
    auto top = area.removeFromTop (area.getHeight() * 0.62f);
    auto noteArea = top.removeFromLeft (top.getWidth() * 0.5f);

    g.setColour (d.voiced ? (d.active ? Palette::textPrimary : Palette::textMuted) : Palette::textMuted);
    g.setFont (juce::FontOptions (64.0f, juce::Font::bold));
    g.drawText (d.note, noteArea.removeFromTop (noteArea.getHeight() * 0.75f), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (15.0f));
    g.setColour (Palette::textMuted);
    g.drawText (d.hz, noteArea, juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (40.0f, juce::Font::bold));
    g.setColour (valueColour);
    g.drawText (d.cents, top.removeFromTop (top.getHeight() * 0.75f), juce::Justification::centredRight);

    g.setFont (juce::FontOptions (13.0f));
    g.setColour (d.inTune ? Palette::ok : Palette::textMuted);
    g.drawText (d.status, top, juce::Justification::centredRight);

    // Cents scale -----------------------------------------------------------
    area.removeFromTop (8.0f);
    auto scale = area.removeFromTop (34.0f);
    const float x0 = scale.getX(), x1 = scale.getRight();
    auto xFor = [&] (float cents) { return juce::jmap (juce::jlimit (-50.0f, 50.0f, cents), -50.0f, 50.0f, x0, x1); };
    const float midY = scale.getCentreY();

    g.setColour (Palette::grid);
    g.fillRoundedRectangle (scale.withHeight (6.0f).withCentre ({ scale.getCentreX(), midY }), 3.0f);

    const auto zone = juce::Rectangle<float> (xFor (-kInTuneCents), midY - 3.0f, xFor (kInTuneCents) - xFor (-kInTuneCents), 6.0f);
    g.setColour (Palette::ok.withAlpha (0.55f));
    g.fillRoundedRectangle (zone, 3.0f);

    g.setFont (juce::FontOptions (11.0f));
    for (const float c : { -50.0f, -25.0f, 0.0f, 25.0f, 50.0f })
    {
        const float x = xFor (c);
        g.setColour (Palette::textMuted.withAlpha (0.6f));
        g.drawLine (x, midY + 6.0f, x, midY + 10.0f, 1.0f);
        const auto label = c > 0 ? "+" + juce::String (static_cast<int> (c)) : juce::String (static_cast<int> (c)).replace ("-", u8 ("−"));
        g.drawText (label, juce::Rectangle<float> (x - 20.0f, midY + 10.0f, 40.0f, 14.0f), juce::Justification::centred);
    }

    if (d.voiced)
    {
        const float x = xFor (d.needleCents);
        const auto needleColour = d.inTune ? Palette::ok : accent;
        g.setColour (needleColour.withAlpha (d.active ? 1.0f : 0.4f));
        g.fillRoundedRectangle (juce::Rectangle<float> (4.0f, 22.0f).withCentre ({ x, midY }), 2.0f);
    }

    // Confidence ------------------------------------------------------------
    area.removeFromTop (14.0f); // room for the scale labels
    auto confRow = area.removeFromTop (14.0f);
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (Palette::textMuted);
    g.drawText (u8 ("Confianza"), confRow.removeFromLeft (70.0f), juce::Justification::centredLeft);
    auto bar = confRow.withSizeKeepingCentre (confRow.getWidth(), 4.0f);
    g.setColour (Palette::grid);
    g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (Palette::textMuted.withAlpha (0.9f));
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * d.confidence), 2.0f);
}

} // namespace novapitch
