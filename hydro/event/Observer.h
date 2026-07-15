#pragma once

#include <algorithm>
#include <mutex>
#include <vector>

namespace event
{

template<typename T>
class IObserver
{
public:
    virtual ~IObserver() = default;
    virtual void OnEvent(const T& event) = 0;
};

template<typename T>
class Subject
{
public:
    Subject() = default;

    Subject(const Subject&) = delete;
    Subject& operator=(const Subject&) = delete;

    void Subscribe(IObserver<T>* observer)
    {
        std::lock_guard lock(mutex_);
        observers_.push_back(observer);
    }

    void Unsubscribe(IObserver<T>* observer)
    {
        std::lock_guard lock(mutex_);
        auto it = std::find(observers_.begin(), observers_.end(), observer);
        if (it != observers_.end())
        {
            observers_.erase(it);
        }
    }

    void Notify(const T& event)
    {
        std::vector<IObserver<T>*> snapshot;
        {
            std::lock_guard lock(mutex_);
            snapshot = observers_;
        }
        for (IObserver<T>* observer : snapshot)
        {
            observer->OnEvent(event);
        }
    }

    size_t SubscriberCount() const
    {
        std::lock_guard lock(mutex_);
        return observers_.size();
    }

private:
    std::vector<IObserver<T>*> observers_;
    mutable std::mutex mutex_;
};

} // namespace event
