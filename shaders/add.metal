#include <metal_stdlib>
using namespace metal;

// Simple element-wise vector addition: C = A + B
kernel void add_arrays(device const float *A [[buffer(0)]],
                       device const float *B [[buffer(1)]],
                       device float       *C [[buffer(2)]],
                       uint                i [[thread_position_in_grid]]) {
    C[i] = A[i] + B[i];
}
