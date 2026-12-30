#include <math.h>

#define PI 3.14159265358979323846
#define TWO_PI (2.0 * PI)

int abs(int n) {
    return (n < 0 ? -n : n);
}

double fmod(double a, double b) {
    if (b == 0.0) return 0.0;
    long long quotient = (long long)(a / b);
    return a - (double)quotient * b;
}

static double wrap_angle(double angle) {
    angle = fmod(angle + PI, TWO_PI);
    if (angle < 0.0) {
        angle += TWO_PI;
    }
    return angle - PI;
}

double sin(double angle) {
    angle = wrap_angle(angle);
    double term = angle;
    double sum = term;

    for (int i = 1; i <= 15; i++) {
        term *= -(angle * angle) / ((2*i) * (2*i + 1));
        sum += term;
    }
    return sum;
}

double cos(double angle) {
    angle = wrap_angle(angle);
    double term = 1.0;
    double sum = term;

    for (int n = 1; n <= 15; n++) {
        term *= -(angle * angle) / ((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

int squared(int num) {
    return num * num;
}

int power(int base, int exponent) {
    int i = 0;
    while (i < exponent) {
        base *= base;
    }
    return base;
}