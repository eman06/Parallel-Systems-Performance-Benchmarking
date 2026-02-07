/*
eman ihsan
23i-0530
A1 t1 v1
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>
#include <time.h>

using namespace std;

struct Record {
    double y;
    double features[18];
};

const double BIAS = -0.35;
const double WEIGHTS[18] = {
    0.12, -0.07, 0.05, 0.09, -0.11, 0.03, 0.08, -0.02,
    0.06, 0.04, -0.05, 0.10, -0.08, 0.07, 0.02, -0.03,
    0.11, -0.06
};

struct Metrics {
    long long n = 0;
    long long pred_pos = 0;
    long long tp = 0;
    long long fp = 0;
    long long tn = 0;
    long long fn = 0;
};

// --- DECOMPOSED FUNCTIONS FOR PROFILING ---

void load_dataset(char* path, vector<Record>& dataset) {
    ifstream file(path);
    if (!file.is_open()) return;
    string line;
    bool isHeader = true;
    while (getline(file, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            if (!isdigit(line[0]) && line[0] != '-' && line[0] != '.') {
                isHeader = false;
                continue;
            }
            isHeader = false;
        }
        stringstream ss(line);
        string val;
        Record rec;
        if (!getline(ss, val, ',')) continue;
        rec.y = stod(val);
        for (int i = 0; i < 18; ++i) {
            if (getline(ss, val, ',')) {
                rec.features[i] = stod(val);
            }
        }
        dataset.push_back(rec);
    }
    file.close();
}

void compute_logistic_metrics(const vector<Record>& dataset, Metrics& m) {
    for (const auto& rec : dataset) {
        double s = BIAS;
        for (int i = 0; i < 18; ++i) {
            s += rec.features[i] * WEIGHTS[i];
        }
        double p = 1.0 / (1.0 + exp(-s));
        int y_hat = (p >= 0.5) ? 1 : 0;
        m.n++;
        if (y_hat == 1) {
            m.pred_pos++;
            if (rec.y == 1.0) m.tp++;
            else m.fp++;
        } else {
            if (rec.y == 0.0) m.tn++;
            else m.fn++;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <dataset_path>" << endl;
        return 1;
    }

    vector<Record> dataset;
    load_dataset(argv[1], dataset);

    Metrics m;
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    compute_logistic_metrics(dataset, m);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_taken = (end.tv_sec - start.tv_sec) * 1e3 + (end.tv_nsec - start.tv_nsec) / 1e6;

    cout << "N " << m.n << endl;
    cout << "PRED_POS " << m.pred_pos << endl;
    cout << "TP " << m.tp << endl;
    cout << "FP " << m.fp << endl;
    cout << "TN " << m.tn << endl;
    cout << "FN " << m.fn << endl;
    cerr << "Time (ms): " << time_taken << endl;

    return 0;
}
