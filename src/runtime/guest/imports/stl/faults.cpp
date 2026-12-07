
// Check LICENSE.md for more information regarding the BORA license.
#include "faults.h"
#include "guest/imports/templates/LinkerTemplate.h"
#include "guest/imports/templates/ImportCommandRegister.h"

COMMAND_REGISTER(faults_register, "env")
{
    LinkerTemplate::Function(linker, ns, "segfault", EnvFaultHostSymbols::segfault_handler);
    LinkerTemplate::Function(linker, ns, "alignfault", EnvFaultHostSymbols::alignfault_handler);
    LinkerTemplate::Function(linker, ns, "emscripten_notify_memory_growth", EnvFaultHostSymbols::memory_growth);
    LinkerTemplate::Function(linker, ns, "__main_argc_argv", EnvFaultHostSymbols::main_argc_argv_handler);

    LinkerTemplate::Function(linker, ns, "puts", EnvFaultHostSymbols::puts_handler);
    LinkerTemplate::Function(linker, ns, "iprintf", EnvFaultHostSymbols::iprintf_handler);

    LinkerTemplate::Function(linker, ns, "__cxa_atexit", EnvFaultHostSymbols::cxa_atexit_handler);
    // LinkerTemplate::Function(linker, ns, "_ZdlPvm", EnvFaultHostSymbols::operator_delete_sized_handler);
    // LinkerTemplate::Function(linker, ns, "_ZdlPvmSt11align_val_t", EnvFaultHostSymbols::operator_delete_aligned_handler);
}