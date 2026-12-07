// Dubstep relay engine: 3 interlocking lanes, zero overlap, zero gaps.
// v1.2.0: Loop continuity + snare-aware phrasing.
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
    GeneratedResult generate (int rootNote, Scale scale, Intensity intensity, double bpm)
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
        // Divide 128 beats into segments of 4-16 beats (1-4 bars)
        // Each segment is assigned to one lane
        struct Segment { float start; float end; int laneIdx; };
        std::vector<Segment> segments;

        float cursor = 0.0f;
        // Segment length options depend on intensity
        std::vector<float> segLens;
        switch (intensity)
        {
            case Intensity::Low:    segLens = { 8.0f, 12.0f, 16.0f }; break;
            case Intensity::Medium: segLens = { 4.0f, 8.0f, 12.0f }; break;
            case Intensity::High:   segLens = { 4.0f, 4.0f, 8.0f };  break;
        }

        // Track how much time each lane has gotten
        float laneTime[3] = { 0, 0, 0 };
        int lastLane = -1;

        while (cursor < totalBeats)
        {
            float len = segLens[(size_t)(rng() % segLens.size())];

            // ── LOOP CONTINUITY: snap segment end to 4-bar boundary ──
            // If this segment would cross a 4-bar boundary (every 16 beats),
            // split it at the boundary so lane transitions align with loop points.
            float nextLoopPoint = (std::floor (cursor / 16.0f) + 1.0f) * 16.0f;
            if (nextLoopPoint < totalBeats && cursor + len > nextLoopPoint + 0.01f)
            {
                // 70% chance to snap to the 4-bar boundary for cleaner loops
                // 30% chance to let it cross for more organic feel
                if (rng() % 100 < 70)
                    len = nextLoopPoint - cursor;
            }

            if (cursor + len > totalBeats)
                len = totalBeats - cursor;
            if (len <= 0) break;

            // Pick lane: never same as last, bias toward the lane with least time
            int candidates[2];
            int nc = 0;
            for (int i = 0; i < 3; ++i)
                if (i != lastLane)
                    candidates[nc++] = i;

            // Pick the one with less accumulated time (with some randomness)
            int pick;
            if (nc == 2 && rng() % 100 < 70)
                pick = (laneTime[candidates[0]] <= laneTime[candidates[1]]) ? candidates[0] : candidates[1];
            else
                pick = candidates[rng() % (size_t)nc];

            segments.push_back ({ cursor, cursor + len, pick });
            laneTime[pick] += len;
            lastLane = pick;
            cursor += len;
        }

        // ── 2) Fill each segment with notes ──
        // Lane characteristics:
        //   GROTCHA: mid-range, aggressive staccato, lots of short hits
        //   GROWL:   higher, medium sustains, gnarly growl notes
        //   WUBS:    low, wobble bass, mix of short and long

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
        // Also add root from adjacent octave for more range
        int altBase = base + 12;
        if (altBase <= 127) notes.push_back (altBase);
        return notes.empty() ? std::vector<int>{ base } : notes;
    }

    // ── Helper: find the next boundary that this note should not cross ──
    // Returns the nearest important boundary after 'pos':
    //   1) 4-bar loop points (every 16 beats) — HARD boundary, never cross
    //   2) Snare hits (beat 3 of each bar) — SOFT boundary, usually respect
    static float nextHardBoundary (float pos, float segEnd)
    {
        // Next 4-bar loop point (every 16 beats)
        float nextLoop = (std::floor (pos / 16.0f) + 1.0f) * 16.0f;
        return std::min (nextLoop, segEnd);
    }

    static float nextSnareBeat (float pos)
    {
        // Beat 3 of the current bar = barStart + 2.0
        // In dubstep half-time: kick on beat 1, snare on beat 3
        // Beat 1 = barStart + 0.0, beat 3 = barStart + 2.0
        float barStart = std::floor (pos / 4.0f) * 4.0f;
        float snare = barStart + 2.0f;
        if (snare <= pos + 0.01f)
            snare += 4.0f;  // next bar's snare
        return snare;
    }

    static void fillSegment (std::vector<MidiNote>& notes, float segStart, float segEnd,
                             const std::vector<int>& availableNotes, int laneIdx,
                             Intensity intensity, std::mt19937& rng)
    {
        float cursor = segStart;

        // Duration palettes per lane
        // GROTCHA: aggressive, lots of short hits with occasional longer
        // GROWL: medium-length gnarly notes
        // WUBS: mix of wobble patterns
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

        // Velocity ranges per lane
        int velBase, velRange;
        switch (laneIdx)
        {
            case 0: velBase = 100; velRange = 20; break; // GROTCHA: aggressive
            case 1: velBase =  90; velRange = 15; break; // GROWL: gnarly
            case 2: velBase =  95; velRange = 20; break; // WUBS: punchy
        }

        // Fill the segment completely — no gaps
        while (cursor < segEnd - 0.01f)
        {
            float dur = durOptions[rng() % durOptions.size()];
            float remaining = segEnd - cursor;

            // ════════════════════════════════════════════════════
            // LOOP CONTINUITY: never cross a 4-bar boundary
            // ════════════════════════════════════════════════════
            float hardBound = nextHardBoundary (cursor, segEnd);
            float maxBeforeHard = hardBound - cursor;
            if (maxBeforeHard > 0.01f && dur > maxBeforeHard)
                dur = maxBeforeHard;

            // ════════════════════════════════════════════════════
            // SNARE AWARENESS: treat beat 3 as a natural boundary
            // Notes phrase around the snare hit, not through it
            // ════════════════════════════════════════════════════
            float snare = nextSnareBeat (cursor);
            if (snare > cursor + 0.01f && snare < segEnd - 0.01f)
            {
                float distToSnare = snare - cursor;

                // If cursor is ON the snare beat, that's fine — start a note there
                // If the note would sustain through the snare, usually split at the snare
                if (dur > distToSnare + 0.01f)
                {
                    // 70% chance: end the note at the snare (let snare breathe)
                    // 30% chance: let it sustain through for variety
                    if (rng() % 100 < 70)
                        dur = distToSnare;
                }
            }

            // Clamp duration to fit remaining space exactly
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
// Splits notes at bar or beat boundaries so every boundary is a clean chop point.
// The engine output is untouched — this runs after generate().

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
                // Next grid line after pos (or end, whichever comes first)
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

    // Tempo message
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
