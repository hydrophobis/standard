#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace event
{

template<typename... Args>
class Signal;

template<typename... Args>
class Connection
{
public:
    Connection() = default;

    Connection(size_t slot, std::weak_ptr<std::vector<std::pair<size_t, std::function<void(Args...)>>>> slots, std::weak_ptr<std::mutex> mutex)
        : slot_(slot)
        , slots_(std::move(slots))
        , mutex_(std::move(mutex))
    {
    }

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Connection(Connection&& other) noexcept
        : slot_(other.slot_)
        , slots_(std::move(other.slots_))
        , mutex_(std::move(other.mutex_))
        , connected_(other.connected_)
    {
        other.connected_ = false;
    }

    Connection& operator=(Connection&& other) noexcept
    {
        if (this != &other)
        {
            Disconnect();
            slot_ = other.slot_;
            slots_ = std::move(other.slots_);
            mutex_ = std::move(other.mutex_);
            connected_ = other.connected_;
            other.connected_ = false;
        }
        return *this;
    }

    ~Connection()
    {
        Disconnect();
    }

    void Disconnect()
    {
        if (!connected_)
        {
            return;
        }
        auto slots = slots_.lock();
        auto mtx = mutex_.lock();
        if (slots && mtx)
        {
            std::lock_guard lock(*mtx);
            for (size_t i = 0; i < slots->size(); ++i)
            {
                if ((*slots)[i].first == slot_)
                {
                    slots->erase(slots->begin() + static_cast<std::ptrdiff_t>(i));
                    break;
                }
            }
        }
        connected_ = false;
    }

    bool Connected() const
    {
        return connected_;
    }

private:
    size_t slot_ = 0;
    std::weak_ptr<std::vector<std::pair<size_t, std::function<void(Args...)>>>> slots_;
    std::weak_ptr<std::mutex> mutex_;
    bool connected_ = false;
};

template<typename... Args>
class Signal
{
public:
    using Callback = std::function<void(Args...)>;

    Signal() = default;

    Connection<Args...> Connect(Callback callback)
    {
        size_t id = nextId_++;
        std::lock_guard lock(*slotsMutex_);
        slots_->push_back({ id, std::move(callback) });
        return Connection<Args...>(id, slots_, slotsMutex_);
    }

    void Emit(Args... args)
    {
        std::vector<Callback> snapshot;
        {
            std::lock_guard lock(*slotsMutex_);
            snapshot.reserve(slots_->size());
            for (const auto& slot : *slots_)
            {
                snapshot.push_back(slot.second);
            }
        }
        for (const auto& callback : snapshot)
        {
            callback(args...);
        }
    }

    size_t SlotCount() const
    {
        std::lock_guard lock(*slotsMutex_);
        return slots_->size();
    }

private:
    std::shared_ptr<std::vector<std::pair<size_t, Callback>>> slots_ = std::make_shared<std::vector<std::pair<size_t, Callback>>>();
    std::shared_ptr<std::mutex> slotsMutex_ = std::make_shared<std::mutex>();
    size_t nextId_ = 1;
};

} // namespace event
