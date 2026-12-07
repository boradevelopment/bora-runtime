#include "guestImports.h"
#include "imports/templates/ImportCommandRegister.h"

void guestImports::registerSymbols(wasmtime_linker_t* linker) {
    CommandHookRegistry::instance().registerCommands(linker);
}

