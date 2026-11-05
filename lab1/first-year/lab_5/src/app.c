#include "app.h"

#include "io.h"
#include "topsort.h"

#include <stdio.h>

static void print_graph(const Graph *graph) {
    printf("Graph: %d vertices, %d edges\n", graph->vertices_count,
           graph->edges_count);
    printf("Edges:\n");
    for (int arc_slot = 0; arc_slot < graph->edges_count; ++arc_slot) {
        printf("  %d -> %d\n", graph->edges[arc_slot].from,
               graph->edges[arc_slot].to);
    }
}

static int print_sort_result(const TopsortResult *sort_result) {
    if (sort_result->status == TOPSORT_OK) {
        printf("Topological order:");
        for (int node_pos = 0; node_pos < sort_result->size; ++node_pos) {
            printf(" %d", sort_result->order[node_pos]);
        }
        printf("\n");
        return 0;
    }

    if (sort_result->status == TOPSORT_HAS_CYCLE) {
        printf("Graph has a cycle — topological sort is not possible.\n");
        return 1;
    }

    fprintf(stderr, "Error: topological sort failed.\n");
    return 2;
}

int app_run(const CliOptions *options) {
    Graph *loaded_graph;
    TopsortResult sort_result;
    int exit_code;
    int write_failed = 0;

    if (options == NULL) {
        return 2;
    }

    loaded_graph = graph_read_from_file(options->input_path);
    if (loaded_graph == NULL) {
        fprintf(stderr, "Error: failed to read graph from '%s'\n",
                options->input_path);
        return 2;
    }

    print_graph(loaded_graph);

    if (options->graph_output_path != NULL) {
        if (graph_write_to_file(loaded_graph, options->graph_output_path) != 0) {
            fprintf(stderr, "Error: failed to write graph to '%s'\n",
                    options->graph_output_path);
            write_failed = 1;
        } else {
            printf("Graph saved to '%s'\n", options->graph_output_path);
        }
    }

    sort_result = topsort_kahn(loaded_graph);
    exit_code = print_sort_result(&sort_result);

    if (options->result_output_path != NULL) {
        if (topsort_result_write_to_file(&sort_result,
                                         options->result_output_path) != 0) {
            fprintf(stderr, "Error: failed to write result to '%s'\n",
                    options->result_output_path);
            write_failed = 1;
        } else {
            printf("Result saved to '%s'\n", options->result_output_path);
        }
    }

    topsort_result_destroy(&sort_result);
    graph_destroy(loaded_graph);
    return write_failed ? 2 : exit_code;
}
