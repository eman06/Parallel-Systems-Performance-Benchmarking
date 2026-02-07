/*
eman ihsan
23i-0530
A1 t3 v1
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <time.h>
#include <iomanip>

using namespace std;

struct GraphEdge {
    int from_node;
    int to_node;
};

// --- DECOMPOSED FUNCTIONS FOR PROFILING ---

void load_graph_data(char* path, vector<GraphEdge>& edges, long long& num_nodes) {
    ifstream input(path);
    if (!input.is_open()) return;
    string line;
    while (getline(input, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') continue;
        int u, v;
        if (sscanf(line.c_str(), "%d %d", &u, &v) == 2) {
            edges.push_back({u, v});
            if (u >= num_nodes) num_nodes = u + 1;
            if (v >= num_nodes) num_nodes = v + 1;
        }
    }
    input.close();
}

void bfs_mult_kernel(long long num_edges, const vector<GraphEdge>& edges, const vector<double>& x_ranks, vector<double>& y_out) {
    for (long long i = 0; i < num_edges; i++) {
        y_out[edges[i].to_node] += x_ranks[edges[i].from_node];
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { cout << "no" << endl; return 1; }

    long long num_nodes = 0;
    vector<GraphEdge> edges;
    load_graph_data(argv[1], edges, num_nodes);
    long long num_edges = edges.size();

    vector<double> x_ranks(num_nodes);
    for (int j = 0; j < num_nodes; j++) {
        x_ranks[j] = ((j + 1) % 1000) / 1000.0;
    }
    vector<double> y_out(num_nodes, 0.0);

    struct timespec start_t, end_t;
    clock_gettime(CLOCK_MONOTONIC, &start_t);

    bfs_mult_kernel(num_edges, edges, x_ranks, y_out);

    double checksum = 0;
    for (int i = 0; i < num_nodes; i++) {
        checksum += y_out[i];
    }

    clock_gettime(CLOCK_MONOTONIC, &end_t);
    double duration = (end_t.tv_sec - start_t.tv_sec) * 1e3 + (end_t.tv_nsec - start_t.tv_nsec) / 1e6;

    cout << "Nodes " << num_nodes << " Edges " << num_edges << endl;
    cout << fixed << setprecision(6) << "CHECKSUM " << checksum << endl;
    cerr << "Time (ms): " << duration << endl;

    return 0;
}
