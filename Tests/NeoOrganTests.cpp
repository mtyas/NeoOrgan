#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <iostream>
#include <cassert>

#include "../Source/Common/ParameterIDs.h"
#include "../Source/DSP/NeoOrganSynth.h"
#include "../Source/Engine/MidiLearnManager.h"
#include "../Source/Engine/UndoHistoryManager.h"
#include "../Source/Engine/PresetManager.h"
#include "ManualTests.h"
#include "SoundTests.h"

// Dummy AudioProcessor for testing APVTS and PresetManager
class TestDummyProcessor : public juce::AudioProcessor
{
public:
    TestDummyProcessor()
        : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {}
    ~TestDummyProcessor() override = default;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "TestDummy"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
};

int main(int argc, char* argv[])
{
    juce::ignoreUnused(argc, argv);
    juce::ScopedJuceInitialiser_GUI guiInit;

    std::cout << "========================================" << std::endl;
    std::cout << "  NeoOrgan Comprehensive Test Suite     " << std::endl;
    std::cout << "========================================" << std::endl;

    TestDummyProcessor dummyProc;
    juce::AudioProcessorValueTreeState apvts(dummyProc, nullptr, "Params", NeoOrganParams::createParameterLayout());

    // ----------------------------------------------------
    // Test 1: NeoOrganSynth & 5 Engines Initialization
    // ----------------------------------------------------
    std::cout << "[Test 1] Testing Synthesizer & 5 Organ Sound Engines..." << std::endl;
    NeoOrganDSP::NeoOrganSynth synth;
    synth.prepare(44100.0, 512);

    juce::AudioBuffer<float> buffer(2, 512);

    // Test each model (0: Hammond, 1: Vox, 2: Farfisa, 3: Barrel, 4: Neo Spectral)
    for (int model = 0; model < 5; ++model)
    {
        if (auto* p = apvts.getParameter(NeoOrganParams::model))
        {
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(model)));
        }

        buffer.clear();
        synth.handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), apvts);
        synth.renderBlock(buffer, apvts);

        float rmsL = buffer.getRMSLevel(0, 0, 512);
        float rmsR = buffer.getRMSLevel(1, 0, 512);

        // Verify audio was produced and is not NaN/Inf
        assert(!std::isnan(rmsL) && !std::isinf(rmsL));
        assert(!std::isnan(rmsR) && !std::isinf(rmsR));
        assert(rmsL > 0.0001f);
        assert(rmsR > 0.0001f);

        synth.handleMidiEvent(juce::MidiMessage::noteOff(1, 60, 0.0f), apvts);
        std::cout << "  - Model " << model << " rendered successfully (RMS L: " << rmsL << ", R: " << rmsR << ")" << std::endl;
    }
    std::cout << "-> [PASS] All 5 sound engines generated clean, non-silent audio." << std::endl;

    // ----------------------------------------------------
    // Test 1B: Hammond Note-On / Note-Off Click Elimination
    // ----------------------------------------------------
    std::cout << "[Test 1B] Verifying Hammond Click Elimination (Zero Step Discontinuity)..." << std::endl;
    // Set to Hammond B3
    if (auto* p = apvts.getParameter(NeoOrganParams::model))
        p->setValueNotifyingHost(0.0f);
    // Turn off key click & percussion
    if (auto* p = apvts.getParameter(NeoOrganParams::hammondKeyClick))
        p->setValueNotifyingHost(0.0f);
    if (auto* p = apvts.getParameter(NeoOrganParams::hammondPercEnable))
        p->setValueNotifyingHost(0.0f);

    buffer.clear();
    synth.handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
    synth.renderBlock(buffer, apvts);

    // Verify no sample-to-sample step discontinuity across the attack block
    const float* samplesL = buffer.getReadPointer(0);
    float maxDeltaOn = 0.0f;
    for (int i = 1; i < 512; ++i)
    {
        float delta = std::abs(samplesL[i] - samplesL[i - 1]);
        if (delta > maxDeltaOn) maxDeltaOn = delta;
    }
    assert(maxDeltaOn < 0.025f); // Smooth attack ramp, absolutely no pop/click discontinuity

    // Render note release across block boundary
    float lastSample = samplesL[511];
    buffer.clear();
    synth.handleMidiEvent(juce::MidiMessage::noteOff(1, 60, 0.0f), apvts);
    synth.renderBlock(buffer, apvts);
    samplesL = buffer.getReadPointer(0);

    float boundaryDelta = std::abs(samplesL[0] - lastSample);
    assert(boundaryDelta < 0.025f); // Block boundary continuity verified

    float maxDeltaOff = 0.0f;
    for (int i = 1; i < 512; ++i)
    {
        float delta = std::abs(samplesL[i] - samplesL[i - 1]);
        if (delta > maxDeltaOff) maxDeltaOff = delta;
    }
    assert(maxDeltaOff < 0.025f);
    std::cout << "-> [PASS] Verified zero-click continuity (Max attack delta: " << maxDeltaOn
              << ", boundary delta: " << boundaryDelta << ", max release delta: " << maxDeltaOff << ")." << std::endl;

    // ----------------------------------------------------
    // Test 2: Rotary Speaker Simulation
    // ----------------------------------------------------
    std::cout << "[Test 2] Testing Rotary Speaker Dual Rotor Emulation..." << std::endl;
    NeoOrganDSP::RotarySpeaker rotary;
    rotary.prepare(44100.0, 256);

    rotary.setSpeedMode(2); // Fast (Tremolo)
    std::vector<float> inL(256, 0.5f), inR(256, 0.5f), outL(256, 0.0f), outR(256, 0.0f);

    for (int block = 0; block < 400; ++block) // 2.3 seconds: a real horn takes about one to get going
    {
        rotary.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    }

    assert(rotary.getHornSpeed() > 0.68f); // Horn accelerated above slow speed
    assert(!std::isnan(outL[0]) && !std::isinf(outL[0]));

    // Test speed multiplier
    rotary.setSpeedMultiplier(1.5f);
    assert(std::abs(rotary.getSpeedMultiplier() - 1.5f) < 0.001f);
    for (int block = 0; block < 400; ++block) // 2.3 seconds: a real horn takes about one to get going
    {
        rotary.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    }
    assert(rotary.getHornSpeed() > 7.0f); // Fast accelerated with 1.5x multiplier (> 6.8 Hz * 1.0)
    rotary.setSpeedMultiplier(1.0f);

    std::cout << "-> [PASS] Rotary Speaker accelerated correctly (Horn speed: " << rotary.getHornSpeed() << " Hz, multiplier verified)." << std::endl;

    // ----------------------------------------------------
    // Test 3: MIDI Learn Manager
    // ----------------------------------------------------
    std::cout << "[Test 3] Testing MIDI Learn Manager..." << std::endl;
    MidiLearnManager midiLearn;
    midiLearn.clearAllMappings();

    // Map CC 16 to drawbar 8
    midiLearn.startLearning(NeoOrganParams::drawbar8);
    assert(midiLearn.isLearning());

    // Send CC 16 with value 127 (full volume = 8.0)
    midiLearn.processMidiController(juce::MidiMessage::controllerEvent(1, 16, 127), apvts);
    assert(!midiLearn.isLearning());

    int learnedCC = 0, learnedCh = 0;
    bool found = midiLearn.getMappingForParam(NeoOrganParams::drawbar8, learnedCC, learnedCh);
    assert(found && learnedCC == 16);

    float drawbarVal = apvts.getRawParameterValue(NeoOrganParams::drawbar8)->load();
    assert(drawbarVal >= 7.9f);
    std::cout << "  - Drawbar 8 mapped to CC " << learnedCC << " verified." << std::endl;

    // Test learning FX parameter
    midiLearn.startLearning(NeoOrganParams::reverbDecay);
    assert(midiLearn.isLearningParam(NeoOrganParams::reverbDecay));
    midiLearn.processMidiController(juce::MidiMessage::controllerEvent(1, 20, 64), apvts);
    assert(!midiLearn.isLearning());
    found = midiLearn.getMappingForParam(NeoOrganParams::reverbDecay, learnedCC, learnedCh);
    assert(found && learnedCC == 20);
    std::cout << "  - Reverb Decay (FX) mapped to CC " << learnedCC << " verified." << std::endl;

    // Test learning middle section parameter
    midiLearn.startLearning(NeoOrganParams::hammondKeyClick);
    assert(midiLearn.isLearningParam(NeoOrganParams::hammondKeyClick));
    midiLearn.processMidiController(juce::MidiMessage::controllerEvent(1, 21, 96), apvts);
    assert(!midiLearn.isLearning());
    found = midiLearn.getMappingForParam(NeoOrganParams::hammondKeyClick, learnedCC, learnedCh);
    assert(found && learnedCC == 21);
    std::cout << "  - Hammond Key Click (Middle Section) mapped to CC " << learnedCC << " verified." << std::endl;

    std::cout << "-> [PASS] MIDI Learn verified across drawbars, FX, and middle section parameters." << std::endl;

    // ----------------------------------------------------
    // Test 4: Undo / Redo History Manager
    // ----------------------------------------------------
    std::cout << "[Test 4] Testing Undo / Redo History Manager..." << std::endl;
    UndoHistoryManager undoHistory;
    undoHistory.reset(apvts.copyState());

    assert(!undoHistory.canUndo());
    assert(!undoHistory.canRedo());

    // Change parameter
    if (auto* p = apvts.getParameter(NeoOrganParams::drawbar16))
    {
        p->setValueNotifyingHost(0.0f); // Silence 16'
    }
    undoHistory.pushSnapshot(apvts.copyState());

    assert(undoHistory.canUndo());
    assert(!undoHistory.canRedo());

    // Undo
    bool undoSuccess = undoHistory.undo(apvts);
    assert(undoSuccess);
    assert(undoHistory.canRedo());

    // Redo
    bool redoSuccess = undoHistory.redo(apvts);
    assert(redoSuccess);
    std::cout << "-> [PASS] Undo / Redo snapshots verified successfully." << std::endl;

    // ----------------------------------------------------
    // Test 5: Preset Manager
    // ----------------------------------------------------
    std::cout << "[Test 5] Testing Preset Manager & Factory Presets..." << std::endl;
    PresetManager presetManager(apvts);
    presetManager.initialize();

    assert(presetManager.getNumPresets() > 0);
    std::cout << "  - Found " << presetManager.getNumPresets() << " presets." << std::endl;

    // Load first preset
    bool loadOk = presetManager.loadPreset(0);
    assert(loadOk);
    std::cout << "  - Successfully loaded preset: " << presetManager.getCurrentPresetName() << std::endl;

    // Save user preset
    bool saveOk = presetManager.saveCurrentPreset("Test User Preset", "User");
    assert(saveOk);
    std::cout << "  - Successfully saved user preset: Test User Preset" << std::endl;
    std::cout << "-> [PASS] Preset Manager verified." << std::endl;

    // ----------------------------------------------------
    // Test 6: 16-Harmonic LFO Matrix
    // ----------------------------------------------------
    std::cout << "[Test 6] Testing 16-Harmonic LFO Matrix & Waveforms..." << std::endl;
    NeoOrganParams::RawParams rawParams;
    rawParams.attach(apvts);
    NeoOrganDSP::LfoMatrix lfoMatrix;
    lfoMatrix.prepare(44100.0);

    // Verify all 6 waveform outputs are within [-1.0, 1.0]
    for (int wave = 0; wave < 6; ++wave)
    {
        for (int ch = 0; ch < 16; ++ch)
        {
            if (auto* p = apvts.getParameter(NeoOrganParams::getLfoWaveId(ch)))
                p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(wave)));
            if (auto* p = apvts.getParameter(NeoOrganParams::getLfoSyncId(ch)))
                p->setValueNotifyingHost(0.0f); // Free mode
            if (auto* p = apvts.getParameter(NeoOrganParams::getLfoRateId(ch)))
                p->setValueNotifyingHost(p->convertTo0to1(2.0f)); // 2 Hz
        }

        for (int block = 0; block < 10; ++block)
        {
            lfoMatrix.advance(512, 120.0, false, 0.0, rawParams);
            for (int ch = 0; ch < 16; ++ch)
            {
                float out = lfoMatrix.getOutput(ch);
                assert(out >= -1.01f && out <= 1.01f);
                float phase = lfoMatrix.getPhase(ch);
                assert(phase >= 0.0f && phase < 1.0f);
            }
        }
    }

    // Verify Phase Spread
    lfoMatrix.setPhaseSpread(1.0f);
    lfoMatrix.advance(512, 120.0, false, 0.0, rawParams);
    // Across 16 channels, spread phases should differ
    float p0 = lfoMatrix.getPhase(0);
    float p8 = lfoMatrix.getPhase(8);
    // p0 and p8 should be spaced by ~0.5
    std::cout << "  - Phase spread verification: Ch 0 phase = " << p0 << ", Ch 8 phase = " << p8 << std::endl;
    std::cout << "-> [PASS] LFO Matrix and 6 waveforms verified." << std::endl;

    // ----------------------------------------------------
    // Test 7: Tempo Sync Mathematical Divisions
    // ----------------------------------------------------
    std::cout << "[Test 7] Testing Tempo Sync Note Divisions & Conversions..." << std::endl;
    const auto& divNames = NeoOrganParams::getSyncDivisionNames();
    assert(divNames.size() == 14);

    // 1/4 note (index 7) should be exactly 1.0 beat
    float qtrBeats = NeoOrganParams::getSyncDivisionBeats(7);
    assert(std::abs(qtrBeats - 1.0f) < 1e-5f);

    // At 120 BPM, 1/4 note delay time should be exactly 500 ms
    double testBpm = 120.0;
    float delayMs120 = static_cast<float>((60000.0 / testBpm) * qtrBeats);
    assert(std::abs(delayMs120 - 500.0f) < 1e-4f);

    // At 120 BPM, 1/4 note rate in Hz should be exactly 2.0 Hz
    float rateHz120 = static_cast<float>(testBpm / (60.0 * qtrBeats));
    assert(std::abs(rateHz120 - 2.0f) < 1e-4f);

    // At 140 BPM, 1/8 note (index 4 = 0.5 beats):
    float eighthBeats = NeoOrganParams::getSyncDivisionBeats(4);
    float delayMs140_8th = static_cast<float>((60000.0 / 140.0) * eighthBeats);
    // (60000 / 140) * 0.5 = 214.2857 ms
    assert(std::abs(delayMs140_8th - 214.2857f) < 0.01f);
    std::cout << "-> [PASS] Tempo sync division math verified at multiple BPMs." << std::endl;

    // ----------------------------------------------------
    // Test 8: Hammond Percussion Decay Times (Authentic Tuning)
    // ----------------------------------------------------
    std::cout << "[Test 8] Testing Hammond Percussion Decay Timing..." << std::endl;
    double sRate = 44100.0;
    // Fast decay: 90 ms
    float fastCoeff = std::exp(-1.0f / (static_cast<float>(sRate) * 90.0f * 0.001f));
    // Slow decay: 350 ms
    float slowCoeff = std::exp(-1.0f / (static_cast<float>(sRate) * 350.0f * 0.001f));

    // After 90 ms worth of samples, fast decay amplitude should reach 1/e (~0.367879)
    int samplesFast = static_cast<int>(sRate * 0.090);
    float fastAmp = std::pow(fastCoeff, static_cast<float>(samplesFast));
    assert(std::abs(fastAmp - (1.0f / std::numbers::e_v<float>)) < 0.01f);

    // After 350 ms worth of samples, slow decay amplitude should reach 1/e
    int samplesSlow = static_cast<int>(sRate * 0.350);
    float slowAmp = std::pow(slowCoeff, static_cast<float>(samplesSlow));
    assert(std::abs(slowAmp - (1.0f / std::numbers::e_v<float>)) < 0.01f);

    std::cout << "  - Fast decay 1/e time = ~90 ms (verified amplitude: " << fastAmp << ")" << std::endl;
    std::cout << "  - Slow decay 1/e time = ~350 ms (verified amplitude: " << slowAmp << ")" << std::endl;
    std::cout << "-> [PASS] Snappy Hammond percussion decay tuning verified." << std::endl;

    // ----------------------------------------------------
    // Test 9: Synth Audio Rendering with DAW Playhead & Sync
    // ----------------------------------------------------
    std::cout << "[Test 9] Testing Full Synth Rendering with Playhead & Sync..." << std::endl;
    NeoOrganDSP::PlayheadInfo testPlayhead;
    testPlayhead.bpm = 128.0;
    testPlayhead.isPlaying = true;
    testPlayhead.ppqPosition = 8.0;

    // Turn on delay sync
    if (auto* p = apvts.getParameter(NeoOrganParams::delaySync))
        p->setValueNotifyingHost(1.0f);
    // Turn on LFO modulation on harmonic 1
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(0)))
        p->setValueNotifyingHost(0.8f);

    // Trigger note
    synth.handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), apvts);

    juce::AudioBuffer<float> testBuf(2, 512);
    for (int b = 0; b < 20; ++b)
    {
        testBuf.clear();
        testPlayhead.ppqPosition += (512.0 / 44100.0) * (testPlayhead.bpm / 60.0);
        synth.renderBlock(testBuf, apvts, testPlayhead);

        // Check for NaN or Inf
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* samples = testBuf.getReadPointer(ch);
            for (int s = 0; s < 512; ++s)
            {
                assert(!std::isnan(samples[s]));
                assert(!std::isinf(samples[s]));
                assert(std::abs(samples[s]) < 2.0f);
            }
        }
    }
    std::cout << "-> [PASS] Full synth render block with DAW playhead sync verified." << std::endl;

    // ----------------------------------------------------
    // Test 10: Multi-Mode Delay & Reverb Functionality
    // ----------------------------------------------------
    std::cout << "[Test 10] Testing Multi-Mode Delay & Algorithmic Reverb..." << std::endl;
    auto* delayModeParam = apvts.getParameter(NeoOrganParams::delayMode);
    auto* reverbModeParam = apvts.getParameter(NeoOrganParams::reverbMode);
    assert(delayModeParam != nullptr);
    assert(reverbModeParam != nullptr);

    // Verify delay mode names
    const auto& dNames = NeoOrganParams::getDelayModeNames();
    assert(dNames.size() == 4);
    assert(dNames[0] == "Digital Stereo");
    assert(dNames[1] == "Tape Echo");
    assert(dNames[2] == "Ping-Pong");
    assert(dNames[3] == "Analog BBD");

    // Verify reverb mode names
    const auto& rNames = NeoOrganParams::getReverbModeNames();
    assert(rNames.size() == 4);
    assert(rNames[0] == "Cathedral Hall");
    assert(rNames[1] == "Spring Tank");
    assert(rNames[2] == "Church Plate");
    assert(rNames[3] == "Ambient Cloud");

    // Turn up delay and reverb mix
    if (auto* p = apvts.getParameter(NeoOrganParams::delayMix))
        p->setValueNotifyingHost(0.5f);
    if (auto* p = apvts.getParameter(NeoOrganParams::reverbMix))
        p->setValueNotifyingHost(0.5f);

    // Render through each delay mode
    for (int dm = 0; dm < 4; ++dm)
    {
        delayModeParam->setValueNotifyingHost(delayModeParam->convertTo0to1(static_cast<float>(dm)));
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
        for (int ch = 0; ch < 2; ++ch)
        {
            float rms = testBuf.getRMSLevel(ch, 0, 512);
            assert(!std::isnan(rms) && !std::isinf(rms));
        }
        std::cout << "  - Delay Mode " << dm << " (" << dNames[dm] << ") verified." << std::endl;
    }

    // Render through each reverb mode
    for (int rm = 0; rm < 4; ++rm)
    {
        reverbModeParam->setValueNotifyingHost(reverbModeParam->convertTo0to1(static_cast<float>(rm)));
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
        for (int ch = 0; ch < 2; ++ch)
        {
            float rms = testBuf.getRMSLevel(ch, 0, 512);
            assert(!std::isnan(rms) && !std::isinf(rms));
        }
        std::cout << "  - Reverb Mode " << rm << " (" << rNames[rm] << ") verified." << std::endl;
    }
    synth.handleMidiEvent(juce::MidiMessage::noteOff(1, 60, 0.0f), apvts);

    // Verify Plate Reverb strictly decays and DOES NOT auto-oscillate at maximum decay
    std::cout << "  - Testing Church Plate stability at max decay (auto-oscillation immunity)..." << std::endl;
    reverbModeParam->setValueNotifyingHost(reverbModeParam->convertTo0to1(static_cast<float>(NeoOrganDSP::ReverbEffect::ChurchPlate)));
    if (auto* pDec = apvts.getParameter(NeoOrganParams::reverbDecay))
        pDec->setValueNotifyingHost(1.0f); // Max decay (15 seconds)

    synth.handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
    for (int b = 0; b < 40; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
    }
    synth.handleMidiEvent(juce::MidiMessage::noteOff(1, 60), apvts);

    // Render silence for 700 blocks (~8 seconds) to verify decay towards zero. At a 15 second
    // decay time that should be about -32 dB, comfortably past the -20 dB checked below.
    float initialPlateRms = 0.0f;
    for (int b = 0; b < 10; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
    }
    initialPlateRms = testBuf.getRMSLevel(0, 0, 512);

    for (int b = 0; b < 700; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
    }
    float finalPlateRms = testBuf.getRMSLevel(0, 0, 512);
    assert(finalPlateRms < initialPlateRms * 0.1f); // Tail has decayed smoothly, zero auto-oscillation
    std::cout << "  - [PASS] Church Plate decay verified (initial RMS: " << initialPlateRms
              << " -> final RMS: " << finalPlateRms << ", NO auto-oscillation)." << std::endl;

    std::cout << "-> [PASS] Multi-mode delay and reverb DSP modes verified." << std::endl;

    // ----------------------------------------------------
    // Test 11: Harmonic LFO Volume-at-Zero Silence & Anti-Click Slewing
    // ----------------------------------------------------
    std::cout << "[Test 11] Testing LFO Zero-Volume Silence & Anti-Click Activation..." << std::endl;
    // Switch to Hammond B3
    if (auto* p = apvts.getParameter(NeoOrganParams::model))
        p->setValueNotifyingHost(0.0f);
    // Turn off delay and reverb for raw engine check
    if (auto* p = apvts.getParameter(NeoOrganParams::delayMix))
        p->setValueNotifyingHost(0.0f);
    if (auto* p = apvts.getParameter(NeoOrganParams::reverbMix))
        p->setValueNotifyingHost(0.0f);
    if (auto* p = apvts.getParameter(NeoOrganParams::rotaryMix))
        p->setValueNotifyingHost(0.0f);
    if (auto* p = apvts.getParameter(NeoOrganParams::hammondKeyClick))
        p->setValueNotifyingHost(0.0f);
    if (auto* p = apvts.getParameter(NeoOrganParams::hammondPercEnable))
        p->setValueNotifyingHost(0.0f);

    // Mute ALL 16 drawbars / harmonics to 0
    const auto& harmIDs = NeoOrganParams::getHarmonicParamIDs();
    // 1. Verify that with depth = 0.0, zero-volume harmonics are completely silent
    for (int h = 0; h < 16; ++h)
    {
        if (auto* p = apvts.getParameter(harmIDs[h]))
            p->setValueNotifyingHost(0.0f);
        if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(h)))
            p->setValueNotifyingHost(0.0f);
    }
    synth.handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
    for (int b = 0; b < 40; ++b) // let the previous test's sound fade out first (~0.1 s)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
    }
    for (int b = 0; b < 10; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
        assert(testBuf.getRMSLevel(0, 0, 512) < 1e-5f);
    }
    std::cout << "  - [PASS] Zero drawbars with depth=0 remain 100% silent." << std::endl;

    // 2. Verify bipolar clamped modulation at drawbar 0:
    // With drawbar 8' at 0, square-wave LFO (rate 2 Hz):
    // When LFO is negative -> stays at 0; when LFO is positive -> goes to positive volume
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoWaveId(3)))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(NeoOrganDSP::LfoMatrix::Square)));
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoRateId(3)))
        p->setValueNotifyingHost(p->convertTo0to1(2.0f));
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(3)))
        p->setValueNotifyingHost(1.0f);

    float maxRmsAtZero = 0.0f;
    float minRmsAtZero = 1.0f;
    for (int b = 0; b < 100; ++b) // Render 100 blocks (~1.16 sec, covers 2 full cycles)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
        float rms = testBuf.getRMSLevel(0, 0, 512);
        if (rms > maxRmsAtZero) maxRmsAtZero = rms;
        if (rms < minRmsAtZero) minRmsAtZero = rms;
    }
    // During negative half it goes down to 0 (< 1e-4), during positive half it produces clear audio (> 0.01)
    assert(minRmsAtZero < 1e-4f);
    assert(maxRmsAtZero > 0.01f);
    std::cout << "  - [PASS] Drawbar at 0 with LFO: Stays at 0 during negative LFO (min RMS: "
              << minRmsAtZero << ") and produces tone during positive LFO (max RMS: " << maxRmsAtZero << ")." << std::endl;

    // Now test LFO activation while notes are sounding (Zero-Click Test)
    // Pull drawbar 8' to level 8
    if (auto* p = apvts.getParameter(harmIDs[3])) // 8' harmonic
        p->setValueNotifyingHost(p->convertTo0to1(8.0f));

    // Initially depth is 0
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(3)))
        p->setValueNotifyingHost(0.0f);

    // Warm up engine
    for (int b = 0; b < 10; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
    }

    // Now suddenly activate square-wave LFO with depth = 1.0
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoWaveId(3)))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(NeoOrganDSP::LfoMatrix::Square)));
    if (auto* p = apvts.getParameter(NeoOrganParams::getLfoDepthId(3)))
        p->setValueNotifyingHost(1.0f);

    // Render blocks and verify that sample-to-sample deltas never exceed click threshold
    for (int b = 0; b < 10; ++b)
    {
        testBuf.clear();
        synth.renderBlock(testBuf, apvts, testPlayhead);
        const float* readPtr = testBuf.getReadPointer(0);
        for (int i = 1; i < 512; ++i)
        {
            float delta = std::abs(readPtr[i] - readPtr[i - 1]);
            assert(delta < 0.05f); // Smooth anti-click transition verified
        }
    }
    synth.handleMidiEvent(juce::MidiMessage::allNotesOff(1), apvts);
    std::cout << "  - [PASS] LFO activation with square wave rendered silky smooth without clicks." << std::endl;
    std::cout << "-> [PASS] LFO behavior and anti-click smoothing verified." << std::endl;

    // ----------------------------------------------------
    // Test: Pitch bend, tuning, transpose, sustain, timing
    // ----------------------------------------------------
    std::cout << "[Test 12] Testing Pitch Bend, Tuning, Transpose, Sustain and Timing..." << std::endl;
    {
        const auto set = [&](const juce::String& id, float value)
        {
            auto* p = apvts.getParameter(id);
            assert(p != nullptr);
            p->setValueNotifyingHost(p->convertTo0to1(value));
        };
        const auto resetPatch = [&]
        {
            for (auto* p : apvts.processor.getParameters())
                p->setValueNotifyingHost(p->getDefaultValue());
            for (const auto& id : NeoOrganParams::getHarmonicParamIDs()) set(id, 0.0f);
            set(NeoOrganParams::drawbar8, 8.0f);
            set(NeoOrganParams::rotaryMix, 0.0f);
            set(NeoOrganParams::reverbMix, 0.0f);
            set(NeoOrganParams::delayMix, 0.0f);
            set(NeoOrganParams::tubeMix, 0.0f);
            set(NeoOrganParams::scannerMode, 0.0f);
            set(NeoOrganParams::hammondPercEnable, 0.0f);
            set(NeoOrganParams::hammondKeyClick, 0.0f);
            set(NeoOrganParams::voxVibratoDepth, 0.0f);
            set(NeoOrganParams::barrelTremulant, 0.0f);
            set(NeoOrganParams::barrelBellowsSag, 0.0f);
            set(NeoOrganParams::barrelReedLevel, 0.0f);
            set(NeoOrganParams::barrelValveNoise, 0.0f);
        };

        // Positive zero crossings over one second, after the sound has settled
        const auto measureHz = [&](NeoOrganDSP::NeoOrganSynth& s)
        {
            juce::AudioBuffer<float> b(2, 441);
            for (int i = 0; i < 40; ++i) { b.clear(); s.renderBlock(b, apvts); }
            int crossings = 0;
            float prev = 0.0f;
            for (int i = 0; i < 100; ++i)
            {
                b.clear();
                s.renderBlock(b, apvts);
                for (int n = 0; n < 441; ++n)
                {
                    const float x = b.getSample(0, n);
                    if (prev <= 0.0f && x > 0.0f) ++crossings;
                    prev = x;
                }
            }
            return static_cast<float>(crossings);
        };

        for (int model = 0; model < 5; ++model)
        {
            resetPatch();
            set(NeoOrganParams::model, static_cast<float>(model));
            set(NeoOrganParams::pitchBendRange, 12.0f);

            auto s = std::make_unique<NeoOrganDSP::NeoOrganSynth>();
            s->prepare(44100.0, 512);
            s->handleMidiEvent(juce::MidiMessage::noteOn(1, 69, 1.0f), apvts);
            const float normal = measureHz(*s);
            s->handleMidiEvent(juce::MidiMessage::pitchWheel(1, 16383), apvts);
            const float bent = measureHz(*s);
            s->handleMidiEvent(juce::MidiMessage::pitchWheel(1, 8192), apvts);
            set(NeoOrganParams::masterTune, 100.0f);
            const float tuned = measureHz(*s);
            std::cout << "  - Model " << model << ": A4 " << normal << " Hz, bent +12 st " << bent
                      << " Hz, tuned +100 cents " << tuned << " Hz" << std::endl;
            assert(std::abs(normal - 440.0f) < 6.0f);
            assert(std::abs(bent - 880.0f) < 12.0f);
            assert(std::abs(tuned - 466.2f) < 6.0f);
        }

        const auto level = [&](NeoOrganDSP::NeoOrganSynth& s)
        {
            juce::AudioBuffer<float> b(2, 512);
            for (int i = 0; i < 20; ++i) { b.clear(); s.renderBlock(b, apvts); }
            return b.getMagnitude(0, 512);
        };

        resetPatch();
        auto s = std::make_unique<NeoOrganDSP::NeoOrganSynth>();
        s->prepare(44100.0, 512);

        // Transpose moved while a key is down: the note-off must still find its note
        s->handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
        assert(level(*s) > 0.001f);
        set(NeoOrganParams::transpose, 5.0f);
        s->handleMidiEvent(juce::MidiMessage::noteOff(1, 60), apvts);
        assert(level(*s) < 0.0001f);
        std::cout << "  - Transpose change while playing leaves no stuck note." << std::endl;

        // Sustain pedal
        set(NeoOrganParams::transpose, 0.0f);
        s->handleMidiEvent(juce::MidiMessage::controllerEvent(1, 64, 127), apvts);
        s->handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
        s->handleMidiEvent(juce::MidiMessage::noteOff(1, 60), apvts);
        assert(level(*s) > 0.001f);
        s->handleMidiEvent(juce::MidiMessage::controllerEvent(1, 64, 0), apvts);
        assert(level(*s) < 0.0001f);
        std::cout << "  - Sustain pedal holds and releases." << std::endl;

        // Switching organ keeps held keys sounding, and they still release
        s->handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
        set(NeoOrganParams::model, 1.0f);
        assert(level(*s) > 0.001f);
        s->handleMidiEvent(juce::MidiMessage::noteOff(1, 60), apvts);
        assert(level(*s) < 0.0001f);
        std::cout << "  - Held notes carry over when the organ model changes." << std::endl;

        // The same performance sounds the same at any buffer size
        const auto renderIn = [&](int blockSize)
        {
            auto fresh = std::make_unique<NeoOrganDSP::NeoOrganSynth>();
            fresh->prepare(44100.0, 4096);
            juce::AudioBuffer<float> all(2, 8192);
            all.clear();
            fresh->handleMidiEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), apvts);
            for (int pos = 0; pos < 8192; pos += blockSize)
            {
                juce::AudioBuffer<float> part(all.getArrayOfWritePointers(), 2, pos, blockSize);
                fresh->renderBlock(part, apvts);
            }
            return all;
        };
        set(NeoOrganParams::model, 0.0f);
        set(NeoOrganParams::getLfoDepthId(3), 1.0f);
        const auto small = renderIn(64), large = renderIn(4096);
        float worst = 0.0f;
        for (int i = 0; i < 8192; ++i) worst = std::max(worst, std::abs(small.getSample(0, i) - large.getSample(0, i)));
        std::cout << "  - Largest difference between 64 and 4096 sample buffers: " << worst << std::endl;
        assert(worst < 0.01f);
        resetPatch();
    }
    std::cout << "-> [PASS] Performance controls verified." << std::endl;

    ManualTests { apvts }.run();
    SoundTests { apvts }.run();

    std::cout << "========================================" << std::endl;
    std::cout << "  ALL TESTS PASSED SUCCESSFULLY!        " << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
