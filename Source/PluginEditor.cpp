#include "PluginEditor.h"

using namespace gorge;
using namespace gorge::ui;

namespace
{
struct ControlSpec { const char* id; const char* label; };
struct SectionSpec { const char* title; std::vector<ControlSpec> controls; };

const std::vector<std::vector<SectionSpec>>& layoutSpec()
{
    static const std::vector<std::vector<SectionSpec>> spec {
        {
            { "OSCILADORES", { { "osc1Wave", "OSC 1" }, { "osc2Wave", "OSC 2" }, { "osc2Semi", "SEMI" }, { "osc2Fine", "FINO" },
                               { "oscMix", "MEZCLA" }, { "subLevel", "SUB" }, { "pulseWidth", "ANCHO" },
                               { "fmAmount", "FM" }, { "fmEnv", "FM ENV" } } },
            { "FILTRO", { { "hpCutoff", "HP" }, { "lpCutoff", "LP" }, { "resonance", "RESO" }, { "filterEnv", "ENV" },
                          { "keyTrack", "TECLA" }, { "drive", "DRIVE" }, { "lpSlope", "PEND" } } },
        },
        {
            { "ENV FILTRO", { { "fAttack", "A" }, { "fDecay", "D" }, { "fSustain", "S" }, { "fRelease", "R" } } },
            { "ENV AMP",    { { "aAttack", "A" }, { "aDecay", "D" }, { "aSustain", "S" }, { "aRelease", "R" } } },
            { "LFO", { { "lfoWave", "FORMA" }, { "lfoRate", "VELOC" }, { "lfoPitch", "PITCH" }, { "lfoFilter", "FILTRO" }, { "lfoPwm", "PWM" } } },
            { "VOCES", { { "voiceMode", "MODO" }, { "glide", "GLIDE" }, { "bendRange", "BEND" } } },
        },
        {
            { "EFECTOS", { { "chorus", "CHORUS" }, { "delayMix", "DELAY" }, { "delayTime", "TIEMPO" },
                           { "delayFeedback", "REPET" }, { "reverb", "REVERB" } } },
            { "SALIDA", { { "velSens", "VELOC" }, { "volume", "VOLUMEN" } } },
            { "ARPEGIADOR", { { "arpOn", "ARP" }, { "arpMode", "MODO" }, { "arpRate", "RITMO" },
                              { "arpOctaves", "OCT" }, { "arpGate", "GATE" }, { "arpLatch", "LATCH" } } },
        },
    };
    return spec;
}

juce::String signedInt (int v) { return (v > 0 ? "+" : "") + juce::String (v); }
} // namespace

// ============================================================================ panel principal (tamaño de diseño fijo, se escala)
class GorgeMainPanel : public juce::Component
{
public:
    explicit GorgeMainPanel (GorgeAudioProcessor& p)
        : proc (p),
          prevBtn ("<"), nextBtn (">"),
          bendWheel ("PITCH", true), modWheel ("MOD", false),
          octDown ("OCT -"), octUp ("OCT +"), holdBtn ("HOLD"), panicBtn ("PANICO"),
          keyboard (p.keyboardState, [this] { return octaveValue; })
    {
        auto& model = getModel();
        theme().accent = model.accent;
        theme().accentDark = model.accentDark;

        auto touchFn = [this] (const juce::String& id) { touchedId = id; touchTime = juce::Time::getMillisecondCounter(); };

        for (const auto& rowSpec : layoutSpec())
        {
            std::vector<Section> row;
            for (const auto& sec : rowSpec)
            {
                Section s;
                s.title = sec.title;
                for (const auto& c : sec.controls)
                {
                    auto* param = proc.apvts.getParameter (c.id);
                    jassert (param != nullptr);
                    if (param == nullptr) continue;

                    juce::Component* comp = nullptr;
                    if (dynamic_cast<juce::AudioParameterChoice*> (param) != nullptr)
                        comp = new PixelChoice (*param, c.label, touchFn);
                    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
                        comp = new PixelToggle (*param, c.label, touchFn);
                    else
                        comp = new PixelKnob (proc.apvts, *param, c.label, touchFn);

                    controls.add (comp);
                    addAndMakeVisible (comp);
                    s.items.push_back (comp);
                    displayNames.set (c.id, juce::String (sec.title) + " " + c.label);
                }
                row.push_back (std::move (s));
            }
            rows.push_back (std::move (row));
        }

        addAndMakeVisible (lcd);
        for (auto* b : { &prevBtn, &nextBtn, &octDown, &octUp, &holdBtn, &panicBtn })
            addAndMakeVisible (b);
        addAndMakeVisible (bendWheel);
        addAndMakeVisible (modWheel);
        addAndMakeVisible (keyboard);

        prevBtn.onClick = [this] { stepPreset (-1); };
        nextBtn.onClick = [this] { stepPreset (1); };

        if (auto* octParam = proc.apvts.getParameter ("octave"))
        {
            octaveAttachment = std::make_unique<juce::ParameterAttachment> (*octParam, [this] (float v)
            {
                octaveValue = juce::roundToInt (v);
                repaint (octaveTextArea);
            });
            octaveAttachment->sendInitialUpdate();
        }
        octDown.onClick = [this] { shiftOctave (-1); };
        octUp.onClick   = [this] { shiftOctave (1); };
        keyboard.onOctaveShift = [this] (int d) { shiftOctave (d); };

        holdBtn.onClick = [this] { proc.uiHold = ! proc.uiHold.load(); holdBtn.repaint(); };
        holdBtn.isLit = [this] { return proc.uiHold.load(); };

        panicBtn.onClick = [this]
        {
            proc.uiHold = false;
            keyboard.releaseComputerKeys();
            proc.keyboardState.allNotesOff (0);
            proc.panic = true;
            holdBtn.repaint();
        };

        bendWheel.onMove = [this] (float v) { proc.uiBend = v; };
        modWheel.onMove  = [this] (float v) { proc.uiMod = v; };
    }

