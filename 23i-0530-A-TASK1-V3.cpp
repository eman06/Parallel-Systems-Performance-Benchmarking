/*
eman ihsan
23i-0530
a1 t1 v3
*/

#define _GNU_SOURCE
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <pthread.h>
#include <sched.h>
#include <time.h>

using namespace std;

struct Record {
    double y;
    double features[18];
};

struct ThreadData {
    const vector<Record>* records;
    int start_idx;
    int end_idx;
    int core_id;
    long long pred_pos = 0, tp = 0, fp = 0, tn = 0, fn = 0;
};

const double BIAS = -0.35;
const double W[18] = {
    0.12, -0.07, 0.05, 0.09, -0.11, 0.03, 0.08, -0.02,
    0.06, 0.04, -0.05, 0.10, -0.08, 0.07, 0.02, -0.03,
    0.11, -0.06
};

void* process_batch_v3(void* arg) {
    ThreadData* data = (ThreadData*)arg;

    // --- SET CPU AFFINITY ---
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(data->core_id, &cpuset);
    
    pthread_t current_thread = pthread_self();
    pthread_setaffinity_np(current_thread, sizeof(cpu_set_t), &cpuset);

    // --- COMPUTATION ---
    for (int i = data->start_idx; i < data->end_idx; ++i) {
        const Record& rec = (*data->records)[i];
        
        double s = BIAS;
        for (int j = 0; j < 18; ++j) {
            s += rec.features[j] * W[j];
        }

        double p = 1.0 / (1.0 + exp(-s));
        int y_hat = (p >= 0.5) ? 1 : 0;

        if (y_hat == 1) {
            data->pred_pos++;
            if (rec.y == 1.0) data->tp++;
            else data->fp++;
        } else {
            if (rec.y == 0.0) data->tn++;
            else data->fn++;
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "no" << endl;
        return 1;
    }

    int num_threads = stoi(argv[2]);
    ifstream file(argv[1]);
    if (!file.is_open()) {
        cerr << "Error opening file!!!!!!!!" << endl;
        return 1;
    }

    //(Not Timed)
    vector<Record> dataset;
    string line;
    bool isHeader = true;//to ignore
    while (getline(file, line)) 
    {
        if (line.empty()) continue;
        if (isHeader && !isdigit(line[0]) && line[0] != '-' && line[0] != '.') {
            isHeader = false; 
            continue;
        }
        isHeader = false;
        stringstream ss(line);
        string val;
        Record r;
        getline(ss, val, ','); r.y = stod(val);
        for (int i = 0; i < 18; i++) {
            getline(ss, val, ','); r.features[i] = stod(val);
        }
        dataset.push_back(r);
    }
    file.close();

    
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[num_threads];
    ThreadData t_data[num_threads];
    int total_records = dataset.size();
    int chunk_size = total_records / num_threads;// work on each thread

    for (int i = 0; i < num_threads; i++) 
    {
        t_data[i].records = &dataset;
        t_data[i].start_idx = i * chunk_size;
        // Last thread takes the remainder points
        t_data[i].end_idx = (i == num_threads - 1) ? total_records : (i + 1) * chunk_size;
        t_data[i].core_id = i % 12; // 12 cores nproc
        
        pthread_create(&threads[i], NULL, process_batch_v3, &t_data[i]);
    }

    //results
    long long final_pp = 0, final_tp = 0, final_fp = 0, final_tn = 0, final_fn = 0;
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
        final_pp += t_data[i].pred_pos;
        final_tp += t_data[i].tp;
        final_fp += t_data[i].fp;
        final_tn += t_data[i].tn;
        final_fn += t_data[i].fn;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) * 1e3 + (end.tv_nsec - start.tv_nsec) / 1e6;
    cout << "N " << total_records << endl;
    cout << "PRED_POS " << final_pp << endl;
    cout << "TP " << final_tp << endl;
    cout << "FP " << final_fp << endl;
    cout << "TN " << final_tn << endl;
    cout << "FN " << final_fn << endl;
    cerr << "Time (ms): " << time_taken << endl;

    return 0;
}
