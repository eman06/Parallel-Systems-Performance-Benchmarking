/*
eman ihsan
23i-0530
A1 t1 v2
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <pthread.h>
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
    long long pred_pos = 0, tp = 0, fp = 0, tn = 0, fn = 0;
};

const double BIAS = -0.35;
const double W[18] = {0.12, -0.07, 0.05, 0.09, -0.11, 0.03, 0.08, -0.02, 0.06, 0.04, -0.05, 0.10, -0.08, 0.07, 0.02, -0.03, 0.11, -0.06};


void* process_records(void* arg) {
    ThreadData* data = (ThreadData*)arg;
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
        cout << "Usage: " << argv[0] << " <dataset_path> <num_threads>" << endl;
        return 1;
    }

    int num_threads = stoi(argv[2]);
    ifstream file(argv[1]);
    vector<Record> dataset;
    string line;
    
   
    bool isHeader = true;
    while (getline(file, line)) {
        if (line.empty()) continue;
        if (isHeader && !isdigit(line[0]) && line[0] != '-' && line[0] != '.') {
            isHeader = false; continue;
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

    //timeddd
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[num_threads];
    ThreadData t_data[num_threads];
    int chunk_size = dataset.size() / num_threads;

    for (int i = 0; i < num_threads; i++) {
        t_data[i].records = &dataset;
        t_data[i].start_idx = i * chunk_size;
        t_data[i].end_idx = (i == num_threads - 1) ? dataset.size() : (i + 1) * chunk_size;
        pthread_create(&threads[i], NULL, process_records, &t_data[i]);
    }

    long long n = dataset.size(), pred_pos = 0, tp = 0, fp = 0, tn = 0, fn = 0;
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
        pred_pos += t_data[i].pred_pos;
        tp += t_data[i].tp;
        fp += t_data[i].fp;
        tn += t_data[i].tn;
        fn += t_data[i].fn;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
   

    double time_taken = (end.tv_sec - start.tv_sec) * 1e3 + (end.tv_nsec - start.tv_nsec) / 1e6;

    cout << "N " << n << endl;
    cout << "PRED_POS " << pred_pos << endl;
    cout << "TP " << tp << endl;
    cout << "FP " << fp << endl;
    cout << "TN " << tn << endl;
    cout << "FN " << fn << endl;
    cerr << "Time (ms): " << time_taken << endl;

    return 0;
}
