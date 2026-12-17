#pragma once

#include <JuceHeader.h>
#include <BinaryData.h>
#include <array>
#include <functional>
#include <vector>
#include "NeonLookAndFeel.h"

//==============================================================================
// Small vector-icon button (arrows, undo/redo, download, text).
class IconButton : public juce::Button
{
public:
    enum class Kind { Left, Right, Undo, Redo, Download, Like, Dislike, Text };

    IconButton (const juce::String& name, Kind k, juce::Colour accentColour = neon::cyan, const juce::String& text = {})
        : juce::Button (name), kind (k), accent (accentColour), label (text)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setAccent (juce::Colour c) { accent = c; repaint(); }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat();
        const float a = ! isEnabled() ? 0.25f : (down ? 1.0f : (over ? 0.95f : 0.7f));
        const auto col = accent.withAlpha (a);
        const float cx = b.getCentreX(), cy = b.getCentreY();

        if (kind == Kind::Text)
        {
            g.setColour (juce::Colour ((juce::uint32) 0xff0b0916));
            g.fillRoundedRectangle (b.reduced (1.0f), 5.0f);
            g.setColour (col);
            g.drawRoundedRectangle (b.reduced (1.0f), 5.0f, down ? 2.0f : 1.4f);
            g.setFont (neon::makeFont (12.0f));
            g.drawText (label, b, juce::Justification::centred, false);
            return;
        }

        if (over && isEnabled())
        {
            g.setColour (accent.withAlpha (0.12f));
            g.fillRoundedRectangle (b.reduced (1.0f), 5.0f);
        }

        g.setColour (col);
        juce::Path p;
        const juce::PathStrokeType st (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        switch (kind)
        {
            case Kind::Left:
                p.addTriangle (cx - 6.0f, cy, cx + 5.0f, cy - 9.0f, cx + 5.0f, cy + 9.0f);
                g.fillPath (p);
                break;
            case Kind::Right:
                p.addTriangle (cx + 6.0f, cy, cx - 5.0f, cy - 9.0f, cx - 5.0f, cy + 9.0f);
                g.fillPath (p);
                break;
            case Kind::Undo:
            case Kind::Redo:
            {
                juce::Path head;
                head.addTriangle (cx - 9.0f, cy - 3.0f, cx - 2.0f, cy - 9.0f, cx - 2.0f, cy + 3.0f);
                p.startNewSubPath (cx - 2.0f, cy - 3.0f);
                p.lineTo (cx + 3.0f, cy - 3.0f);
                p.cubicTo (cx + 10.0f, cy - 3.0f, cx + 10.0f, cy + 8.0f, cx + 3.0f, cy + 8.0f);
                p.lineTo (cx - 4.0f, cy + 8.0f);
                if (kind == Kind::Redo)
                {
                    const auto flip = juce::AffineTransform::scale (-1.0f, 1.0f, cx, cy);
                    p.applyTransform (flip);
                    head.applyTransform (flip);
                }
                g.fillPath (head);
                g.strokePath (p, st);
                break;
            }
            case Kind::Like:
                p.startNewSubPath (cx, cy + 8.0f);
                p.cubicTo (cx - 14.0f, cy - 2.0f, cx - 8.0f, cy - 12.0f, cx, cy - 5.0f);
                p.cubicTo (cx + 8.0f, cy - 12.0f, cx + 14.0f, cy - 2.0f, cx, cy + 8.0f);
                p.closeSubPath();
                g.fillPath (p);
                break;
            case Kind::Dislike:
                p.startNewSubPath (cx - 7.0f, cy - 7.0f);
                p.lineTo (cx + 7.0f, cy + 7.0f);
                p.startNewSubPath (cx + 7.0f, cy - 7.0f);
                p.lineTo (cx - 7.0f, cy + 7.0f);
                g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            case Kind::Download:
                p.startNewSubPath (cx, cy - 8.0f);
                p.lineTo (cx, cy + 3.0f);
                p.startNewSubPath (cx - 6.0f, cy - 3.0f);
                p.lineTo (cx, cy + 4.0f);
                p.lineTo (cx + 6.0f, cy - 3.0f);
                p.startNewSubPath (cx - 8.0f, cy + 9.0f);
                p.lineTo (cx + 8.0f, cy + 9.0f);
                g.strokePath (p, st);
                break;
            case Kind::Text:
                break;
        }
    }

private:
    Kind kind;
    juce::Colour accent;
    juce::String label;
};

