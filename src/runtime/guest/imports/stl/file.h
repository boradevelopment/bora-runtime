// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/* * FileName: file.h
 * Purpose: File symbols
 */

#pragma once
#include <random>
#include "guest/wasm/WasmTools.h"
#include "networking/supervisor/codecs/FileSystem.h"
#include "networking/supervisor/codecs/Primitives.h"

class FileHostSymbols {
public:
    // Helper to resolve a 64-bit WASM offset into a real host native address
    static i32 open_file(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* caller, i64 filePath, i64 modeString) {
        u8* mem_base = WasmTools::getBaseMemoryOfModule(module);
        if (!mem_base) return -1;
        auto path = WasmTools::fromWASM<const char*>(threadInstance, module, filePath);
        auto mode = WasmTools::fromWASM<const char*>(threadInstance, module, modeString);
        auto supervisor = WasmGlobal::getInstance()->getSupervisor();
        vec8 pathBuffer;
        SupervisorCodecs::String(path).serialize(pathBuffer);
        SupervisorCodecs::String(mode).serialize(pathBuffer);
        auto message = supervisor->communicate(OpenFile, pathBuffer.data(), pathBuffer.size());
        if (message.payload.empty()) return -1;
        int id;
        DeserializeCursor cursor(message.payload);
        if (!CursorReader(cursor).read(id)) return -1;

        return id;
    }

    static i32 seek_file(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* caller, i32 handle, i64 offset, i32 position) {
        u8* mem_base = WasmTools::getBaseMemoryOfModule(module);
        if (!mem_base) return -1;
        auto supervisor = WasmGlobal::getInstance()->getSupervisor();
        vec8 buffer;
        auto writer = VectorWriter(buffer);
        writer.write(handle);
        writer.write(offset);
        writer.write(position);
        auto message = supervisor->communicate(SeekFile, buffer.data(), buffer.size());
        if (message.payload.empty()) return -1;
        int nOffset;
        DeserializeCursor cursor(message.payload);
        CursorReader(cursor).read(nOffset);
        return nOffset;
    }

    static i32 read_file(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* caller, i32 handle, i64 buf_offset, u64 size, u64 nmemb) {
        u8* mem_base = WasmTools::getBaseMemoryOfModule(module);
        if (!mem_base) return -1;
        auto supervisor = WasmGlobal::getInstance()->getSupervisor();
        vec8 buffer;
        SupervisorCodecs::FileTransfer(handle, buf_offset, size, nmemb).serialize(buffer);
        auto message = supervisor->communicate(ReadFile, buffer.data(), buffer.size());
        if (message.payload.empty()) return -1;
        int nOffset;
        DeserializeCursor cursor(message.payload);
        CursorReader(cursor).read(nOffset);
        return nOffset;
    }

    static i32 close_file(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* caller, i32 handle) {
        u8* mem_base = WasmTools::getBaseMemoryOfModule(module);
        if (!mem_base) return -1;
        auto supervisor = WasmGlobal::getInstance()->getSupervisor();
        vec8 buffer;
        VectorWriter(buffer).write(handle);
        auto message = supervisor->communicate(CloseFile, buffer.data(), buffer.size());
        if (message.payload.empty()) return -1;
        int nOffset;
        DeserializeCursor cursor(message.payload);
        CursorReader(cursor).read(nOffset);
        return nOffset;
    }

    FileHostSymbols() = default;

};
