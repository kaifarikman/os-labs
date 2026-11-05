#include "topsort.h"

#include <stdlib.h>

static TopsortResult make_error_result(void) {
    TopsortResult failed;

    failed.order = NULL;
    failed.size = 0;
    failed.status = TOPSORT_ERROR;

    return failed;
}

TopsortResult topsort_kahn(const Graph *graph) {
    TopsortResult kahn_result = make_error_result();
    int *indegree = NULL;
    int *adjacency_head = NULL;
    int *adjacency_next = NULL;
    int *ready_queue = NULL;
    int queue_read_pos = 0;
    int queue_write_pos = 0;
    int arc_slot;

    if (graph == NULL) {
        return kahn_result;
    }

    kahn_result.order =
        (int *)malloc((size_t)graph->vertices_count * sizeof(int));
    if (kahn_result.order == NULL) {
        return kahn_result;
    }

    indegree = (int *)calloc((size_t)graph->vertices_count, sizeof(int));
    adjacency_head =
        (int *)malloc((size_t)graph->vertices_count * sizeof(int));
    ready_queue = (int *)malloc((size_t)graph->vertices_count * sizeof(int));

    if (indegree == NULL || adjacency_head == NULL || ready_queue == NULL) {
        free(indegree);
        free(adjacency_head);
        free(ready_queue);
        free(kahn_result.order);
        return make_error_result();
    }

    for (int node_idx = 0; node_idx < graph->vertices_count; ++node_idx) {
        adjacency_head[node_idx] = -1;
    }

    if (graph->edges_count > 0) {
        adjacency_next =
            (int *)malloc((size_t)graph->edges_count * sizeof(int));
        if (adjacency_next == NULL) {
            free(indegree);
            free(adjacency_head);
            free(ready_queue);
            free(kahn_result.order);
            return make_error_result();
        }
    }

    for (arc_slot = 0; arc_slot < graph->edges_count; ++arc_slot) {
        int tail_node = graph->edges[arc_slot].from - 1;
        int head_node = graph->edges[arc_slot].to - 1;

        adjacency_next[arc_slot] = adjacency_head[tail_node];
        adjacency_head[tail_node] = arc_slot;
        indegree[head_node]++;
    }

    for (int node_idx = 0; node_idx < graph->vertices_count; ++node_idx) {
        if (indegree[node_idx] == 0) {
            ready_queue[queue_write_pos++] = node_idx;
        }
    }

    while (queue_read_pos < queue_write_pos) {
        int processed_node = ready_queue[queue_read_pos++];
        int outgoing_arc = adjacency_head[processed_node];

        kahn_result.order[kahn_result.size++] = processed_node + 1;

        while (outgoing_arc != -1) {
            int successor = graph->edges[outgoing_arc].to - 1;

            indegree[successor]--;
            if (indegree[successor] == 0) {
                ready_queue[queue_write_pos++] = successor;
            }
            outgoing_arc = adjacency_next[outgoing_arc];
        }
    }

    kahn_result.status = (kahn_result.size == graph->vertices_count)
                             ? TOPSORT_OK
                             : TOPSORT_HAS_CYCLE;

    free(indegree);
    free(adjacency_head);
    free(adjacency_next);
    free(ready_queue);

    return kahn_result;
}

void topsort_result_destroy(TopsortResult *result) {
    if (result == NULL) {
        return;
    }

    free(result->order);
    result->order = NULL;
    result->size = 0;
    result->status = TOPSORT_ERROR;
}
