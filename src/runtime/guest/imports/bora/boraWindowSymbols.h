#pragma once
#include "nWindow/bnUserWindow.h"

class BoraWindowSymbols {
public:
 static inline std::unordered_map<int, bnUserWindow*> windows;

 static void windowCommandHookInit();
 static u64 createWindow(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* moduleCaller, u64 configuration_ptr, u64 idk);
 static u64 runWindow(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* moduleCaller,  u64 window_ptr);
 static u64 closeWindow(const WasmRuntimeModule* module, const WasmThreadInstance* threadInstance, wasmtime_caller_t* moduleCaller,  u64 window_ptr);
};
