// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: SupervisorClientFSHook.h
 * Purpose: Sets up the hook for the filesystem in clients.
*/
#pragma once
#include <fcntl.h>
#include <unistd.h>

#include "networking/supervisor/codecs/FileSystem.h"
#include "networking/supervisor/codecs/Primitives.h"
#include "supervisor/networking/hooks/HookTemplate.h"
#include "networking/supervisor/hooks/SupervisorHookRegister.h"
#include "nThread/ThreadBufferPool.h"

// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
- FileName: SupervisorClientFSHook.h
- Purpose: Sets up the hook for the filesystem in clients.
*/
#pragma once
#include <atomic>
#include <fcntl.h>
#include <mutex>
#include <unordered_map>
#include <unistd.h>

class SupervisorClientFSHook
{
public:
    struct FileEntry {
        int hostFd = -1;
        off_t currentOffset = 0; // Tracks POSIX-compliant file position
        bool writable = true;
    };

    struct ClientFileTable {
        u32 nextHandle = 1; // New client starts at handle 1
        std::unordered_map<u32, FileEntry> files;
    };

    struct SupervisorFileRegistry {
        std::mutex mutex;
        std::unordered_map<i64, ClientFileTable> clientTables;

        u32 registerFile(i64 clientId, int hostFd, bool writable = true) {
            std::lock_guard<std::mutex> lock(mutex);
            auto& table = clientTables[clientId];
            u32 handle = table.nextHandle++;
            table.files[handle] = FileEntry{hostFd, 0, writable};
            return handle;
        }

        bool closeFile(i64 clientId, u32 handle) {
            std::lock_guard<std::mutex> lock(mutex);
            auto clientIt = clientTables.find(clientId);
            if (clientIt == clientTables.end()) {
                return false;
            }
            auto& files = clientIt->second.files;
            auto fileIt = files.find(handle);
            if (fileIt == files.end()) {
                return false;
            }
            if (fileIt->second.hostFd >= 0) {
                close(fileIt->second.hostFd);
            }
            files.erase(fileIt);
            return true;
        }

        void closeAllForClient(i64 clientId) {
            std::lock_guard<std::mutex> lock(mutex);
            auto clientIt = clientTables.find(clientId);
            if (clientIt == clientTables.end()) {
                return;
            }
            for (auto& [handle, entry] : clientIt->second.files) {
                if (entry.hostFd >= 0) {
                    close(entry.hostFd);
                }
            }
            clientTables.erase(clientIt);
        }

        // Inherit open files from parentClientId to childClientId (e.g., on fork)
        void inheritOnFork(i64 parentClientId, i64 childClientId) {
            std::lock_guard<std::mutex> lock(mutex);
            auto parentIt = clientTables.find(parentClientId);
            if (parentIt == clientTables.end()) {
                clientTables.try_emplace(childClientId);
                return;
            }

            auto& childTable = clientTables[childClientId];
            for (const auto& [handle, entry] : parentIt->second.files) {
                int dupFd = (entry.hostFd >= 0) ? dup(entry.hostFd) : 0;
                if (dupFd >= 0) {
                    childTable.files[handle] = FileEntry{dupFd, entry.currentOffset, entry.writable};
                    if (handle >= childTable.nextHandle) {
                        childTable.nextHandle = handle + 1;
                    }
                }
            }
        }

        // Explicitly share an open file handle from ownerClientId to targetClientId.
        // Returns the new handle assigned in targetClientId, or static_cast<u32>(0) on failure.
        u32 shareFile(i64 ownerClientId, u32 ownerHandle, i64 targetClientId, bool allowWrite = true) {
            std::lock_guard<std::mutex> lock(mutex);
            auto ownerIt = clientTables.find(ownerClientId);
            if (ownerIt == clientTables.end()) {
                return static_cast<u32>(0);
            }
            auto fileIt = ownerIt->second.files.find(ownerHandle);
            if (fileIt == ownerIt->second.files.end() || fileIt->second.hostFd < 0) {
                return static_cast<u32>(0);
            }

            int dupFd = dup(fileIt->second.hostFd);
            if (dupFd < 0) {
                return static_cast<u32>(0);
            }

            auto& targetTable = clientTables[targetClientId];
            u32 targetHandle = targetTable.nextHandle++;
            bool effectiveWritable = fileIt->second.writable && allowWrite;
            targetTable.files[targetHandle] = FileEntry{dupFd, fileIt->second.currentOffset, effectiveWritable};
            return targetHandle;
        }

