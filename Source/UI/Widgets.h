#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>
#include "PixelFont.h"

namespace gorge::ui
{
// ============================================================================ paleta 8 bit
struct Theme
{
    juce::Colour bg       { 0xff0b0b1e };
    juce::Colour panel    { 0xff15153a };
    juce::Colour panelHi  { 0xff2a2a66 };
    juce::Colour border   { 0xff3c3c86 };
    juce::Colour outline  { 0xff04040c };
    juce::Colour text     { 0xfffcfcfc };
    juce::Colour dim      { 0xff8a8ac8 };
    juce::Colour lcdBg    { 0xff0f380f };
    juce::Colour lcdMid   { 0xff306230 };
    juce::Colour lcdFg    { 0xff9bbc0f };
    juce::Colour keyWhite { 0xfff0f0e0 };
    juce::Colour keyShade { 0xffb8b8c8 };
    juce::Colour keyBlack { 0xff101024 };
    juce::Colour accent   { 0xff3cbcfc };
    juce::Colour accentDark { 0xff0058a8 };
};

inline Theme& theme()
{
    static Theme t;
    return t;
}

using TouchFn = std::function<void (const juce::String&)>;

// Rectángulo "pixel" con borde negro y luz/sombra de 2 px (botones, cajas)
inline void drawBevelBox (juce::Graphics& g, juce::Rectangle<int> r, juce::Colour fill, bool pressed)
{
    auto& t = theme();
    g.setColour (t.outline);
    g.fillRect (r);
    r = r.reduced (2);
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (pressed ? fill.darker (0.5f) : fill.brighter (0.35f));
    g.fillRect (r.getX(), r.getY(), r.getWidth(), 2);
    g.fillRect (r.getX(), r.getY(), 2, r.getHeight());
    g.setColour (pressed ? fill.brighter (0.35f) : fill.darker (0.5f));
    g.fillRect (r.getX(), r.getBottom() - 2, r.getWidth(), 2);
    g.fillRect (r.getRight() - 2, r.getY(), 2, r.getHeight());
}

// ============================================================================ perilla pixel
class PixelKnob : public juce::Slider
{
public:
    PixelKnob (juce::AudioProcessorValueTreeState& state, juce::RangedAudioParameter& p, juce::String labelText, TouchFn touchFn)
        : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
          param (p), label (std::move (labelText)), touch (std::move (touchFn))
    {
        setMouseDragSensitivity (170);
        setPopupMenuEnabled (false);
        setScrollWheelEnabled (true);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, p.getParameterID(), *this);
        setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue()));

        const auto& range = p.getNormalisableRange();
        bipolar = range.start < 0.0f && juce::approximatelyEqual (range.start, -range.end);

        onDragStart   = [this] { touch (param.getParameterID()); };
        onValueChange = [this] { if (isMouseOverOrDragging()) touch (param.getParameterID()); };
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        constexpr int px = 3;
        const int cx = getWidth() / 2;
        const int cy = 22;
        const int r = 14;
        const float norm = (float) valueToProportionOfLength (getValue());
        const float a0 = -2.356f, a1 = 2.356f;

        // aro de 11 "leds"
        for (int i = 0; i < 11; ++i)
        {
            const float frac = (float) i / 10.0f;
            const float ang = a0 + frac * (a1 - a0);
            const int x = juce::roundToInt ((float) cx + std::sin (ang) * (float) (r + 7));
            const int y = juce::roundToInt ((float) cy - std::cos (ang) * (float) (r + 7));
            bool lit;
            if (bipolar)
                lit = (frac >= 0.5f - 1.0e-3f && frac <= norm + 1.0e-3f) || (frac <= 0.5f + 1.0e-3f && frac >= norm - 1.0e-3f);
            else
                lit = frac <= norm + 1.0e-3f;
            g.setColour (lit ? t.accent : t.border);
            g.fillRect (x - 1, y - 1, 3, 3);
        }

        // cuerpo en bloques
        for (int yy = -r; yy < r; yy += px)
        {
            for (int xx = -r; xx < r; xx += px)
            {
                const float fx = (float) xx + px * 0.5f, fy = (float) yy + px * 0.5f;
                const float d = std::sqrt (fx * fx + fy * fy);
                if (d > (float) r) continue;
                juce::Colour c = t.panelHi;
                if (d > (float) (r - px))        c = t.outline;
                else if (fx + fy < -7.0f)        c = t.panelHi.brighter (0.35f);
                else if (fx + fy > 9.0f)         c = t.panelHi.darker (0.35f);
                g.setColour (c);
                g.fillRect (cx + xx, cy + yy, px, px);
            }
        }

        // aguja
        const float ang = a0 + norm * (a1 - a0);
        g.setColour (isMouseButtonDown() ? t.accent : t.text);
        for (int d = 1; d <= r - 5; d += 2)
        {
            const int x = juce::roundToInt ((float) cx + std::sin (ang) * (float) d);
            const int y = juce::roundToInt ((float) cy - std::cos (ang) * (float) d);
            g.fillRect (x - 1, y - 1, 3, 3);
        }

        pixel::drawTextCentred (g, label, { 0, 44, getWidth(), 9 }, 1, isMouseOverOrDragging() ? t.accent : t.dim);
    }

    void mouseEnter (const juce::MouseEvent& e) override { juce::Slider::mouseEnter (e); repaint(); }
    void mouseExit  (const juce::MouseEvent& e) override { juce::Slider::mouseExit (e);  repaint(); }

