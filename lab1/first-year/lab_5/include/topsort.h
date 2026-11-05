#ifndef TOPSORT_H
#define TOPSORT_H

#include "graph.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TopsortStatus {
    TOPSORT_OK = 0,
    TOPSORT_HAS_CYCLE = 1,
    TOPSORT_ERROR = 2
} TopsortStatus;

typedef struct TopsortResult {
    int *order;
    int size;
    TopsortStatus status;
} TopsortResult;

TopsortResult topsort_kahn(const Graph *graph);

void topsort_result_destroy(TopsortResult *result);

#ifdef __cplusplus
}
#endif

#endif
