// main.cpp — CS250 Assignment 3 reference implementation
#include <vector>
#include <algorithm>
#include <iostream>
#include <chrono>
#include <functional>
#include <random>
#include <stdexcept>
using namespace std;
using ll = long long;

//Helpers
static std::mt19937_64 rng(123456789ULL);

vector<int> gen_random(int n, int minv, int maxv) {
    uniform_int_distribution<int> dist(minv, maxv);
    vector<int> a(n);
    for (int i = 0; i < n; ++i) a[i] = dist(rng);
    return a;
}

vector<int> gen_sorted(int n, int minv, int maxv) {
    vector<int> a = gen_random(n, minv, maxv);
    sort(a.begin(), a.end());
    return a;
}

vector<int> gen_reverse(int n, int minv, int maxv) {
    vector<int> a = gen_random(n, minv, maxv);
    sort(a.rbegin(), a.rend());
    return a;
}

vector<int> gen_many_duplicates(int n, int minv, int maxv) {
    // small domain producing many duplicates
    int domain = max(1, (maxv - minv + 1) / 10);
    uniform_int_distribution<int> dist(minv, minv + domain);
    vector<int> a(n);
    for (int i = 0; i < n; ++i) a[i] = dist(rng);
    return a;
}

// verify sorted
bool is_sorted_nondec(const vector<int>& a) {
    for (size_t i = 1; i < a.size(); ++i) if (a[i-1] > a[i]) return false;
    return true;
}

//Counting Sort (non-stable)
vector<int> counting_sort_nonstable(const vector<int>& a, int minv, int maxv) {
    if (a.empty()) return {};
    int range = maxv - minv + 1;
    vector<int> counts(range, 0);
    for (int x : a) counts[x - minv]++;
    vector<int> out; out.reserve(a.size());
    for (int i = 0; i < range; ++i) {
        while (counts[i]--) out.push_back(i + minv);
    }
    return out;
}

//Counting Sort (stable)
vector<int> counting_sort_stable(const vector<int>& a, int minv, int maxv) {
    if (a.empty()) return {};
    int range = maxv - minv + 1;
    vector<int> counts(range, 0);
    for (int x : a) counts[x - minv]++;
    // prefix sums: counts[i] will be number of elements <= i+minv
    for (int i = 1; i < range; ++i) counts[i] += counts[i-1];
    vector<int> out(a.size());
    for (int i = (int)a.size()-1; i >= 0; --i) {
        int x = a[i];
        int idx = --counts[x - minv];
        out[idx] = x;
    }
    return out;
}

//LSD Radix Sort (base 256)
vector<int> lsd_radix_sort(vector<int> a) {
    if (a.empty()) return a;
    // handle negatives: map to unsigned via offset
    int mn = *min_element(a.begin(), a.end());
    if (mn < 0) {
        for (auto &v: a) v -= mn; // shift to non-negative
    }
    int mx = *max_element(a.begin(), a.end());
    // base 256 => bytes; number of passes = number of bytes needed
    const int base = 256;
    vector<int> out(a.size());
    // compute number of passes: enough to cover mx
    int passes = 0;
    long long temp = (long long)mx;
    do {
        ++passes;
        temp >>= 8;
    } while (temp > 0);
    for (int shift = 0; shift < passes; ++shift) {
        vector<int> counts(base, 0);
        for (int v : a) {
            int digit = (v >> (8*shift)) & 0xFF;
            counts[digit]++;
        }
        for (int i = 1; i < base; ++i) counts[i] += counts[i-1];
        for (int i = (int)a.size()-1; i >= 0; --i) {
            int v = a[i];
            int digit = (v >> (8*shift)) & 0xFF;
            out[--counts[digit]] = v;
        }
        a.swap(out);
    }
    // if we shifted negatives, shift back
    if (mn < 0) for (auto &v: a) v += mn;
    return a;
}

