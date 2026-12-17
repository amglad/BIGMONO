/*
  ==============================================================================

    CappedVBlank.h

    A juce::VBlankAttachment with a frame-rate cap.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>


/** The most times per second any CappedVBlank calls back. Displays at or below this rate get
    every frame; faster ones (120 / 144 / 240 Hz) get this rate. Override it in Projucer's
    preprocessor definitions if needed. */
#ifndef MAX_FPS
 #define MAX_FPS 120
#endif

namespace BIGMONO::UI
{

//==============================================================================
/** Drop-in for juce::VBlankAttachment that calls back at most MAX_FPS times a second.

    Callbacks still land on display frames - just on fewer of them - so everything moved in one
    is still drawn in the frame that follows. On a display whose rate isn't a multiple of the cap
    (e.g. 144 Hz with a 60 cap), the gap between callbacks alternates between 2 and 3 frames, and
    it averages out to the cap. So anything animated in a callback should be timed from the
    timestamp it's passed, or by getFrameSeconds(), never by counting callbacks.
 */
class CappedVBlank
{
public:
    CappedVBlank (juce::Component* component, std::function<void (double timestampSec)> callbackIn)
        : callback (std::move (callbackIn)),
          vBlank (component, [this] (double timestampSec) { onVBlank (timestampSec); })
    {}

    /** The cap in use: MAX_FPS, unless changed at runtime (e.g. from a performance HUD).
        0 = no cap. Shared by every CappedVBlank in the process. */
    static inline std::atomic<int> maxFps { MAX_FPS };

    /** This one's own cap, for something that doesn't need the full rate (e.g. 30 for a number
        readout). It only ever lowers the shared cap, never raises it. 0 (the default) = just the
        shared cap. */
    void setMaxFps (int fps) { ownMaxFps = fps; }

    /** Inside the callback: the seconds since the last one, to step anything that moves by real time.
        Limited to maxFrameSeconds (or two of this one's frames, if it's capped lower than that), so
        after a stall (window hidden, host busy) things take a normal step rather than jumping; the
        first callback counts as a 60th of a second. */
    double getFrameSeconds() const { return frameSeconds; }

    static constexpr double maxFrameSeconds = 0.05;

private:
    void onVBlank (double timestampSec)
    {
        // the lower of the shared cap and this one's own (either can be 0, for none)
        const int sharedFps = maxFps.load (std::memory_order_relaxed);
        const int fps = ownMaxFps > 0 && (sharedFps <= 0 || ownMaxFps < sharedFps) ? ownMaxFps : sharedFps;

        if (fps <= 0) {
            interval = 0.0;
            call (timestampSec);
            return;
        }

        interval = 1.0 / fps;
        static constexpr double slack = 0.001;   // display timestamps jitter slightly

        if (timestampSec + slack < nextDueSec)
            return;

        // Schedule from when this one was due, so the average rate holds - unless we've fallen
        // more than a whole interval behind (window hidden, host stalled): then start afresh
        nextDueSec += interval;

        if (nextDueSec < timestampSec)
            nextDueSec = timestampSec + interval;

        call (timestampSec);
    }

    void call (double timestampSec)
    {
        const double limit = juce::jmax (maxFrameSeconds, 2.0 * interval);
        frameSeconds = lastCallSec > 0.0 ? juce::jlimit (0.0, limit, timestampSec - lastCallSec) : 1.0 / 60.0;
        lastCallSec = timestampSec;

        callback (timestampSec);
    }

    std::function<void (double)> callback;
    int ownMaxFps = 0;              // see setMaxFps()
    double interval = 0.0;          // seconds between callbacks at the cap in use (0 = every frame)
    double nextDueSec = 0.0;
    double lastCallSec = 0.0;       // 0 until the first callback
    double frameSeconds = 1.0 / 60.0;
    juce::VBlankAttachment vBlank;   // last, so it's destroyed first

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CappedVBlank)
};

} // BIGMONO::UI
