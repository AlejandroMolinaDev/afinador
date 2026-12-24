#include "ui/components/PitchTrace.h"

#include "dsp/PitchUtils.h"
#include "ui/LookAndFeel.h"
#include "ui/components/PolylineTools.h"

#include <algorithm>
#include <cmath>

namespace novapitch
{

namespace
{
constexpr float kVisibleSemitones = 24.0f;
constexpr double kMaxGapSeconds = 0.06;
} // namespace

PitchTrace::PitchTrace (double windowSeconds)
    : window (windowSeconds), points (8192), accent (Palette::defaultAccent)
{
}

void PitchTrace::pushFrame (double t, float midi, float outputMidi)
{
    if (count > 0 && t + 0.25 < latestTime)
        count = 0; // stream restarted (prepareToPlay / sample-rate change)

    points[head] = { t, midi, outputMidi };
    head = (head + 1) % points.size();
    count = std::min (count + 1, points.size());
    latestTime = t;

    // Follow the singer slowly so the plot stays centred.
    if (const float m = outputMidi >= 0.0f ? outputMidi : midi; m >= 0.0f)
        centreMidi += 0.02f * (m - centreMidi);
}

void PitchTrace::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    drawGlass (g, area);

    auto plot = area.reduced (10.0f, 8.0f);
    plot.removeFromLeft (30.0f); // note labels
    const float lowMidi = centreMidi - kVisibleSemitones * 0.5f;
    const float highMidi = centreMidi + kVisibleSemitones * 0.5f;
    auto yFor = [&] (float m) { return juce::jmap (m, lowMidi, highMidi, plot.getBottom(), plot.getY()); };
    auto xFor = [&] (double t) {
        return static_cast<float> (juce::jmap (t, latestTime - window, latestTime,
                                               static_cast<double> (plot.getX()), static_cast<double> (plot.getRight())));
    };

    // Semitone grid
    g.setFont (uiFont (12.0f));
    for (int n = static_cast<int> (std::ceil (lowMidi)); n <= static_cast<int> (std::floor (highMidi)); ++n)
    {
        const float y = yFor (static_cast<float> (n));
        const bool isC = ((n % 12) + 12) % 12 == 0;
        g.setColour (isC ? Palette::panelOutline.brighter (0.2f) : Palette::grid.withAlpha (0.65f));
        g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
        if (isC)
        {
            g.setColour (Palette::textMuted);
            g.drawText (juce::String (dsp::midiNoteName (n)), juce::Rectangle<float> (area.getX() + 6.0f, y - 7.0f, 30.0f, 14.0f),
                        juce::Justification::centredLeft);
        }
    }

    if (count < 2)
        return;

    // ~375 frames/s over a few hundred pixels: several points per pixel and long flat
    // runs. Points within a twentieth of a device pixel of the line through their
    // neighbours are left out: the stroke looks the same, with far fewer segments.
    const float tolerance = simplifyPixels / std::max (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor());
    auto buildPath = [&] (bool output) {
        juce::Path path;
        SimplifiedPolyline line (path, tolerance);
        bool penDown = false;
        double prevT = 0.0;
        const size_t start = (head + points.size() - count) % points.size();

        for (size_t i = 0; i < count; ++i)
        {
            const auto& p = points[(start + i) % points.size()];
            if (p.t < latestTime - window)
                continue;

            const float m = output ? p.out : p.midi;
            if (m < 0.0f || (penDown && p.t - prevT > kMaxGapSeconds))
            {
                penDown = false;
                if (m < 0.0f)
                    continue;
            }

            const juce::Point<float> xy { xFor (p.t), yFor (juce::jlimit (lowMidi - 1.0f, highMidi + 1.0f, m)) };
            if (! penDown)
                line.startNewSubPath (xy);
            else
                line.lineTo (xy);
            penDown = true;
            prevT = p.t;
        }
        line.endSubPath();
        return path;
    };

    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());
    // Input pitch (thin, muted) under the corrected output (accent).
    g.setColour (Palette::textMuted.withAlpha (0.7f));
    g.strokePath (buildPath (false), juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (buildPath (true), juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.restoreState();

    // Legend: over the plot, on a patch of glass so the curves do not cross it
    g.setFont (uiFont (12.0f));
    auto legend = juce::Rectangle<float> (area.getRight() - 142.0f, area.getY() + 4.0f, 134.0f, 16.0f);
    g.setColour (Palette::glass.withAlpha (0.85f));
    g.fillRect (legend);
    auto entry = [&] (const char* text, juce::Colour colour, float width) {
        auto cell = legend.removeFromLeft (width);
        g.setColour (colour);
        g.fillRect (cell.removeFromLeft (12.0f).withSizeKeepingCentre (12.0f, 2.0f));
        g.setColour (Palette::textMuted);
        g.drawText (juce::String::fromUTF8 (text), cell.withTrimmedLeft (5.0f), juce::Justification::centredLeft);
    };
    legend.removeFromLeft (4.0f);
    entry ("entrada", Palette::textMuted, 62.0f);
    entry ("corregida", accent, 68.0f);
}

} // namespace novapitch
