/* =====================================================================
 * eOS Kernel Library Subsystem - LIB/MATH.C
 * Fixed-Point Mathematics and Real-Mode Computational Utilities
 * ===================================================================== */

#include "../H/KERNEL.H"

long eos_abs(long n) {
    return (n < 0) ? -n : n;
}

long eos_pow(long base, int exp) {
    long result = 1;
    if (exp < 0) return 0;
    while (exp > 0) {
        if (exp & 1) result *= base;
        base *= base;
        exp >>= 1;
    }
    return result;
}

unsigned long eos_sqrt(unsigned long n) {
    unsigned long res = 0;
    unsigned long bit = 1UL << 30;
    while (bit > n) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (n >= res + bit) {
            n -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

int eos_gcd(int a, int b) {
    while (b != 0) {
        int t = b;
        b = a % b;
        a = t;
    }
    return a;
}

int eos_lcm(int a, int b) {
    if (a == 0 || b == 0) return 0;
    return (eos_abs(a) / eos_gcd(a, b)) * eos_abs(b);
}

long eos_fixed_mul(long a, long b, int shift) {
    return (a * b) >> shift;
}

long eos_fixed_div(long a, long b, int shift) {
    if (b == 0) return 0;
    return (a << shift) / b;
}
