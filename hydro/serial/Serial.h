#pragma once

#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <type_traits>
#include <cstring>

namespace serial {

    template<typename T>
    typename std::enable_if<std::is_trivially_copyable<T>::value, std::string>::type
    serialize(const T& value)
    {
        std::string result;
        result.resize(sizeof(T));
        std::memcpy(result.data(), &value, sizeof(T));
        return result;
    }

    template<typename T>
    typename std::enable_if<std::is_trivially_copyable<T>::value, bool>::type
    deserialize(const std::string& data, T& out)
    {
        if (data.size() != sizeof(T))
            return false;
        std::memcpy(&out, data.data(), sizeof(T));
        return true;
    }

    template<typename T>
    auto serialize(const T& obj) -> decltype(obj.serialize())
    {
        return obj.serialize();
    }

    template<typename T>
    auto deserialize(const std::string& data, T& obj) -> decltype(obj.deserialize(data), bool())
    {
        return obj.deserialize(data);
    }

    template<typename T>
    typename std::enable_if<std::is_trivially_copyable<T>::value, std::string>::type
    serialize_vector(const std::vector<T>& vec)
    {
        std::string result;
        size_t count = vec.size();
        result.resize(sizeof(count));
        std::memcpy(result.data(), &count, sizeof(count));
        if (count > 0) {
            result.append(reinterpret_cast<const char*>(vec.data()), count * sizeof(T));
        }
        return result;
    }

    template<typename T>
    typename std::enable_if<std::is_trivially_copyable<T>::value, bool>::type
    deserialize_vector(const std::string& data, std::vector<T>& out)
    {
        if (data.size() < sizeof(size_t))
            return false;
        size_t count = 0;
        std::memcpy(&count, data.data(), sizeof(count));
        size_t expectedSize = sizeof(count) + count * sizeof(T);
        if (data.size() != expectedSize)
            return false;
        out.resize(count);
        if (count > 0) {
            std::memcpy(out.data(), data.data() + sizeof(count), count * sizeof(T));
        }
        return true;
    }

    inline std::string serialize_text(const std::string& str)
    {
        std::string result;
        size_t len = str.size();
        result.resize(sizeof(len));
        std::memcpy(result.data(), &len, sizeof(len));
        result.append(str);
        return result;
    }

    inline bool deserialize_text(const std::string& data, std::string& out)
    {
        if (data.size() < sizeof(size_t))
            return false;
        size_t len = 0;
        std::memcpy(&len, data.data(), sizeof(len));
        if (data.size() != sizeof(len) + len)
            return false;
        out.assign(data.data() + sizeof(len), len);
        return true;
    }
}