#pragma once
// ============================================================================
//  TERAMETERS — THE METER CONTRACT
//
//  A meter is one class in one file: meters/<id>.cpp
//
//    1. Subclass tera::Meter.
//    2. Implement consume() and paint(). Optionally prepare() and reset().
//    3. Register it at the bottom of the file:
//
//         TERA_REGISTER_METER (MyMeter, "my-id", "My Meter", 360, 220)
//
//  That's it. The suite plugin picks it up automatically (meters/*.cpp is
//  globbed, and CMake generates the call that registers it). To also ship it as its own plugin, add one line to plugins.cmake
//  (tools/new-meter.sh does both steps for you).
//
//  Threading guarantees (the host does the hard part):
//    - Every method is called on the MESSAGE (UI) thread. Never the audio thread.
//    - The audio thread only writes into a lock-free tap; the host drains it at
//      ~60 Hz and hands you every new sample since the last tick via consume().
//    - So: allocate freely, keep whatever state you like, no locks needed.
//
//  Contract details:
//    prepare(sr)   called once after construction and whenever the host's
//                  sample rate changes. Size your buffers / filters here.
//    consume(a)    all new audio since the last tick. Stereo always (mono
//                  input arrives duplicated). numSamples may be 0 (silence /
//                  transport stopped) or large (UI stalled) — handle both.
//    paint(g, r)   draw yourself into r. Background is already filled.
//    reset()       user double-clicked your pane: clear holds/history.
// ============================================================================

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>
#include <vector>

namespace tera
{

struct AudioView
{
    const float* left  = nullptr;
    const float* right = nullptr;
    int numSamples     = 0;
    double sampleRate  = 48000.0;
};

class Meter
{
public:
    virtual ~Meter() = default;

    virtual void prepare (double sampleRate)                         { juce::ignoreUnused (sampleRate); }
    virtual void consume (const AudioView& audio)                    = 0;
    virtual void paint   (juce::Graphics& g, juce::Rectangle<float>) = 0;
    virtual void reset()                                             {}
};

struct MeterInfo
{
    juce::String id;
    juce::String name;
    int defaultWidth  = 360;
    int defaultHeight = 220;
    std::function<std::unique_ptr<Meter>()> create;
};

// ---- registry
// Meters are registered explicitly, not by static initialisers: plugin code is
// linked from a static library, and the linker drops any meter object file that
// nothing references. CMake generates registerAllMeters() (one call per
// meters/*.cpp), so every meter in the build is always referenced.
void registerAllMeters(); // generated: build/<target>_meters.cpp

inline std::vector<MeterInfo>& rawMeterRegistry()
{
    static std::vector<MeterInfo> registry;
    return registry;
}

inline std::vector<MeterInfo>& meterRegistry()
{
    static bool done = false;
    if (! done) { done = true; registerAllMeters(); }
    return rawMeterRegistry();
}

inline const MeterInfo* findMeter (const juce::String& id)
{
    for (auto& m : meterRegistry())
        if (m.id == id)
            return &m;
    return nullptr;
}

struct MeterRegistrar
{
    explicit MeterRegistrar (MeterInfo info) { rawMeterRegistry().push_back (std::move (info)); }
};

} // namespace tera

// TERA_METER_ENTRY is set per file by CMake (teraMeterEntry_<id>).
#ifndef TERA_METER_ENTRY
 #define TERA_METER_ENTRY teraMeterEntry_unnamed
#endif

#define TERA_REGISTER_METER(Class, idString, displayName, width, height)                   \
    void TERA_METER_ENTRY();                                                               \
    void TERA_METER_ENTRY()                                                                \
    {                                                                                      \
        static const tera::MeterRegistrar registrar {                                      \
            tera::MeterInfo { idString, displayName, width, height,                        \
                              [] () -> std::unique_ptr<tera::Meter> { return std::make_unique<Class>(); } } }; \
    }
