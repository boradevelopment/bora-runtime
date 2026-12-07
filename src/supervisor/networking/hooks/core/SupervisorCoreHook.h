// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: SupervisorCoreHook.h
 * Purpose: Sets the core commands f
*/
#pragma once
#include "networking/supervisor/codecs/ClientInitalization.h"
#include "networking/supervisor/codecs/FileDescriptor.h"
#include "networking/supervisor/codecs/Primitives.h"
#include "supervisor/networking/hooks/HookTemplate.h"
#include "networking/supervisor/hooks/SupervisorHookRegister.h"
#include "nThread/ThreadBufferPool.h"
#include "process/ProcessFactory.h"
#include "supervisor/networking/hooks/fs/SupervisorClientFSHook.h"

class SupervisorCoreHook
{
public:
    // Sets the file descriptor for shared wasm memory
    static void set_wasm_fd(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        // there will be two different types of file descriptors sent.
        // 0 - Shared Memory FD
        // 1 - TAZA Archive FD - requires an ID inside the message.

        auto client = SupervisorGlobal::instance().getClient(clientId);
        auto session = managerInstance->getSession(clientId);
        if (!client || !session) return;

        DeserializeCursor buffer(msg.payload);
        auto reader = BufferReader(msg.payload);
        u32 type;
        if (!reader.read(type))
        {
            vec8& nBuffer = ThreadBufferPool::getScratchBuffer();
            SupervisorCodecs::String("INVALID PAYLOAD").serialize(nBuffer);
            managerInstance->reply(msg, clientId, nBuffer.data(), nBuffer.size());
            return;
        }
        if (type == SupervisorCodecs::TAZAArchiveMapping)
        {
            auto fileDescriptorInfo = SupervisorCodecs::GeneralFileDescriptor<SupervisorCodecs::TAZAArchiveMappingFileDescriptor>(buffer);
            if (!fileDescriptorInfo.fileDescriptor)
            {
                vec8& nBuffer = ThreadBufferPool::getScratchBuffer();
                SupervisorCodecs::String("INVALID PAYLOAD").serialize(nBuffer);
                managerInstance->reply(msg, clientId, nBuffer.data(), nBuffer.size());
                return;
            }

            // Get the name
            auto future = managerInstance->reply(msg, clientId);
            future.wait(); // Wait for it to get sent.

            session->disableReading = true;
            while (!session->hasStoppedReading)
            {
                // todo.
            }
            managerInstance->sendMessage(clientId, FileDescriptorNotifier);
            int fd = managerInstance->getSocket(clientId)->receive_fd();
            session->disableReading = false;

            auto& id = fileDescriptorInfo.fileDescriptor->appId;
            if (client->getAppId().empty())
            {
                client->setAppId(id);
            }

            if (id == client->getAppId())
            {
                client->setFileDescriptorArchive(fd);
            } else
            {
                client->addDependency(id, fd);
            }
        } else
        {
            auto future = managerInstance->reply(msg, clientId);
            future.wait();
            session->disableReading = true;
            while (!session->hasStoppedReading)
            {
                // todo.
            }
            managerInstance->sendMessage(clientId, FileDescriptorNotifier);
            int fd = managerInstance->getSocket(clientId)->receive_fd();
            session->disableReading = false;
            client->setFileDescriptor(fd);
        }

        managerInstance->sendMessage(clientId, FileDescriptorNotifier);
    }

    static void ping_unauthorized(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        vec8 scratchBuffer = ThreadBufferPool::getScratchBuffer();
        SupervisorCodecs::String("INVALID").serialize(scratchBuffer);
        managerInstance->reply(msg, clientId, scratchBuffer.data(), scratchBuffer.size());
    }

    static void ping(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        managerInstance->reply(msg, clientId); // reply back, we can measure it using communicate(
    }

