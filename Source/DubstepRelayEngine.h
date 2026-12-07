// Dubstep relay engine: 3 interlocking lanes, zero overlap, zero gaps.
// v1.3.0: Loop continuity + snare-aware phrasing + diversity control.
#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <random>
#include <algorithm>
#include <array>
#include <cmath>

namespace woller
{

// ── Scale intervals ────────────────────────────────────────────
static const int kMinor[]    = { 0, 2, 3, 5, 7, 8, 10 };
static const int kPhrygian[] = { 0, 1, 3, 5, 7, 8, 10 };
static const int kDorian[]   = { 0, 2, 3, 5, 7, 9, 10 };

enum class Scale { Minor = 0, Phrygian, Dorian };
enum class Intensity { Low = 0, Medium, High };
enum class ChopMode { Off = 0, Bars, Beats };
enum class Diversity { Low = 0, Medium, High };
enum class Lane { Grotcha = 0, Growl, Wubs };

struct MidiNote
{
    float startBeat;    // 0-based, in quarter notes
    float duration;     // in quarter notes
    int   note;         // MIDI note number
    int   velocity;
};

struct LaneData
{
    juce::String name;
    std::vector<MidiNote> notes;
};

struct GeneratedResult
{
    LaneData lanes[3];
};

// ── The engine ────────────────────────────────────────────────

class DubstepRelayEngine
{
public:
    GeneratedResult generate (int rootNote, Scale scale, Intensity intensity,
                              Diversity diversity, double bpm)
    {
        std::mt19937 rng ((unsigned) std::random_device{}());
        GeneratedResult result;
        result.lanes[0].name = "GROTCHA";
        result.lanes[1].name = "GROWL";
        result.lanes[2].name = "WUBS";

        const int totalBars  = 32;
        const float totalBeats = (float)(totalBars * 4);  // 128 beats

        const int* scaleIntervals = kMinor;
        int scaleSize = 7;
        if (scale == Scale::Phrygian)   scaleIntervals = kPhrygian;
        else if (scale == Scale::Dorian) scaleIntervals = kDorian;

        // ── 1) Build segment timeline — no gaps, no overlaps ──
        struct Segment { float start; float end; int laneIdx; };
        std::vector<Segment> segments;

        float cursor = 0.0f;

        // ── DIVERSITY affects segment lengths ──
        // Low:    longer segments, lanes dominate for extended stretches
        // Medium: balanced, the original feel
        // High:   shorter segments, lanes trade off rapidly for even distribution
        std::vector<float> segLens;
        switch (diversity)
        {
            case Diversity::Low:
                switch (intensity)
                {
                    case Intensity::Low:    segLens = { 12.0f, 16.0f, 16.0f }; break;
                    case Intensity::Medium: segLens = { 8.0f, 12.0f, 16.0f }; break;
                    case Intensity::High:   segLens = { 4.0f, 8.0f, 12.0f };  break;
                }
                break;
            case Diversity::Medium:
                switch (intensity)
                {
                    case Intensity::Low:    segLens = { 8.0f, 12.0f, 16.0f }; break;
                    case Intensity::Medium: segLens = { 4.0f, 8.0f, 12.0f }; break;
                    case Intensity::High:   segLens = { 4.0f, 4.0f, 8.0f };  break;
                }
                break;
            case Diversity::High:
                switch (intensity)
                {
                    case Intensity::Low:    segLens = { 4.0f, 8.0f, 8.0f }; break;
                    case Intensity::Medium: segLens = { 4.0f, 4.0f, 8.0f }; break;
                    case Intensity::High:   segLens = { 4.0f, 4.0f, 4.0f }; break;
                }
                break;
        }

        // ── DIVERSITY affects lane selection bias ──
        // Higher diversity = stronger preference for the least-used lane
        int laneBalanceBias;
        switch (diversity)
        {
            case Diversity::Low:    laneBalanceBias = 55; break;  // slight preference
            case Diversity::Medium: laneBalanceBias = 70; break;  // moderate preference
            case Diversity::High:   laneBalanceBias = 90; break;  // strong preference
        }

        // Track how much time each lane has gotten
        float laneTime[3] = { 0, 0, 0 };
        int lastLane = -1;
        int consecSameLane = 0;

        // High diversity: max consecutive segments before forced switch
        int maxConsec = (diversity == Diversity::High) ? 1 :
                        (diversity == Diversity::Medium) ? 2 : 4;

        while (cursor < totalBeats)
        {
            float len = segLens[(size_t)(rng() % segLens.size())];

            // ── LOOP CONTINUITY: snap segment end to 4-bar boundary ──
            float nextLoopPoint = (std::floor (cursor / 16.0f) + 1.0f) * 16.0f;
            if (nextLoopPoint < totalBeats && cursor + len > nextLoopPoint + 0.01f)
            {
                if (rng() % 100 < 70)
                    len = nextLoopPoint - cursor;
            }

            if (cursor + len > totalBeats)
                len = totalBeats - cursor;
            if (len <= 0) break;

            // Pick lane: never same as last (or forced switch after maxConsec)
            int candidates[3];
            int nc = 0;
            bool forceSwitch = (consecSameLane >= maxConsec);

            for (int i = 0; i < 3; ++i)
            {
                if (forceSwitch && i == lastLane) continue;
                if (!forceSwitch && i == lastLane) continue;
                candidates[nc++] = i;
            }

            // Pick the one with less accumulated time (bias strength from diversity)
            int pick;
            if (nc >= 2 && (int)(rng() % 100) < laneBalanceBias)
            {
                // Find the lane with the LEAST accumulated time
                int best = candidates[0];
                for (int c = 1; c < nc; ++c)
                    if (laneTime[candidates[c]] < laneTime[best])
                        best = candidates[c];
                pick = best;
            }
            else
            {
                pick = candidates[rng() % (size_t)nc];
            }

            segments.push_back ({ cursor, cursor + len, pick });
            laneTime[pick] += len;

            if (pick == lastLane)
                consecSameLane++;
            else
                consecSameLane = 1;

            lastLane = pick;
            cursor += len;
        }

        // ── 2) Fill each segment with notes ──
        for (auto& seg : segments)
        {
            auto& lane = result.lanes[seg.laneIdx];
            int octave;
            switch (seg.laneIdx)
            {
                case 0: octave = 1; break; // GROTCHA - low
                case 1: octave = 3; break; // GROWL - higher
                case 2: octave = 2; break; // WUBS - mid
            }

            auto availableNotes = getScaleNotes (rootNote, scaleIntervals, scaleSize, octave);
            fillSegment (lane.notes, seg.start, seg.end, availableNotes, seg.laneIdx, intensity, rng);
        }

        // Sort each lane by start time
        for (auto& l : result.lanes)
            std::sort (l.notes.begin(), l.notes.end(),
                       [] (auto& a, auto& b) { return a.startBeat < b.startBeat; });

        return result;
    }

private:
    static std::vector<int> getScaleNotes (int root, const int* intervals, int size, int octave)
    {
        std::vector<int> notes;
        int base = root + octave * 12;
        for (int i = 0; i < size; ++i)
        {
            int n = base + intervals[i];
            if (n >= 0 && n <= 127)
                notes.push_back (n);
        }
        int altBase = base + 12;
        if (altBase <= 127) notes.push_back (altBase);
        return notes.empty() ? std::vector<int>{ base } : notes;
    }

