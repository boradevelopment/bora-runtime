// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: WasmtimeInitalizer.h
 * Purpose: ?
*/
#pragma once
#include "WasmGlobal.h"

class WasmtimeInitalizer
{
public:
    static inline WasmGlobal global;
    static bool Init();
};
