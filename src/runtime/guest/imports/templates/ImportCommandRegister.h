#pragma once
#include <vector>
#include <functional>
#include <wasmtime/linker.h>

class CommandHookRegistry {
public:
    using RegisterCallback = void (*)(wasmtime_linker_t* linker, const char* name_space);

    static CommandHookRegistry& instance() {
        static CommandHookRegistry inst;
        return inst;
    }

    void add(const char* name_space, RegisterCallback cb) {
        callbacks_[name_space] = cb;
    }

    void registerCommands(wasmtime_linker_t* linker) {
        for (auto& cb : callbacks_) {
            cb.second(linker, cb.first);
        }
    }


private:
    sMap<const char*, RegisterCallback> callbacks_;
};

class CommandHookRegister {
public:
    CommandHookRegister(const char* name_space, CommandHookRegistry::RegisterCallback cb) {
        CommandHookRegistry::instance().add(name_space, cb);
    }
};

#define COMMAND_REGISTER(func_name, name_space) \
    static void func_name(wasmtime_linker_t* linker, const char* ns); \
    static CommandHookRegister CONCAT(auto_reg_, __LINE__)(name_space, func_name); \
    static void func_name(wasmtime_linker_t* linker, const char* ns)
