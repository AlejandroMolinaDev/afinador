// Drawing shortcuts that must not change what is seen: partial repaints of the
// graph roll build only the part of the curves that can touch the clip, and the
// pitch trace leaves out points that a twentieth of a pixel would not show.
//
// The images use JUCE's software renderer on every platform: the checks are about
// the geometry the components build. Native renderers (CoreGraphics, Direct2D)
// anti-alias with their own rules, e.g. by a level in a pixel or two depending on
// the extent of the whole path.

#include "UiHarness.h"
#include "dsp/PitchUtils.h"
#include "plugin/graph/GraphModel.h"
#include "signals/SignalGenerators.h"
#include "ui/components/PitchTrace.h"

#include <cmath>

using namespace novapitch;
using namespace novapitch::uitest;

namespace
{
juce::Image render (juce::Component& c, float scale, std::optional<juce::Rectangle<int>> deviceClip = {})
{
    juce::Image image (juce::Image::ARGB, juce::roundToInt (static_cast<float> (c.getWidth()) * scale),
                       juce::roundToInt (static_cast<float> (c.getHeight()) * scale), true, juce::SoftwareImageType());
    juce::Graphics g (image);
    if (deviceClip)
        g.reduceClipRegion (*deviceClip); // device space, as a window repaints a dirty region
    g.addTransform (juce::AffineTransform::scale (scale));
    c.paintEntireComponent (g, false);
    return image;
}

struct Difference
{
    int pixels = 0, maxChannel = 0;
};

Difference compare (const juce::Image& a, const juce::Image& b, juce::Rectangle<int> area)
{
    Difference d;
    for (int y = area.getY(); y < area.getBottom(); ++y)
        for (int x = area.getX(); x < area.getRight(); ++x)
        {
            const auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y);
            const int m = std::max ({ std::abs (p.getRed() - q.getRed()), std::abs (p.getGreen() - q.getGreen()),
                                      std::abs (p.getBlue() - q.getBlue()), std::abs (p.getAlpha() - q.getAlpha()) });
            d.pixels += m > 0 ? 1 : 0;
            d.maxChannel = std::max (d.maxChannel, m);
        }
    return d;
}

/** A window's back buffer: only what the editor asks to repaint is painted on it. */
struct BackBuffer final : juce::CachedComponentImage
{
    BackBuffer (juce::Component& c, float s) : owner (c), scale (s), image (render (c, s)) {}
    void paint (juce::Graphics& g) override { owner.paintEntireComponent (g, false); }
    bool invalidateAll() override { dirty = owner.getLocalBounds(); return true; }
    bool invalidate (const juce::Rectangle<int>& area) override { dirty.add (area); return true; }
    void releaseResources() override {}

    void flush()
    {
        juce::RectangleList<int> region;
        for (const auto& r : dirty)
            region.add ((r.toFloat() * scale).getSmallestIntegerContainer());
        dirty.clear();
        if (region.isEmpty())
            return;
        juce::Graphics g (image);
        g.reduceClipRegion (region);
        g.addTransform (juce::AffineTransform::scale (scale));
        owner.paintEntireComponent (g, false);
    }

    juce::Component& owner;
    const float scale;
    juce::Image image;
    juce::RectangleList<int> dirty;
};
} // namespace

TEST_CASE ("Live displays: repainting only what changes leaves nothing stale on screen", "[ui][live][render]")
{
    NOVAPITCH_REQUIRE_DISPLAY();
    // Notes that change name, octave, sign and state, then silence (everything fades).
    std::vector<float> song;
    for (const float midi : { 57.3f, 61.8f, 60.0f, 72.4f, 49.7f })
    {
        const auto note = signals::vibratoSine (dsp::midiToHz (midi, 440.0f), 5.5, 35.0, Harness::kSampleRate, 0.35);
        song.insert (song.end(), note.begin(), note.end());
    }
    song.insert (song.end(), static_cast<size_t> (0.3 * Harness::kSampleRate), 0.0f);

    for (const char* tab : { "tab0", "tab1", "tab3" }) // Correccion, Notas, Vibrato
        for (const float scale : { 1.0f, 1.5f })
        {
            INFO (tab << " at scale " << scale);
            Harness h;
            Bot bot;
            bot.click (h.get<juce::Button> (tab));
            pump (100);
            auto* screen = new BackBuffer (h.ed(), scale);
            h.ed().setCachedComponentImage (screen); // owned by the editor

            const size_t slice = static_cast<size_t> (Harness::kSampleRate / 20.0);
            for (size_t p = 0; p < song.size(); p += slice)
            {
                h.feed ({ song.begin() + static_cast<std::ptrdiff_t> (p), song.begin() + static_cast<std::ptrdiff_t> (std::min (p + slice, song.size())) },
                        nullptr, nullptr, true, false);
                screen->flush();
                if (p / slice % 7 != 6)
                    continue;
                // Partial repaints differ from a full one by rounding on the edges of the
                // clip; a left-over glyph or needle differs by most of the range.
                const auto d = compare (screen->image, render (h.ed(), scale), screen->image.getBounds());
                INFO ("after " << p / Harness::kSampleRate << " s: " << d.pixels << " pixels differ, by up to " << d.maxChannel << " / 255");
                CHECK (d.maxChannel <= 40);
            }
            h.ed().setCachedComponentImage (nullptr);
        }
}

