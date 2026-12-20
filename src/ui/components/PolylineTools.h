#pragma once

#include <juce_graphics/juce_graphics.h>

#include <array>
#include <cmath>

namespace novapitch
{

/** Builds a polyline into a juce::Path leaving out the points that lie within
    `tolerance` (path units) of the segment joining the kept points around them
    (every skipped point is checked). With a tolerance of a small fraction of a
    device pixel the stroked result looks the same, but dense plots (several
    points per pixel, long flat runs) give far fewer segments to stroke.
    tolerance <= 0 keeps every point. */
class SimplifiedPolyline
{
public:
    SimplifiedPolyline (juce::Path& target, float toleranceInPathUnits) : path (target), tolerance (toleranceInPathUnits) {}
    ~SimplifiedPolyline() { endSubPath(); }

    void startNewSubPath (juce::Point<float> p)
    {
        endSubPath();
        path.startNewSubPath (p);
        anchor = p;
        open = true;
    }

    void lineTo (juce::Point<float> p)
    {
        if (tolerance <= 0.0f)
        {
            path.lineTo (p);
            return;
        }
        // The previous point can be dropped if every point since the anchor stays
        // within the tolerance of the chord anchor -> p.
        if (numSkipped == static_cast<int> (skipped.size()) || (numSkipped > 0 && ! chordFits (p)))
        {
            const auto last = skipped[static_cast<size_t> (numSkipped - 1)];
            path.lineTo (last);
            anchor = last;
            numSkipped = 0;
        }
        skipped[static_cast<size_t> (numSkipped++)] = p;
    }

    /** Draws the pending end of the current subpath (the end point is always kept). */
    void endSubPath()
    {
        if (open && numSkipped > 0)
            path.lineTo (skipped[static_cast<size_t> (numSkipped - 1)]);
        numSkipped = 0;
        open = false;
    }

private:
    bool chordFits (juce::Point<float> end) const
    {
        const auto d = end - anchor;
        const float length = std::sqrt (d.x * d.x + d.y * d.y);
        for (int i = 0; i < numSkipped; ++i)
        {
            const auto q = skipped[static_cast<size_t> (i)] - anchor;
            const float distance = length > 1.0e-6f ? std::abs (d.x * q.y - d.y * q.x) / length : std::sqrt (q.x * q.x + q.y * q.y);
            if (distance > tolerance)
                return false;
        }
        return true;
    }

    juce::Path& path;
    const float tolerance;
    juce::Point<float> anchor;
    std::array<juce::Point<float>, 32> skipped {};
    int numSkipped = 0;
    bool open = false;
};

/** Builds only the part of a polyline (x increasing) that can touch the x range
    [left, right]: points further left or right are not added, except the one
    just outside each end so the segments crossing the range are complete. Pass a
    range wider than the clip by more than half the stroke width and the stroke
    inside the clip is the same as with the whole polyline (used for partial
    repaints such as a moving playhead strip). */
class ClippedPolyline
{
public:
    ClippedPolyline (juce::Path& target, float leftX, float rightX) : path (target), left (leftX), right (rightX) {}

    /** True once a point right of the range was added: later points (further right) are not needed. */
    bool isDone() const noexcept { return done; }

    void startNewSubPath (juce::Point<float> p)
    {
        open = false;
        hasPending = false;
        add (p);
    }

    void lineTo (juce::Point<float> p) { add (p); }

private:
    void add (juce::Point<float> p)
    {
        if (done)
            return;
        if (p.x < left)
        {
            pending = p; // may start the segment that enters the range
            hasPending = true;
            open = false;
            return;
        }
        if (! open)
        {
            path.startNewSubPath (hasPending ? pending : p);
            if (hasPending)
                path.lineTo (p);
            open = true;
            hasPending = false;
        }
        else
            path.lineTo (p);
        done = p.x > right;
    }

    juce::Path& path;
    const float left, right;
    juce::Point<float> pending;
    bool hasPending = false, open = false, done = false;
};

} // namespace novapitch