private:
    juce::RangedAudioParameter& param;
    juce::String label;
    TouchFn touch;
    bool bipolar = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ============================================================================ selector (parámetros de opciones)
class PixelChoice : public juce::Component
{
public:
    PixelChoice (juce::RangedAudioParameter& p, juce::String labelText, TouchFn touchFn)
        : param (p), label (std::move (labelText)), touch (std::move (touchFn))
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (&p))
            choices = c->choices;
        attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v) { index = juce::roundToInt (v); repaint(); });
        attachment->sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void step (int dir)
    {
        const int n = juce::jmax (1, choices.size());
        attachment->setValueAsCompleteGesture ((float) ((index + dir + n) % n));
        touch (param.getParameterID());
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        step (e.mods.isPopupMenu() || e.mods.isShiftDown() || e.x < getWidth() / 4 ? -1 : 1);
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (std::abs (w.deltaY) > 0.0f) step (w.deltaY > 0.0f ? 1 : -1);
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        const bool hover = isMouseOver();
        const auto box = juce::Rectangle<int> (3, 10, getWidth() - 6, 24);
        drawBevelBox (g, box, hover ? t.panelHi.brighter (0.15f) : t.panelHi, false);
        const juce::String txt = choices[index];
        pixel::drawTextCentred (g, txt, box, 1, t.text);
        pixel::drawText (g, "<", box.getX() + 4, box.getCentreY() - 3, 1, hover ? t.accent : t.border);
        pixel::drawText (g, ">", box.getRight() - 9, box.getCentreY() - 3, 1, hover ? t.accent : t.border);
        pixel::drawTextCentred (g, label, { 0, 44, getWidth(), 9 }, 1, hover ? t.accent : t.dim);
    }

private:
    juce::RangedAudioParameter& param;
    juce::String label;
    TouchFn touch;
    juce::StringArray choices;
    int index = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// ============================================================================ llave ON/OFF (parámetros bool)
class PixelToggle : public juce::Component
{
public:
    PixelToggle (juce::RangedAudioParameter& p, juce::String labelText, TouchFn touchFn)
        : param (p), label (std::move (labelText)), touch (std::move (touchFn))
    {
        attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v) { on = v > 0.5f; repaint(); });
        attachment->sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        attachment->setValueAsCompleteGesture (on ? 0.0f : 1.0f);
        touch (param.getParameterID());
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit  (const juce::MouseEvent&) override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        const auto box = juce::Rectangle<int> (getWidth() / 2 - 20, 10, 40, 24);
        drawBevelBox (g, box, on ? t.accent : t.panelHi, on);
        pixel::drawTextCentred (g, on ? "ON" : "OFF", box, 1, on ? t.outline : t.dim);
        pixel::drawTextCentred (g, label, { 0, 44, getWidth(), 9 }, 1, isMouseOver() ? t.accent : t.dim);
    }

private:
    juce::RangedAudioParameter& param;
    juce::String label;
    TouchFn touch;
    bool on = false;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// ============================================================================ botón
class PixelButton : public juce::Component
{
public:
    explicit PixelButton (juce::String t) : text (std::move (t)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    std::function<void()> onClick;
    std::function<bool()> isLit;

    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        down = false;
        repaint();
        if (getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        const bool lit = isLit && isLit();
        drawBevelBox (g, getLocalBounds(), lit ? t.accent : t.panelHi, down || lit);
        pixel::drawTextCentred (g, text, getLocalBounds().translated (down ? 1 : 0, down ? 1 : 0), 1, lit ? t.outline : t.text);
    }

private:
    juce::String text;
    bool down = false;
};

// ============================================================================ pantalla LCD
class Lcd : public juce::Component
{
public:
    void setLines (const juce::String& a, const juce::String& b)
    {
        if (a == line1 && b == line2) return;
        line1 = a; line2 = b;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        auto r = getLocalBounds();
        g.setColour (t.outline);
        g.fillRect (r);
        r = r.reduced (3);
        g.setColour (t.lcdBg);
        g.fillRect (r);
        g.setColour (t.lcdMid.withAlpha (0.35f));
        for (int y = r.getY(); y < r.getBottom(); y += 3)
            g.fillRect (r.getX(), y, r.getWidth(), 1);
        const int maxChars = (r.getWidth() - 12) / 12;
        pixel::drawText (g, line1.substring (0, maxChars), r.getX() + 8, r.getY() + 7, 2, t.lcdFg);
        pixel::drawText (g, line2.substring (0, maxChars), r.getX() + 8, r.getY() + 29, 2, t.lcdFg.withAlpha (0.85f));
    }

private:
    juce::String line1, line2;
};

// ============================================================================ rueda de pitch / modulación
class PixelWheel : public juce::Component
{
public:
    PixelWheel (juce::String l, bool isBipolar) : label (std::move (l)), bipolar (isBipolar) {}

