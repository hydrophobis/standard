#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>

#include "Defs.h"

enum class ContractStatus {
    Pending,
    Completed,
    Failed
};

template<typename T>
struct SharedState {
    std::mutex mutex;
    std::condition_variable cv;

    ContractStatus status = ContractStatus::Pending;

    std::optional<T> value;
    std::string error;

    void (*subscriberCallback[MAX_SUBSCRIBERS])(T*, ContractStatus*) = {};
};

template<>
struct SharedState<void>
{
    std::mutex mutex;
    std::condition_variable cv;

    ContractStatus status = ContractStatus::Pending;

    std::string error;

    void (*subscriberCallback[MAX_SUBSCRIBERS])(ContractStatus*) = {};
};