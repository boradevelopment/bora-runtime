// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: WasmRunner.h
 * Purpose: Setups a WASM module.
 */

#pragma once
#include "wasmtime.hh"
#include "TAZA.h"
#include "guest/guestImports.h"
#include "guest/wasm/WasmCommon.h"

class WasmGlobal;

class WasmModuleLoader {
 static WasmRuntimeModule* initializeModule(sSharedPointer<Logger>& logInstance, sUniquePointer<IMappedMemory>& mappedMemory, sString& appId, sString& checksum, WasmGlobal* global, sVec<u8>& vData, wasmtime_sharedmemory_t* shared_memory = nullptr, const wasmtime_global_t* globalStack = nullptr);
 static void waitForFileDescriptor(WasmGlobal* global, int fd);
 static inline wasm_limits_t appMemoryLimits;

public:
 /// Loads the WASM using the TAZA format which all bora applications standardly used.
 static const WasmRuntimeModule* loadModuleByTAZA(WasmGlobal* global, const char* tazaFileName, wasmtime_sharedmemory_t* shared_memory = nullptr, const wasmtime_global_t* globalStack = nullptr, bool isRecursed = false);
 /// Loads the WASM using the standard IO stream
 static const WasmRuntimeModule* loadModuleByFilename(WasmGlobal* linker, sString& appId, const char* filePath);
 /// Loads the WASM through memory for maybe built in WASM binaries.
 static const WasmRuntimeModule* loadModuleByMemory(WasmGlobal* linker, sString& appId, u8* data, u64 size);

 static const WasmThreadInstance* createThreadInstance(WasmGlobal* global, wasmtime_store_t* store, wasmtime_context_t* context, const WasmRuntimeModule *engine, u64 stackOffset);

};


