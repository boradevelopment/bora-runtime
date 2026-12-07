// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "WasmtimeInitalizer.h"

#include "WasmGlobal.h"
#include "wasmtime.hh"
#include "guest/imports/stl/thread.h"
#include "process/ProcessFactory.h"
#include "terminal/TerminalFactory.h"

bool WasmtimeInitalizer::Init()
{
    wasm_config_t *config = wasm_config_new();
    if (!config) {
        fprintf(stderr, "Failed to create Wasmtime configuration.\n");
        return false;
    }

    wasmtime_config_cranelift_opt_level_set(config, WASMTIME_OPT_LEVEL_SPEED);
    wasmtime_config_wasm_simd_set(config, true);
    wasmtime_config_wasm_memory64_set(config, true);
    wasmtime_config_wasm_threads_set(config, true);
    wasmtime_config_shared_memory_set(config, true);
    wasmtime_config_async_stack_size_set(config, 1 * 1024 * 1024);
    wasmtime_config_max_wasm_stack_set(config, 1 * 1024 * 1024);
    wasmtime_config_epoch_interruption_set(config, true);
    wasmtime_config_wasm_component_model_async_set(config, true);
    wasm_engine_t *engine = nullptr;
    if (AppParam::has("debug"))
    {
        wasmtime_config_guest_debug_set(config, true);
        wasmtime_config_cranelift_opt_level_set(config, WASMTIME_OPT_LEVEL_NONE);
        wasmtime_config_debug_info_set(config, true);
        wasmtime_config_native_unwind_info_set(config, true);
        global.enableDebugging(config, "127.0.0.1:12345");
        engine = global.getEngine();
    } else
    {
        engine = wasm_engine_new_with_config(config);
        if (!engine) {
            fprintf(stderr, "Failed to initialize Wasmtime engine.\n");
            return false;
        }
    }

    wasmtime_store_t *store = wasmtime_store_new(engine, nullptr, nullptr);
    if (!store) {
        fprintf(stderr, "Failed to create Wasmtime store.\n");
        wasm_engine_delete(engine);
        return false;
    }
    wasmtime_store_epoch_deadline_callback(store, BoraThreadSymbols::stub_epoch_callback, nullptr, nullptr); // stub
    wasmtime_context_t *context = wasmtime_store_context(store);

    global = std::move(WasmGlobal(context, engine, store));
    if (AppParam::has("debug"))
    {
        wasmtime_context_epoch_deadline_async_yield_and_update(context, 1);
    }
#ifdef NDEBUG
    if (AppParam::has("noseperateterminal"))
    {
#endif
        global.terminal = TerminalFactory::openTerminal(ProcessFactory::self()->pid());
        if (!global.terminal) return false;
#ifdef NDEBUG
    }
#endif
    wasi_config_t *wasi_config = wasi_config_new();
    wasi_config_inherit_stdout(wasi_config);
    wasi_config_inherit_stderr(wasi_config);
    wasi_config_inherit_stdin(wasi_config);
    wasi_config_preopen_dir(wasi_config, "./", "./", WASMTIME_WASI_DIR_PERMS_READ | WASMTIME_WASI_DIR_PERMS_WRITE, WASMTIME_WASI_FILE_PERMS_READ | WASMTIME_WASI_FILE_PERMS_WRITE);
    wasmtime_store_limiter(store, INT64_MAX, -1, -1, -1, -1);
    wasmtime_error_t *error = wasmtime_context_set_wasi(context, wasi_config);
    if (error != nullptr) {
        std::cerr << "Failed to set WASI configuration.\n";
        global.destroy();
        wasmtime_error_delete(error);
        return false;
    }

    auto message = global.getSupervisor()->communicate(Ping);
    if (!message.payload.empty())
    {
        LOG_ERROR_VERBOSE(global.getLogger(), 1) << "WE ARE NOT UNAUTHORIZED!!!";
        return false;
    }
    return true;
}
