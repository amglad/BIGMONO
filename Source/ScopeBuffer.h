/*
  ==============================================================================

    ScopeBuffer.h
    Created: 17 Dec 2026
    Author:  Mitch Glad

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

/* ============================================================================== */
// the last few thousand output samples (left and right), for drawing the signal in the UI.
// the audio thread pushes every block into a ring; the message thread copies out whatever has
// arrived since it last looked. no locks and no allocation: one writer, and a reader that
// only ever draws what it gets, so a sample being overwritten mid-read just looks like audio
class ScopeBuffer {
public:
    static constexpr int capacity = 8192;   // power of two, about 170ms at 48k
    
    // audio thread. a mono layout is pushed as the same signal on both sides
    void push (const juce::AudioBuffer<float>& buffer) noexcept {
        int numChannels = buffer.getNumChannels(), numSamples = buffer.getNumSamples();
        if (numChannels == 0 || numSamples == 0)
            return;
        
        auto* left = buffer.getReadPointer (0);
        auto* right = buffer.getReadPointer (numChannels > 1 ? 1 : 0);
        auto start = written.load (std::memory_order_relaxed);
        
        for (int i = 0; i < numSamples; ++i) {
            auto slot = (size_t) ((start + (juce::uint64) i) & (capacity - 1));
            leftRing[slot].store (left[i], std::memory_order_relaxed);
            rightRing[slot].store (right[i], std::memory_order_relaxed);
        }
        
        lastBlock.store (numSamples, std::memory_order_relaxed);
        written.store (start + (juce::uint64) numSamples, std::memory_order_release);
    }
    
    // audio thread, from prepareToPlay
    void setSampleRate (double newRate) noexcept { sampleRate.store (newRate, std::memory_order_relaxed); }
    double getSampleRate() const noexcept { return sampleRate.load (std::memory_order_relaxed); }
    
    // how many samples came in the last push, which is how far ahead of the reader the audio can jump
    int getLastBlockSize() const noexcept { return lastBlock.load (std::memory_order_relaxed); }
    
    // how many samples have ever been pushed
    juce::uint64 getWritten() const noexcept { return written.load (std::memory_order_acquire); }
    
    // copies the samples from `from` up to `to` (both from getWritten()), at most `maxCount` of the
    // newest. returns how many were copied
    int read (juce::uint64 from, juce::uint64 to, float* left, float* right, int maxCount) const noexcept {
        if (to <= from)
            return 0;
        
        auto count = (int) juce::jmin ((juce::uint64) juce::jmin (maxCount, capacity), to - from);
        auto start = to - (juce::uint64) count;
        for (int i = 0; i < count; ++i) {
            auto slot = (size_t) ((start + (juce::uint64) i) & (capacity - 1));
            left[i] = leftRing[slot].load (std::memory_order_relaxed);
            right[i] = rightRing[slot].load (std::memory_order_relaxed);
        }
        return count;
    }
    
private:
    std::array<std::atomic<float>, capacity> leftRing {}, rightRing {};
    std::atomic<juce::uint64> written { 0 };
    std::atomic<double> sampleRate { 0.0 };
    std::atomic<int> lastBlock { 0 };
};
