// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
// Main Function for a regular runtime process
#include "__runtime_main.h"
#include "TAZA.h"
#include <stdlib.h>
#include <string.h>
#include "wasmtime.hh"
#include "guest/wasm/WasmModuleLoader.h"
#include "guest/imports/bora/Commands.h"
#include "guest/imports/stl/thread.h"
#include "logging/LogManager.h"
#include "host/common/nWindow/bnMessageBox.h"
#include "host/common/nWindow/bnUserWindow.h"
#include "tools/AppParam.h"
#include "tools/CPUInfo.h"
#include "guest/wasm/WasmGlobal.h"
#include "guest/wasm/WasmtimeInitalizer.h"
#include "networking/supervisor/codecs/ClientInitalization.h"
#include "networking/supervisor/hooks/SupervisorHookRegister.h"
#include "nNetworking/DomainSocketFactory.h"
#include "nNetworking/IDomainSocket.h"
#include "process/ProcessFactory.h"
#include "terminal/TerminalFactory.h"

REGISTER_PARAM(authorized)
REGISTER_PARAM(noseperateterminal)

#if __linux__
#include <dlfcn.h>
#endif

// gdb debugging does not return WASI code properly...
const int app_instance_main(wasmtime_context_t* context, const WasmRuntimeModule* module_inst)
{
    wasmtime_extern_t item;
    bool found = wasmtime_instance_export_get(context, &module_inst->mainThread.instance, "_start", 6, &item);

    if (!found || item.kind != WASMTIME_EXTERN_FUNC) {
        found = wasmtime_instance_export_get(context, &module_inst->mainThread.instance, "main", 4, &item);
    }
    if (!found || item.kind != WASMTIME_EXTERN_FUNC) {
        std::cerr << "Could not find _start or main function inside instance!\n";
        return 2;
    }

    wasmtime_func_t entry_func = item.of.func;
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error = nullptr;
    if (WasmGlobal::getInstance()->getDebugging()) error = bwasmtime_gdb_call_func(WasmGlobal::getInstance()->getDebugServer(), WasmGlobal::getInstance()->getStore(), &entry_func, nullptr, 0, nullptr, nullptr, 0);
    else error = wasmtime_func_call(context, &entry_func, nullptr, 0, nullptr, 0, &trap);

    if (error == nullptr && trap == nullptr) {
        printf("Guest returned: 0\n");
        return 0;
    }

    if (error != nullptr) {
        int exit_code = 0;
        // Wasmtime packages WASI exit calls into standard engine errors
        if (wasmtime_error_exit_status(error, &exit_code)) {
            wasmtime_error_delete(error);
            return exit_code;
        }

        // It wasn't a standard exit; it was a physical engine execution failure
        wasm_name_t msg;
        wasmtime_error_message(error, &msg);
        std::cerr << "Wasmtime execution engine error: " << std::string(msg.data, msg.size) << "\n";
        wasm_name_delete(&msg);
        wasmtime_error_delete(error);
        return 3;
    }

        if (trap != nullptr) {
            wasm_name_t msg;
            wasm_trap_message(trap, &msg);
            std::cerr << "Wasm execution trapped! Call Stack:\n" << std::string(msg.data, msg.size) << "\n";

            // 1. Log Memory Base & Table Base for dynamic libraries
            wasmtime_val_t mem_base_ext;
            wasmtime_val_t stack_ptr_ext;

            wasmtime_global_get(context, &module_inst->mainThread.globalMemoryBase, &mem_base_ext);
            i64 mem_base = mem_base_ext.of.i64;
            std::cerr << "   [Debug State] __memory_base = " << mem_base << "\n";

            wasmtime_global_get(context, &module_inst->mainThread.globalStack, &stack_ptr_ext);
            i64 stackPtr = stack_ptr_ext.of.i64;
            std::cerr << "   [Debug State] stackPtr = " << stackPtr << "\n";

            wasm_name_delete(&msg);
            wasm_trap_delete(trap);
            return 3;
        }

    return 3;
}

