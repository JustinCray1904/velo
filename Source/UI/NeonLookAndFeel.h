#pragma once

#include <JuceHeader.h>

namespace neon
{
inline const juce::Colour bgTop    { (juce::uint32) 0xff0b0817 };
inline const juce::Colour bgBottom { (juce::uint32) 0xff04030a };
inline const juce::Colour panel    { (juce::uint32) 0xff130f26 };
inline const juce::Colour panelHi  { (juce::uint32) 0xff1d1738 };
inline const juce::Colour edge     { (juce::uint32) 0xff3a2f6b };
inline const juce::Colour lcd      { (juce::uint32) 0xff05040b };
inline const juce::Colour text     { (juce::uint32) 0xffd9d4ff };
inline const juce::Colour textDim  { (juce::uint32) 0xff7d75b0 };

inline const juce::Colour cyan     { (juce::uint32) 0xff00f0ff };
inline const juce::Colour pink     { (juce::uint32) 0xffff2bd6 };
inline const juce::Colour violet   { (juce::uint32) 0xffa970ff };
inline const juce::Colour amber    { (juce::uint32) 0xffffc233 };
inline const juce::Colour orange   { (juce::uint32) 0xffff7a1a };
inline const juce::Colour red      { (juce::uint32) 0xffff2e63 };
inline const juce::Colour blue     { (juce::uint32) 0xff3d8bff };
inline const juce::Colour lime     { (juce::uint32) 0xff7dff6b };

inline juce::Font makeFont (float height, bool bold = true)
{
   #if JUCE_MAJOR_VERSION >= 8
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (height, bold ? juce::Font::bold : juce::Font::plain);
   #endif
}

inline juce::Colour styleAccent (int style)
{
    switch (style)
    {
        case 0:  return pink;     // Aggressive
        case 1:  return cyan;     // Clean
        case 2:  return orange;   // Dirty
        case 3:  return violet;   // Lo-Fi
        default: return lime;     // Unique
    }
}

inline juce::Colour colourProp (const juce::Component& c, const char* key, juce::Colour fallback)
{
    const auto& v = c.getProperties()[key];
    return v.isString() ? juce::Colour::fromString (v.toString()) : fallback;
}

inline void setAccent (juce::Component& c, juce::Colour col) { c.getProperties().set ("accent", col.toString()); }

// Neon "tube" stroke: wide faint pass, medium pass, solid core.
inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour col, float w)
{
    using PST = juce::PathStrokeType;
    g.setColour (col.withAlpha (0.10f));
    g.strokePath (p, PST (w * 3.2f, PST::curved, PST::rounded));
    g.setColour (col.withAlpha (0.22f));
    g.strokePath (p, PST (w * 2.0f, PST::curved, PST::rounded));
    g.setColour (col);
    g.strokePath (p, PST (w, PST::curved, PST::rounded));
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

    const auto col = locked ? accent : neon::textDim;
    if (locked)
        glowStroke (g, shackle, col, 1.8f);
    else
    {
        g.setColour (col);
        g.strokePath (shackle, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (locked ? accent.withAlpha (0.9f) : neon::edge);
    g.fillRoundedRectangle (body, 2.5f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (cx - 1.6f, body.getCentreY() - 1.6f, 3.2f, 3.2f);
}

//==============================================================================
class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, neon::lcd);
        setColour (juce::ComboBox::outlineColourId, neon::cyan.withAlpha (0.5f));
        setColour (juce::ComboBox::textColourId, neon::text);
        setColour (juce::ComboBox::arrowColourId, neon::cyan);
        setColour (juce::PopupMenu::backgroundColourId, neon::panel);
        setColour (juce::PopupMenu::textColourId, neon::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, neon::pink.withAlpha (0.35f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextEditor::backgroundColourId, neon::lcd);
        setColour (juce::TextEditor::textColourId, neon::text);
        setColour (juce::TextEditor::highlightColourId, neon::pink.withAlpha (0.4f));
        setColour (juce::TextEditor::outlineColourId, neon::cyan.withAlpha (0.5f));
        setColour (juce::TextEditor::focusedOutlineColourId, neon::cyan);
        setColour (juce::Label::textColourId, neon::text);
    }

    //--------------------------------------------------------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float d = std::min (area.getWidth(), area.getHeight());
        const auto c = area.getCentre();
        const float r = d * 0.5f - 6.0f;
        const auto accent = colourProp (s, "accent", neon::cyan);
        const float ang = startAngle + sliderPos * (endAngle - startAngle);

        // body
        const float rb = r - 9.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colour ((juce::uint32) 0xff2a2250), c.x, c.y - rb,
                                                 juce::Colour ((juce::uint32) 0xff0a0715), c.x, c.y + rb, false));
        g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);
        g.setColour (neon::edge);
        g.drawEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f, 1.5f);

        // track + value arc
        juce::Path track;
        track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour ((juce::uint32) 0xff1d1836));
        g.strokePath (track, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPos > 0.002f)
        {
            juce::Path val;
            val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, ang, true);
            glowStroke (g, val, accent, 5.0f);
        }

        // pointer dot
        const float pr = rb - 8.0f;
        const float px = c.x + pr * std::sin (ang);
        const float py = c.y - pr * std::cos (ang);
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (px - 6.0f, py - 6.0f, 12.0f, 12.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (px - 2.6f, py - 2.6f, 5.2f, 5.2f);

        // label (value while hovering / dragging)
        const bool showValue = s.isMouseOverOrDragging();
        const juce::String txt = showValue ? s.getTextFromValue (s.getValue()) : s.getProperties()["label"].toString();
        g.setColour (showValue ? juce::Colours::white : neon::text);
        g.setFont (makeFont (showValue ? 14.0f : 12.5f));
        g.drawText (txt, juce::Rectangle<float> (c.x - rb, c.y - 10.0f, rb * 2.0f, 20.0f), juce::Justification::centred, false);
    }

    //--------------------------------------------------------------------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const auto accent = colourProp (s, "accent", neon::cyan);
        const bool inlineKind = s.getProperties()["kind"].toString() == "inline";
        const bool hover = s.isMouseOverOrDragging();
        const juce::String label = s.getProperties()["label"].toString();
        const juce::String value = s.getTextFromValue (s.getValue());

        const float fx = (float) x, fy = (float) y, fw = (float) width, fh = (float) height;
        juce::Rectangle<float> bar = inlineKind ? juce::Rectangle<float> (fx + 1.0f, fy + 1.0f, fw - 2.0f, fh - 2.0f)
                                                : juce::Rectangle<float> (fx + 2.0f, fy + 3.0f, fw - 4.0f, 11.0f);

        g.setColour (juce::Colour ((juce::uint32) 0xff0b0916));
        g.fillRoundedRectangle (bar, 3.0f);

        const float pos = juce::jlimit (bar.getX(), bar.getRight(), sliderPos);
        if (pos > bar.getX() + 0.5f)
        {
            auto fill = bar.withRight (pos);
            g.setColour (accent.withAlpha (hover ? 0.30f : 0.20f));
            g.fillRoundedRectangle (fill.expanded (1.5f, 1.5f), 4.0f);
            g.setColour (accent);
            g.fillRoundedRectangle (inlineKind ? fill.reduced (0.0f, bar.getHeight() * 0.38f).withTrimmedBottom (0.0f) : fill, 3.0f);
        }
        g.setColour (neon::edge);
        g.drawRoundedRectangle (bar, 3.0f, 1.0f);

        if (! inlineKind)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillRoundedRectangle (pos - 1.5f, bar.getY() - 2.0f, 3.0f, bar.getHeight() + 4.0f, 1.2f);
            g.setColour (hover ? juce::Colours::white : neon::text);
            g.setFont (makeFont (10.5f));
            g.drawText (hover ? value : label, juce::Rectangle<float> (fx, fy + fh - 15.0f, fw, 14.0f), juce::Justification::centred, false);
        }
        else
        {
            g.setColour (neon::text);
            g.setFont (makeFont (11.5f));
            g.drawText (label, bar.reduced (8.0f, 0.0f), juce::Justification::centredLeft, false);
            g.setColour (juce::Colours::white);
            g.drawText (value, bar.reduced (8.0f, 0.0f), juce::Justification::centredRight, false);
        }
    }

    //--------------------------------------------------------------------------
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        const auto accent = colourProp (b, "accent", neon::cyan);
        const bool on = b.getToggleState();
        const auto bounds = b.getLocalBounds().toFloat();

        if (b.getProperties()["kind"].toString() == "lock")
        {
            drawPadlock (g, bounds.reduced (1.0f), on, accent);
            return;
        }

        auto box = juce::Rectangle<float> (bounds.getX() + 2.0f, bounds.getCentreY() - 7.0f, 14.0f, 14.0f);
        g.setColour (juce::Colour ((juce::uint32) 0xff0b0916));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (on ? accent : (highlighted ? neon::text : neon::edge));
        g.drawRoundedRectangle (box, 3.0f, 1.4f);
        if (on)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillRoundedRectangle (box.expanded (2.0f), 4.0f);
            g.setColour (accent);
            g.fillRoundedRectangle (box.reduced (3.5f), 2.0f);
        }
        g.setColour (on ? juce::Colours::white : neon::text);
        g.setFont (makeFont (11.5f));
        g.drawText (b.getButtonText(), bounds.withTrimmedLeft (box.getRight() + 6.0f - bounds.getX()),
                    juce::Justification::centredLeft, false);
    }
};
} // namespace neon
