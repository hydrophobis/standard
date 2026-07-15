#pragma once

#include <atomic>
#include <cstddef>

namespace resource
{

class RefCounted
{
public:
    RefCounted() = default;

    RefCounted(const RefCounted&) = delete;
    RefCounted& operator=(const RefCounted&) = delete;

    virtual ~RefCounted() = default;

    void AddRef()
    {
        count_.fetch_add(1, std::memory_order_relaxed);
    }

    void Release()
    {
        if (count_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            delete this;
        }
    }

    std::size_t UseCount() const
    {
        return count_.load(std::memory_order_relaxed);
    }

private:
    std::atomic<std::size_t> count_{0};
};

template<typename T>
class IntrusivePtr
{
public:
    IntrusivePtr() noexcept = default;

    IntrusivePtr(std::nullptr_t) noexcept {}

    explicit IntrusivePtr(T* ptr) noexcept
        : ptr_(ptr)
    {
        if (ptr_ != nullptr)
        {
            ptr_->AddRef();
        }
    }

    IntrusivePtr(const IntrusivePtr& other) noexcept
        : ptr_(other.ptr_)
    {
        if (ptr_ != nullptr)
        {
            ptr_->AddRef();
        }
    }

    IntrusivePtr(IntrusivePtr&& other) noexcept
        : ptr_(other.ptr_)
    {
        other.ptr_ = nullptr;
    }

    IntrusivePtr& operator=(const IntrusivePtr& other) noexcept
    {
        if (ptr_ != other.ptr_)
        {
            if (other.ptr_ != nullptr)
            {
                other.ptr_->AddRef();
            }
            if (ptr_ != nullptr)
            {
                ptr_->Release();
            }
            ptr_ = other.ptr_;
        }
        return *this;
    }

    IntrusivePtr& operator=(IntrusivePtr&& other) noexcept
    {
        if (this != &other)
        {
            Reset();
            ptr_ = other.ptr_;
            other.ptr_ = nullptr;
        }
        return *this;
    }

    ~IntrusivePtr()
    {
        Reset();
    }

    void Reset(T* ptr = nullptr) noexcept
    {
        if (ptr_ != nullptr)
        {
            ptr_->Release();
        }
        ptr_ = ptr;
    }

    T* Get() const noexcept
    {
        return ptr_;
    }

    T& operator*() const noexcept
    {
        return *ptr_;
    }

    T* operator->() const noexcept
    {
        return ptr_;
    }

    explicit operator bool() const noexcept
    {
        return ptr_ != nullptr;
    }

private:
    T* ptr_ = nullptr;
};

template<typename T, typename... Args>
IntrusivePtr<T> MakeIntrusive(Args&&... args)
{
    return IntrusivePtr<T>(new T(std::forward<Args>(args)...));
}

} // namespace resource
