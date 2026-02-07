/*
eman ihsan
23i-0530
A1 t2 v1
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <time.h>
#include <iomanip>

using namespace std;

struct MatEntry {
    int r_idx;
    int c_idx;
    double value;
};

// --- DECOMPOSED FUNCTIONS FOR PROFILING ---

void load_sparse_data(char* path, vector<MatEntry>& sparse_data, long long& rows, long long& cols, long long& nnz) {
    ifstream input_file(path);
    if (!input_file.is_open()) return;
    string cur_line;
    while (getline(input_file, cur_line) && cur_line[0] == '%');
    sscanf(cur_line.c_str(), "%lld %lld %lld", &rows, &cols, &nnz);
    sparse_data.reserve(nnz);
    int r, c;
    double v;
    while (input_file >> r >> c) {
        if (input_file.peek() == '\n' || input_file.eof()) {
            v = 1.0; 
        } else {
            input_file >> v;
        }
        sparse_data.push_back({r - 1, c - 1, v});
    }
    input_file.close();
}

void spmv_kernel(long long nnz_count, const vector<MatEntry>& sparse_data, const vector<double>& vec_x, vector<double>& res_y) {
    for (long long i = 0; i < nnz_count; i++) {
        res_y[sparse_data[i].r_idx] += sparse_data[i].value * vec_x[sparse_data[i].c_idx];
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { cout << "no" << endl; return 1; }

    long long rows_count, cols_count, nnz_count;
    vector<MatEntry> sparse_data;
    load_sparse_data(argv[1], sparse_data, rows_count, cols_count, nnz_count);

    vector<double> vec_x(cols_count);
    for (int j = 0; j < cols_count; j++) {
        vec_x[j] = ((j + 1) % 1000) / 1000.0;
    }
    vector<double> res_y(rows_count, 0.0);

    struct timespec start_t, end_t;
    clock_gettime(CLOCK_MONOTONIC, &start_t);

    spmv_kernel(nnz_count, sparse_data, vec_x, res_y);

    double final_chksum = 0;
    for (int i = 0; i < rows_count; i++) {
        final_chksum += res_y[i];
    }

    clock_gettime(CLOCK_MONOTONIC, &end_t);
    double total_ms = (end_t.tv_sec - start_t.tv_sec) * 1e3 + (end_t.tv_nsec - start_t.tv_nsec) / 1e6;

    cout << "M " << rows_count << " N " << cols_count << " NZ " << nnz_count << endl;
    cout << fixed << setprecision(6) << "CHECKSUM " << final_chksum << endl;
    cerr << "Time (ms): " << total_ms << endl;

    return 0;
}
