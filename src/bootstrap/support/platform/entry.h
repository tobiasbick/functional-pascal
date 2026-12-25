/* [Documentation](../../../../docs/pascal/program-structure/runtime/runtime-support.md) */

#ifndef FPAS_PLATFORM_ENTRY_H
#define FPAS_PLATFORM_ENTRY_H

#include <stdio.h>
#include <wchar.h>

/* Run a bootstrap command with UTF-8 argument strings borrowed until it returns. */
typedef int (*FpasBootstrapCommand)(int argc, char **argv);

#ifdef _WIN32
/* Convert the Windows command line to UTF-8, call command, and free the arguments. */
int fpas_bootstrap_windows_main(int argc, wchar_t **argv, FpasBootstrapCommand command);
#define FPAS_BOOTSTRAP_MAIN(command) \
    int wmain(int argc, wchar_t **argv) { return fpas_bootstrap_windows_main(argc, argv, command); }
#else
#define FPAS_BOOTSTRAP_MAIN(command) \
    int main(int argc, char **argv) { return command(argc, argv); }
#endif

/* Open a UTF-8 path in the supplied ASCII mode. Return NULL on failure. */
FILE *fpas_bootstrap_open(const char *path, const char *mode);
/* Remove a UTF-8 path. Return zero on success or -1 with errno on failure. */
int fpas_bootstrap_remove(const char *path);

#endif
