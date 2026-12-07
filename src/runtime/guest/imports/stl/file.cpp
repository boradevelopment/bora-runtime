// Check LICENSE.md for more information regarding the BORA license.
#include "file.h"
#include "guest/imports/templates/LinkerTemplate.h"
#include "guest/imports/templates/ImportCommandRegister.h"

COMMAND_REGISTER(file_register, "bora::fs")
{
    LinkerTemplate::Function(linker, ns, "openFile", FileHostSymbols::open_file);
    LinkerTemplate::Function(linker, ns, "seekFile", FileHostSymbols::seek_file);
    LinkerTemplate::Function(linker, ns, "readFile", FileHostSymbols::read_file);
    LinkerTemplate::Function(linker, ns, "closeFile", FileHostSymbols::close_file);
}