        // Safe value copy under lock
        bool getFileEntry(i64 clientId, u32 handle, FileEntry& outEntry) {
            std::lock_guard<std::mutex> lock(mutex);
            auto clientIt = clientTables.find(clientId);
            if (clientIt == clientTables.end()) {
                return false;
            }
            auto fileIt = clientIt->second.files.find(handle);
            if (fileIt == clientIt->second.files.end()) {
                return false;
            }
            outEntry = fileIt->second;
            return true;
        }

        void advanceOffset(i64 clientId, u32 handle, off_t bytesAdvanced) {
            std::lock_guard<std::mutex> lock(mutex);
            auto clientIt = clientTables.find(clientId);
            if (clientIt == clientTables.end()) {
                return;
            }
            auto fileIt = clientIt->second.files.find(handle);
            if (fileIt != clientIt->second.files.end()) {
                fileIt->second.currentOffset += bytesAdvanced;
            }
        }

        void setOffset(i64 clientId, u32 handle, off_t newOffset) {
            std::lock_guard<std::mutex> lock(mutex);
            auto clientIt = clientTables.find(clientId);
            if (clientIt == clientTables.end()) {
                return;
            }
            auto fileIt = clientIt->second.files.find(handle);
            if (fileIt != clientIt->second.files.end()) {
                fileIt->second.currentOffset = newOffset;
            }
        }
    };

    static SupervisorFileRegistry& getRegistry() {
        static SupervisorFileRegistry registry;
        return registry;
    }

    static void onClientFork(i64 parentClientId, i64 childClientId) {
        getRegistry().inheritOnFork(parentClientId, childClientId);
    }

    static u32 shareFileWithClient(i64 ownerClientId, u32 ownerHandle, i64 targetClientId, bool allowWrite = true) {
        return getRegistry().shareFile(ownerClientId, ownerHandle, targetClientId, allowWrite);
    }

    static void open_file(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        auto client = SupervisorGlobal::instance().getClient(clientId);
        if (!client) return;
        vec8& buffer = ThreadBufferPool::getScratchBuffer();

        // todo: get permission, for now, don't check just get file
        DeserializeCursor cursor(msg.payload);
        auto path = SupervisorCodecs::String(cursor);
        auto mode = SupervisorCodecs::String(cursor);

        // We will need to resolve the path which could be relative or full to a full path in order to check with the permission system
        std::error_code ec;
        fs::path resolvedPath = fs::weakly_canonical(fs::path(*path), ec);
        if (ec)
        {
            SupervisorCodecs::File().serialize(buffer);
            managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
            return;
        }

        int host_fd = open(resolvedPath.c_str(), O_RDWR | O_CREAT, 0666);
        if (host_fd < 0) {
            SupervisorCodecs::File().serialize(buffer);
            managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
            return;
        }

        u32 supervisorHandle = getRegistry().registerFile(clientId, host_fd, true);
        auto spFile = SupervisorCodecs::File();
        spFile.handle = supervisorHandle;
        spFile.serialize(buffer);
        managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
    }

    static void close_file(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        auto client = SupervisorGlobal::instance().getClient(clientId);
        if (!client) return;
        if (msg.payload.empty())
        {
            managerInstance->reply(msg, clientId);
            return;
        }

        u32 handle;
        DeserializeCursor cursor(msg.payload);
        CursorReader(cursor).read(handle);
        if (!getRegistry().closeFile(clientId, handle)) {
            managerInstance->reply(msg, clientId);
            return;
        }

        vec8& buffer = ThreadBufferPool::getScratchBuffer();
        VectorWriter(buffer).write(0);
        managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
    }

