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
    repaint();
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

            g.setColour(active ? NeoOrganLookAndFeel::getAccentGold().withAlpha(0.6f) : juce::Colour(0xfff8fafc));
            g.fillRect(wr);

            g.setColour(juce::Colour(0xffcbd5e1));
            g.drawRect(wr, 1.0f);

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

            g.setColour(active ? NeoOrganLookAndFeel::getAccentCyan() : juce::Colour(0xff181a1f));
            g.fillRect(br);

            g.setColour(juce::Colour(0xff334155));
            g.drawRect(br, 1.0f);
        }
        else
        {
            whiteIdx++;
        }
    }
}

void KeyboardComponent::mouseDown(const juce::MouseEvent& e)
{
    int note = getNoteAtPosition(e.position);
    if (note >= 0)
    {
        mouseHeldNote = note;
        processor.getSynth().handleMidiEvent(juce::MidiMessage::noteOn(1, note, 0.85f), processor.getAPVTS());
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
            processor.getSynth().handleMidiEvent(juce::MidiMessage::noteOff(1, mouseHeldNote, 0.0f), processor.getAPVTS());
        }
        mouseHeldNote = note;
        if (mouseHeldNote >= 0)
        {
            processor.getSynth().handleMidiEvent(juce::MidiMessage::noteOn(1, mouseHeldNote, 0.85f), processor.getAPVTS());
        }
        repaint();
    }
}

void KeyboardComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::ignoreUnused(e);
    if (mouseHeldNote >= 0)
    {
        processor.getSynth().handleMidiEvent(juce::MidiMessage::noteOff(1, mouseHeldNote, 0.0f), processor.getAPVTS());
        mouseHeldNote = -1;
        repaint();
    }
}
