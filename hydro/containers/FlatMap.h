#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace containers
{

template<typename K, typename V>
class FlatMap
{
public:
    using Entry = std::pair<K, V>;
    using Iterator = typename std::vector<Entry>::iterator;
    using ConstIterator = typename std::vector<Entry>::const_iterator;

    FlatMap() = default;

    bool Insert(const K& key, const V& value)
    {
        auto it = LowerBound(key);
        if (it != entries_.end() && it->first == key)
        {
            it->second = value;
            return false;
        }
        entries_.insert(it, Entry(key, value));
        return true;
    }

    bool Emplace(K key, V value)
    {
        auto it = LowerBound(key);
        if (it != entries_.end() && it->first == key)
        {
            it->second = std::move(value);
            return false;
        }
        entries_.insert(it, Entry(std::move(key), std::move(value)));
        return true;
    }

    bool Contains(const K& key) const
    {
        auto it = LowerBound(key);
        return it != entries_.end() && it->first == key;
    }

    const V* Find(const K& key) const
    {
        auto it = LowerBound(key);
        if (it == entries_.end() || it->first != key)
        {
            return nullptr;
        }
        return &it->second;
    }

    V* Find(const K& key)
    {
        auto it = LowerBound(key);
        if (it == entries_.end() || it->first != key)
        {
            return nullptr;
        }
        return &it->second;
    }

    V& Get(const K& key)
    {
        auto it = LowerBound(key);
        if (it == entries_.end() || it->first != key)
        {
            throw std::out_of_range("FlatMap: key not found");
        }
        return it->second;
    }

    const V& Get(const K& key) const
    {
        auto it = LowerBound(key);
        if (it == entries_.end() || it->first != key)
        {
            throw std::out_of_range("FlatMap: key not found");
        }
        return it->second;
    }

    V& operator[](const K& key)
    {
        auto it = LowerBound(key);
        if (it != entries_.end() && it->first == key)
        {
            return it->second;
        }
        it = entries_.insert(it, Entry(key, V()));
        return it->second;
    }

    bool Erase(const K& key)
    {
        auto it = LowerBound(key);
        if (it == entries_.end() || it->first != key)
        {
            return false;
        }
        entries_.erase(it);
        return true;
    }

    size_t Size() const
    {
        return entries_.size();
    }

    bool Empty() const
    {
        return entries_.empty();
    }

    void Clear()
    {
        entries_.clear();
    }

    Iterator begin()
    {
        return entries_.begin();
    }

    Iterator end()
    {
        return entries_.end();
    }

    ConstIterator begin() const
    {
        return entries_.begin();
    }

    ConstIterator end() const
    {
        return entries_.end();
    }

private:
    auto LowerBound(const K& key) const
    {
        return std::lower_bound(entries_.begin(), entries_.end(), key, [](const Entry& entry, const K& k)
        {
            return entry.first < k;
        });
    }

    auto LowerBound(const K& key)
    {
        return std::lower_bound(entries_.begin(), entries_.end(), key, [](const Entry& entry, const K& k)
        {
            return entry.first < k;
        });
    }

    std::vector<Entry> entries_;
};

} // namespace containers