    std::function<void (float)> onMove;

    void setDisplayValue (float v)
    {
        if (dragging || juce::approximatelyEqual (v, value)) return;
        value = v;
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override { dragging = true; moveTo (e.y); }
    void mouseDrag (const juce::MouseEvent& e) override { moveTo (e.y); }
    void mouseUp (const juce::MouseEvent&) override
    {
        dragging = false;
        if (bipolar) { value = 0.0f; if (onMove) onMove (0.0f); repaint(); }
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        value = 0.0f; if (onMove) onMove (0.0f); repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        const auto slot = slotArea();
        g.setColour (t.outline);
        g.fillRect (slot);
        const auto inner = slot.reduced (3);
        g.setColour (t.panelHi.darker (0.3f));
        g.fillRect (inner);

        // estrías que "giran" con el valor
        const float frac = bipolar ? (value + 1.0f) * 0.5f : value;
        const int offset = juce::roundToInt (frac * 24.0f) % 6;
        g.setColour (t.panelHi.brighter (0.2f));
        for (int y = inner.getY() + offset; y < inner.getBottom(); y += 6)
            g.fillRect (inner.getX() + 2, y, inner.getWidth() - 4, 2);

        // marcador
        const int my = inner.getBottom() - 6 - juce::roundToInt (frac * (float) (inner.getHeight() - 12));
        g.setColour (t.accent);
        g.fillRect (inner.getX(), my, inner.getWidth(), 6);
        if (bipolar)
        {
            g.setColour (t.dim);
            g.fillRect (slot.getRight() + 1, inner.getCentreY() - 1, 3, 3);
        }
        pixel::drawTextCentred (g, label, { 0, getHeight() - 10, getWidth(), 9 }, 1, t.dim);
    }

private:
    juce::Rectangle<int> slotArea() const { return { 4, 0, getWidth() - 10, getHeight() - 16 }; }

    void moveTo (int y)
    {
        const auto inner = slotArea().reduced (3);
        float frac = 1.0f - (float) (y - inner.getY() - 3) / (float) juce::jmax (1, inner.getHeight() - 6);
        frac = juce::jlimit (0.0f, 1.0f, frac);
        value = bipolar ? frac * 2.0f - 1.0f : frac;
        if (onMove) onMove (value);
        repaint();
    }

    juce::String label;
    bool bipolar;
    bool dragging = false;
    float value = 0.0f;
};

// ============================================================================ teclado en pantalla
class PixelKeyboard : public juce::Component
{
public:
    static constexpr int lowNote = 48, highNote = 96; // 4 octavas

    PixelKeyboard (juce::MidiKeyboardState& s, std::function<int()> octaveFn)
        : state (s), getOctave (std::move (octaveFn))
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    std::function<void (int)> onOctaveShift;
    std::function<void()> onFocusRequest;

    void refresh()
    {
        std::array<bool, 128> now {};
        for (int n = lowNote; n <= highNote; ++n)
            now[(size_t) n] = state.isNoteOnForChannels (0xffff, n);
        const int oct = getOctave();
        if (now != shown || oct != shownOctave)
        {
            shown = now;
            shownOctave = oct;
            repaint();
        }
    }

    // ---------------------------------------------------------------- teclado de la compu
    bool handleKeyPressed (const juce::KeyPress& key)
    {
        const auto c = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        if (c == 'z') { if (onOctaveShift) onOctaveShift (-1); return true; }
        if (c == 'x') { if (onOctaveShift) onOctaveShift (1);  return true; }
        return keys.containsChar (c);
    }

    bool handleKeyStateChanged()
    {
        bool used = false;
        for (int i = 0; i < keys.length(); ++i)
        {
            const bool isDown = juce::KeyPress::isKeyCurrentlyDown (keys[i]);
            const int note = 60 + i;
            if (isDown && ! keysDown[(size_t) i])
            {
                keysDown[(size_t) i] = true;
                state.noteOn (1, note, 0.8f);
                used = true;
            }
            else if (! isDown && keysDown[(size_t) i])
            {
                keysDown[(size_t) i] = false;
                state.noteOff (1, note, 0.0f);
                used = true;
            }
        }
        return used;
    }

