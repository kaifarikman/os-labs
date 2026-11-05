#include "io.h"

#include <stdio.h>
#include <stdlib.h>

Graph *graph_read_from_file(const char *path) {
    FILE *file_handle;
    Graph *loaded_graph;
    int vertex_count, edge_count, arc_slot, tail, head;

    if (path == NULL) {
        return NULL;
    }

    file_handle = fopen(path, "r");
    if (file_handle == NULL) {
        return NULL;
    }

    if (fscanf(file_handle, "%d %d", &vertex_count, &edge_count) != 2) {
        fclose(file_handle);
        return NULL;
    }

    loaded_graph = graph_create(vertex_count, edge_count);
    if (loaded_graph == NULL) {
        fclose(file_handle);
        return NULL;
    }

    for (arc_slot = 0; arc_slot < edge_count; ++arc_slot) {
        if (fscanf(file_handle, "%d %d", &tail, &head) != 2) {
            graph_destroy(loaded_graph);
            fclose(file_handle);
            return NULL;
        }
        if (graph_set_edge(loaded_graph, arc_slot, tail, head) != 0) {
            graph_destroy(loaded_graph);
            fclose(file_handle);
            return NULL;
        }
    }

    fclose(file_handle);
    return loaded_graph;
}

static int finish_output(FILE *file_handle) {
    int write_failed = ferror(file_handle);
    if (fclose(file_handle) != 0)
        return 1;
    return write_failed != 0;
}

int graph_write_to_file(const Graph *graph, const char *path) {
    FILE *file_handle;
    int arc_slot;

    if (graph == NULL || path == NULL) {
        return 1;
    }

    file_handle = fopen(path, "w");
    if (file_handle == NULL) {
        return 1;
    }

    fprintf(file_handle, "%d %d\n", graph->vertices_count, graph->edges_count);
    for (arc_slot = 0; arc_slot < graph->edges_count; ++arc_slot) {
        fprintf(file_handle, "%d %d\n", graph->edges[arc_slot].from,
                graph->edges[arc_slot].to);
    }

    return finish_output(file_handle);
}

int topsort_result_write_to_file(const TopsortResult *result,
                                  const char *path) {
    FILE *file_handle;
    int node_pos;

    if (result == NULL || path == NULL) {
        return 1;
    }

    file_handle = fopen(path, "w");
    if (file_handle == NULL) {
        return 1;
    }

    if (result->status == TOPSORT_HAS_CYCLE) {
        fprintf(file_handle, "cycle detected\n");
    } else if (result->status == TOPSORT_OK) {
        for (node_pos = 0; node_pos < result->size; ++node_pos) {
            if (node_pos > 0) {
                fprintf(file_handle, " ");
            }
            fprintf(file_handle, "%d", result->order[node_pos]);
        }
        fprintf(file_handle, "\n");
    } else {
        fprintf(file_handle, "error\n");
    }

    return finish_output(file_handle);
}
