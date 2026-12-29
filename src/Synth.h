// A small built-in sound so chords are audible straight away. Set Sound to "Off (MIDI only)" to use your own synth.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

enum Sound { soundOff, soundKeys, soundPad, soundPluck };

struct BasicSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

struct BasicVoice : juce::SynthesiserVoice
{
    int* type = nullptr;
    explicit BasicVoice (int* t) : type (t) {}
    bool canPlaySound (juce::SynthesiserSound*) override { return true; }

    void startNote (int note, float vel, juce::SynthesiserSound*, int) override
    {
        kind = *type;
        env.setSampleRate (getSampleRate());
        env.setParameters (kind == soundPad   ? juce::ADSR::Parameters { 0.25f, 0.5f, 0.8f, 0.9f }
                         : kind == soundPluck ? juce::ADSR::Parameters { 0.002f, 0.5f, 0.0f, 0.25f }
                                              : juce::ADSR::Parameters { 0.003f, 2.2f, 0.12f, 0.3f });
        const double f = juce::MidiMessage::getMidiNoteInHertz (note);
        inc = f / getSampleRate();
        level = 0.018f + 0.075f * vel * vel;
        brightness = 0.35f + 0.65f * vel;
        age = 0; lp1 = lp2 = 0;
        p1 = p2 = p3 = 0; if (kind == soundPad) { p1 = 0.13; p2 = 0.57; }
        env.reset(); env.noteOn();
    }
    void stopNote (float, bool tail) override
    {
        if (tail) env.noteOff(); else { env.reset(); clearCurrentNote(); }
    }
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    static double saw (double p, double dt)
    {
        double v = 2 * p - 1;                               // band-limited with PolyBLEP
        if (p < dt)          { const double t = p / dt;       v -= t + t - t * t - 1; }
        else if (p > 1 - dt) { const double t = (p - 1) / dt; v -= t * t + t + t + 1; }
        return v;
    }
    static void step (double& p, double d) { p += d; if (p >= 1) p -= 1; }

    void renderNextBlock (juce::AudioBuffer<float>& b, int start, int num) override
    {
        if (! isVoiceActive()) return;
        const double tau = juce::MathConstants<double>::twoPi, sr = getSampleRate();
        for (int i = start; i < start + num; ++i)
        {
            const double t = age++ / sr;
            double s;
            if (kind == soundKeys)
            {
                const double body = std::sin (tau * p2) * brightness * 1.6 * std::exp (-t * 3.0);
                const double tine = std::sin (tau * p3) * brightness * 0.35 * std::exp (-t * 14.0);
                s = std::sin (tau * p1 + body + tine) * 1.5;
                step (p1, inc); step (p2, inc); step (p3, std::fmod (inc * 7.0, 1.0));
            }
            else
            {
                const double d = kind == soundPad ? 1.006 : 1.002;
                s = saw (p1, inc) + saw (p2, inc * d);
                step (p1, inc); step (p2, inc * d);
                const double cutoff = kind == soundPad ? 700.0 + 900.0 * brightness
                                                       : 500.0 + 5500.0 * brightness * std::exp (-t * 9.0);
                const double a = 1.0 - std::exp (-tau * juce::jmin (cutoff, sr * 0.4) / sr);
                lp1 += a * (s - lp1); lp2 += a * (lp1 - lp2);
                s = lp2;
            }
            const float v = (float) s * level * env.getNextSample();
            for (int c = 0; c < b.getNumChannels(); ++c) b.addSample (c, i, v);
            if (! env.isActive()) { clearCurrentNote(); break; }
        }
    }

    juce::ADSR env;
    int kind = soundKeys; juce::int64 age = 0;
    double inc = 0, p1 = 0, p2 = 0, p3 = 0, lp1 = 0, lp2 = 0;
    float level = 0, brightness = 0;
};
