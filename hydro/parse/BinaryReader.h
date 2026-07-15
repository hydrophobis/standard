#pragma once

#include <algorithm>
#include <cstring>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace parse
{

class BinaryReader
{
public:
    explicit BinaryReader(const std::vector<uint8_t>& data)
        : data_(data.data())
        , size_(data.size())
    {
    }

    BinaryReader(const uint8_t* data, size_t size)
        : data_(data)
        , size_(size)
    {
    }

    template<typename T>
    T Read()
    {
        Ensure(sizeof(T));
        T value;
        std::memcpy(&value, data_ + pos_, sizeof(T));
        pos_ += sizeof(T);
        return value;
    }

    template<typename T>
    T ReadBigEndian()
    {
        return ByteSwap(Read<T>());
    }

    std::string ReadString(size_t length)
    {
        Ensure(length);
        std::string out(reinterpret_cast<const char*>(data_ + pos_), length);
        pos_ += length;
        return out;
    }

    std::string ReadNullTerminatedString()
    {
        size_t start = pos_;
        while (pos_ < size_ && data_[pos_] != 0)
        {
            ++pos_;
        }
        std::string out(reinterpret_cast<const char*>(data_ + start), pos_ - start);
        if (pos_ < size_)
        {
            ++pos_;
        }
        return out;
    }

    void ReadBytes(void* destination, size_t count)
    {
        Ensure(count);
        std::memcpy(destination, data_ + pos_, count);
        pos_ += count;
    }

    std::vector<uint8_t> ReadBytes(size_t count)
    {
        Ensure(count);
        std::vector<uint8_t> out(data_ + pos_, data_ + pos_ + count);
        pos_ += count;
        return out;
    }

    void Seek(size_t position)
    {
        if (position > size_)
        {
            throw std::out_of_range("Seek out of range");
        }
        pos_ = position;
    }

    size_t Position() const
    {
        return pos_;
    }

    size_t Remaining() const
    {
        return size_ - pos_;
    }

    bool Eof() const
    {
        return pos_ >= size_;
    }

private:
    void Ensure(size_t count)
    {
        if (pos_ + count > size_)
        {
            throw std::out_of_range("Read past end of buffer");
        }
    }

    const uint8_t* data_;
    size_t size_;
    size_t pos_ = 0;
};

class BinaryWriter
{
public:
    BinaryWriter() = default;

    template<typename T>
    void Write(T value)
    {
        static_assert(std::is_trivially_copyable_v<T>, "Write requires a trivially copyable type");
        size_t offset = buffer_.size();
        buffer_.resize(offset + sizeof(T));
        std::memcpy(buffer_.data() + offset, &value, sizeof(T));
    }

    template<typename T>
    void WriteBigEndian(T value)
    {
        Write(ByteSwap(value));
    }

    void WriteBytes(const void* data, size_t count)
    {
        size_t offset = buffer_.size();
        buffer_.resize(offset + count);
        std::memcpy(buffer_.data() + offset, data, count);
    }

    void WriteString(const std::string& value)
    {
        WriteBytes(value.data(), value.size());
    }

    void WriteNullTerminatedString(const std::string& value)
    {
        WriteBytes(value.data(), value.size());
        uint8_t zero = 0;
        WriteBytes(&zero, 1);
    }

    void Clear()
    {
        buffer_.clear();
    }

    size_t Size() const
    {
        return buffer_.size();
    }

    const uint8_t* Data() const
    {
        return buffer_.data();
    }

    const std::vector<uint8_t>& Buffer() const
    {
        return buffer_;
    }

    std::vector<uint8_t> Take()
    {
        return std::move(buffer_);
    }

private:
    std::vector<uint8_t> buffer_;
};

template<typename T>
inline T ByteSwap(T value)
{
    static_assert(std::is_trivially_copyable_v<T>, "ByteSwap requires a trivially copyable type");
    uint8_t bytes[sizeof(T)];
    std::memcpy(bytes, &value, sizeof(T));
    std::reverse(bytes, bytes + sizeof(T));
    T result;
    std::memcpy(&result, bytes, sizeof(T));
    return result;
}

} // namespace parse