    static void seek_file(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        auto client = SupervisorGlobal::instance().getClient(clientId);
        if (!client) return;

        if (msg.payload.empty())
        {
            managerInstance->reply(msg, clientId);
            return;
        }

        u32 handle;
        i32 position; // POSITION corresponds to POSIX whence (SEEK_SET, SEEK_CUR, SEEK_END)
        i64 offset;

        DeserializeCursor cursor(msg.payload);
        auto reader = CursorReader(cursor);
        reader.read(handle);
        reader.read(offset);
        reader.read(position);

        FileEntry fileEntry;
        if (!getRegistry().getFileEntry(clientId, handle, fileEntry)) {
            managerInstance->reply(msg, clientId);
            return;
        }

        off_t newOffset = lseek(fileEntry.hostFd, offset, position);
        if (newOffset == static_cast<off_t>(-1)) {
            managerInstance->reply(msg, clientId);
            return;
        }

        getRegistry().setOffset(clientId, handle, newOffset);
        vec8& buffer = ThreadBufferPool::getScratchBuffer();
        VectorWriter(buffer).write(newOffset);
        managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
    }

    static void read_file(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        auto client = SupervisorGlobal::instance().getClient(clientId);
        if (!client) return;

        DeserializeCursor cursor(msg.payload);
        auto fileReadInstructions = SupervisorCodecs::FileTransfer(cursor);
        FileEntry fileEntry;
        if (!getRegistry().getFileEntry(clientId, fileReadInstructions.handle, fileEntry)) {
            managerInstance->reply(msg, clientId);
            return;
        }

        u8* shared_mem_base = client->getWasmMemoryMapping()->getData();
        void* target_dest = shared_mem_base + fileReadInstructions.offset;
        size_t totalBytesToRead = fileReadInstructions.size * fileReadInstructions.nmemb;
        ssize_t bytesRead = pread(fileEntry.hostFd, target_dest, totalBytesToRead, fileEntry.currentOffset);
        if (bytesRead > 0) {
            getRegistry().advanceOffset(clientId, fileReadInstructions.handle, bytesRead);
        }

        vec8& buffer = ThreadBufferPool::getScratchBuffer();
        VectorWriter(buffer).write(bytesRead);
        managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
    }

    static void write_file(i64 clientId, const SupervisorMessage& msg, SupervisorSocketManager* managerInstance)
    {
        auto client = SupervisorGlobal::instance().getClient(clientId);
        if (!client) return;

        // Matches ReadFile codec layout: 4-byte handle, 8-byte wasm offset, size, nmemb
        DeserializeCursor cursor(msg.payload);
        auto fileWriteInstructions = SupervisorCodecs::FileTransfer(cursor);
        FileEntry fileEntry;
        if (!getRegistry().getFileEntry(clientId, fileWriteInstructions.handle, fileEntry) || !fileEntry.writable) {
            vec8& buffer = ThreadBufferPool::getScratchBuffer();
            VectorWriter(buffer).write(static_cast<ssize_t>(-1));
            managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
            return;
        }

        auto mapping = client->getWasmMemoryMapping();
        if (!mapping || !mapping->getData()) {
            vec8& buffer = ThreadBufferPool::getScratchBuffer();
            VectorWriter(buffer).write(static_cast<ssize_t>(-1));
            managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
            return;
        }

        const u8* shared_mem_base = mapping->getData();
        const void* source_src = shared_mem_base + fileWriteInstructions.offset;
        size_t totalBytesToWrite = fileWriteInstructions.size * fileWriteInstructions.nmemb;

        ssize_t bytesWritten = pwrite(fileEntry.hostFd, source_src, totalBytesToWrite, fileEntry.currentOffset);
        if (bytesWritten > 0) {
            getRegistry().advanceOffset(clientId, fileWriteInstructions.handle, bytesWritten);
        }

        vec8& buffer = ThreadBufferPool::getScratchBuffer();
        VectorWriter(buffer).write(bytesWritten);
        managerInstance->reply(msg, clientId, buffer.data(), buffer.size());
    }
};