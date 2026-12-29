#pragma once
// Lock-free single-producer / single-consumer stereo tap.
// Audio thread: push(). UI thread: pull(). The writer never waits; if the
// reader falls behind by more than the capacity it simply skips ahead
// (old samples are irrelevant to a visualizer).

#include <atomic>
#include <cstdint>
#include <vector>

namespace tera
{

class AudioTap
{
public:
    static constexpr uint64_t capacity = 1u << 17; // ~2.7 s at 48 kHz
    static constexpr uint64_t mask     = capacity - 1;

    AudioTap() : bufL (capacity, 0.0f), bufR (capacity, 0.0f) {}

    void   setSampleRate (double sr) noexcept { sampleRate.store (sr, std::memory_order_relaxed); }
    double getSampleRate() const noexcept     { return sampleRate.load (std::memory_order_relaxed); }

    // Audio thread.
    void push (const float* l, const float* r, int n) noexcept
    {
        auto w = writePos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            const auto idx = (w + (uint64_t) i) & mask;
            bufL[idx] = l[i];
            bufR[idx] = r[i];
        }
        writePos.store (w + (uint64_t) n, std::memory_order_release);
    }

    // UI thread. Replaces the contents of outL/outR with every sample written
    // since the last pull. Returns the count.
    int pull (std::vector<float>& outL, std::vector<float>& outR)
    {
        const auto w = writePos.load (std::memory_order_acquire);

        if (w - readPos > capacity / 2) // fell behind: keep the newest half, leave margin vs. the writer
            readPos = w - capacity / 2;

        const auto n = (int) (w - readPos);
        outL.resize ((size_t) n);
        outR.resize ((size_t) n);

        for (int i = 0; i < n; ++i)
        {
            const auto idx = (readPos + (uint64_t) i) & mask;
            outL[(size_t) i] = bufL[idx];
            outR[(size_t) i] = bufR[idx];
        }

        readPos = w;
        return n;
    }

private:
    std::vector<float> bufL, bufR;
    std::atomic<uint64_t> writePos { 0 };
    uint64_t readPos = 0; // reader-owned
    std::atomic<double> sampleRate { 48000.0 };
};

} // namespace tera
