#include "api.h"
#include <errno.h>
#include <math.h>

float Derivative(float A, float h) {
    if (!isfinite(A) || !isfinite(h) || h == 0) {
        errno = EDOM;
        return NAN;
    }
    return (float)((cos((double)A + h) - cos((double)A - h)) / (2.0 * h));
}

float Pi(int K) {
    if (K <= 0) {
        errno = EDOM;
        return NAN;
    }
    double product = 2;
    for (int i = 0; i < K; ++i) {
        double n = (double)i + 1;
        product *= (2 * n / (2 * n - 1)) * (2 * n / (2 * n + 1));
    }
    return (float)product;
}
