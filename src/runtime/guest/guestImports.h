#pragma once
#include <wasmtime/linker.h>


class guestImports {
public:
  static void registerSymbols(wasmtime_linker_t* linker);
};


