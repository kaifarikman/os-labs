#include "graph.h"

#include <stdlib.h>

Graph *graph_create(int vertices_count, int edges_count) {
    Graph *allocated_graph;

    if (vertices_count <= 0 || edges_count < 0) {
        return NULL;
    }

    allocated_graph = (Graph *)malloc(sizeof(Graph));
    if (allocated_graph == NULL) {
        return NULL;
    }

    allocated_graph->vertices_count = vertices_count;
    allocated_graph->edges_count = edges_count;
    allocated_graph->edges = NULL;

    if (edges_count > 0) {
        allocated_graph->edges =
            (Edge *)calloc((size_t)edges_count, sizeof(Edge));
        if (allocated_graph->edges == NULL) {
            free(allocated_graph);
            return NULL;
        }
    }

    return allocated_graph;
}

void graph_destroy(Graph *graph) {
    if (graph == NULL) {
        return;
    }

    free(graph->edges);
    free(graph);
}

int graph_set_edge(Graph *graph, int slot, int tail, int head) {
    if (graph == NULL) {
        return 1;
    }

    if (slot < 0 || slot >= graph->edges_count) {
        return 2;
    }

    if (tail < 1 || tail > graph->vertices_count || head < 1 ||
        head > graph->vertices_count) {
        return 3;
    }

    graph->edges[slot].from = tail;
    graph->edges[slot].to = head;

    return 0;
}
