#include "SampleStore.h"
#include <chrono>

namespace granular
{
SampleStore::SampleStore() : worker ([this] { run(); }) {}

SampleStore::~SampleStore()
{
    {
        const std::lock_guard lock (mutex);
        stopping = true;
    }
    cv.notify_one();
    worker.join();
}

void SampleStore::load (juce::File file)
{
    enqueue ({ std::move (file), {}, 0, false });
}

void SampleStore::restore (std::shared_ptr<const EncodedSample> sample)
{
    enqueue ({ {}, std::move (sample), 0, true });
}

void SampleStore::enqueue (Request request)
{
    {
        const std::lock_guard lock (mutex);
        request.id = ++latest;
        restoring = request.restore ? std::optional<Request> (request) : std::nullopt;
        pending = std::move (request);
        view.status = pending->restore ? "Restoring project sample…" : "Reading sample…";
        view.busy = true;
        view.error = false;
        ++view.revision;
    }
    cv.notify_one();
}

void SampleStore::reportInvalidState (juce::String message)
{
    const std::lock_guard lock (mutex);
    ++latest;
    pending.reset();
    restoring.reset();
    view.status = std::move (message);
    view.error = true;
    view.busy = false;
    ++view.revision;
}

SampleStore::Display SampleStore::display() const
{
    const std::lock_guard lock (mutex);
    return view;
}

std::shared_ptr<const EncodedSample> SampleStore::stateSample() const
{
    const std::lock_guard lock (mutex);
    if (restoring)
        return restoring->embedded;
    return current != nullptr ? current->encoded : nullptr;
}

const SampleAsset* SampleStore::acquireForAudio() noexcept
{
    // Sequential consistency orders publication, hazard registration and
    // revalidation against the worker's reclamation check.
    for (int attempt = 0; attempt < 3; ++attempt)
    {
        const auto* sample = published.load();
        hazard.store (sample);
        if (sample == published.load())
            return sample;
    }
    releaseFromAudio();
    return nullptr;
}

void SampleStore::releaseFromAudio() noexcept
{
    hazard.store (nullptr);
}

void SampleStore::reclaim()
{
    if (retired != nullptr && retired.get() != hazard.load())
        retired.reset();
}

void SampleStore::publish (std::unique_ptr<SampleAsset> sample)
{
    auto previous = std::move (current);
    current = std::move (sample);
    published.store (current.get());
    const auto* protectedSample = hazard.load();
    if (retired.get() != protectedSample)
        retired.reset();
    if (previous != nullptr && previous.get() == protectedSample)
        retired = std::move (previous);
    view.waveform = current != nullptr ? current->waveform : nullptr;
}

void SampleStore::run()
{
    for (;;)
    {
        Request request;
        {
            std::unique_lock lock (mutex);
            if (retired == nullptr)
                cv.wait (lock, [this] { return pending.has_value() || stopping; });
            else
                cv.wait_for (lock, std::chrono::milliseconds (30), [this] { return pending.has_value() || stopping; });
            if (stopping)
                return;
            reclaim();
            if (! pending)
                continue;
            request = std::move (*pending);
            pending.reset();
        }

        juce::String error;
        std::unique_ptr<SampleAsset> result;
        try
        {
            if (! request.restore)
                result = decodeSample (request.file, error);
            else if (request.embedded != nullptr)
                result = decodeSample (request.embedded, error);
        }
        catch (const std::bad_alloc&)
        {
            error = "There is insufficient memory to open this sample.";
        }

        const std::lock_guard lock (mutex);
        if (stopping || request.id != latest)
            continue;
        if (result != nullptr || (request.restore && request.embedded == nullptr))
        {
            if (result != nullptr)
                result->generation = request.id;
            publish (std::move (result));
        }
        else if (error.isEmpty())
        {
            error = "The sample could not be opened.";
        }
        restoring.reset();
        view.status = std::move (error);
        view.error = view.status.isNotEmpty();
        view.busy = false;
        ++view.revision;
    }
}
}
