#include "ui/LookAndFeel.h"

#include <NovaPitchAssets.h>

namespace novapitch
{

//==============================================================================
UiTypefaces::UiTypefaces()
    : regular (juce::Typeface::createSystemTypefaceFor (assets::BarlowMedium_ttf, static_cast<size_t> (assets::BarlowMedium_ttfSize))),
      bold (juce::Typeface::createSystemTypefaceFor (assets::BarlowSemiBold_ttf, static_cast<size_t> (assets::BarlowSemiBold_ttfSize)))
{
}

juce::FontOptions uiFont (float height, bool bold)
{
    const juce::SharedResourcePointer<UiTypefaces> faces;
    return juce::FontOptions (height).withTypeface (bold ? faces->bold : faces->regular);
}

juce::FontOptions uiFigures (float height, bool bold)
{
    return uiFont (height, bold).withFeatureEnabled ("tnum");
}

//==============================================================================
namespace
{
/** True when the clip stays clear of the rounded corners and the 1 px border, so a
    plain fill is enough (partial repaints of the live displays). */
bool clipIsInside (const juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    return r.reduced (0.3f * corner + 1.5f).contains (g.getClipBounds().toFloat());
}
} // namespace

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    g.setGradientFill (juce::ColourGradient::vertical (Palette::panelTop, r.getY(), Palette::panel, r.getBottom()));
    if (clipIsInside (g, r, corner))
    {
        g.fillAll();
        return;
    }
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.09f)); // lit upper edge
    g.fillRect (r.getX() + corner, r.getY() + 1.0f, r.getWidth() - 2.0f * corner, 1.0f);
}

void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    g.setColour (Palette::glass);
    if (clipIsInside (g, r, corner))
    {
        g.fillAll();
        return;
    }
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f)); // recessed: shaded above, lit lip below
    g.fillRect (r.getX() + corner, r.getY(), r.getWidth() - 2.0f * corner, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillRect (r.getX() + corner, r.getBottom() - 1.0f, r.getWidth() - 2.0f * corner, 1.0f);
}

namespace
{
bool hasFlag (const juce::Component& c, const char* name) { return c.getProperties().contains (name); }

/** Raised key: buttons and boxes. */
void drawRaised (juce::Graphics& g, const juce::Path& shape, juce::Rectangle<float> r, juce::Colour base, bool highlighted, bool down)
{
    const auto lit = down ? base.darker (0.25f) : base.brighter (highlighted ? 0.16f : 0.07f);
    const auto shade = down ? base.darker (0.15f) : base.darker (highlighted ? 0.05f : 0.16f);
    g.setGradientFill (juce::ColourGradient::vertical (lit, r.getY(), shade, r.getBottom()));
    g.fillPath (shape);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (shape, juce::PathStrokeType (1.0f));
    if (! down)
    {
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillRect (r.getX() + 5.0f, r.getY() + 0.5f, r.getWidth() - 10.0f, 1.0f);
    }
}

void drawChevron (juce::Graphics& g, juce::Point<float> centre, float size, bool pointingRight)
{
    juce::Path p;
    if (pointingRight)
    {
        p.startNewSubPath (centre.x - size * 0.5f, centre.y - size);
        p.lineTo (centre.x + size * 0.5f, centre.y);
        p.lineTo (centre.x - size * 0.5f, centre.y + size);
    }
    else
    {
        p.startNewSubPath (centre.x - size, centre.y - size * 0.5f);
        p.lineTo (centre.x, centre.y + size * 0.5f);
        p.lineTo (centre.x + size, centre.y - size * 0.5f);
    }
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

juce::TextLayout layoutTip (const juce::String& text)
{
    juce::AttributedString s;
    s.setJustification (juce::Justification::centredLeft);
    s.append (text, juce::Font (uiFont (14.0f)), Palette::textPrimary);
    juce::TextLayout layout;
    layout.createLayoutWithBalancedLineLengths (s, 400.0f);
    return layout;
}
} // namespace

//==============================================================================
NovaLookAndFeel::NovaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, Palette::background);
    setColour (juce::Label::textColourId, Palette::textPrimary);

    setColour (juce::TextButton::buttonColourId, Palette::panelRaised);
    setColour (juce::TextButton::textColourOffId, Palette::textPrimary);
    setColour (juce::ComboBox::backgroundColourId, Palette::panelRaised);
    setColour (juce::ComboBox::outlineColourId, Palette::panelOutline);
    setColour (juce::ComboBox::textColourId, Palette::textPrimary);
    setColour (juce::ComboBox::arrowColourId, Palette::textMuted);
    setColour (juce::PopupMenu::backgroundColourId, Palette::panelRaised);
    setColour (juce::PopupMenu::textColourId, Palette::textPrimary);
    setColour (juce::PopupMenu::headerTextColourId, Palette::textMuted);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour (juce::Slider::textBoxTextColourId, Palette::textPrimary);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderOutlineColourId, Palette::grid);

    setColour (juce::AlertWindow::backgroundColourId, Palette::panel);
    setColour (juce::AlertWindow::textColourId, Palette::textPrimary);
    setColour (juce::AlertWindow::outlineColourId, Palette::panelOutline);
    setColour (juce::TextEditor::backgroundColourId, Palette::glass);
    setColour (juce::TextEditor::textColourId, Palette::textPrimary);
    setColour (juce::TextEditor::outlineColourId, Palette::panelOutline);
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::CaretComponent::caretColourId, Palette::textPrimary);

    setAccent (Palette::defaultAccent);
}

