#pragma once

#include "Handle.h"

namespace async
{

template<typename T>
class Contract {
public:

    Contract()
        : state(std::make_shared<SharedState<T>>())
    {
    }


    Handle<T> GetHandle()
    {
        return Handle<T>(state);
    }


    void Complete(T value)
    {
        {
            std::lock_guard lock(state->mutex);

            if (state->status != ContractStatus::Pending)
                throw std::runtime_error("Already completed");

            state->value = std::move(value);
            state->status = ContractStatus::Completed;
        }

        for (int i = 0; i < MAX_SUBSCRIBERS; ++i)
        {
            if (state->subscriberCallback[i] != nullptr)
            {
                state->subscriberCallback[i](state->value.has_value() ? &(*state->value) : nullptr, &state->status);
            }
        }

        state->cv.notify_all();
    }


    void Fail(std::string error)
    {
        {
            std::lock_guard lock(state->mutex);

            if (state->status != ContractStatus::Pending)
                throw std::runtime_error("Already completed");

            state->error = std::move(error);
            state->status = ContractStatus::Failed;
        }

        state->cv.notify_all();
    }


private:

    std::shared_ptr<SharedState<T>> state;
};

template<>
class Contract<void>
{
public:
    Contract()
        : state(std::make_shared<SharedState<void>>())
    {
    }

    Handle<void> GetHandle()
    {
        return Handle<void>(state);
    }

    void Complete()
    {
        {
            std::lock_guard lock(state->mutex);

            if (state->status != ContractStatus::Pending)
            {
                throw std::runtime_error("Already completed");
            }

            state->status = ContractStatus::Completed;
        }

        for (int i = 0; i < MAX_SUBSCRIBERS; ++i)
        {
            if (state->subscriberCallback[i] != nullptr)
            {
                state->subscriberCallback[i](&state->status);
            }
        }

        state->cv.notify_all();
    }

    void Fail(std::string error)
    {
        {
            std::lock_guard lock(state->mutex);

            if (state->status != ContractStatus::Pending)
            {
                throw std::runtime_error("Already completed");
            }

            state->error = std::move(error);
            state->status = ContractStatus::Failed;
        }

        state->cv.notify_all();
    }

private:
    std::shared_ptr<SharedState<void>> state;
};

}