    GorgeAudioProcessor& getProcessor() { return proc; }
    PixelKeyboard& getKeyboard() { return keyboard; }

    // ---------------------------------------------------------------- refresco (30 fps)
    void tick()
    {
        const int prog = proc.getCurrentProgram();
        const juce::String line1 = "P" + juce::String (prog + 1).paddedLeft ('0', 2) + " " + proc.getProgramName (prog);

        juce::String line2;
        const auto now = juce::Time::getMillisecondCounter();
        if (touchedId.isNotEmpty() && now - touchTime < 2000)
        {
            if (auto* p = proc.apvts.getParameter (touchedId))
                line2 = displayNames[touchedId] + " " + p->getCurrentValueAsText();
        }
        else
        {
            line2 = "VOCES " + juce::String (proc.activeVoices.load()) + "/" + juce::String (getModel().maxVoices)
                  + "  OCT " + signedInt (octaveValue);
            if (proc.apvts.getRawParameterValue ("arpOn")->load() > 0.5f)
                line2 << "  ARP";
        }
        lcd.setLines (line1, line2);

        bendWheel.setDisplayValue (proc.shownBend.load());
        modWheel.setDisplayValue (proc.shownMod.load());
        keyboard.refresh();
    }

    // ---------------------------------------------------------------- layout
    void resized() override
    {
        constexpr int margin = 16, gap = 10, pad = 8;
        const int rowY[] = { 84, 190, 296 };
        constexpr int rowH = 98;

        for (size_t r = 0; r < rows.size(); ++r)
        {
            auto& row = rows[r];
            int totalCells = 0;
            for (auto& s : row) totalCells += (int) s.items.size();
            const int avail = GorgeAudioProcessorEditor::designW - 2 * margin - gap * ((int) row.size() - 1) - 2 * pad * (int) row.size();
            const int cellW = juce::jmin (74, avail / juce::jmax (1, totalCells));

            // centramos la fila si sobra espacio
            const int used = totalCells * cellW + 2 * pad * (int) row.size() + gap * ((int) row.size() - 1);
            int x = (GorgeAudioProcessorEditor::designW - used) / 2;

            for (auto& s : row)
            {
                const int w = (int) s.items.size() * cellW + 2 * pad;
                s.bounds = { x, rowY[r], w, rowH };
                int cx = x + pad;
                for (auto* c : s.items)
                {
                    c->setBounds (cx, rowY[r] + 24, cellW, 58);
                    cx += cellW;
                }
                x += w + gap;
            }
        }

        lcd.setBounds (548, 10, 352, 58);
        prevBtn.setBounds (910, 10, 54, 32);
        nextBtn.setBounds (968, 10, 54, 32);

        keyboardPanel = { margin, 404, GorgeAudioProcessorEditor::designW - 2 * margin, 184 };
        bendWheel.setBounds (keyboardPanel.getX() + 12, keyboardPanel.getY() + 12, 38, 160);
        modWheel.setBounds (keyboardPanel.getX() + 54, keyboardPanel.getY() + 12, 38, 160);

        const int bx = keyboardPanel.getX() + 100;
        octDown.setBounds (bx, keyboardPanel.getY() + 12, 46, 28);
        octUp.setBounds (bx + 50, keyboardPanel.getY() + 12, 46, 28);
        octaveTextArea = { bx, keyboardPanel.getY() + 44, 96, 14 };
        holdBtn.setBounds (bx, keyboardPanel.getY() + 62, 96, 28);
        panicBtn.setBounds (bx, keyboardPanel.getY() + 94, 96, 28);
        hintArea = { bx, keyboardPanel.getY() + 130, 96, 40 };

        keyboard.setBounds (keyboardPanel.getX() + 206, keyboardPanel.getY() + 10,
                            keyboardPanel.getWidth() - 216, keyboardPanel.getHeight() - 20);
    }

