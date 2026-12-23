#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include "../../Common/AudioBufferUtils.h"
#include "../../Common/RawParams.h"

namespace NeoOrganDSP
{
    class OrganEngine
    {
    public:
        virtual ~OrganEngine() = default;

        virtual void prepare(double sampleRate, int maxBlockSize) = 0;
        virtual void reset() = 0;

        virtual void noteOn(int midiNote, float velocity) = 0;
        virtual void noteOff(int midiNote) = 0;
        virtual void allNotesOff() = 0;

        virtual void renderNextBlock(float* outputL, float* outputR, int numSamples,
                                     const NeoOrganParams::RawParams& params) = 0;

        virtual void setHarmonicGainsOverride(const float* gains) { juce::ignoreUnused(gains); }
        virtual void setHostBpm(double bpm) { juce::ignoreUnused(bpm); }

        /** Overall pitch multiplier: master tuning and pitch bend */
        void setTuningRatio(float ratio) noexcept { tuningRatio = ratio; }

        virtual bool isNoteActive(int midiNote) const = 0;
        virtual int getActiveNoteCount() const = 0;

    protected:
        float tuningRatio = 1.0f;
    };
}