//Bucket Sort
vector<int> bucket_sort(const vector<int>& a, int minv, int maxv) {
    int n = (int)a.size();
    if (n == 0) return {};
    int k = max(1, n); // number of buckets — choose n
    double range = maxv - (double)minv + 1.0;
    vector<vector<int>> buckets(k);
    for (int v : a) {
        int idx = (int)(((v - minv) / range) * k);
        if (idx < 0) idx = 0;
        if (idx >= k) idx = k-1;
        buckets[idx].push_back(v);
    }
    vector<int> out; out.reserve(n);
    for (auto &b : buckets) {
        // insertion sort for small bucket
        for (size_t i = 1; i < b.size(); ++i) {
            int key = b[i];
            int j = (int)i - 1;
            while (j >= 0 && b[j] > key) { b[j+1] = b[j]; --j; }
            b[j+1] = key;
        }
        for (int v : b) out.push_back(v);
    }
    return out;
}

//Pigeonhole Sort (stable)
vector<int> pigeonhole_sort(const vector<int>& a, int minv, int maxv) {
    if (a.empty()) return {};
    int range = maxv - minv + 1;
    vector<vector<int>> holes(range);
    for (int v : a) holes[v - minv].push_back(v); // preserve order -> stable
    vector<int> out; out.reserve(a.size());
    for (int i = 0; i < range; ++i) for (int v: holes[i]) out.push_back(v);
    return out;
}

//Benchmark harness
using my_clock = std::chrono::steady_clock;

long long time_ms(function<vector<int>(void)> fn) {
    auto t0 = my_clock::now();
    vector<int> res = fn(); // compute
    auto t1 = my_clock::now();
    std::chrono::duration<double, std::milli> diff = t1 - t0;
    // basic sanity check
    if (!is_sorted_nondec(res)) {
        cerr << "ERROR: result not sorted!" << endl;
        // still return time
    }
    return (long long)diff.count();
}

// run single experiment, return elapsed ms
long long run_algorithm_by_name(const string &alg, const vector<int>& arr, int minv, int maxv, vector<int> &out) {
    function<vector<int>(void)> fn;
    if (alg == "counting_nonstable") fn = [&]() { return counting_sort_nonstable(arr, minv, maxv); };
    else if (alg == "counting_stable") fn = [&]() { return counting_sort_stable(arr, minv, maxv); };
    else if (alg == "radix_lsd") fn = [&]() { return lsd_radix_sort(arr); };
    else if (alg == "bucket") fn = [&]() { return bucket_sort(arr, minv, maxv); };
    else if (alg == "pigeonhole") fn = [&]() { return pigeonhole_sort(arr, minv, maxv); };
    else throw runtime_error("Unknown algorithm");
    auto t0 = my_clock::now();
    out = fn();
    auto t1 = my_clock::now();
    std::chrono::duration<double, std::milli> diff = t1 - t0;
    return (long long)diff.count();
}

// write CSV header
void csv_header(ostream &os) {
    os << "algorithm,size,distribution,range_min,range_max,repetition,elapsed_ms\n";
}

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // By default run a benchmark suite and write to stdout CSV; user may redirect.
    vector<string> algorithms = {"counting_nonstable","counting_stable","radix_lsd","bucket","pigeonhole"};
    vector<string> dists = {"random","sorted","reverse","duplicates"};

    // sizes to test
    vector<int> sizes = {1000, 5000, 10000, 50000, 100000};
    // ranges to test: small range relative to n and large range
    vector<pair<int,int>> ranges = {{0, 100}, {0, 1000}, {0, 1000000}};
    int repetitions = 3;

    csv_header(cout);
    for (auto &alg : algorithms) {
        for (auto &sz : sizes) {
            for (auto &r : ranges) {
                for (auto &dist_name : dists) {
                    for (int rep = 0; rep < repetitions; ++rep) {
                        vector<int> arr;
                        if (dist_name == "random") arr = gen_random(sz, r.first, r.second);
                        else if (dist_name == "sorted") arr = gen_sorted(sz, r.first, r.second);
                        else if (dist_name == "reverse") arr = gen_reverse(sz, r.first, r.second);
                        else arr = gen_many_duplicates(sz, r.first, r.second);
                        vector<int> out;
                        long long ms = run_algorithm_by_name(alg, arr, r.first, r.second, out);
                        cout << alg << "," << sz << "," << dist_name << "," << r.first << "," << r.second << "," << rep << "," << ms << "\n";
                    }
                }
            }
        }
    }
    return 0;
}