#define _POSIX_C_SOURCE 200809L
#include "weave/cli.h"
#include "weave/utils/download.h"

int main(int argc, char **argv) {
    download_global_init();

    int exit_code = cli_run(argc, argv);

    download_global_cleanup();

    return exit_code;
}
