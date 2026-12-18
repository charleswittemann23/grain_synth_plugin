#pragma once
#include "SampleAsset.h"
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

namespace granular
{
class SampleStore
{
public:
    struct Display
    {
        std::shared_ptr<const Waveform> waveform;
        juce::String status;
        uint64_t revision = 0;
        bool busy = false, error = false;
    };

    SampleStore();
    ~SampleStore();
    void load (juce::File);
    void restore (std::shared_ptr<const EncodedSample>);
    void reportInvalidState (juce::String);
    Display display() const;
    std::shared_ptr<const EncodedSample> stateSample() const;

    const SampleAsset* acquireForAudio() noexcept;
    void releaseFromAudio() noexcept;

private:
    struct Request
    {
        juce::File file;
        std::shared_ptr<const EncodedSample> embedded;
        uint64_t id = 0;
        bool restore = false;
    };

    void enqueue (Request);
    void run();
    void publish (std::unique_ptr<SampleAsset>);
    void reclaim();

    // The callback borrows a raw pointer for one block. Only the worker owns
    // and reclaims assets; UI snapshots retain the small waveform separately.
    static_assert (std::atomic<const SampleAsset*>::is_always_lock_free);
    std::atomic<const SampleAsset*> published { nullptr }, hazard { nullptr };
    std::unique_ptr<SampleAsset> current, retired;
    mutable std::mutex mutex;
    std::condition_variable cv;
    std::optional<Request> pending, restoring;
    Display view;
    uint64_t latest = 0;
    bool stopping = false;
    std::thread worker;
};
}
