#ifndef GRAPH_H
#define GRAPH_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Edge {
    int from;
    int to;
} Edge;

typedef struct Graph {
    int vertices_count;
    int edges_count;
    Edge *edges;
} Graph;

Graph *graph_create(int vertices_count, int edges_count);

void graph_destroy(Graph *graph);

int graph_set_edge(Graph *graph, int index, int from, int to);

#ifdef __cplusplus
}
#endif

#endif
