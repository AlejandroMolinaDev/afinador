#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace novapitch
{

/** NovaPitch palette: a warm graphite chassis with raised controls, readouts in
    recessed near-black "glass", ivory text and a user-configurable accent colour
    (coral by default) kept for live data and active states. */
namespace Palette
{
inline const juce::Colour backgroundTop{ 0xff212124 }; // chassis, lit from above
inline const juce::Colour background   { 0xff141416 };
inline const juce::Colour panelTop     { 0xff2a2a2e };
inline const juce::Colour panel        { 0xff1f1f22 };
inline const juce::Colour panelRaised  { 0xff2d2d31 }; // buttons, boxes, menus
inline const juce::Colour panelOutline { 0xff3d3d42 };
inline const juce::Colour glass        { 0xff0c0c0e }; // readouts
inline const juce::Colour glassLane    { 0xff161618 };
inline const juce::Colour grid         { 0xff252529 };
inline const juce::Colour ivory        { 0xffd6d1c6 }; // piano keys
inline const juce::Colour textPrimary  { 0xfff3f0ea };
inline const juce::Colour textMuted    { 0xffa19e97 };
inline const juce::Colour ok           { 0xff5ccb95 };
inline const juce::Colour warn         { 0xffe8b34a };
inline const juce::Colour defaultAccent{ 0xffff6b4a };
} // namespace Palette

/** Interface typeface (Barlow, embedded): the same shapes and widths on Windows,
    macOS and Linux. Characters it lacks fall back to a system font. */
juce::FontOptions uiFont (float height, bool bold = false);
/** Same, with figures of equal width: readouts that change do not jitter. */
juce::FontOptions uiFigures (float height, bool bold = false);

/** Embedded typefaces, shared by every editor of the process while one is open. */
struct UiTypefaces
{
    UiTypefaces();
    juce::Typeface::Ptr regular, bold;
};

// Surfaces ---------------------------------------------------------------------
// Flat fills, vertical gradients and hairlines only (no blurs): they repaint at
// the cost of a plain rounded rectangle.

/** Raised module of the chassis. */
void drawPanel (juce::Graphics&, juce::Rectangle<float>, float corner = 8.0f);
/** Recessed readout. */
void drawGlass (juce::Graphics&, juce::Rectangle<float>, float corner = 8.0f);

class NovaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    NovaLookAndFeel();

    void setAccent (juce::Colour newAccent);
    juce::Colour getAccent() const noexcept { return accent; }

    // Knobs and sliders
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    // Buttons
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;
    /** 15 px; 14 px for buttons marked compact (setCompact), e.g. dense toolbars;
        12 px for quiet ones (setQuiet). */
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;
    static juce::Font getToggleFont() { return uiFont (14.0f); }

    // Boxes and menus
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>& area, const juce::String& name) override;
    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardMenuItemHeight,
                                    int& idealWidth, int& idealHeight) override;

    // Tooltips and dialogs
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    juce::Font getAlertWindowTitleFont() override { return uiFont (19.0f, true); }
    juce::Font getAlertWindowMessageFont() override { return uiFont (16.0f); }
    juce::Font getAlertWindowFont() override { return uiFont (15.0f); }
    void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;

    /** Counts the pop-up menu windows opened with this look (diagnostics / UI tests). */
    void preparePopupMenuWindow (juce::Component&) override { ++menusOpened; }
    int getNumMenusOpened() const noexcept { return menusOpened; }

private:
    juce::SharedResourcePointer<UiTypefaces> typefaces; // keeps them loaded while the editor is open
    juce::Colour accent { Palette::defaultAccent };
    int menusOpened = 0;
};

/** Marks a button to use the compact (14 px) font. */
inline void setCompact (juce::Button& b) { b.getProperties().set ("compactFont", true); }
/** Marks a button as a page tab: text on the panel, underlined when selected. */
inline void setTabStyle (juce::Button& b) { b.getProperties().set ("tabStyle", true); }
/** Marks a small secondary button: outline only. */
inline void setQuiet (juce::Button& b) { b.getProperties().set ("quietStyle", true); }

/** Width a TextButton needs to show its text without squashing (same text area
    as LookAndFeel_V2::drawButtonText), plus `margin` px of bounds reduction.
    Lay toolbars out with this, never with widths measured by hand. */
inline int widthToFitText (juce::TextButton& b, int height, int margin = 4, int minWidth = 28)
{
    const auto font = b.getLookAndFeel().getTextButtonFont (b, height);
    const int indent = juce::jmin (juce::roundToInt (font.getHeight() * 0.6f), 2 + height / 4);
    const int text = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, b.getButtonText())));
    return juce::jmax (minWidth, text + 2 * indent + margin + 2);
}

} // namespace novapitch
