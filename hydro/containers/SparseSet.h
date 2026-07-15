#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace containers
{

template<typename K>
class SparseSet
{
    static_assert(std::is_integral_v<K>, "SparseSet requires an integral key type");

public:
    SparseSet() = default;

    bool Insert(K key)
    {
        EnsureSparse(static_cast<size_t>(key));
        if (sparse_[key] != UINT32_MAX)
        {
            return false;
        }
        sparse_[key] = static_cast<uint32_t>(dense_.size());
        dense_.push_back(key);
        return true;
    }

    bool Contains(K key) const
    {
        if (static_cast<size_t>(key) >= sparse_.size())
        {
            return false;
        }
        return sparse_[key] != UINT32_MAX;
    }

    void Erase(K key)
    {
        if (!Contains(key))
        {
            return;
        }

        uint32_t index = sparse_[key];
        uint32_t lastIndex = static_cast<uint32_t>(dense_.size()) - 1;
        if (index != lastIndex)
        {
            K last = dense_.back();
            dense_[index] = last;
            sparse_[last] = index;
        }
        dense_.pop_back();
        sparse_[key] = UINT32_MAX;
    }

    size_t Size() const
    {
        return dense_.size();
    }

    bool Empty() const
    {
        return dense_.empty();
    }

    void Clear()
    {
        dense_.clear();
        sparse_.clear();
    }

    auto begin()
    {
        return dense_.begin();
    }

    auto end()
    {
        return dense_.end();
    }

    auto begin() const
    {
        return dense_.begin();
    }

    auto end() const
    {
        return dense_.end();
    }

private:
    void EnsureSparse(size_t key)
    {
        if (key >= sparse_.size())
        {
            sparse_.resize(key + 1, UINT32_MAX);
        }
    }

    std::vector<K> dense_;
    std::vector<uint32_t> sparse_;
};

} // namespace containers
