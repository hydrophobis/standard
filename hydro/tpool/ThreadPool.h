#pragma once

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <stdexcept>

#include "../async/Async.h"

using namespace async;

namespace tpool
{

class ThreadPool
{
public:
    explicit ThreadPool(size_t threads);
    template<class F, class... Args>
    auto Enqueue(F&& f, Args&&... args)
        -> typename std::enable_if<
            !std::is_same_v<std::invoke_result_t<F, Args...>, void>,
            Handle<typename std::invoke_result_t<F, Args...>>
        >::type;
    template<class F, class... Args>
    auto Enqueue(F&& f, Args&&... args)
        -> typename std::enable_if<
            std::is_same_v<std::invoke_result_t<F, Args...>, void>,
            Handle<void>
        >::type;
    void Stop();
    ~ThreadPool();
private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;

    std::mutex queue_mutex_;
    std::condition_variable condition_;
    bool stop_;
};

inline ThreadPool::ThreadPool(size_t threads)
    : stop_(false)
{
    for (size_t i = 0; i < threads; ++i)
        workers_.emplace_back(
            [this] {
                for (;;) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex_);
                        this->condition_.wait(lock,
                            [this] { return this->stop_ || !this->tasks_.empty(); });
                        if (this->stop_ && this->tasks_.empty())
                            return;
                        task = std::move(this->tasks_.front());
                        this->tasks_.pop();
                    }
                    task();
                }
            }
        );
}

template<class F, class... Args>
auto ThreadPool::Enqueue(F&& f, Args&&... args)
    -> typename std::enable_if<
        !std::is_same_v<std::invoke_result_t<F, Args...>, void>,
        Handle<typename std::invoke_result_t<F, Args...>>
    >::type
{
    using ReturnType = typename std::invoke_result_t<F, Args...>;
    std::function<ReturnType()> task = std::bind(std::forward<F>(f), std::forward<Args>(args)...);

    auto contract = std::make_shared<Contract<ReturnType>>();
    auto handle = contract->GetHandle();

    auto wrapper = [contract, task]() {
        try {
            if constexpr (std::is_same_v<ReturnType, void>) {
                task();
                contract->Complete();
            } else {
                auto result = task();
                contract->Complete(std::move(result));
            }
        } catch (...) {
            try {
                std::rethrow_exception(std::current_exception());
            } catch (const std::exception& e) {
                contract->Fail(e.what());
            } catch (...) {
                contract->Fail("Unknown exception");
            }
        }
    };

    {
        std::unique_lock<std::mutex> lock(this->queue_mutex_);

        if (this->stop_)
            throw std::runtime_error("enqueue on stopped ThreadPool");

        tasks_.emplace([wrapper]() { wrapper(); });
    }
    this->condition_.notify_one();
    return handle;
}

template<class F, class... Args>
auto ThreadPool::Enqueue(F&& f, Args&&... args)
    -> typename std::enable_if<
        std::is_same_v<std::invoke_result_t<F, Args...>, void>,
        Handle<void>
    >::type
{
    std::function<void()> task = std::bind(std::forward<F>(f), std::forward<Args>(args)...);

    auto contract = std::make_shared<Contract<void>>();
    auto handle = contract->GetHandle();

    auto wrapper = [contract, task]() {
        try {
            task();
            contract->Complete();
        } catch (...) {
            try {
                std::rethrow_exception(std::current_exception());
            } catch (const std::exception& e) {
                contract->Fail(e.what());
            } catch (...) {
                contract->Fail("Unknown exception");
            }
        }
    };

    {
        std::unique_lock<std::mutex> lock(this->queue_mutex_);

        if (this->stop_)
            throw std::runtime_error("enqueue on stopped ThreadPool");

        tasks_.emplace([wrapper]() { wrapper(); });
    }
    this->condition_.notify_one();
    return handle;
}

inline void ThreadPool::Stop()
{
    {
        std::unique_lock<std::mutex> lock(this->queue_mutex_);
        stop_ = true;
    }
    this->condition_.notify_all();
    for (std::thread& worker : workers_)
        worker.join();
}

inline ThreadPool::~ThreadPool()
{
    Stop();
}

}