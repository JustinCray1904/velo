#pragma once

#include <JuceHeader.h>

// Velo's look: a brushed-steel arcade cabinet with flat cartoon controls (namespace kept as "neon" for brevity).
namespace neon
{
inline const juce::Colour bgTop    { (juce::uint32) 0xff26272f };
inline const juce::Colour bgBottom { (juce::uint32) 0xff15151b };
inline const juce::Colour steelHi  { (juce::uint32) 0xff5a5e72 };
inline const juce::Colour panel    { (juce::uint32) 0xff434658 };   // steel
inline const juce::Colour panelHi  { (juce::uint32) 0xff50546a };
inline const juce::Colour steelLo  { (juce::uint32) 0xff30323f };
inline const juce::Colour edge     { (juce::uint32) 0xff17171e };   // ink outline
inline const juce::Colour lcd      { (juce::uint32) 0xff0d0d12 };
inline const juce::Colour text     { (juce::uint32) 0xfff2f3f8 };
inline const juce::Colour textDim  { (juce::uint32) 0xffa4a8bc };
inline const juce::Colour headerBg { (juce::uint32) 0xffe3e6ec };
inline const juce::Colour headerInk{ (juce::uint32) 0xff1d1e27 };

inline const juce::Colour cyan     { (juce::uint32) 0xff36d6ff };
inline const juce::Colour pink     { (juce::uint32) 0xffff6bd0 };
inline const juce::Colour violet   { (juce::uint32) 0xffb36bff };
inline const juce::Colour amber    { (juce::uint32) 0xfff5b83a };
inline const juce::Colour orange   { (juce::uint32) 0xfff08a1c };
inline const juce::Colour red      { (juce::uint32) 0xffff3d5e };
inline const juce::Colour blue     { (juce::uint32) 0xff4d80ff };
inline const juce::Colour lime     { (juce::uint32) 0xff7be35a };

inline juce::Font makeFont (float height, bool bold = true)
{
   #if JUCE_MAJOR_VERSION >= 8
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (height, bold ? juce::Font::bold : juce::Font::plain);
   #endif
}

inline juce::Colour styleAccent (int) { return juce::Colour ((juce::uint32) 0xffffffff); }

inline juce::Colour colourProp (const juce::Component& c, const char* key, juce::Colour fallback)
{
    const auto& v = c.getProperties()[key];
    return v.isString() ? juce::Colour::fromString (v.toString()) : fallback;
}

inline void setAccent (juce::Component& c, juce::Colour col) { c.getProperties().set ("accent", col.toString()); }

// flat outlined stroke (kept under the old name so callers don't change)
inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour col, float w)
{
    using PST = juce::PathStrokeType;
    g.setColour (col);
    g.strokePath (p, PST (w, PST::curved, PST::rounded));
}

inline void drawScrew (juce::Graphics& g, float cx, float cy, float r = 4.5f)
{
    g.setColour (edge);
    g.fillEllipse (cx - r - 1.0f, cy - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour ((juce::uint32) 0xff9094a8), cx - r, cy - r,
                                             juce::Colour ((juce::uint32) 0xff4a4d5e), cx + r, cy + r, false));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (edge.withAlpha (0.8f));
    g.drawLine (cx - r * 0.6f, cy + r * 0.3f, cx + r * 0.6f, cy - r * 0.3f, 1.4f);
}

