#include "cli.h"

#include <stdio.h>
#include <string.h>

void cli_print_usage(const char *program_name) {
    fprintf(stderr,
            "Usage: %s <input_file> [--output-graph <file>] "
            "[--output-result <file>]\n",
            program_name);
}

int cli_parse_args(int argc, char *argv[], CliOptions *options) {
    if (options == NULL || argc < 2) {
        return 1;
    }

    options->input_path = argv[1];
    options->graph_output_path = NULL;
    options->result_output_path = NULL;

    for (int arg_pos = 2; arg_pos < argc; ++arg_pos) {
        if (strcmp(argv[arg_pos], "--output-graph") == 0 &&
            arg_pos + 1 < argc) {
            options->graph_output_path = argv[++arg_pos];
        } else if (strcmp(argv[arg_pos], "--output-result") == 0 &&
                   arg_pos + 1 < argc) {
            options->result_output_path = argv[++arg_pos];
        } else {
            fprintf(stderr, "Unknown argument: %s\n", argv[arg_pos]);
            return 1;
        }
    }

    return 0;
}
