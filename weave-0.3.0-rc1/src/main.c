#include "weave/cli.h"
#include "weave/utils/download.h"

int main(int argc, char **argv) {
    download_init_global();
    int exit_code = cli_run(argc, argv);
    download_cleanup_global();
    return exit_code;
}