void NovaLookAndFeel::setAccent (juce::Colour newAccent)
{
    accent = newAccent;
    setColour (juce::Slider::thumbColourId, accent);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.28f));
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.4f));
}

//==============================================================================
void NovaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (3.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool enabled = slider.isEnabled();

    // Printed scale: 11 marks around the ring
    g.setColour (Palette::textMuted.withAlpha (0.55f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * static_cast<float> (i) * 0.1f;
        const float length = i % 5 == 0 ? 4.0f : 2.5f;
        g.drawLine ({ centre.getPointOnCircumference (radius - length, a), centre.getPointOnCircumference (radius, a) }, 1.0f);
    }

    // Groove and value. Two-way controls (−12..+12) fill from their zero.
    constexpr float ring = 3.0f;
    const float arcRadius = radius - 7.0f;
    const juce::PathStrokeType stroke (ring, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (Palette::glass);
    g.strokePath (track, stroke);

    const bool twoWay = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const float zero = twoWay ? startAngle + static_cast<float> (slider.valueToProportionOfLength (0.0)) * (endAngle - startAngle) : startAngle;
    if (std::abs (angle - zero) > 0.01f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, juce::jmin (zero, angle), juce::jmax (zero, angle), true);
        g.setColour (enabled ? accent : Palette::textMuted);
        g.strokePath (value, stroke);
    }

    // Machined cap: contact shadow, bevel, slightly concave face
    const float bevel = arcRadius - ring - 2.0f;
    auto disc = [&centre] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (disc (bevel + 1.0f).translated (0.0f, 2.0f));
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff66666c), centre.y - bevel,
                                                       juce::Colour (0xff1b1b1d), centre.y + bevel));
    g.fillEllipse (disc (bevel));
    const float face = bevel - 1.6f;
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff303034), centre.y - face,
                                                       juce::Colour (0xff3e3e43), centre.y + face));
    g.fillEllipse (disc (face));

    g.setColour (enabled ? Palette::textPrimary : Palette::textMuted);
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.4f, -(face - 2.5f), 2.8f, face * 0.42f, 1.4f);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void NovaLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                        float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle style, juce::Slider& slider)
{
    if (style != juce::Slider::LinearHorizontal)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }
    const float midY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto track = juce::Rectangle<float> (static_cast<float> (x), midY - 2.0f, static_cast<float> (width), 4.0f);
    g.setColour (Palette::glass);
    g.fillRoundedRectangle (track, 2.0f);
    if (slider.isEnabled())
    {
        g.setColour (accent.withAlpha (0.9f));
        g.fillRoundedRectangle (track.withRight (sliderPos), 2.0f);
    }
    const auto thumb = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ sliderPos, midY });
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (thumb.expanded (1.0f));
    g.setColour (slider.isEnabled() ? Palette::textPrimary : Palette::panelOutline);
    g.fillEllipse (thumb);
}

juce::Label* NovaLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox (slider);
    label->setFont (uiFigures (15.0f));
    return label;
}

