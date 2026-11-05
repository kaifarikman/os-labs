#include "app.h"
#include "cli.h"

int main(int argc, char *argv[]) {
    CliOptions options;

    if (cli_parse_args(argc, argv, &options) != 0) {
        cli_print_usage(argv[0]);
        return 2;
    }

    return app_run(&options);
}
