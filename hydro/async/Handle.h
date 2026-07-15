#pragma once

#include "SharedState.h"
#include "Defs.h"
#include <memory>

namespace async
{

template<typename T>
class Contract; // FD

template<typename T>
class Handle {
public:

    T Await()
    {
        std::unique_lock lock(state->mutex);

        state->cv.wait(lock, [&] {
            return state->status != ContractStatus::Pending;
        });

        if (state->status == ContractStatus::Failed) 
        {    
            std::cout << state->error << std::endl;
            throw std::runtime_error(state->error);
        }

        return *state->value;
    }

    void Subscribe(void (*callback)(T*, ContractStatus*))
    {
        for (int i = 0; i < MAX_SUBSCRIBERS; ++i)
        {
            if (state->subscriberCallback[i] == nullptr)
            {
                state->subscriberCallback[i] = callback;
                return;
            }
        }
    }

private:

    friend class Contract<T>;

    explicit Handle(std::shared_ptr<SharedState<T>> state)
        : state(state)
    {
    }

    std::shared_ptr<SharedState<T>> state;
};

template<>
class Handle<void>
{
public:
    void Await()
    {
        std::unique_lock lock(state->mutex);

        state->cv.wait(lock, [&]
        {
            return state->status != ContractStatus::Pending;
        });

        if (state->status == ContractStatus::Failed) 
        {    
            std::cout << state->error << std::endl;
            throw std::runtime_error(state->error);
        }
    }

    void Subscribe(void (*callback)(ContractStatus*))
    {
        for (int i = 0; i < MAX_SUBSCRIBERS; ++i)
        {
            if (state->subscriberCallback[i] == nullptr)
            {
                state->subscriberCallback[i] = callback;
                return;
            }
        }
    }

private:
    friend class Contract<void>;

    explicit Handle(std::shared_ptr<SharedState<void>> state)
        : state(state)
    {
    }

    std::shared_ptr<SharedState<void>> state;
};

}