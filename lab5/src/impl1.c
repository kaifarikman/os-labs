#include "api.h"
#include <errno.h>
#include <math.h>

float Derivative(float A, float h) {
    if (!isfinite(A) || !isfinite(h) || h == 0) {
        errno = EDOM;
        return NAN;
    }
    return (float)((cos((double)A + h) - cos((double)A)) / h);
}

float Pi(int K) {
    if (K <= 0) {
        errno = EDOM;
        return NAN;
    }
    double sum = 0;
    for (int n = 0; n < K; ++n)
        sum += (n % 2 ? -1.0 : 1.0) / (2.0 * n + 1.0);
    return (float)(4.0 * sum);
}