TEST_CASE ("Graph roll: a playhead strip repaint gives the same pixels as a full repaint", "[ui][graph][render]")
{
    NOVAPITCH_REQUIRE_DISPLAY();
    Harness h;
    Bot bot;
    auto& model = h.p().getGraphModel();
    std::vector<CaptureFrame> frames; // 12 s with vibrato, note steps, gaps and levels
    for (int k = 0; k < 1200; ++k)
    {
        const double t = k * 0.01;
        const bool voiced = (k % 170) < 150;
        frames.push_back ({ t, voiced ? 57.0f + static_cast<float> ((k / 90) % 4) + 0.35f * std::sin (static_cast<float> (t) * 34.6f) : -1.0f,
                            voiced ? -20.0f + 6.0f * std::sin (static_cast<float> (t)) : -70.0f });
    }
    model.appendCaptured (frames.data(), static_cast<int> (frames.size()));
    model.commitCapture();
    h.p().importGraphFromAuto(); // notes, and the predicted corrected curve under them
    model.beginEdit();
    model.addLine (5.05, 5.4, 58.0f, 60.0f);
    model.addCurve ({ { 7.0, 59.0f }, { 7.2, 59.6f }, { 7.4, 58.8f }, { 7.6, 59.3f } });
    bot.click (h.get<juce::Button> ("modeGraph"));
    REQUIRE (UiTestAccess::graphView (h.ed()));
    auto& graph = UiTestAccess::graph (h.ed());
    UiTestAccess::setView (graph, 0.0, 12.0, 64.0f, 16.0f);
    pump (200);
    auto& roll = UiTestAccess::roll (graph);
    REQUIRE (roll.getWidth() > 300);

    // The same partial repaint with the whole curves built (as before the shortcut)
    // and with only what can reach the clip. (A partial repaint is not pixel-identical
    // to a full one in JUCE's renderer anyway: a few edge pixels differ.)
    for (const float scale : { 1.0f, 2.0f })
    {
        INFO ("scale " << scale);
        const auto bounds = juce::Rectangle<int> (juce::roundToInt (static_cast<float> (roll.getWidth()) * scale),
                                                  juce::roundToInt (static_cast<float> (roll.getHeight()) * scale));
        // Strips across the whole roll: over curves, gaps, objects and both edges.
        for (int x = 0; x < roll.getWidth(); x += roll.getWidth() / 23)
        {
            INFO ("strip at x = " << x);
            const auto strip = juce::Rectangle<int> (x, 0, 8, roll.getHeight()).transformedBy (juce::AffineTransform::scale (scale))
                                   .getIntersection (bounds);
            UiTestAccess::setCullToClip (graph, false);
            const auto wholeCurves = render (roll, scale, strip);
            UiTestAccess::setCullToClip (graph, true);
            const auto culled = render (roll, scale, strip);
            CHECK (compare (wholeCurves, culled, strip).pixels == 0);
        }
    }
    // And a full repaint is unaffected (the clip is the whole roll).
    UiTestAccess::setCullToClip (graph, false);
    const auto fullBefore = render (roll, 1.0f);
    UiTestAccess::setCullToClip (graph, true);
    CHECK (compare (fullBefore, render (roll, 1.0f), fullBefore.getBounds()).pixels == 0);
}

TEST_CASE ("Pitch trace: the simplified path looks the same as drawing every point", "[ui][render]")
{
    PitchTrace trace (5.0);
    trace.setBounds (0, 0, 720, 112);
    for (int k = 0; k < 2200; ++k) // 5.9 s at 375 frames/s: vibrato, note steps, gaps, corrected output
    {
        const double t = k / 375.0;
        const bool voiced = (k % 300) < 280;
        const float midi = 57.0f + 0.4f * std::sin (34.56f * static_cast<float> (t)) + static_cast<float> ((k / 400) % 3);
        trace.pushFrame (t, voiced ? midi : -1.0f, voiced ? std::round (midi) + 0.05f * std::sin (static_cast<float> (k)) : -1.0f);
    }

    for (const float scale : { 1.0f, 1.5f, 2.0f })
    {
        INFO ("scale " << scale);
        UiTestAccess::setSimplifyPixels (trace, 0.0f);
        const auto everyPoint = render (trace, scale);
        UiTestAccess::setSimplifyPixels (trace, 0.05f);
        const auto simplified = render (trace, scale);
        const auto d = compare (everyPoint, simplified, everyPoint.getBounds());
        INFO (d.pixels << " pixels differ, by up to " << d.maxChannel << " / 255");
        // Edge anti-aliasing only: an edge moves by at most the tolerance, 0.05 px, i.e.
        // <= 13 / 255 of a pixel's coverage, and a pixel can hold both edges of a thin stroke.
        CHECK (d.maxChannel <= 28);
        CHECK (d.pixels < everyPoint.getWidth() * everyPoint.getHeight() / 25);
    }
}