//==============================================================================
void NovaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& background,
                                            bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();

    if (hasFlag (button, "tabStyle"))
    {
        if (on)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (bounds.withTop (bounds.getBottom() - 2.0f).reduced (bounds.getWidth() * 0.14f, 0.0f), 1.0f);
        }
        else if (highlighted)
        {
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.fillRoundedRectangle (bounds.reduced (3.0f, 4.0f), 5.0f);
        }
        return;
    }
    if (hasFlag (button, "quietStyle"))
    {
        g.setColour (juce::Colours::white.withAlpha (! button.isEnabled() ? 0.0f : (down ? 0.14f : (highlighted ? 0.10f : 0.04f))));
        g.fillRoundedRectangle (bounds.reduced (0.5f), 4.0f);
        g.setColour (Palette::panelOutline.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
        return;
    }

    // Segments of a group (Auto | Gráfico) share their inner edge.
    const auto r = bounds.reduced (0.5f);
    const bool left = button.isConnectedOnLeft(), right = button.isConnectedOnRight();
    juce::Path shape;
    shape.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 5.0f, 5.0f, ! left, ! right, ! left, ! right);

    if (! on)
    {
        drawRaised (g, shape, r, background.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f), highlighted, down);
        return;
    }
    if (const auto fill = button.findColour (juce::TextButton::buttonOnColourId); fill != accent) // e.g. recording
    {
        drawRaised (g, shape, r, fill, highlighted, down);
        return;
    }
    // Selected: pressed in, with a lit line
    g.setColour (Palette::glass);
    g.fillPath (shape);
    g.setColour (accent.withAlpha (0.12f));
    g.fillPath (shape);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (shape, juce::PathStrokeType (1.0f));
    g.setColour (accent);
    g.fillRoundedRectangle (r.withTop (r.getBottom() - 3.0f).reduced (6.0f, 0.0f).withHeight (2.0f), 1.0f);
}

void NovaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool highlighted, bool)
{
    const auto font = getTextButtonFont (button, button.getHeight());
    const bool on = button.getToggleState();
    juce::Colour colour = button.findColour (on ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId);
    if (on && button.findColour (juce::TextButton::buttonOnColourId) == accent)
        colour = Palette::textPrimary;
    else if (! on)
        colour = highlighted ? Palette::textPrimary : (hasFlag (button, "tabStyle") ? Palette::textMuted : colour);

    g.setFont (font);
    g.setColour (colour.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.4f));

    // Same side margins as LookAndFeel_V2::drawButtonText (widthToFitText and the layout tests rely on them).
    const int corner = juce::jmin (button.getHeight(), button.getWidth()) / 2;
    const int most = juce::roundToInt (font.getHeight() * 0.6f);
    const int left = juce::jmin (most, 2 + corner / (button.isConnectedOnLeft() ? 4 : 2));
    const int right = juce::jmin (most, 2 + corner / (button.isConnectedOnRight() ? 4 : 2));
    if (const int w = button.getWidth() - left - right; w > 0)
        g.drawFittedText (button.getButtonText(), left, 0, w, button.getHeight(), juce::Justification::centred, 1);
}

juce::Font NovaLookAndFeel::getTextButtonFont (juce::TextButton& button, int buttonHeight)
{
    if (hasFlag (button, "quietStyle"))
        return uiFont (12.0f);
    const float size = hasFlag (button, "compactFont") ? 14.0f : 15.0f;
    return uiFont (juce::jmin (size, static_cast<float> (buttonHeight) * 0.6f));
}

void NovaLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    // Pill switch on the left, caption on the right.
    const auto bounds = button.getLocalBounds().toFloat();
    const auto track = juce::Rectangle<float> (34.0f, 18.0f).withCentre ({ bounds.getX() + 18.0f, bounds.getCentreY() });
    const bool on = button.getToggleState();

    g.setColour (on && button.isEnabled() ? accent : Palette::glass);
    g.fillRoundedRectangle (track, 9.0f);
    g.setColour (juce::Colours::white.withAlpha (highlighted ? 0.30f : 0.12f));
    g.drawRoundedRectangle (track.reduced (0.5f), 8.5f, 1.0f);

    const float d = 14.0f;
    const float cx = on ? track.getRight() - 2.0f - d * 0.5f : track.getX() + 2.0f + d * 0.5f;
    const auto thumb = juce::Rectangle<float> (d, d).withCentre ({ cx, track.getCentreY() });
    g.setGradientFill (on ? juce::ColourGradient::vertical (juce::Colours::white, thumb.getY(), Palette::ivory, thumb.getBottom())
                          : juce::ColourGradient::vertical (juce::Colour (0xff8b8a86), thumb.getY(), juce::Colour (0xff5c5b59), thumb.getBottom()));
    g.fillEllipse (thumb);

    g.setColour (button.isEnabled() ? Palette::textPrimary : Palette::textMuted);
    g.setFont (getToggleFont());
    g.drawText (button.getButtonText(), bounds.withTrimmedLeft (track.getRight() + 10.0f - bounds.getX()),
                juce::Justification::centredLeft);
}

//==============================================================================
void NovaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                    int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int> (0, 0, width, height).toFloat().reduced (0.5f);
    juce::Path shape;
    shape.addRoundedRectangle (r, 5.0f);
    drawRaised (g, shape, r, box.findColour (juce::ComboBox::backgroundColourId), box.isMouseOver (true), isButtonDown);
    if (box.hasKeyboardFocus (true))
    {
        g.setColour (accent);
        g.strokePath (shape, juce::PathStrokeType (1.0f));
    }
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    drawChevron (g, { static_cast<float> (width) - 15.0f, static_cast<float> (height) * 0.5f }, 4.0f, false);
}

