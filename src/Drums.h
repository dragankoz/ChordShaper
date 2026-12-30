// The practice beat on the Rhythmpad screen: a kick, a clap and a hat, only heard here and never sent as MIDI.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "RhythmPresets.h"

class Drums
{
public:
    void prepare (double sr) { rate = sr; age.fill (gone); hits = 0; }

    // One of the eight half beats of a bar, t samples into this block.
    void beat (int half, theory::Beat style, int t)
    {
        if (style != theory::fourBeat ? half == 0 || half == 5 : half % 2 == 0) add (kick, t);
        if (style == theory::halfBeat ? half == 4 : half == 2 || half == 6)     add (clap, t);
        if (style != theory::fourBeat || half % 2 == 1)                         add (hat, t);
    }

    void render (juce::AudioBuffer<float>& b)
    {
        if (hits == 0 && age[kick] == gone && age[clap] == gone && age[hat] == gone) return;
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            for (int h = 0; h < hits; ++h) if (queue[(size_t) h].t == i) { age[queue[(size_t) h].drum] = 0; if (queue[(size_t) h].drum == kick) phase = 0; }
            const float noise = random.nextFloat() * 2 - 1;
            float s = 0;
            if (const double t = seconds (kick); t < 0.3)
            {
                phase += (45.0 + 110.0 * std::exp (-t * 38.0)) / rate;
                s += 0.42f * (float) (std::sin (juce::MathConstants<double>::twoPi * phase) * std::exp (-t * 13.0) * juce::jmin (1.0, t * 1500.0));
            }
            low += 0.35f * (noise - low); lower += 0.10f * (noise - lower);      // rough filters: the clap keeps the middle, the hat the top
            if (const double t = seconds (clap); t < 0.2) s += 0.34f * (low - lower) * (float) std::exp (-t * 24.0);
            if (const double t = seconds (hat); t < 0.08) s += 0.07f * (noise - low) * (float) std::exp (-t * 70.0);
            for (int c = 0; c < b.getNumChannels(); ++c) b.addSample (c, i, s);
            for (auto& a : age) if (a != gone && ++a > (int) (rate * 0.4)) a = gone;
        }
        hits = 0;
    }

private:
    enum Drum { kick, clap, hat, numDrums };
    static constexpr int gone = std::numeric_limits<int>::max();
    void add (Drum d, int t) { if (hits < (int) queue.size()) queue[(size_t) hits++] = { d, t }; }
    double seconds (Drum d) const { return age[d] == gone ? 1.0e6 : age[d] / rate; }

    struct Hit { Drum drum; int t; };
    std::array<Hit, 32> queue {};
    std::array<int, numDrums> age { gone, gone, gone };
    int hits = 0;
    double rate = 44100, phase = 0;
    float low = 0, lower = 0;
    juce::Random random;
};
