// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: ClientInitalization.h
 * Purpose: Initializing the client through the supervisor
*/
#pragma once
#include "networking/supervisor/ISupervisorInterface.h"
#include "Primitives.h"

namespace SupervisorCodecs {
    class ClientInitalizationReply : public ISupervisorCodec
    {
    public:
        int pid = 0;

        ClientInitalizationReply() = default;
        ClientInitalizationReply(DeserializeCursor& cursor)
        {
            deserialize(cursor);
        }

    protected:
        // Serializes the class
        bool serializeFunc(vec8& buffer) const override
        {
            String("REPLY").serialize(buffer);
            VectorWriter writer(buffer);
            writer.write(pid);
            return true;
        }

        // Deserializes bytes back into its own fields
        bool deserializeFunc(DeserializeCursor& cursor) override
        {
            CursorReader reader(cursor);
            String magic(cursor);
            if (*magic != "REPLY") return false;

            reader.read(pid);
            return pid > 0;
        }
    };

    class ClientInitalization : public ISupervisorCodec
    {
    public:
        sString executablePath;
        sString currentWorkingDirectory;
        sVec<sString> boraArguments;
        sVec<sString> appArguments;

        ClientInitalization() = default;
        ClientInitalization(DeserializeCursor& cursor)
        {
            deserialize(cursor);
        }

    protected:
        // Serializes the class
        bool serializeFunc(vec8& buffer) const override
        {
            Vector<String> boraArguments_;
            Vector<String> appArguments_;
            for (const auto& boraArgument : boraArguments)
            {
                boraArguments_->emplace_back(boraArgument);
            }
            for (const auto& appArgument : appArguments)
            {
                appArguments_->emplace_back(appArgument);
            }

            return String(executablePath).serialize(buffer)
            && String(currentWorkingDirectory).serialize(buffer) && boraArguments_.serialize(buffer)
            && appArguments_.serialize(buffer);
        }

        // Deserializes bytes back into its own fields
        bool deserializeFunc(DeserializeCursor& cursor) override
        {
            executablePath = String(cursor);
            currentWorkingDirectory = String(cursor);
            auto boraArgumentsVector = Vector<String>(cursor);
            auto appArgumentsVector = Vector<String>(cursor);

            for (auto& string : *boraArgumentsVector)
            {
                boraArguments.push_back(string);
            }
            for (auto& string : *appArgumentsVector)
            {
                appArguments.push_back(string);
            }

            return !executablePath.empty() && !currentWorkingDirectory.empty();
        }
    };
}