#include "host/common/nWindow/bnWindow.h"
#include "host/common/nWindow/devBnLogoWindow.h"
#include "host/common/nWindow/bnWindowTitlebar.h"
static void updateFunction(bnUserWindow* window, void* userObject, unsigned int msg, uintptr_t wParam, intptr_t lParam) {
if (msg == ON_UPDATE){
    // std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    }
}

bnWindow* win;
// ULONG_PTR gdiplusToken;
int
runtime_main(int argc, char *argv[]){
    auto rootLogger = LogManager::instance().getLogger("root");
    AppParam::registerParam("debug", {"-db"});
    AppParam::initialize(argc, argv);
    if (AppParam::has("verbosity"))
    {
        rootLogger->setVerbosityLimit(AppParam::getValue<int>("verbosity"));
    }


    // auto client = DomainSocketFactory::createClient("/tmp/bora_supervisor.sock");
    // if (!client->isConnected())
    // {
    //     LOG_ERROR(rootLogger) << "Could not connect to supervisor.";
    //     return 1;
    // }
    // while (client->isConnected()) {
    //     client->send("Hello Server", 12);
    // }

    // GdiplusStartupInput gdiplusStartupInput;
    // GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);
     // CreateBlockingMessageBox(L"test", L"Messagebox Title", L"Messagebox Body for descriptions and details");
     //std::cin.get();
     // devBnLogoWindow();
    //  std::cin.get();
    // auto e = new bnWindowTitlebarConfig();
    // e->buttonHoverColor = { 25, 25, 25 };
    // e->borderColor = { 255, 255, 255 };
    // e->sysButtons = 0;
    // e->enabled = true;
    //
    // win = new bnUserWindow({ 1920, 1080, nullptr, L"BoraError1", L"Wano's application", -1, new Data(R"(./borat.png)"),
    // {
    //
    //     0, 0, 0,1,
    //
    // }, {0,0,0}, 8, true, e, updateFunction });
    // win->run();
    // delete win;
    //
    // return 0;
    //
    // win->run();
    // std::cin.get();
    // delete win;
    // win = nullptr;
    // GdiplusShutdown(gdiplusToken);
    // std::cin.get();
    // return 0;

    // If we want to output all logs to a file, we add the FileAppender to the root instance to the filepath the user wants.
    // Other children can use the same AppParam style check to create unique log files.
    auto wasm_file = AppParam::get("");
    if (wasm_file.empty())
    {
        printf("Provide a bora application\n");
        return 0;
    }

    // if (AppParam::has("logfile"))
    // { // todo: get string, convert to a fs path and add root to fileAppender!!!
    //     rootLogger->addAppender(std::make_shared<FileAppender>("./main_log.log"));
    // }
    if (!AppParam::has("authorized"))
    {
        // We will need to tokenize it, good thing we can use AppParam for this
        // AppParam will need to use functions, one that gets all arguments before a argument and after.
        // Since the wasm_file will not contain an valid id for an argument but will be a plain text, we will use an empty.
        int pid_;
        {
            WasmGlobal global{};
            global.supervisor_ = std::make_unique<ClientSupervisorManager>();
            SupervisorHookRegister::registerClient();
            global.supervisor_->open();
            while (!global.supervisor_->isConnected() || !global.fully_connected)
            {
                std::this_thread::yield();
            }
            SupervisorCodecs::ClientInitalization clientInitInfo;
            clientInitInfo.executablePath = wasm_file;
            clientInitInfo.currentWorkingDirectory = fs::current_path();
            clientInitInfo.appArguments = AppParam::getArgumentsAfterKey("");
            clientInitInfo.boraArguments = AppParam::getArgumentsBeforeKey("");
            vec8 buffer;
            clientInitInfo.serialize(buffer);
            auto message = global.supervisor_->communicate(CreateClient, buffer.data(), buffer.size());
            DeserializeCursor cursor(message.payload);
            SupervisorCodecs::ClientInitalizationReply reply(cursor);
            if (reply.pid == 0)
            {
                return 1;
            }
            pid_ = reply.pid;
        }
#ifdef NDEBUG
        if (AppParam::has("noseperateterminal"))
        {
#endif
        // Connect to terminal socket and redirect from here.
        auto terminal = TerminalFactory::connectToTerminal(pid_);
        if (!terminal) return 1;
        terminal->waitForCompletion();
#ifdef NDEBUG
        }
#endif
        return 0;
    } else
    {
        if (!WasmtimeInitalizer::Init())
        {
            return 1;
        }
        auto global = WasmGlobal::getInstance();
        const WasmRuntimeModule* mainModule = WasmModuleLoader::loadModuleByTAZA(global, wasm_file.c_str());
        if (mainModule == nullptr)
        {
            global->destroy();
            printf("Unable to execute file as it is not a valid BORA application.");
            wasm_engine_delete(global->getEngine());
            return 1;
        }

        ProcessFactory::self()->changeName(mainModule->appId);
        BoraThreadSymbols::CreateEpochThread();
        HostCommandManager::AddOnUpdateHook([](u64 handle, const HostCommandListRecord& record) {
            CommandRegistry::ExecuteCommandBuffer(record.instance, record.module, nullptr, (u8*)WasmTools::fromWASM<u8*>(record.instance, record.module, record.wasmPtr), record.size);
        });

        wasmtime_func_t func;
        if (!WasmTools::getFunctionInInstance(&mainModule->mainThread, "get_bora_sdk_version", &func)) {
            printf("Unable to get SDK version function! This is not a proper BORA Universal Assembly");
            return 0;
        } else
        {
            auto versionPointer = WasmTools::RequestExportedMethod<u32*>(&mainModule->mainThread, mainModule, "get_bora_sdk_version");
            auto version = WasmTools::fromWASM<const char*>(&mainModule->mainThread, mainModule, (u64)versionPointer);
            LOG_INFO_VERBOSE(LogManager::instance().getLogger("bora"), 1) << "Module is running BORA SDK: " << version;
        }

        int ret = app_instance_main(global->getContext(), mainModule);
        BoraThreadSymbols::ShutdownAllThreads();
        global->destroy(); // dependencies need to be destroyed before mainModule.
        mainModule->destroy();
        wasm_engine_delete(global->getEngine());
        WasmGlobal::getInstance()->terminal->stopSession();
        return ret;
    }
}
