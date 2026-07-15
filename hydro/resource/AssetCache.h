#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

namespace resource
{

template<typename Key, typename Asset, typename Hash = std::hash<Key>>
class AssetCache
{
public:
    explicit AssetCache(std::size_t maxSize)
        : maxSize_(maxSize)
    {
    }

    void SetMaxSize(std::size_t maxSize)
    {
        std::lock_guard lock(mutex_);
        if (maxSize < maxSize_)
        {
            while (entries_.size() > maxSize)
            {
                EvictLeastRecentlyUsed();
            }
        }
        maxSize_ = maxSize;
    }

    std::shared_ptr<Asset> GetOrLoad(const Key& key, std::function<std::shared_ptr<Asset>(const Key&)> loader)
    {
        std::lock_guard lock(mutex_);
        auto it = index_.find(key);
        if (it != index_.end())
        {
            it->second->MoveToFront(entries_);
            return it->second->Asset;
        }

        std::shared_ptr<Asset> asset = loader(key);
        if (asset == nullptr)
        {
            return nullptr;
        }

        while (entries_.size() >= maxSize_)
        {
            EvictLeastRecentlyUsed();
        }

        entries_.emplace_front(key, asset);
        index_[key] = entries_.begin();
        return asset;
    }

    void Put(const Key& key, std::shared_ptr<Asset> asset)
    {
        if (asset == nullptr)
        {
            return;
        }

        std::lock_guard lock(mutex_);
        auto it = index_.find(key);
        if (it != index_.end())
        {
            it->second->Asset = asset;
            it->second->MoveToFront(entries_);
            return;
        }

        while (entries_.size() >= maxSize_)
        {
            EvictLeastRecentlyUsed();
        }

        entries_.emplace_front(key, asset);
        index_[key] = entries_.begin();
    }

    std::shared_ptr<Asset> Find(const Key& key)
    {
        std::lock_guard lock(mutex_);
        auto it = index_.find(key);
        if (it == index_.end())
        {
            return nullptr;
        }
        it->second->MoveToFront(entries_);
        return it->second->Asset;
    }

    bool Erase(const Key& key)
    {
        std::lock_guard lock(mutex_);
        auto it = index_.find(key);
        if (it == index_.end())
        {
            return false;
        }
        entries_.erase(it->second);
        index_.erase(it);
        return true;
    }

    void Clear()
    {
        std::lock_guard lock(mutex_);
        entries_.clear();
        index_.clear();
    }

    std::size_t Size() const
    {
        std::lock_guard lock(mutex_);
        return entries_.size();
    }

    bool Exists(const Key& key) const
    {
        std::lock_guard lock(mutex_);
        return index_.find(key) != index_.end();
    }

private:
    struct Entry
    {
        Key Key;
        std::shared_ptr<Asset> Asset;

        Entry(const Key& key, std::shared_ptr<Asset> asset)
            : Key(key)
            , Asset(std::move(asset))
        {
        }

        void MoveToFront(std::list<Entry>& list)
        {
            list.splice(list.begin(), list, list.iterator_to(*this));
        }
    };

    void EvictLeastRecentlyUsed()
    {
        if (entries_.empty())
        {
            return;
        }
        Entry& entry = entries_.back();
        index_.erase(entry.Key);
        entries_.pop_back();
    }

    std::list<Entry> entries_;
    std::unordered_map<Key, typename std::list<Entry>::iterator, Hash> index_;
    std::size_t maxSize_;
    mutable std::mutex mutex_;
};

} // namespace resource
