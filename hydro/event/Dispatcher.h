#pragma once

#include <functional>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace event
{

template<typename Key, typename Msg>
class Dispatcher
{
public:
    using Callback = std::function<void(const Msg&)>;

    Dispatcher() = default;

    void Subscribe(const Key& key, Callback callback)
    {
        std::lock_guard lock(mutex_);
        handlers_[key] = std::move(callback);
    }

    bool Unsubscribe(const Key& key)
    {
        std::lock_guard lock(mutex_);
        return handlers_.erase(key) > 0;
    }

    void Dispatch(const Key& key, const Msg& message)
    {
        Callback callback;
        {
            std::lock_guard lock(mutex_);
            auto it = handlers_.find(key);
            if (it == handlers_.end())
            {
                return;
            }
            callback = it->second;
        }
        callback(message);
    }

    bool Has(const Key& key) const
    {
        std::lock_guard lock(mutex_);
        return handlers_.find(key) != handlers_.end();
    }

    size_t HandlerCount() const
    {
        std::lock_guard lock(mutex_);
        return handlers_.size();
    }

    void Clear()
    {
        std::lock_guard lock(mutex_);
        handlers_.clear();
    }

private:
    std::unordered_map<Key, Callback> handlers_;
    mutable std::mutex mutex_;
};

} // namespace event
