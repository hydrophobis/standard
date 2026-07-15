#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace reflect
{

template<typename Base>
class Registry
{
public:
    using Factory = std::function<std::unique_ptr<Base>()>;

    Registry() = default;

    static Registry& Instance()
    {
        static Registry registry;
        return registry;
    }

    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;

    void Register(const std::string& name, Factory factory)
    {
        std::lock_guard lock(mutex_);
        factories_[name] = std::move(factory);
    }

    std::unique_ptr<Base> Create(const std::string& name) const
    {
        std::lock_guard lock(mutex_);
        auto it = factories_.find(name);
        if (it == factories_.end())
        {
            return nullptr;
        }
        return it->second();
    }

    bool Has(const std::string& name) const
    {
        std::lock_guard lock(mutex_);
        return factories_.find(name) != factories_.end();
    }

    std::vector<std::string> Names() const
    {
        std::lock_guard lock(mutex_);
        std::vector<std::string> names;
        names.reserve(factories_.size());
        for (const auto& [name, _] : factories_)
        {
            names.push_back(name);
        }
        return names;
    }

    size_t Count() const
    {
        std::lock_guard lock(mutex_);
        return factories_.size();
    }

private:
    std::unordered_map<std::string, Factory> factories_;
    mutable std::mutex mutex_;
};

} // namespace reflect
