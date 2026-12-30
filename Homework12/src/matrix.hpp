#pragma once
#include <memory>
#include <omp.h>

struct Block {
    int* data;
    int stride;
    int& operator()(int i, int j) const { return data[i * stride + j]; }
    Block sub(int i, int j, int h) const {
        return {data + i*h*stride + j*h, stride};
    }
};

inline void serial(Block A, Block B, Block C, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            for (int k = 0; k < n; ++k)
                C(i,j) += A(i,k) * B(k,j);
}

inline void loop(Block A, Block B, Block C, int n) {
    #pragma omp parallel for collapse(2) schedule(static)
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            for (int k = 0; k < n; ++k)
                C(i,j) += A(i,k) * B(k,j);
}

inline void recursive(Block A, Block B, Block C, int n, int b) {
    if (n == 1) {
        C(0,0) += A(0,0) * B(0,0);
        return;
    }
    if (n <= b) {
        serial(A,B,C,n);
        return;
    }
    std::unique_ptr<int[]> buffer(new int[n*n]);
    Block D{buffer.get(), n};
    const int grain = (b == 1 ? 1 : 4096);
    #pragma omp taskloop collapse(2) grainsize(grain) firstprivate(D,n)
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            D(i,j) = 0;

    const int h = n / 2;
    #pragma omp taskgroup
    {
        for (int t = 0; t < 7; ++t) {
            const int i = t / 2 % 2, j = t % 2, k = t / 4;
            Block X = A.sub(i,k,h), Y = B.sub(k,j,h);
            Block Z = (k == 0 ? C : D).sub(i,j,h);
            #pragma omp task firstprivate(X,Y,Z,h,b)
            recursive(X,Y,Z,h,b);
        }
        recursive(A.sub(1,1,h), B.sub(1,1,h), D.sub(1,1,h), h, b);
    }
    #pragma omp taskloop collapse(2) grainsize(grain) firstprivate(C,D,n)
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            C(i,j) += D(i,j);
}

inline void two_phase(Block A, Block B, Block C, int n, int b) {
    if (n <= b) {
        serial(A,B,C,n);
        return;
    }
    const int h = n / 2;
    for (int k = 0; k < 2; ++k) {
        #pragma omp taskgroup
        {
            for (int t = 0; t < 3; ++t) {
                const int i = t / 2, j = t % 2;
                Block X = A.sub(i,k,h), Y = B.sub(k,j,h), Z = C.sub(i,j,h);
                #pragma omp task firstprivate(X,Y,Z,h,b)
                two_phase(X,Y,Z,h,b);
            }
            two_phase(A.sub(1,k,h), B.sub(k,1,h), C.sub(1,1,h), h, b);
        }
    }
}

inline void divide(Block A, Block B, Block C, int n, int b, bool use_temp) {
    #pragma omp parallel
    {
        #pragma omp single
        {
            if (use_temp) recursive(A,B,C,n,b);
            else two_phase(A,B,C,n,b);
        }
    }
}
