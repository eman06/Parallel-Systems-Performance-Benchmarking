/*
eman ihsan
23i-0530
A1 t2 v3
*/

#define _GNU_SOURCE
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <iomanip>
#include <algorithm>

using namespace std;

struct MatEntry {
    int r_idx;
    int c_idx;
    double value;
};

// helps group rows for safety
bool compareEntries(const MatEntry& a, const MatEntry& b) {
    if (a.r_idx != b.r_idx) return a.r_idx < b.r_idx;
    return a.c_idx < b.c_idx;
}

struct ThreadData {
    const vector<MatEntry>* data;
    const vector<double>* x;
    vector<double>* y;
    int start_entry;
    int end_entry;
    int core_id; // 12
};

void* spmv_worker_v3(void* arg) {
    ThreadData* d = (ThreadData*)arg;

    //pinning logic
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(d->core_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);

    for (int i = d->start_entry; i < d->end_entry; i++) {
        const MatEntry& e = (*d->data)[i];
        (*d->y)[e.r_idx] += e.value * (*d->x)[e.c_idx];
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: " << argv[0] << " <file> <threads>" << endl;
        return 1;
    }

    int num_threads = stoi(argv[2]);
    ifstream input_file(argv[1]);
    string line;
    while (getline(input_file, line) && line[0] == '%');

    long long M, N, NZ;
    sscanf(line.c_str(), "%lld %lld %lld", &M, &N, &NZ);

    vector<MatEntry> sparse_data;
    sparse_data.reserve(NZ);

    int r, c;
    double v;
    while (input_file >> r >> c) {
        if (input_file.peek() == '\n' || input_file.eof()) v = 1.0;
        else input_file >> v;
        sparse_data.push_back({r - 1, c - 1, v});
    }
    input_file.close();

    //data race prob
    sort(sparse_data.begin(), sparse_data.end(), compareEntries);

    vector<double> vec_x(N);
    for (int j = 0; j < N; j++) vec_x[j] = ((j + 1) % 1000) / 1000.0;
    
    vector<double> res_y(M, 0.0);

    struct timespec start_t, end_t;
    clock_gettime(CLOCK_MONOTONIC, &start_t);

    pthread_t threads[num_threads];
    ThreadData t_info[num_threads];
    
    int current_pos = 0;
    int base_chunk = NZ / num_threads;

    for (int i = 0; i < num_threads; i++) {
        t_info[i].data = &sparse_data;
        t_info[i].x = &vec_x;
        t_info[i].y = &res_y;
        t_info[i].start_entry = current_pos;
        t_info[i].core_id = i % 12; 

        if (i == num_threads - 1) {
            t_info[i].end_entry = NZ;
        } else {
            int target_end = current_pos + base_chunk;
            while (target_end < NZ && sparse_data[target_end].r_idx == sparse_data[target_end - 1].r_idx) {
                target_end++;
            }
            t_info[i].end_entry = (target_end > NZ) ? NZ : target_end;
        }
        current_pos = t_info[i].end_entry;
        pthread_create(&threads[i], NULL, spmv_worker_v3, &t_info[i]);
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &end_t);

    double final_chksum = 0;
    for (int i = 0; i < M; i++) final_chksum += res_y[i];

    double total_ms = (end_t.tv_sec - start_t.tv_sec) * 1e3 + (end_t.tv_nsec - start_t.tv_nsec) / 1e6;

    cout << "M " << M << " N " << N << " NZ " << NZ << endl;
    cout << fixed << setprecision(6) << "CHECKSUM " << final_chksum << endl;
    cerr << "Time (ms): " << total_ms << endl;

    return 0;
}
