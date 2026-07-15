#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace event
{

class MessageBus
{
public:
    MessageBus() = default;

    MessageBus(const MessageBus&) = delete;
    MessageBus& operator=(const MessageBus&) = delete;

    template<typename T>
    uint64_t Subscribe(std::function<void(const T&)> callback)
    {
        Channel<T>& channel = GetChannel<T>();
        std::lock_guard lock(mutex_);
        uint64_t id = channel.nextId++;
        channel.subscribers.push_back({ id, std::move(callback) });
        return id;
    }

    template<typename T>
    void Unsubscribe(uint64_t id)
    {
        Channel<T>* channel = FindChannel<T>();
        if (channel == nullptr)
        {
            return;
        }
        std::lock_guard lock(mutex_);
        for (auto it = channel->subscribers.begin(); it != channel->subscribers.end(); ++it)
        {
            if (it->first == id)
            {
                channel->subscribers.erase(it);
                return;
            }
        }
    }

    template<typename T>
    void Publish(const T& message)
    {
        Channel<T>* channel = FindChannel<T>();
        if (channel == nullptr)
        {
            return;
        }

        std::vector<std::function<void(const T&)>> snapshot;
        {
            std::lock_guard lock(mutex_);
            snapshot.reserve(channel->subscribers.size());
            for (const auto& entry : channel->subscribers)
            {
                snapshot.push_back(entry.second);
            }
        }
        for (const auto& callback : snapshot)
        {
            callback(message);
        }
    }

private:
    class ChannelBase
    {
    public:
        virtual ~ChannelBase() = default;
    };

    template<typename T>
    struct Channel : public ChannelBase
    {
        struct Entry
        {
            uint64_t id;
            std::function<void(const T&)> callback;
        };

        std::vector<Entry> subscribers;
        uint64_t nextId = 1;
    };

    template<typename T>
    Channel<T>& GetChannel()
    {
        std::type_index key = std::type_index(typeid(T));
        std::lock_guard lock(mutex_);
        auto& slot = channels_[key];
        if (slot == nullptr)
        {
            slot = std::make_unique<Channel<T>>();
        }
        return static_cast<Channel<T>&>(*slot);
    }

    template<typename T>
    Channel<T>* FindChannel()
    {
        std::type_index key = std::type_index(typeid(T));
        std::lock_guard lock(mutex_);
        auto it = channels_.find(key);
        if (it == channels_.end() || it->second == nullptr)
        {
            return nullptr;
        }
        return static_cast<Channel<T>*>(it->second.get());
    }

    std::unordered_map<std::type_index, std::unique_ptr<ChannelBase>> channels_;
    mutable std::mutex mutex_;
};

} // namespace event