juce::Font NovaLookAndFeel::getComboBoxFont (juce::ComboBox&) { return uiFont (15.0f); }
juce::Font NovaLookAndFeel::getPopupMenuFont() { return uiFont (15.0f); }

void NovaLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto r = juce::Rectangle<int> (width, height);
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (Palette::panelOutline.brighter (0.1f));
    g.drawRect (r, 1);
}

void NovaLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                                         bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                                         const juce::String& shortcutKeyText, const juce::Drawable* icon,
                                         const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (Palette::panelOutline);
        g.fillRect (area.reduced (10, 0).withSizeKeepingCentre (area.getWidth() - 20, 1));
        return;
    }

    auto r = area.reduced (3, 0);
    const bool lit = isHighlighted && isActive;
    if (lit)
    {
        g.setColour (findColour (juce::PopupMenu::highlightedBackgroundColourId));
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
    }
    const auto colour = (lit ? findColour (juce::PopupMenu::highlightedTextColourId)
                             : (textColour != nullptr ? *textColour : findColour (juce::PopupMenu::textColourId)))
                            .withMultipliedAlpha (isActive ? 1.0f : 0.5f);

    auto mark = r.removeFromLeft (22).toFloat();
    if (icon != nullptr)
        icon->drawWithin (g, mark.reduced (4.0f), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize, 1.0f);
    else if (isTicked)
    {
        const auto c = mark.getCentre();
        juce::Path tick;
        tick.startNewSubPath (c.x - 4.0f, c.y + 0.3f);
        tick.lineTo (c.x - 1.0f, c.y + 3.3f);
        tick.lineTo (c.x + 4.5f, c.y - 3.7f);
        g.setColour (lit ? colour : accent);
        g.strokePath (tick, juce::PathStrokeType (1.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    }

    g.setColour (colour);
    if (hasSubMenu)
        drawChevron (g, r.removeFromRight (18).toFloat().getCentre(), 4.0f, true);
    else
        r.removeFromRight (8);

    auto font = getPopupMenuFont();
    font.setHeight (juce::jmin (font.getHeight(), static_cast<float> (area.getHeight()) / 1.3f));
    g.setFont (font);
    g.drawFittedText (text, r, juce::Justification::centredLeft, 1);
    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour (colour.withMultipliedAlpha (0.7f));
        g.drawText (shortcutKeyText, r, juce::Justification::centredRight, true);
    }
}

void NovaLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setFont (uiFont (13.0f, true));
    g.setColour (findColour (juce::PopupMenu::headerTextColourId));
    g.drawFittedText (name, area.withTrimmedLeft (12).withTrimmedRight (8).withTrimmedBottom (2), juce::Justification::bottomLeft, 1);
}

void NovaLookAndFeel::getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                                 int& idealWidth, int& idealHeight)
{
    if (isSeparator)
    {
        idealWidth = 50;
        idealHeight = 9;
        return;
    }
    idealHeight = standardMenuItemHeight > 0 ? standardMenuItemHeight : 23;
    auto font = getPopupMenuFont();
    font.setHeight (juce::jmin (font.getHeight(), static_cast<float> (idealHeight) / 1.3f));
    idealWidth = juce::GlyphArrangement::getStringWidthInt (font, text) + 56; // mark, arrow and margins
}

//==============================================================================
juce::Rectangle<int> NovaLookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                                        juce::Rectangle<int> parentArea)
{
    const auto layout = layoutTip (tipText);
    const int w = static_cast<int> (std::ceil (layout.getWidth())) + 21, h = static_cast<int> (std::ceil (layout.getHeight())) + 14;
    return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                                 screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
        .constrainedWithin (parentArea);
}

void NovaLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    g.fillAll (Palette::panelRaised);
    g.setColour (Palette::panelOutline.brighter (0.1f));
    g.drawRect (0, 0, width, height, 1);
    layoutTip (text).draw (g, juce::Rectangle<int> (width, height).toFloat().reduced (10.0f, 7.0f));
}

void NovaLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
{
    g.setColour (Palette::textMuted.withAlpha (isMouseOver || isMouseDragging ? 0.9f : 0.45f));
    const auto fw = static_cast<float> (w), fh = static_cast<float> (h);
    for (const float d : { 4.0f, 8.0f, 12.0f })
        g.drawLine (fw - d, fh - 3.0f, fw - 3.0f, fh - d, 1.2f);
}

} // namespace novapitch