//==============================================================================
// Waveform "LCD" showing the generated 808. Drag it out into a DAW (writes a WAV), or use export.
class WaveformView : public juce::Component
{
public:
    std::function<juce::File()> onDragOut;
    std::function<void()> onClick;
    juce::Colour accent { neon::cyan };

    WaveformView() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void setData (const std::vector<float>& d)
    {
        data = d;
        repaint();
    }

    // sweeping playhead while the 808 is auditioned
    void startPlayhead (double seconds)
    {
        playDur = std::max (0.05, seconds);
        playStartMs = juce::Time::getMillisecondCounterHiRes();
        playing = true;
        repaint();
    }

    void tick()
    {
        if (! playing)
            return;
        if ((juce::Time::getMillisecondCounterHiRes() - playStartMs) * 0.001 >= playDur)
            playing = false;
        repaint();
    }

    void setAccent (juce::Colour c)
    {
        if (c != accent)
        {
            accent = c;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (neon::lcd);
        g.fillRoundedRectangle (b, 8.0f);

        auto area = b.reduced (12.0f, 16.0f);
        g.setColour (accent.withAlpha (0.07f));
        for (int i = 1; i < 8; ++i)
            g.drawVerticalLine ((int) (area.getX() + area.getWidth() * (float) i / 8.0f), area.getY(), area.getBottom());
        g.drawHorizontalLine ((int) area.getCentreY(), area.getX(), area.getRight());

        if (! data.empty())
        {
            const int w = std::max (1, (int) area.getWidth());
            const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
            const size_t n = data.size();

            std::vector<float> mx ((size_t) w), mn ((size_t) w);
            for (int px = 0; px < w; ++px)
            {
                const size_t a = (size_t) px * n / (size_t) w;
                const size_t e = std::max (a + 1, (size_t) (px + 1) * n / (size_t) w);
                float hi = -1.0f, lo = 1.0f;
                for (size_t i = a; i < e && i < n; ++i)
                {
                    hi = std::max (hi, data[i]);
                    lo = std::min (lo, data[i]);
                }
                mx[(size_t) px] = hi;
                mn[(size_t) px] = lo;
            }

            juce::Path p;
            p.startNewSubPath (area.getX(), mid - mx[0] * half);
            for (int px = 1; px < w; ++px)
                p.lineTo (area.getX() + (float) px, mid - mx[(size_t) px] * half);
            for (int px = w - 1; px >= 0; --px)
                p.lineTo (area.getX() + (float) px, mid - mn[(size_t) px] * half);
            p.closeSubPath();

            g.setColour (accent.withAlpha (0.28f));
            g.strokePath (p, juce::PathStrokeType (4.0f));
            g.setColour (accent.withAlpha (0.85f));
            g.fillPath (p);
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.strokePath (p, juce::PathStrokeType (0.8f));
        }

        if (playing)
        {
            const double prog = std::min (1.0, (juce::Time::getMillisecondCounterHiRes() - playStartMs) * 0.001 / playDur);
            const float px = area.getX() + (float) prog * area.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.15f));
            g.fillRect (px - 4.0f, area.getY() - 4.0f, 8.0f, area.getHeight() + 8.0f);
            g.setColour (juce::Colours::white);
            g.fillRect (px - 1.0f, area.getY() - 4.0f, 2.0f, area.getHeight() + 8.0f);
        }

