#pragma once

#include <juce_core/juce_core.h>
#include <cmath>
#include "../../Common/AudioBufferUtils.h"
#include "AmpModel.h"

namespace NeoOrganDSP
{
    class TubeDrive
    {
    public:
        TubeDrive() = default;
        ~TubeDrive() = default;

        void prepare(double sampleRate, int maxBlockSize)
        {
            juce::ignoreUnused(maxBlockSize);
            toneLPF_L.setCutoff(6000.0f, static_cast<float>(sampleRate));
            toneLPF_R.setCutoff(6000.0f, static_cast<float>(sampleRate));
            dcBlockerL.reset();
            dcBlockerR.reset();
            amp.prepare(sampleRate);
            fadeStep = static_cast<float>(1.0 / (0.005 * sampleRate));
        }

        /** 0 is the organ's own preamp; the others are amplifiers, see getAmpNames() */
        void setModel(int newModel) noexcept { wanted = newModel; }

        void reset()
        {
            amp.reset();
            toneLPF_L.reset();
            toneLPF_R.reset();
            dcBlockerL.reset();
            dcBlockerR.reset();
        }

        void setParameters(float driveNorm, float toneNorm, float mixNorm, float sampleRate)
        {
            drive = std::clamp(driveNorm, 0.0f, 1.0f);
            mix = std::clamp(mixNorm, 0.0f, 1.0f);

            float cutoff = 1500.0f + toneNorm * 12000.0f;
            toneLPF_L.setCutoff(cutoff, sampleRate);
            toneLPF_R.setCutoff(cutoff, sampleRate);
        }

        void process(const float* inL, const float* inR, float* outL, float* outR, int numSamples)
        {
            if (mix <= 0.001f && inL == outL && inR == outR)
            {
                if (model != wanted) switchModel();
                fade = 1.0f;
                return;
            }

            const float driveGain = 1.0f + drive * 5.0f;
            const float compGain = 1.0f / std::sqrt(1.0f + drive * 5.0f);

            for (int i = 0; i < numSamples; ++i)
            {
                if (model != wanted)
                {
                    // Fades to the dry organ, changes, and fades back
                    fade -= fadeStep;
                    if (fade <= 0.0f) { fade = 0.0f; switchModel(); }
                }
                else if (fade < 1.0f)
                    fade = std::min(1.0f, fade + fadeStep);

                if (model > 0)
                {
                    float l = inL[i], r = inR[i];
                    amp.process(l, r, drive);
                    outL[i] = inL[i] + mix * fade * (toneLPF_L.process(l) - inL[i]);
                    outR[i] = inR[i] + mix * fade * (toneLPF_R.process(r) - inR[i]);
                    continue;
                }

                // Asymmetric tube distortion (12AX7 emulation)
                float satL = asymmetricTube(inL[i], driveGain, 0.12f) * compGain;
                float satR = asymmetricTube(inR[i], driveGain, 0.12f) * compGain;

                // Tone post-filtering
                satL = toneLPF_L.process(satL);
                satR = toneLPF_R.process(satR);

                // DC Block
                satL = dcBlockerL.process(satL);
                satR = dcBlockerR.process(satR);

                const float m = mix * fade;
                outL[i] = inL[i] * (1.0f - m) + satL * m;
                outR[i] = inR[i] * (1.0f - m) + satR * m;
            }
        }

    private:
        void switchModel() noexcept
        {
            model = wanted;
            if (model > 0) amp.setModel(model);
            toneLPF_L.reset();
            toneLPF_R.reset();
            dcBlockerL.reset();
            dcBlockerR.reset();
        }

        AmpModel amp;
        int model = 0, wanted = 0;
        float fade = 1.0f, fadeStep = 0.005f;
        float drive = 0.25f;
        float mix = 0.0f;
        OnePoleLPF toneLPF_L;
        OnePoleLPF toneLPF_R;
        DCBlocker dcBlockerL;
        DCBlocker dcBlockerR;
    };
}
