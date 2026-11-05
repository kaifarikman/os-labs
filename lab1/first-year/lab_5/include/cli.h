#ifndef CLI_H
#define CLI_H

typedef struct CliOptions {
    const char *input_path;
    const char *graph_output_path;
    const char *result_output_path;
} CliOptions;

int cli_parse_args(int argc, char *argv[], CliOptions *options);

void cli_print_usage(const char *program_name);

#endif
