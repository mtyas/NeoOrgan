#include "KeyboardComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

KeyboardComponent::KeyboardComponent(NeoOrganAudioProcessor& processorToUse)
    : processor(processorToUse)
{
    startTimerHz(25); // 25 fps UI note state refresh
}

KeyboardComponent::~KeyboardComponent()
{
    stopTimer();
}

void KeyboardComponent::timerCallback()
{
    const auto value = [this](const juce::String& id) { return juce::roundToInt(processor.getAPVTS().getRawParameterValue(id)->load()); };
    std::array<int, NUM_KEYS + 3> now {};
    for (int i = 0; i < NUM_KEYS; ++i) now[static_cast<size_t>(i)] = processor.getSynth().isNoteActive(START_NOTE + i);
    now[NUM_KEYS] = value(NeoOrganParams::manualMode);
    now[NUM_KEYS + 1] = value(NeoOrganParams::splitPoint);
    now[NUM_KEYS + 2] = value(NeoOrganParams::pedalSplit);
    if (std::exchange(drawn, now) != now) repaint();
}

void KeyboardComponent::resized()
{
}

static bool isWhiteKey(int note)
{
    int n = note % 12;
    return (n == 0 || n == 2 || n == 4 || n == 5 || n == 7 || n == 9 || n == 11);
}

int KeyboardComponent::getNoteAtPosition(juce::Point<float> pos) const
{
    auto bounds = getLocalBounds().toFloat();
    if (!bounds.contains(pos)) return -1;

    // Count white keys in 61 keys
    int totalWhiteKeys = 0;
    for (int i = 0; i < NUM_KEYS; ++i)
    {
        if (isWhiteKey(START_NOTE + i))
            totalWhiteKeys++;
    }

    float whiteKeyW = bounds.getWidth() / static_cast<float>(totalWhiteKeys);
    float blackKeyW = whiteKeyW * 0.65f;
    float blackKeyH = bounds.getHeight() * 0.62f;

    // 1. Check black keys first (they sit on top)
    if (pos.y <= blackKeyH)
    {
        int whiteIdx = 0;
        for (int i = 0; i < NUM_KEYS; ++i)
        {
            int note = START_NOTE + i;
            if (!isWhiteKey(note))
            {
                float bx = whiteIdx * whiteKeyW - blackKeyW * 0.5f;
                juce::Rectangle<float> blackRect(bx, 0.0f, blackKeyW, blackKeyH);
                if (blackRect.contains(pos))
                    return note;
            }
            else
            {
                whiteIdx++;
            }
        }
    }

    // 2. Check white keys
    int whiteIdx = static_cast<int>(pos.x / whiteKeyW);
    whiteIdx = std::clamp(whiteIdx, 0, totalWhiteKeys - 1);

    int count = 0;
    for (int i = 0; i < NUM_KEYS; ++i)
    {
        int note = START_NOTE + i;
        if (isWhiteKey(note))
        {
            if (count == whiteIdx)
                return note;
            count++;
        }
    }

    return -1;
}

void KeyboardComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    int totalWhiteKeys = 0;
    for (int i = 0; i < NUM_KEYS; ++i)
    {
        if (isWhiteKey(START_NOTE + i))
            totalWhiteKeys++;
    }

    float whiteKeyW = bounds.getWidth() / static_cast<float>(totalWhiteKeys);
    float blackKeyW = whiteKeyW * 0.65f;
    float blackKeyH = bounds.getHeight() * 0.62f;

    // 1. Draw White Keys
    int whiteIdx = 0;
    for (int i = 0; i < NUM_KEYS; ++i)
    {
        int note = START_NOTE + i;
        if (isWhiteKey(note))
        {
            float wx = whiteIdx * whiteKeyW;
            juce::Rectangle<float> wr(wx, 0.0f, whiteKeyW, bounds.getHeight());

            bool active = processor.getSynth().isNoteActive(note) || (mouseHeldNote == note);

            g.setColour(active ? NeoOrganLookAndFeel::getAccentGold() : juce::Colour(0xffe9e7e2));
            g.fillRect(wr);

            g.setColour(juce::Colour(0xff9a9891));
            g.drawRect(wr, 1.0f);

            if (note % 12 == 0)
            {
                g.setColour(juce::Colour(0xff6d6b66));
                g.setFont(juce::FontOptions(10.0f));
                g.drawText(juce::MidiMessage::getMidiNoteName(note, true, true, 3), wr.withTrimmedTop(wr.getHeight() - 15.0f), juce::Justification::centred, false);
            }

            whiteIdx++;
        }
    }

    // 2. Draw Black Keys
    whiteIdx = 0;
    for (int i = 0; i < NUM_KEYS; ++i)
    {
        int note = START_NOTE + i;
        if (!isWhiteKey(note))
        {
            float bx = whiteIdx * whiteKeyW - blackKeyW * 0.5f;
            juce::Rectangle<float> br(bx, 0.0f, blackKeyW, blackKeyH);

            bool active = processor.getSynth().isNoteActive(note) || (mouseHeldNote == note);

            g.setColour(active ? NeoOrganLookAndFeel::getAccentGold().darker(0.2f) : juce::Colour(0xff1b1c1e));
            g.fillRect(br);

            g.setColour(juce::Colour(0xff0e0f11));
            g.drawRect(br, 1.0f);
        }
        else
        {
            whiteIdx++;
        }
    }

    // A split keyboard: a coloured edge shows which manual each key plays
    if (drawn[NUM_KEYS] == NeoOrganParams::SplitKeyboard)
    {
        whiteIdx = 0;
        for (int note = START_NOTE; note < START_NOTE + NUM_KEYS; ++note)
        {
            if (!isWhiteKey(note)) continue;
            g.setColour(note < drawn[NUM_KEYS + 2] ? NeoOrganLookAndFeel::getDrawbarBrown()
                        : note < drawn[NUM_KEYS + 1] ? NeoOrganLookAndFeel::getTabStringsGreen() : NeoOrganLookAndFeel::getAccentGold());
            g.fillRect(static_cast<float>(whiteIdx++) * whiteKeyW, 0.0f, whiteKeyW, 4.0f);
        }
    }
}

void KeyboardComponent::mouseDown(const juce::MouseEvent& e)
{
    int note = getNoteAtPosition(e.position);
    if (note >= 0)
    {
        mouseHeldNote = note;
        processor.playKey(note, 0.85f);
        repaint();
    }
}

void KeyboardComponent::mouseDrag(const juce::MouseEvent& e)
{
    int note = getNoteAtPosition(e.position);
    if (note != mouseHeldNote)
    {
        if (mouseHeldNote >= 0)
        {
            processor.playKey(mouseHeldNote, 0.0f);
        }
        mouseHeldNote = note;
        if (mouseHeldNote >= 0)
        {
            processor.playKey(mouseHeldNote, 0.85f);
        }
        repaint();
    }
}

void KeyboardComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    if (mouseHeldNote >= 0)
    {
        processor.playKey(mouseHeldNote, 0.0f);
        mouseHeldNote = -1;
        repaint();
    }
}
