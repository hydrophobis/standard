#pragma once

#include <cstdint>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace containers
{

template<typename T>
class SlotMap
{
public:
    struct Key
    {
        uint32_t Index;
        uint32_t Generation;

        bool operator==(const Key& other) const
        {
            return Index == other.Index && Generation == other.Generation;
        }

        bool operator!=(const Key& other) const
        {
            return !(*this == other);
        }

        bool Valid() const
        {
            return Index != UINT32_MAX;
        }
    };

    SlotMap() = default;

    Key Insert(T value)
    {
        uint32_t slot;
        if (!freeList_.empty())
        {
            slot = freeList_.back();
            freeList_.pop_back();
        }
        else
        {
            slot = static_cast<uint32_t>(generations_.size());
            generations_.push_back(0);
            sparseToDense_.push_back(0);
        }

        uint32_t dense = static_cast<uint32_t>(entries_.size());
        sparseToDense_[slot] = dense;
        denseToSparse_.push_back(slot);
        entries_.push_back(std::move(value));

        return Key{slot, generations_[slot]};
    }

    T& Get(Key key)
    {
        CheckKey(key);
        return entries_[sparseToDense_[key.Index]];
    }

    const T& Get(Key key) const
    {
        CheckKey(key);
        return entries_[sparseToDense_[key.Index]];
    }

    bool Contains(Key key) const
    {
        return IsValid(key);
    }

    void Erase(Key key)
    {
        if (!IsValid(key))
        {
            throw std::out_of_range("SlotMap: stale key");
        }

        uint32_t dense = sparseToDense_[key.Index];
        uint32_t lastDense = static_cast<uint32_t>(entries_.size()) - 1;

        if (dense != lastDense)
        {
            entries_[dense] = std::move(entries_.back());
            denseToSparse_[dense] = denseToSparse_[lastDense];
            sparseToDense_[denseToSparse_[dense]] = dense;
        }

        entries_.pop_back();
        denseToSparse_.pop_back();
        ++generations_[key.Index];
        freeList_.push_back(key.Index);
    }

    size_t Size() const
    {
        return entries_.size();
    }

    T* Data()
    {
        return entries_.data();
    }

    const T* Data() const
    {
        return entries_.data();
    }

    T* begin()
    {
        return entries_.data();
    }

    T* end()
    {
        return entries_.data() + entries_.size();
    }

    const T* begin() const
    {
        return entries_.data();
    }

    const T* end() const
    {
        return entries_.data() + entries_.size();
    }

private:
    bool IsValid(Key key) const
    {
        if (key.Index >= generations_.size())
        {
            return false;
        }
        return generations_[key.Index] == key.Generation;
    }

    void CheckKey(Key key) const
    {
        if (!IsValid(key))
        {
            throw std::out_of_range("SlotMap: stale or invalid key");
        }
    }

    std::vector<T> entries_;
    std::vector<uint32_t> sparseToDense_;
    std::vector<uint32_t> denseToSparse_;
    std::vector<uint32_t> generations_;
    std::vector<uint32_t> freeList_;
};

} // namespace containers
