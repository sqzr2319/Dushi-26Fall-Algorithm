#include "matrix.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using Matrix = std::vector<int>;
constexpr std::array<const char*,4> names{"serial","loop","recursive","two_phase"};

void run(int id, Matrix& a, Matrix& b, Matrix& c, int n, int cutoff) {
    Block A{a.data(),n}, B{b.data(),n}, C{c.data(),n};
    if (id == 0) serial(A,B,C,n);
    else if (id == 1) loop(A,B,C,n);
    else divide(A,B,C,n,cutoff,id == 2);
}

void threads(int p) {
    omp_set_dynamic(0);
    omp_set_num_threads(p);
    int actual = 0;
    #pragma omp parallel
    {
        #pragma omp single
        actual = omp_get_num_threads();
    }
    if (actual != p) throw std::runtime_error("Cannot start requested OpenMP team");
}

Matrix random_matrix(int n, std::mt19937& rng) {
    Matrix x(n*n);
    for (int& v : x) v = int(rng() % 19) - 9;
    return x;
}

std::vector<long long> reference(const Matrix& a, const Matrix& b,
                                 const Matrix& c, int n) {
    std::vector<long long> answer(c.begin(),c.end());
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                answer[i*n+j] += 1LL * a[i*n+k] * b[k*n+j];
    return answer;
}

void verify(int id, const Matrix& c, const std::vector<long long>& answer) {
    for (size_t i = 0; i < c.size(); ++i)
        if (c[i] != answer[i])
            throw std::runtime_error(std::string(names[id]) + " mismatch at index "
                                     + std::to_string(i));
}

void check() {
    std::mt19937 rng(2026);
    int cases = 0;
    for (int p : {1,2,4,8}) {
        threads(p);
        for (int n = 1; n <= 128; n *= 2) {
            for (int cutoff : {1,4,16,64}) {
                if (n > 16*cutoff) continue;
                for (int test = 0; test < 5; ++test) {
                    Matrix a = random_matrix(n,rng), b = random_matrix(n,rng);
                    Matrix initial(n*n);
                    if (test == 0) a.assign(n*n,0);
                    if (test == 1) {
                        b.assign(n*n,0);
                        for (int i = 0; i < n; ++i) b[i*n+i] = 1;
                    }
                    if (test == 2) { a.assign(n*n,-9); b.assign(n*n,9); }
                    if (test == 4) initial = random_matrix(n,rng);
                    auto answer = reference(a,b,initial,n);
                    for (int id = 0; id < 4; ++id) {
                        Matrix c = initial;
                        run(id,a,b,c,n,cutoff);
                        verify(id,c,answer);
                    }
                    ++cases;
                }
            }
        }
    }
    std::cout << cases << " cases x 4 algorithms passed\n";
}

int number(const char* s, int limit) {
    int value = 0;
    const char* end = s + std::char_traits<char>::length(s);
    auto result = std::from_chars(s,end,value);
    if (result.ec != std::errc{} || result.ptr != end || value < 1 || value > limit)
        throw std::runtime_error("Invalid integer or argument out of range");
    return value;
}

void benchmark(int n, int p, int cutoff, int trials, bool from_input) {
    if ((n & (n-1)) || (cutoff & (cutoff-1)) || n > 64*cutoff)
        throw std::runtime_error("Use powers of two for n and cutoff, n <= 64*cutoff");
    threads(p);
    std::mt19937 rng(2026);
    Matrix a(n*n), b(n*n), c(n*n);
    if (from_input) {
        for (Matrix* m : {&a,&b})
            for (int& v : *m)
                if (!(std::cin >> v) || v < -9 || v > 9)
                    throw std::runtime_error("Expected two matrices of integers in [-9,9]");
    } else {
        a = random_matrix(n,rng);
        b = random_matrix(n,rng);
    }
    auto answer = reference(a,b,c,n);
    std::cout << "n,threads,cutoff,trial,method,ms\n" << std::fixed << std::setprecision(6);
    for (int r = 0; r <= trials; ++r) {
        for (int t = 0; t < 4; ++t) {
            int id = (r+t) % 4;
            std::fill(c.begin(),c.end(),0);
            const auto start = std::chrono::steady_clock::now();
            run(id,a,b,c,n,cutoff);
            const auto elapsed = std::chrono::steady_clock::now() - start;
            double ms = std::chrono::duration<double,std::milli>(elapsed).count();
            verify(id,c,answer);
            if (r > 0)
                std::cout << n << ',' << p << ',' << cutoff << ',' << r << ','
                          << names[id] << ',' << ms << '\n';
        }
    }
    if (from_input) {
        std::cout << "C = A*B (verified for all four algorithms)\n";
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                std::cout << c[i*n+j] << (j+1 == n ? '\n' : ' ');
    }
}

int main(int argc, char** argv) try {
    if (argc == 2 && std::string(argv[1]) == "--check") check();
    else if (argc == 5 || (argc == 6 && std::string(argv[5]) == "--input"))
        benchmark(number(argv[1],1024),number(argv[2],64),number(argv[3],1024),
                  number(argv[4],101),argc == 6);
    else {
        std::cerr << "Usage: matrix --check | matrix n threads cutoff trials [--input]\n";
        return 2;
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