    // Details on how the client should be made for the supervisor to authorize it.
    // The client itself is made by the supervisor for safety reasons.
    static void create_client(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        vec8 scratchBuffer = ThreadBufferPool::getScratchBuffer();
        auto client = SupervisorGlobal::instance().getClient(clientId);
        auto session = managerInstance->getSession(clientId);
        if (!client || !session) return;
        DeserializeCursor buffer(msg.payload);
        auto clientInitInfo = SupervisorCodecs::ClientInitalization();
        if (!clientInitInfo.deserialize(buffer))
        {
            SupervisorCodecs::String("INVALID_PAYLOAD").serialize(scratchBuffer);
            managerInstance->reply(msg, clientId, scratchBuffer.data(), scratchBuffer.size());
            return;
        }

        // We will need to summon a new process with the parameters while adding --authorized as a argument.
        // Since summoning processes are different in all OSes, i will use an abstracted instance of Processes and
        // Depending on the Operating System, we may just use the standard BORA executable or the subprocess executable.
        // In Windows, identification is heavily based off the raw data of the EXE file, so the subprocess executable will be neededd for the exe to have app branding
        // In MacOS, it might follow the same behavior for Windows but that will need more research.
        // In Linux, it should be a bit less based off the executable itself so a subprocess executable might not be needed
        std::error_code ec;
        ProcessSpawnConfig spawnConfig;
        spawnConfig.processName = "\"TEST\""; // BORA ID
        // The supervisor on windows will need to copy the subprocess EXE, use rescle to edit the contents of the EXE to follow the branding (logo, name etc)
        // Then it'll continue, the subprocess exe will be apart of the cache, which will be managed by the supervisor for cache cleaning in the future.
        // We are on LINUX, we will
        spawnConfig.executablePath = ProcessFactory::self()->executablePath(ec);
        spawnConfig.arguments.reserve(
        2 + clientInitInfo.boraArguments.size() + clientInitInfo.appArguments.size()
        );

        spawnConfig.arguments.emplace_back("--authorized");
        spawnConfig.arguments.insert(
            spawnConfig.arguments.end(),
            clientInitInfo.boraArguments.begin(),
            clientInitInfo.boraArguments.end()
        );
        if (!clientInitInfo.executablePath.empty())
        {
            spawnConfig.arguments.push_back(clientInitInfo.executablePath);
        }
        spawnConfig.arguments.insert(
            spawnConfig.arguments.end(),
            clientInitInfo.appArguments.begin(),
            clientInitInfo.appArguments.end()
        );

        spawnConfig.workingDirectory = clientInitInfo.currentWorkingDirectory;
        // BORA argument format -> "---authorized  [bora arguments] executable [app_arguments]:

        if (auto process = ProcessFactory::spawn(spawnConfig, ec))
        {
            SupervisorCodecs::ClientInitalizationReply reply;
            reply.pid = process->pid();
            SupervisorGlobal::instance().processes.emplace_back(std::move(process));
            reply.serialize(scratchBuffer);
            managerInstance->reply(msg, clientId, scratchBuffer.data(), scratchBuffer.size());
        } else
        {
            SupervisorCodecs::String(std::format("INVALID_CLIENT:{}", +ec.value())).serialize(scratchBuffer);
            managerInstance->reply(msg, clientId, scratchBuffer.data(), scratchBuffer.size());
        }
    }

    static void on_disconnect(i64 clientId, SupervisorSocketManager* managerInstance)
    {
        SupervisorClientFSHook::getRegistry().closeAllForClient(clientId);
        std::error_code ec;
        if (auto process = SupervisorGlobal::instance().getClient(clientId)->getProcess())
        {
            process->wait(nullptr, ec);
        }
        SupervisorGlobal::instance().removeClient(clientId);
    }

    static void on_connect_init(i64 clientId, SupervisorSocketManager* managerInstance)
    {
       // We need to confirm if the supervisor and client can collaborate properly
        const char* version = BORA_VERSION;
        auto clientVersionMessage = managerInstance->communicate(clientId, GetVersion);
        DeserializeCursor cursor(clientVersionMessage.payload);
        SupervisorCodecs::String cliVersion(cursor);
        if (*cliVersion != version)
        {
            if (auto socket = managerInstance->getSocket(clientId)) socket->close();
        } else
        {
            SupervisorGlobal::instance().addClient(clientId);
            auto client = SupervisorGlobal::instance().getClient(clientId);
            if (!client || !managerInstance->getSession(clientId)) return;

            const auto pid = managerInstance->getSession(clientId)->socket->get_pid();
            auto& processes = SupervisorGlobal::instance().processes;
            auto it = std::ranges::find_if(processes,
                   [pid](const auto& proc) {
                       return proc && proc->pid() == pid;
                   });
            if (it != processes.end())
            {
                client->setProcess(std::move(*it));
                processes.erase(it);
            }

            managerInstance->sendMessage(clientId, Connected);
        }
    }
};
