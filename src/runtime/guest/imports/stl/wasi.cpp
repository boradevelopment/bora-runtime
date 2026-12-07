// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
#include "wasi.h"
#include "guest/imports/templates/LinkerTemplate.h"
#include "guest/imports/templates/ImportCommandRegister.h"


COMMAND_REGISTER(wasi_register, "wasi_snapshot_preview1")
{
    LinkerTemplate::Function(linker, ns, "args_sizes_get", WasiHostSymbols::args_sizes_get_handler);
    LinkerTemplate::Function(linker, ns, "args_get", WasiHostSymbols::args_get_handler);
    LinkerTemplate::Function(linker, ns, "fd_write", WasiHostSymbols::fd_write_handler);
    LinkerTemplate::Function(linker, ns, "fd_seek", WasiHostSymbols::fd_seek_handler);
    LinkerTemplate::Function(linker, ns, "fd_read", WasiHostSymbols::fd_read_handler);
    LinkerTemplate::Function(linker, ns, "fd_fdstat_get", WasiHostSymbols::fd_fdstat_get_handler);
    LinkerTemplate::Function(linker, ns, "fd_prestat_get", WasiHostSymbols::fd_prestat_get_handler);
    LinkerTemplate::Function(linker, ns, "fd_prestat_dir_name", WasiHostSymbols::fd_prestat_dir_name_handler);
    LinkerTemplate::Function(linker, ns, "environ_sizes_get", WasiHostSymbols::environ_sizes_get_handler);
    LinkerTemplate::Function(linker, ns, "environ_get", WasiHostSymbols::environ_get_handler);
    LinkerTemplate::Function(linker, ns, "clock_time_get", WasiHostSymbols::clock_time_get_handler);
    LinkerTemplate::Function(linker, ns, "random_get", WasiHostSymbols::random_get_handler);
}