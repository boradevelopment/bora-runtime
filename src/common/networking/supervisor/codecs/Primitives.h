// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: Primitives.h
 * Purpose: Basic low level data payloads
*/
#pragma once
#include "networking/supervisor/ISupervisorInterface.h"

namespace SupervisorCodecs {

    template <typename K, typename V>
        requires std::derived_from<K, ISupervisorCodec> &&
                 std::derived_from<V, ISupervisorCodec> &&
                 std::default_initializable<K> &&
                 std::default_initializable<V>
    class Map : public ISupervisorCodec
    {
    public:
        using KeyType = K;
        using ValueType = V;
        using ContainerType = std::map<K, V>;

        ContainerType payload;

        Map() = default;
        explicit Map(ContainerType items) : payload(std::move(items)) {}
        explicit Map(DeserializeCursor& cursor)
        {
            deserialize(cursor);
        }

        ContainerType* operator->() noexcept { return &payload; }
        const ContainerType* operator->() const noexcept { return &payload; }

        ContainerType& operator*() noexcept { return payload; }
        const ContainerType& operator*() const noexcept { return payload; }

        operator ContainerType&() noexcept { return payload; }
        operator const ContainerType&() const noexcept { return payload; }

        [[nodiscard]] size_t size() const noexcept { return payload.size(); }
        [[nodiscard]] bool empty() const noexcept { return payload.empty(); }

    protected:
        bool serializeFunc(vec8& buffer) const override
        {
            const u64 count = static_cast<uint64_t>(payload.size());
            VectorWriter writer(buffer);
            writer.write(count);

            for (const auto& [key, value] : payload)
            {
                if (!key.serialize(buffer) || !value.serialize(buffer))
                {
                    return false;
                }
            }
            return true;
        }

        bool deserializeFunc(DeserializeCursor& cursor) override
        {
            payload.clear();

            CursorReader reader(cursor);
            uint64_t count = 0;
            if (!reader.read(count))
            {
                return false;
            }

            // Each key + value pair needs at least 2 bytes on the wire
            if (count > cursor.remaining() / 2)
            {
                return false;
            }

            for (uint64_t i = 0; i < count; ++i)
            {
                K key;
                V value;
                if (!key.deserialize(cursor) || !value.deserialize(cursor))
                {
                    payload.clear();
                    return false;
                }

                payload.insert_or_assign(std::move(key), std::move(value));
            }

            return true;
        }
    };

    template <typename T>
    requires std::derived_from<T, ISupervisorCodec> && std::default_initializable<T>
    class Vector : public ISupervisorCodec
    {
    public:
        using ElementType = T;
        using ContainerType = sVec<ElementType>;

        ContainerType payload;

        Vector() = default;
        explicit Vector(ContainerType items) : payload(std::move(items)) {}
        explicit Vector(DeserializeCursor& cursor)
        {
            deserialize(cursor);
        }

        ContainerType* operator->() noexcept { return &payload; }
        const ContainerType* operator->() const noexcept { return &payload; }

        ContainerType& operator*() noexcept { return payload; }
        const ContainerType& operator*() const noexcept { return payload; }

        operator ContainerType&() noexcept { return payload; }
        operator const ContainerType&() const noexcept { return payload; }

        [[nodiscard]] size_t size() const noexcept { return payload.size(); }
        [[nodiscard]] bool empty() const noexcept { return payload.empty(); }

    protected:
        bool serializeFunc(vec8& buffer) const override
        {
            const u64 count = static_cast<u64>(payload.size());
            VectorWriter writer(buffer);
            writer.write(count);

            for (const T& item : payload)
            {
                if (!item.serialize(buffer))
                {
                    return false;
                }
            }

            return true;
        }

        bool deserializeFunc(DeserializeCursor& cursor) override
        {
            payload.clear();

            CursorReader reader(cursor);
            uint64_t count = 0;
            if (!reader.read(count))
            {
                return false;
            }

            // Guard against bogus counts exceeding remaining bytes or available memory
            if (count > cursor.remaining())
            {
                return false;
            }

            payload.reserve(static_cast<size_t>(count));
            for (uint64_t i = 0; i < count; ++i)
            {
                T element;
                if (!element.deserialize(cursor))
                {
                    payload.clear();
                    return false;
                }
                payload.push_back(std::move(element));
            }

            return true;
        }
    };

    class String : public ISupervisorCodec
    {
    public:
        sString payload;

        String() = default;
        String(sString payload) : payload(std::move(payload)) {}
        String(DeserializeCursor& cursor)
        {
            deserialize(cursor);
        }

        sString* operator->() { return &payload; }
        const sString* operator->() const { return &payload; }

        sString& operator*() { return payload; }
        const std::string& operator*() const { return payload; }

        operator sString&() { return payload; }
        operator const sString&() const { return payload; }

    protected:
        // Serializes the class
        bool serializeFunc(vec8& buffer) const override
        {
            u64 payloadLen = payload.size();
            VectorWriter writer(buffer);
            writer.write(payloadLen);
            if (payloadLen > 0) {
                writer.writeBytes(payload.data(), payloadLen);
            }

            return true;
        }

        // Deserializes bytes back into its own fields
        bool deserializeFunc(DeserializeCursor& cursor) override
        {
            CursorReader reader(cursor);
            u64 payloadLen = 0;
            if (!reader.read(payloadLen)) return false;
            if (cursor.remaining() < payloadLen) {
                return false; // Truncated buffer
            }

            payload.resize(payloadLen);
            if (payloadLen > 0) {
                if (!reader.readBytes(payload.data(), payloadLen)) {
                    return false;
                }
            }
            return true;
        }
    };
}