    void releaseComputerKeys()
    {
        for (int i = 0; i < keys.length(); ++i)
            if (keysDown[(size_t) i]) { keysDown[(size_t) i] = false; state.noteOff (1, 60 + i, 0.0f); }
    }

    // ---------------------------------------------------------------- mouse
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (onFocusRequest) onFocusRequest();
        pressAt (e.position);
    }
    void mouseDrag (const juce::MouseEvent& e) override { pressAt (e.position); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (mouseNote >= 0) state.noteOff (1, mouseNote, 0.0f);
        mouseNote = -1;
    }

    // ---------------------------------------------------------------- dibujo
    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        computeGeometry();
        g.setColour (t.outline);
        g.fillRect (getLocalBounds());

        for (int n = lowNote; n <= highNote; ++n)
        {
            if (isBlack (n)) continue;
            auto r = keyRect (n).toNearestInt();
            const bool down = shown[(size_t) n];
            auto body = r.withTrimmedLeft (2).withTrimmedBottom (2);
            g.setColour (down ? t.accent : t.keyWhite);
            g.fillRect (body);
            g.setColour (down ? t.accentDark : t.keyShade);
            g.fillRect (body.getX(), body.getBottom() - (down ? 4 : 8), body.getWidth(), down ? 4 : 8);
            if (n % 12 == 0)
            {
                const int shownNote = n + 12 * shownOctave;
                const juce::String name = "C" + juce::String (shownNote / 12 - 2);
                pixel::drawTextCentred (g, name, { body.getX(), body.getBottom() - 22, body.getWidth(), 9 }, 1,
                                        down ? t.outline : t.dim.darker (0.2f));
            }
        }

        for (int n = lowNote; n <= highNote; ++n)
        {
            if (! isBlack (n)) continue;
            auto r = keyRect (n).toNearestInt();
            const bool down = shown[(size_t) n];
            g.setColour (t.outline);
            g.fillRect (r);
            auto body = r.reduced (2, 0).withTrimmedBottom (2);
            g.setColour (down ? t.accentDark : t.keyBlack);
            g.fillRect (body);
            g.setColour (down ? t.accent : t.panelHi);
            g.fillRect (body.getX(), body.getBottom() - 6, body.getWidth(), 6);
            g.fillRect (body.getX() + 2, body.getY(), 2, body.getHeight() - 8);
        }
    }

    void resized() override { computeGeometry(); }

private:
    static bool isBlack (int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; }

    void computeGeometry()
    {
        numWhite = 0;
        for (int n = lowNote; n <= highNote; ++n) if (! isBlack (n)) ++numWhite;
        whiteW = juce::jmax (4, getWidth() / numWhite);
        x0 = (getWidth() - whiteW * numWhite) / 2;
        blackW = (int) (whiteW * 0.62f);
        blackH = (int) (getHeight() * 0.6f);
    }

    juce::Rectangle<float> keyRect (int n) const
    {
        int whiteIndex = 0;
        for (int k = lowNote; k < n; ++k) if (! isBlack (k)) ++whiteIndex;
        if (! isBlack (n))
            return { (float) (x0 + whiteIndex * whiteW), 0.0f, (float) whiteW, (float) getHeight() };
        return { (float) (x0 + whiteIndex * whiteW - blackW / 2), 0.0f, (float) blackW, (float) blackH };
    }

    int noteAt (juce::Point<float> p) const
    {
        for (int n = lowNote; n <= highNote; ++n)
            if (isBlack (n) && keyRect (n).contains (p)) return n;
        for (int n = lowNote; n <= highNote; ++n)
            if (! isBlack (n) && keyRect (n).contains (p)) return n;
        return -1;
    }

    void pressAt (juce::Point<float> p)
    {
        const int n = noteAt (p);
        if (n == mouseNote) return;
        if (mouseNote >= 0) state.noteOff (1, mouseNote, 0.0f);
        mouseNote = n;
        if (n >= 0)
        {
            const float h = isBlack (n) ? (float) blackH : (float) getHeight();
            const float vel = juce::jlimit (0.2f, 1.0f, 0.3f + 0.7f * p.y / h);
            state.noteOn (1, n, vel);
        }
    }

    juce::MidiKeyboardState& state;
    std::function<int()> getOctave;
    std::array<bool, 128> shown {};
    int shownOctave = 0;
    int numWhite = 29, whiteW = 20, x0 = 0, blackW = 12, blackH = 80;
    int mouseNote = -1;
    const juce::String keys { "awsedftgyhujkolp;" };
    std::array<bool, 17> keysDown {};
};
} // namespace gorge::ui