    static float nextHardBoundary (float pos, float segEnd)
    {
        float nextLoop = (std::floor (pos / 16.0f) + 1.0f) * 16.0f;
        return std::min (nextLoop, segEnd);
    }

    static float nextSnareBeat (float pos)
    {
        float barStart = std::floor (pos / 4.0f) * 4.0f;
        float snare = barStart + 2.0f;
        if (snare <= pos + 0.01f)
            snare += 4.0f;
        return snare;
    }

    static void fillSegment (std::vector<MidiNote>& notes, float segStart, float segEnd,
                             const std::vector<int>& availableNotes, int laneIdx,
                             Intensity intensity, std::mt19937& rng)
    {
        float cursor = segStart;

        std::vector<float> durOptions;
        switch (laneIdx)
        {
            case 0: // GROTCHA
                switch (intensity)
                {
                    case Intensity::Low:    durOptions = { 2.0f, 4.0f }; break;
                    case Intensity::Medium: durOptions = { 1.0f, 2.0f, 2.0f, 4.0f }; break;
                    case Intensity::High:   durOptions = { 0.5f, 1.0f, 1.0f, 2.0f }; break;
                }
                break;
            case 1: // GROWL
                switch (intensity)
                {
                    case Intensity::Low:    durOptions = { 4.0f, 8.0f }; break;
                    case Intensity::Medium: durOptions = { 2.0f, 4.0f, 4.0f }; break;
                    case Intensity::High:   durOptions = { 1.0f, 2.0f, 4.0f }; break;
                }
                break;
            case 2: // WUBS
                switch (intensity)
                {
                    case Intensity::Low:    durOptions = { 2.0f, 4.0f, 8.0f }; break;
                    case Intensity::Medium: durOptions = { 1.0f, 2.0f, 3.0f, 4.0f }; break;
                    case Intensity::High:   durOptions = { 0.5f, 1.0f, 1.0f, 2.0f, 3.0f }; break;
                }
                break;
        }

        int velBase, velRange;
        switch (laneIdx)
        {
            case 0: velBase = 100; velRange = 20; break;
            case 1: velBase =  90; velRange = 15; break;
            case 2: velBase =  95; velRange = 20; break;
        }

        while (cursor < segEnd - 0.01f)
        {
            float dur = durOptions[rng() % durOptions.size()];
            float remaining = segEnd - cursor;

            // LOOP CONTINUITY: never cross a 4-bar boundary
            float hardBound = nextHardBoundary (cursor, segEnd);
            float maxBeforeHard = hardBound - cursor;
            if (maxBeforeHard > 0.01f && dur > maxBeforeHard)
                dur = maxBeforeHard;

            // SNARE AWARENESS: treat beat 3 as a natural boundary
            float snare = nextSnareBeat (cursor);
            if (snare > cursor + 0.01f && snare < segEnd - 0.01f)
            {
                float distToSnare = snare - cursor;
                if (dur > distToSnare + 0.01f)
                {
                    if (rng() % 100 < 70)
                        dur = distToSnare;
                }
            }

            if (dur > remaining || remaining - dur < 0.5f)
                dur = remaining;

            if (dur <= 0.001f) break;

            int note = availableNotes[rng() % availableNotes.size()];
            int vel  = velBase + (int)(rng() % (unsigned)(velRange + 1)) - velRange / 2;
            vel = std::clamp (vel, 1, 127);

            notes.push_back ({ cursor, dur, note, vel });
            cursor += dur;
        }
    }
};

// ── Chop post-processor ──────────────────────────────────────

inline void applyChopMode (GeneratedResult& result, ChopMode mode)
{
    if (mode == ChopMode::Off) return;

    const float grid = (mode == ChopMode::Bars) ? 4.0f : 1.0f;

    for (auto& lane : result.lanes)
    {
        std::vector<MidiNote> chopped;
        for (const auto& n : lane.notes)
        {
            float pos = n.startBeat;
            float end = pos + n.duration;

            while (pos < end - 0.001f)
            {
                float nextGrid = std::floor (pos / grid) * grid + grid;
                float segEnd   = std::min (nextGrid, end);
                float dur      = segEnd - pos;

                if (dur > 0.001f)
                    chopped.push_back ({ pos, dur, n.note, n.velocity });

                pos = segEnd;
            }
        }
        lane.notes = std::move (chopped);
    }
}

// ── MIDI file builder ─────────────────────────────────────────

inline juce::MidiMessageSequence buildMidiSequence (const LaneData& lane, double bpm, int ticksPerBeat = 480)
{
    juce::MidiMessageSequence seq;

    int microsecondsPerBeat = (int)(60000000.0 / bpm);
    auto tempoData = juce::MemoryBlock (3);
    auto* td = (uint8_t*) tempoData.getData();
    td[0] = (uint8_t)((microsecondsPerBeat >> 16) & 0xFF);
    td[1] = (uint8_t)((microsecondsPerBeat >> 8) & 0xFF);
    td[2] = (uint8_t)(microsecondsPerBeat & 0xFF);
    juce::MidiMessage tempoMsg = juce::MidiMessage::tempoMetaEvent (microsecondsPerBeat);
    seq.addEvent (tempoMsg, 0.0);

    for (auto& n : lane.notes)
    {
        double startTick = (double) n.startBeat * ticksPerBeat;
        double endTick   = startTick + (double) n.duration * ticksPerBeat;

        seq.addEvent (juce::MidiMessage::noteOn  (1, n.note, (uint8_t) n.velocity), startTick);
        seq.addEvent (juce::MidiMessage::noteOff (1, n.note, (uint8_t) 0),          endTick);
    }

    seq.updateMatchedPairs();
    seq.sort();
    return seq;
}

} // namespace woller
