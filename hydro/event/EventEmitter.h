#pragma once

#include <functional>
#include <mutex>
#include <utility>
#include <vector>

namespace event
{

template<typename... Args>
class EventEmitter
{
public:
    using Callback = std::function<void(Args...)>;

    EventEmitter() = default;

    size_t On(Callback callback)
    {
        std::lock_guard lock(mutex_);
        size_t id = nextId_++;
        listeners_.push_back({ id, std::move(callback) });
        return id;
    }

    void Off(size_t id)
    {
        std::lock_guard lock(mutex_);
        for (auto it = listeners_.begin(); it != listeners_.end(); ++it)
        {
            if (it->id == id)
            {
                listeners_.erase(it);
                return;
            }
        }
    }

    void Emit(Args... args)
    {
        std::vector<Callback> snapshot;
        {
            std::lock_guard lock(mutex_);
            snapshot.reserve(listeners_.size());
            for (const auto& listener : listeners_)
            {
                snapshot.push_back(listener.callback);
            }
        }

        for (const auto& callback : snapshot)
        {
            callback(args...);
        }
    }

    size_t ListenerCount() const
    {
        std::lock_guard lock(mutex_);
        return listeners_.size();
    }

    void Clear()
    {
        std::lock_guard lock(mutex_);
        listeners_.clear();
    }

private:
    struct Listener
    {
        size_t id;
        Callback callback;
    };

    std::vector<Listener> listeners_;
    size_t nextId_ = 1;
    mutable std::mutex mutex_;
};

} // namespace event