        g.setColour (accent.withAlpha (0.5f));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.4f);
        g.setColour (neon::textDim);
        g.setFont (neon::makeFont (10.0f));
        g.drawText ("1X", b.reduced (8.0f, 4.0f).removeFromTop (12.0f), juce::Justification::topRight, false);
        g.drawText ("C1", b.reduced (40.0f, 6.0f).removeFromBottom (12.0f), juce::Justification::bottomRight, false);
        g.drawText ("CLICK TO PLAY  -  DRAG TO DAW", b.reduced (10.0f, 4.0f).removeFromTop (12.0f), juce::Justification::topLeft, false);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragStarted && e.getDistanceFromDragStart() > 6 && onDragOut)
        {
            dragStarted = true;
            const auto f = onDragOut();
            if (f.existsAsFile())
            {
                juce::StringArray files;
                files.add (f.getFullPathName());
                juce::DragAndDropContainer::performExternalDragDropOfFiles (files, false, this);
            }
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! dragStarted && e.getDistanceFromDragStart() <= 6 && onClick)
            onClick();
        dragStarted = false;
    }

private:
    std::vector<float> data;
    bool dragStarted = false, playing = false;
    double playStartMs = 0.0, playDur = 1.0;
};

//==============================================================================
// The slot-machine lever. The editor drives pull (0 = up, 1 = fully pulled) during the animation.
class LeverComponent : public juce::Component
{
public:
    std::function<void()> onPull;