// steel plate with bevel
inline void drawSteel (juce::Graphics& g, juce::Rectangle<float> r, float radius, bool inset = false)
{
    g.setGradientFill (juce::ColourGradient (inset ? steelLo : panelHi, r.getX(), r.getY(),
                                             inset ? panel : steelLo, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    g.setColour (juce::Colours::white.withAlpha (inset ? 0.05f : 0.14f));
    g.drawRoundedRectangle (r.reduced (1.5f), radius, 1.2f);
    g.setColour (edge);
    g.drawRoundedRectangle (r, radius, 2.0f);
}

inline void drawPadlock (juce::Graphics& g, juce::Rectangle<float> r, bool locked, juce::Colour accent)
{
    const float halfPi = juce::MathConstants<float>::halfPi;
    auto body = r.withTrimmedTop (r.getHeight() * 0.42f).reduced (r.getWidth() * 0.14f, 0.0f);
    const float cx = r.getCentreX();
    const float rad = body.getWidth() * 0.28f;
    const float top = body.getY();
    const float lift = locked ? 0.0f : 3.0f;

    juce::Path shackle;
    shackle.addCentredArc (cx, top - lift, rad, rad, 0.0f, -halfPi, halfPi, true);
    shackle.startNewSubPath (cx - rad, top - lift);
    shackle.lineTo (cx - rad, top);
    if (locked)
    {
        shackle.startNewSubPath (cx + rad, top - lift);
        shackle.lineTo (cx + rad, top);
    }
    g.setColour (edge);
    g.strokePath (shackle, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (locked ? accent : juce::Colour ((juce::uint32) 0xff9094a8));
    g.strokePath (shackle, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (edge);
    g.fillRoundedRectangle (body.expanded (1.2f), 3.0f);
    g.setColour (locked ? accent : juce::Colour ((juce::uint32) 0xff7a7e92));
    g.fillRoundedRectangle (body, 2.5f);
    g.setColour (edge);
    g.fillEllipse (cx - 1.6f, body.getCentreY() - 1.6f, 3.2f, 3.2f);
}

//==============================================================================
class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel()
    {
        // preset box lives on the light header bar
        setColour (juce::ComboBox::backgroundColourId, juce::Colour ((juce::uint32) 0xffcfd4dd));
        setColour (juce::ComboBox::outlineColourId, juce::Colour ((juce::uint32) 0xff9aa0ae));
        setColour (juce::ComboBox::textColourId, headerInk);
        setColour (juce::ComboBox::arrowColourId, headerInk);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour ((juce::uint32) 0xff2a2c38));
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, orange);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        setColour (juce::TextEditor::backgroundColourId, juce::Colour ((juce::uint32) 0xffcfd4dd));
        setColour (juce::TextEditor::textColourId, headerInk);
        setColour (juce::TextEditor::highlightColourId, orange.withAlpha (0.5f));
        setColour (juce::TextEditor::outlineColourId, juce::Colour ((juce::uint32) 0xff9aa0ae));
        setColour (juce::TextEditor::focusedOutlineColourId, orange);
        setColour (juce::Label::textColourId, headerInk);
    }

    //--------------------------------------------------------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float d = std::min (area.getWidth(), area.getHeight());
        const auto c = area.getCentre();
        const float r = d * 0.5f - 6.0f;
        const auto accent = colourProp (s, "accent", cyan);
        const float ang = startAngle + sliderPos * (endAngle - startAngle);
        const float rb = r - 10.0f;

        // arc track (ink outline + dark groove) and value arc
        juce::Path track;
        track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
        g.setColour (edge);
        g.strokePath (track, juce::PathStrokeType (11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour ((juce::uint32) 0xff262836));
        g.strokePath (track, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (sliderPos > 0.002f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, ang, true);
            g.setColour (accent);
            g.strokePath (val, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // knob body
        g.setColour (edge);
        g.fillEllipse (c.x - rb - 2.0f, c.y - rb - 2.0f, (rb + 2.0f) * 2.0f, (rb + 2.0f) * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour ((juce::uint32) 0xff3a3d52), c.x, c.y - rb,
                                                 juce::Colour ((juce::uint32) 0xff1c1d29), c.x, c.y + rb, false));
        g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

        // pointer dot
        const float pr = r - 0.5f;
        const float px = c.x + pr * std::sin (ang);
        const float py = c.y - pr * std::cos (ang);
        g.setColour (edge);
        g.fillEllipse (px - 5.5f, py - 5.5f, 11.0f, 11.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (px - 3.6f, py - 3.6f, 7.2f, 7.2f);

        const bool showValue = s.isMouseOverOrDragging();
        const juce::String txt = showValue ? s.getTextFromValue (s.getValue()) : s.getProperties()["label"].toString();
        g.setColour (text);
        g.setFont (makeFont (showValue ? 14.0f : 12.5f));
        g.drawText (txt, juce::Rectangle<float> (c.x - rb, c.y - 10.0f, rb * 2.0f, 20.0f), juce::Justification::centred, false);
    }

    //--------------------------------------------------------------------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const auto accent = colourProp (s, "accent", cyan);
        const bool inlineKind = s.getProperties()["kind"].toString() == "inline";
        const bool hover = s.isMouseOverOrDragging();
        const juce::String label = s.getProperties()["label"].toString();
        const juce::String value = s.getTextFromValue (s.getValue());

        const float fx = (float) x, fy = (float) y, fw = (float) width, fh = (float) height;
        juce::Rectangle<float> bar = inlineKind ? juce::Rectangle<float> (fx + 1.0f, fy + 1.0f, fw - 2.0f, fh - 2.0f)
                                                : juce::Rectangle<float> (fx + 2.0f, fy + 3.0f, fw - 4.0f, 11.0f);
        const float pos = juce::jlimit (bar.getX(), bar.getRight(), sliderPos);

        g.setColour (edge);
        g.fillRoundedRectangle (bar.expanded (1.5f), 4.0f);
        g.setColour (juce::Colour ((juce::uint32) 0xff222431));
        g.fillRoundedRectangle (bar, 3.0f);
        if (pos > bar.getX() + 0.5f)
        {
            g.setColour (inlineKind ? accent.withAlpha (hover ? 0.75f : 0.6f) : (hover ? accent.brighter (0.2f) : accent));
            g.fillRoundedRectangle (bar.withRight (pos), 3.0f);
        }

        if (! inlineKind)
        {
            g.setColour (edge);
            g.fillRoundedRectangle (pos - 3.5f, bar.getY() - 2.5f, 7.0f, bar.getHeight() + 5.0f, 2.0f);
            g.setColour (juce::Colour ((juce::uint32) 0xffe6e8f0));
            g.fillRoundedRectangle (pos - 2.0f, bar.getY() - 1.0f, 4.0f, bar.getHeight() + 2.0f, 1.2f);
            g.setColour (text);
            g.setFont (makeFont (10.5f));
            g.drawText (hover ? value : label, juce::Rectangle<float> (fx, fy + fh - 15.0f, fw, 14.0f), juce::Justification::centred, false);
        }
        else
        {
            g.setColour (text);
            g.setFont (makeFont (11.5f));
            g.drawText (label, bar.reduced (8.0f, 0.0f), juce::Justification::centredLeft, false);
            g.drawText (value, bar.reduced (8.0f, 0.0f), juce::Justification::centredRight, false);
        }
    }

    //--------------------------------------------------------------------------
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        const auto accent = colourProp (b, "accent", cyan);
        const bool on = b.getToggleState();
        const auto bounds = b.getLocalBounds().toFloat();

        if (b.getProperties()["kind"].toString() == "lock")
        {
            drawPadlock (g, bounds.reduced (1.0f), on, accent);
            return;
        }

        auto box = juce::Rectangle<float> (bounds.getX() + 2.0f, bounds.getCentreY() - 7.0f, 14.0f, 14.0f);
        g.setColour (edge);
        g.fillRoundedRectangle (box.expanded (1.5f), 4.0f);
        g.setColour (on ? accent : juce::Colour ((juce::uint32) 0xff262836));
        g.fillRoundedRectangle (box, 3.0f);
        if (highlighted && ! on)
        {
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.fillRoundedRectangle (box, 3.0f);
        }
        g.setColour (text);
        g.setFont (makeFont (11.5f));
        g.drawText (b.getButtonText(), bounds.withTrimmedLeft (box.getRight() + 7.0f - bounds.getX()),
                    juce::Justification::centredLeft, false);
    }
};
} // namespace neon
