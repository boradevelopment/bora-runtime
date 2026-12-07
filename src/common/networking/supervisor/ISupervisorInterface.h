// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: ISupervisorInterface.h
 * Purpose: Holds common interfaces for both runtime and supervisor
*/
#pragma once
#include <cstring>
#include <utility>
#include "../BufferRW.h"
#include "nNetworking/IDomainSocket.h"
#include "ISupervisorCommands.h"

#ifdef __DARWIN__
inline const char* SUPERVISOR_SOCK_DIRECTORY = "/var/run/bora";
#elif defined(__linux__)
inline const char* SUPERVISOR_SOCK_DIRECTORY = "/var/run/bora";
#else
inline const char* SUPERVISOR_SOCK_DIRECTORY = "C:\\ProgramData\\bora";
#endif

class ISupervisorCodec
{
public:
    virtual ~ISupervisorCodec() = default;
    /**
     * Non-virtual wrapper for serializing the message object into a byte vector, including any necessary
     * length headers or formatting required for transmission.
     *
     * @param buffer Reference to the destination vector where bytes will be written.
     *               The vector is resized internally to fit the serialized data.
     * @return true on successful serialization, false otherwise.
     */
    bool serialize(vec8& buffer) const
    {
        return serializeFunc(buffer);
    };

    /**
     * Non-virtual wrapper for deserializing the message from a byte span.
     * This avoids virtual function default argument warnings while forwarding
     * the call to the protected implementation.
     *
     * @param cursor A struct with a offset and the data to know what to read.
     * @return true if deserialization succeeded, false if the buffer was truncated or malformed.
     */
    bool deserialize(DeserializeCursor& cursor) // fix for default arguments in virtual warnings
    {
        return deserializeFunc(cursor);
    }

    /**
      * Non-virtual wrapper for deserializing the message from a byte span.
      * This avoids virtual function default argument warnings while forwarding
      * the call to the protected implementation. This will create a temporary cursor, this will NOT update your offset.
      *
      * @param data The span of data to deserialize
      * @return true if deserialization succeeded, false if the buffer was truncated or malformed.
      */
    bool deserialize(std::span<const u8> data) // fix for default arguments in virtual warnings
    {
        DeserializeCursor cursor(data);
        return deserializeFunc(cursor);
    }

    /**
      * Non-virtual wrapper for deserializing the message from a byte span.
      * This avoids virtual function default argument warnings while forwarding
      * the call to the protected implementation. This will create a temporary cursor, this will update your offset
      * for you but it's recommanded to use the cursor struct instead.
      *
      * @param data The span of data to deserialize
      * @param offset The offset you will set, it will get automatically updated for you
      * @return true if deserialization succeeded, false if the buffer was truncated or malformed.
      */
    bool deserialize(std::span<const u8> data, size_t& offset) // fix for default arguments in virtual warnings
    {
        DeserializeCursor cursor(data, offset);
        bool result = deserializeFunc(cursor);
        offset = cursor.offset;
        return result;
    }

protected:
    virtual bool deserializeFunc(DeserializeCursor& cursor) = 0;
    virtual bool serializeFunc(vec8& buffer) const = 0;
};

struct SupervisorMessage : ISupervisorCodec {
    static u32 Magic()
    {
        return 0x42524F53; // "BROS"
    }

    u32 commandType = 0;
    u64 requestId = 0; // Used to match responses to requests
    vec8 payload;
protected:
    bool serializeFunc(vec8& buffer) const override
    {
        u32 payloadSize = static_cast<u32>(payload.size());

        VectorWriter writer(buffer);
        writer.write(commandType);
        writer.write(requestId);

        writer.write(payloadSize);
        if (payloadSize > 0) {
            writer.writeBytes(payload.data(), payloadSize);
        }

        return true;
    }

    bool deserializeFunc(DeserializeCursor& buffer) override
    {
        CursorReader reader(buffer);

        if (!reader.read(commandType))
        {
            return false;
        }
        if (!reader.read(requestId))
        {
            return false;
        }

        if (commandType == 0 && requestId == 0)
        {
            return false;
        }

        u32 payloadSize = 0;
        if (!reader.read(payloadSize)) return false;
        payload.resize(payloadSize);
        if (payloadSize > 0) {
            if (!reader.readBytes(payload.data(), payloadSize)) {
                return false; // Buffer was truncated - invalid.
            }
        }


        if (buffer.remaining() > 0)
        {
            LOG_WARN(LogManager::instance().getLogger("bora.networking")) << "Buffer is bigger than needed";
        }

        return true;
    }
};

class SupervisorPacketReader {
public:
    SupervisorPacketReader(IDomainSocket* socket)
        : socket_(socket), headBuffer_(4) {}

    // Tries to read the next complete message.
    // Returns true if a message was successfully read, false on disconnect/error.
    bool pollAndReadMessage(SupervisorMessage& outMsg) {
        if (size == 0)
        {
            if (headBuffer_.size() != sizeof(u32)) headBuffer_.resize(sizeof(u32));
            auto recv = socket_->receive(headBuffer_.data(), sizeof(u32));
            if (recv != sizeof(u32) || headBuffer_.size() != sizeof(u32)) return false; // NOT AN U32 value
            DeserializeCursor buffer(headBuffer_);
            CursorReader(buffer).read(size);
            if (size == 0)
            {
                headBuffer_.clear();
                return false;
            }
            headBuffer_.clear();
        }

        // If we don't have the data yet because of timeout, we should ensure we can still get it back.
        if (bodyBuffer_.size() != size) bodyBuffer_.resize(size);
        auto recv = socket_->receive(bodyBuffer_.data(), size);
        if (recv == 0) return false;

        if (recv != size)
        {
            bodyBuffer_.clear();
            return false;
        }

        bool success = outMsg.deserialize(bodyBuffer_);
        size = 0;
        bodyBuffer_.clear();

        return success;
    }

private:
    IDomainSocket* socket_;
    u32 size = 0;
    vec8 headBuffer_;   // Accumulates the rest of the packet body
    vec8 bodyBuffer_;   // Accumulates the rest of the packet body
};