    LeverComponent()
    {
        setOpaque (false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void setPull (float p)
    {
        p = juce::jlimit (-0.3f, 1.0f, p);
        if (p != pull)
        {
            pull = p;
            repaint();
        }
    }

    void setBusy (bool b)
    {
        busy = b;
        repaint();
    }

    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override
    {
        if (! busy && onPull)
            onPull();
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        const float px = 52.0f, py = 84.0f, L = 52.0f;
        const float th = pull * MathConstants<float>::pi;
        const float bx = px + L * std::sin (th);
        const float by = py - L * std::cos (th);
        const bool lit = hover || busy;

        // swing track
        Path track;
        track.addCentredArc (px, py, L, L, 0.0f, 0.0f, MathConstants<float>::pi, true);
        g.setColour (neon::pink.withAlpha (lit ? 0.35f : 0.16f));
        g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

        // housing
        auto house = Rectangle<float> (px - 22.0f, py - 24.0f, 44.0f, 48.0f);
        g.setGradientFill (ColourGradient (Colour ((juce::uint32) 0xff2b2350), house.getX(), house.getY(),
                                           Colour ((juce::uint32) 0xff0e0a1d), house.getX(), house.getBottom(), false));
        g.fillRoundedRectangle (house, 9.0f);
        g.setColour (neon::edge);
        g.drawRoundedRectangle (house, 9.0f, 1.6f);
        g.setColour (neon::cyan.withAlpha (0.5f));
        g.drawLine (house.getX() + 8.0f, house.getY() + 6.0f, house.getRight() - 8.0f, house.getY() + 6.0f, 1.2f);

        // arm (chrome-ish tube)
        const Line<float> arm (px, py, bx, by);
        g.setColour (Colour ((juce::uint32) 0xff0a0816));
        g.drawLine (arm, 11.0f);
        g.setColour (Colour ((juce::uint32) 0xff8f86c9));
        g.drawLine (arm, 8.0f);
        g.setColour (Colour ((juce::uint32) 0xffe9e4ff));
        g.drawLine (Line<float> (px - 1.5f, py - 1.5f, bx - 1.5f, by - 1.5f), 2.2f);

        // pivot cap
        g.setColour (Colour ((juce::uint32) 0xff0a0816));
        g.fillEllipse (px - 9.0f, py - 9.0f, 18.0f, 18.0f);
        g.setColour (neon::cyan);
        g.fillEllipse (px - 5.0f, py - 5.0f, 10.0f, 10.0f);

        // ball
        const float r = 16.0f;
        if (lit)
        {
            g.setColour (neon::pink.withAlpha (0.16f));
            g.fillEllipse (bx - r * 1.9f, by - r * 1.9f, r * 3.8f, r * 3.8f);
            g.setColour (neon::pink.withAlpha (0.26f));
            g.fillEllipse (bx - r * 1.4f, by - r * 1.4f, r * 2.8f, r * 2.8f);
        }
        g.setGradientFill (ColourGradient (Colour ((juce::uint32) 0xffff9aa8), bx - r * 0.4f, by - r * 0.5f,
                                           Colour ((juce::uint32) 0xff8a0a2e), bx + r * 0.7f, by + r * 0.8f, true));
        g.fillEllipse (bx - r, by - r, r * 2.0f, r * 2.0f);
        g.setColour (neon::red);
        g.drawEllipse (bx - r, by - r, r * 2.0f, r * 2.0f, 2.0f);

        // little "V" on the ball
        Path v;
        v.startNewSubPath (bx - 6.0f, by - 5.0f);
        v.lineTo (bx, by + 6.0f);
        v.lineTo (bx + 6.0f, by - 5.0f);
        g.setColour (Colours::white.withAlpha (0.95f));
        g.strokePath (v, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

        g.setColour (neon::textDim);
        g.setFont (neon::makeFont (10.0f));
        g.drawText ("PULL", Rectangle<float> (px - 30.0f, getHeight() - 16.0f, 60.0f, 14.0f), Justification::centred, false);
    }

private:
    float pull = 0.0f;
    bool hover = false, busy = false;
};

//==============================================================================
// Three-reel slot window with marquee lights. Symbols are pre-rendered from SVG for cheap animation.
class ReelPanel : public juce::Component
{
public:
    static constexpr int kSymbols = 6;

    ReelPanel()
    {
        const char* data[kSymbols] = { BinaryData::sym_chip_svg, BinaryData::sym_bolt_svg, BinaryData::sym_skull_svg,
                                       BinaryData::sym_cat_svg, BinaryData::sym_robot_svg, BinaryData::sym_gem_svg };
        const int sizes[kSymbols] = { BinaryData::sym_chip_svgSize, BinaryData::sym_bolt_svgSize, BinaryData::sym_skull_svgSize,
                                      BinaryData::sym_cat_svgSize, BinaryData::sym_robot_svgSize, BinaryData::sym_gem_svgSize };
        constexpr int S = 192;
        for (int i = 0; i < kSymbols; ++i)
        {
            auto d = juce::Drawable::createFromImageData (data[i], (size_t) sizes[i]);
            symbolImg[i] = juce::Image (juce::Image::ARGB, S, S, true);
            juce::Graphics ig (symbolImg[i]);
            if (d != nullptr)
                d->drawWithin (ig, juce::Rectangle<float> (0.0f, 0.0f, (float) S, (float) S), juce::RectanglePlacement::centred, 1.0f);
        }
        setOpaque (false);
        setInterceptsMouseClicks (false, false);
    }

    // Symbol layout derived from a seed (also decides jackpots: three equal symbols).
    static void symbolsFromSeed (juce::uint32 seed, int out[3])
    {
        out[0] = (int) (seed % 6u);
        out[1] = (int) ((seed / 6u) % 6u);
        out[2] = (int) ((seed / 36u) % 6u);
    }

    void setSymbolsImmediate (const int s[3])
    {
        for (int r = 0; r < 3; ++r)
            pos[r] = prevPos[r] = (double) s[r];
        timeNow = -1.0;
        mode = 0;
        repaint();
    }

    void startSpin (const int t[3])
    {
        for (int r = 0; r < 3; ++r)
        {
            double sp = std::fmod (pos[r], (double) kSymbols);
            if (sp < 0.0)
                sp += kSymbols;
            startPos[r] = sp;
            const double minDist = 30.0 + 7.0 * r;
            const double k = std::ceil ((sp + minDist - (double) t[r]) / (double) kSymbols);
            dist[r] = (double) t[r] + k * (double) kSymbols - sp;
            dur[r] = 1.55 + 0.45 * r;
            prevPos[r] = pos[r];
        }
    }

    double getDuration() const { return delay + dur[2]; }

    // t = seconds since the pull started
    void setTime (double t)
    {
        timeNow = t;
        if (t < 0.0)
            return;
        for (int r = 0; r < 3; ++r)
        {
            prevPos[r] = pos[r];
            const double u = std::clamp ((t - delay) / dur[r], 0.0, 1.0);
            const double e = 1.0 - std::pow (1.0 - u, 3.0);
            double p = startPos[r] + dist[r] * e;
            const double tt = t - (delay + dur[r]);
            if (tt > 0.0 && tt < 0.6)   // little mechanical settle after landing
                p += 0.09 * std::exp (-9.0 * tt) * std::sin (24.0 * tt);
            pos[r] = p;
        }
        repaint();
    }

    void setMode (int m)   // 0 idle, 1 spinning, 2 jackpot
    {
        mode = m;
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        auto b = getLocalBounds().toFloat();

        // chassis
        g.setGradientFill (ColourGradient (Colour ((juce::uint32) 0xff1a1436), 0.0f, b.getY(),
                                           Colour ((juce::uint32) 0xff0b0818), 0.0f, b.getBottom(), false));
        g.fillRoundedRectangle (b.reduced (2.0f), 14.0f);
        g.setColour (neon::edge);
        g.drawRoundedRectangle (b.reduced (2.0f), 14.0f, 2.0f);

        // marquee bulbs
        {
            auto r = b.reduced (11.0f);
            const double t = timeNow < 0.0 ? 0.0 : timeNow;
            int idx = 0;
            auto bulb = [&] (float x, float y)
            {
                bool on = true;
                float alpha = 0.55f;
                if (mode == 1) { on = ((idx + (int) (t * 16.0)) % 4) < 2; alpha = 1.0f; }
                else if (mode == 2) { on = ((int) (t * 8.0)) % 2 == 0; alpha = 1.0f; }
                const auto col = (idx & 1) ? neon::pink : neon::cyan;
                if (on)
                {
                    g.setColour (col.withAlpha (0.20f * alpha));
                    g.fillEllipse (x - 6.0f, y - 6.0f, 12.0f, 12.0f);
                    g.setColour (col.withAlpha (alpha));
                    g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
                }
                else
                {
                    g.setColour (neon::edge);
                    g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
                }
                ++idx;
            };
            for (float x = r.getX(); x < r.getRight(); x += 24.0f) bulb (x, r.getY());
            for (float y = r.getY(); y < r.getBottom(); y += 24.0f) bulb (r.getRight(), y);
            for (float x = r.getRight(); x > r.getX(); x -= 24.0f) bulb (x, r.getBottom());
            for (float y = r.getBottom(); y > r.getY(); y -= 24.0f) bulb (r.getX(), y);
        }

        // reel window
        auto inner = b.reduced (24.0f, 24.0f);
        g.setColour (neon::lcd);
        g.fillRoundedRectangle (inner, 8.0f);

        const float rw = inner.getWidth() / 3.0f;
        const float cellH = 112.0f, sym = 96.0f;
        for (int r = 0; r < 3; ++r)
        {
            auto rr = Rectangle<float> (inner.getX() + (float) r * rw, inner.getY(), rw, inner.getHeight()).reduced (2.0f, 0.0f);
            g.saveState();
            g.reduceClipRegion (rr.toNearestInt());

            const double delta = pos[r] - prevPos[r];
            const int taps = std::clamp ((int) (std::abs (delta) * 5.0) + 1, 1, 7);
            const float alpha = taps == 1 ? 1.0f : std::max (0.16f, 1.8f / (float) taps);
            g.setOpacity (alpha);
            for (int tp = 0; tp < taps; ++tp)
            {
                const double p = pos[r] - delta * ((double) tp / (double) taps);
                const int base = (int) std::floor (p);
                for (int k = -2; k <= 2; ++k)
                {
                    const int idx = base + k;
                    const int si = ((idx % kSymbols) + kSymbols) % kSymbols;
                    const float cy = rr.getCentreY() + (float) ((double) idx - p) * cellH;
                    g.drawImage (symbolImg[si], Rectangle<float> (rr.getCentreX() - sym * 0.5f, cy - sym * 0.5f, sym, sym),
                                 RectanglePlacement::stretchToFit);
                }
            }
            g.setOpacity (1.0f);

            // glass fade top & bottom
            g.setGradientFill (ColourGradient (neon::lcd.withAlpha (0.96f), 0.0f, rr.getY(), neon::lcd.withAlpha (0.0f), 0.0f, rr.getY() + 46.0f, false));
            g.fillRect (rr.withHeight (46.0f));
            g.setGradientFill (ColourGradient (neon::lcd.withAlpha (0.0f), 0.0f, rr.getBottom() - 46.0f, neon::lcd.withAlpha (0.96f), 0.0f, rr.getBottom(), false));
            g.fillRect (rr.withTop (rr.getBottom() - 46.0f));

            // landing flash
            if (timeNow >= 0.0)
            {
                const double since = timeNow - (delay + dur[r]);
                if (since > 0.0 && since < 0.28)
                {
                    g.setColour (Colours::white.withAlpha (0.30f * (float) (1.0 - since / 0.28)));
                    g.fillRect (rr);
                }
            }
            g.restoreState();

            if (r > 0)
            {
                g.setColour (neon::edge);
                g.drawVerticalLine ((int) (inner.getX() + (float) r * rw), inner.getY(), inner.getBottom());
            }
        }

        g.setColour (neon::cyan.withAlpha (0.45f));
        g.drawRoundedRectangle (inner, 8.0f, 1.4f);

        // payline arrows
        const float cy = inner.getCentreY();
        Path l, rgt;
        l.addTriangle (inner.getX() - 14.0f, cy - 9.0f, inner.getX() - 14.0f, cy + 9.0f, inner.getX() - 2.0f, cy);
        rgt.addTriangle (inner.getRight() + 14.0f, cy - 9.0f, inner.getRight() + 14.0f, cy + 9.0f, inner.getRight() + 2.0f, cy);
        g.setColour (neon::pink);
        g.fillPath (l);
        g.fillPath (rgt);
    }

private:
    std::array<juce::Image, kSymbols> symbolImg;
    double pos[3] = { 0.0, 1.0, 2.0 }, prevPos[3] = { 0.0, 1.0, 2.0 };
    double startPos[3] = { 0, 0, 0 }, dist[3] = { 0, 0, 0 }, dur[3] = { 1.55, 2.0, 2.45 };
    double delay = 0.16, timeNow = -1.0;
    int mode = 0;
};

//==============================================================================
// Neon cat mascot. It peeks over the machine and reacts to the lever.
class MascotView : public juce::Component
{
public:
    enum class State { Idle, Blink, Wow };

    MascotView()
    {
        idle  = juce::Drawable::createFromImageData (BinaryData::mascot_idle_svg, (size_t) BinaryData::mascot_idle_svgSize);
        blink = juce::Drawable::createFromImageData (BinaryData::mascot_blink_svg, (size_t) BinaryData::mascot_blink_svgSize);
        wow   = juce::Drawable::createFromImageData (BinaryData::mascot_wow_svg, (size_t) BinaryData::mascot_wow_svgSize);
        setOpaque (false);
        setInterceptsMouseClicks (false, false);
    }

    void setState (State s)
    {
        if (s != state)
        {
            state = s;
            repaint();
        }
    }

    State getState() const { return state; }

    void setBob (float px)
    {
        if (px != bob)
        {
            bob = px;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto& d = state == State::Wow ? wow : (state == State::Blink ? blink : idle);
        if (d != nullptr)
            d->drawWithin (g, getLocalBounds().toFloat().translated (0.0f, bob), juce::RectanglePlacement::centred, 1.0f);
    }

private:
    std::unique_ptr<juce::Drawable> idle, blink, wow;
    State state = State::Idle;
    float bob = 0.0f;
};
