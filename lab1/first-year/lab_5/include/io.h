#ifndef IO_H
#define IO_H

#include "graph.h"
#include "topsort.h"

#ifdef __cplusplus
extern "C" {
#endif

Graph *graph_read_from_file(const char *path);

int graph_write_to_file(const Graph *graph, const char *path);

int topsort_result_write_to_file(const TopsortResult *result, const char *path);

#ifdef __cplusplus
}
#endif

#endif