    // ---------------------------------------------------------------- fondo
    void paint (juce::Graphics& g) override
    {
        auto& t = theme();
        auto& model = getModel();
        g.fillAll (t.bg);

        // scanlines de CRT
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        for (int y = 0; y < getHeight(); y += 3)
            g.fillRect (0, y, getWidth(), 1);

        // logo
        pixel::drawText (g, "GORGE", 21, 15, 5, t.accentDark);
        pixel::drawText (g, "GORGE", 18, 12, 5, t.accent);
        const int modelX = 18 + pixel::textWidth ("GORGE", 5) + 18;
        pixel::drawText (g, model.shortName, modelX + 3, 15, 5, t.outline);
        pixel::drawText (g, model.shortName, modelX, 12, 5, t.text);
        pixel::drawText (g, model.tagline, 18, 58, 1, t.dim);
        pixel::drawTextCentred (g, "PRESET", { 910, 48, 112, 9 }, 1, t.dim);

        // franja de colores arcade debajo del header
        const juce::Colour stripe[] = { t.accent, t.accentDark, t.panelHi, t.border };
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (stripe[i]);
            g.fillRect (0, 74 + i * 2, getWidth(), 2);
        }

        // secciones
        for (auto& row : rows)
            for (auto& s : row)
                drawSection (g, s.bounds, s.title);

        // panel del teclado
        drawSection (g, keyboardPanel, {});
        pixel::drawTextCentred (g, "OCT " + signedInt (octaveValue), octaveTextArea, 1, t.text);
        pixel::drawText (g, "TECLAS", hintArea.getX(), hintArea.getY(), 1, t.dim);
        pixel::drawText (g, "A W S E D", hintArea.getX(), hintArea.getY() + 11, 1, t.dim);
        pixel::drawText (g, "Z/X OCTAVA", hintArea.getX(), hintArea.getY() + 22, 1, t.dim);
    }

private:
    struct Section
    {
        juce::String title;
        std::vector<juce::Component*> items;
        juce::Rectangle<int> bounds;
    };

    static void drawSection (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
    {
        auto& t = theme();
        g.setColour (t.outline);
        g.fillRect (r);
        g.setColour (t.border);
        g.fillRect (r.reduced (2));
        g.setColour (t.panel);
        g.fillRect (r.reduced (4));
        if (title.isNotEmpty())
        {
            const int w = pixel::textWidth (title, 1) + 12;
            const juce::Rectangle<int> tab (r.getX() + 4, r.getY() + 4, w, 13);
            g.setColour (t.accent);
            g.fillRect (tab);
            pixel::drawText (g, title, tab.getX() + 6, tab.getY() + 3, 1, t.outline);
            g.setColour (t.accent.withAlpha (0.5f));
            g.fillRect (tab.getRight(), tab.getBottom() - 2, r.getRight() - 4 - tab.getRight(), 2);
        }
    }

    void stepPreset (int dir)
    {
        const int n = proc.getNumPrograms();
        proc.loadPreset ((proc.getCurrentProgram() + dir + n) % n);
        touchedId.clear();
    }

    void shiftOctave (int d)
    {
        if (octaveAttachment)
            octaveAttachment->setValueAsCompleteGesture ((float) juce::jlimit (-3, 3, octaveValue + d));
    }

    GorgeAudioProcessor& proc;
    juce::OwnedArray<juce::Component> controls;
    std::vector<std::vector<Section>> rows;
    juce::HashMap<juce::String, juce::String> displayNames;

    Lcd lcd;
    PixelButton prevBtn, nextBtn;
    PixelWheel bendWheel, modWheel;
    PixelButton octDown, octUp, holdBtn, panicBtn;
    PixelKeyboard keyboard;

    std::unique_ptr<juce::ParameterAttachment> octaveAttachment;
    int octaveValue = 0;
    juce::Rectangle<int> keyboardPanel, octaveTextArea, hintArea;

    juce::String touchedId;
    juce::uint32 touchTime = 0;
};

// ============================================================================ editor
GorgeAudioProcessorEditor::GorgeAudioProcessorEditor (GorgeAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    panel = std::make_unique<GorgeMainPanel> (p);
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, designW, designH);

    setWantsKeyboardFocus (true);
    setResizable (true, true);
    setResizeLimits (designW * 6 / 10, designH * 6 / 10, designW * 2, designH * 2);
    getConstrainer()->setFixedAspectRatio ((double) designW / (double) designH);
    panel->getKeyboard().onFocusRequest = [this] { grabKeyboardFocus(); };
    setSize (designW, designH);
    startTimerHz (30);
}

GorgeAudioProcessorEditor::~GorgeAudioProcessorEditor()
{
    panel->getKeyboard().releaseComputerKeys();
    proc.uiBend = 0.0f;
}

void GorgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme().bg);
}

void GorgeAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) designW;
    panel->setTransform (juce::AffineTransform::scale (scale));
}

bool GorgeAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    return panel->getKeyboard().handleKeyPressed (key);
}

bool GorgeAudioProcessorEditor::keyStateChanged (bool)
{
    return panel->getKeyboard().handleKeyStateChanged();
}

void GorgeAudioProcessorEditor::focusLost (FocusChangeType)
{
    panel->getKeyboard().releaseComputerKeys();
}

void GorgeAudioProcessorEditor::visibilityChanged()
{
    if (isShowing())
        grabKeyboardFocus();
}

void GorgeAudioProcessorEditor::timerCallback()
{
    panel->tick();
}
