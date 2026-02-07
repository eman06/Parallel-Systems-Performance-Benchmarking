/*
eman ihsan
23i-0530
A1 t3 v2
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <pthread.h>
#include <time.h>
#include <iomanip>
#include <algorithm>

using namespace std;

struct Edge {
    int from;
    int to;
};

// Sort by the destination node to prevent write conflicts
bool sortByDest(const Edge& a, const Edge& b) {
    if (a.to != b.to) return a.to < b.to;
    return a.from < b.from;
}

struct ThreadData {
    const vector<Edge>* edges;
    const vector<double>* ranks;
    vector<double>* output;
    int start_idx;
    int end_idx;
};

void* pagerank_worker(void* arg) {
    ThreadData* d = (ThreadData*)arg;
    for (int i = d->start_idx; i < d->end_idx; i++) {
        const Edge& e = (*d->edges)[i];
        
        (*d->output)[e.to] += (*d->ranks)[e.from];
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "no" << endl;
        return 1;
    }

    int num_threads = stoi(argv[2]);
    ifstream input(argv[1]);
    string line;
    vector<Edge> edges;
    int max_node = 0;

    while (getline(input, line)) {
        if (line.empty() || line[0] == '#') continue;
        int u, v;
        if (sscanf(line.c_str(), "%d %d", &u, &v) == 2) {
            edges.push_back({u, v});
            if (u > max_node) max_node = u;
            if (v > max_node) max_node = v;
        }
    }
    input.close();

    // Group edges by destination
    sort(edges.begin(), edges.end(), sortByDest);

    int num_nodes = max_node + 1;
    vector<double> x_ranks(num_nodes);
    for (int j = 0; j < num_nodes; j++) x_ranks[j] = ((j + 1) % 1000) / 1000.0;
    
    vector<double> y_out(num_nodes, 0.0);
//time on
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t threads[num_threads];
    ThreadData t_info[num_threads];
    int total_edges = edges.size();
    int current_pos = 0;
    int chunk = total_edges / num_threads;

    for (int i = 0; i < num_threads; i++) {
        t_info[i].edges = &edges;
        t_info[i].ranks = &x_ranks;
        t_info[i].output = &y_out;
        t_info[i].start_idx = current_pos;

        if (i == num_threads - 1) {
            t_info[i].end_idx = total_edges; 
            t_info[i].end_idx = total_edges;
        } else {
            int target = current_pos + chunk;
            // nudge to avoid splitting a destination node across threads
            while (target < total_edges && edges[target].to == edges[target - 1].to) {
                target++;
            }
            t_info[i].end_idx = target;
        }
        current_pos = t_info[i].end_idx;
        pthread_create(&threads[i], NULL, pagerank_worker, &t_info[i]);
    }

    for (int i = 0; i < num_threads; i++) pthread_join(threads[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &end);

    double checksum = 0;
    for (int i = 0; i < num_nodes; i++) checksum += y_out[i];

    double ms = (end.tv_sec - start.tv_sec) * 1e3 + (end.tv_nsec - start.tv_nsec) / 1e6;

    cout << "Nodes " << num_nodes << " Edges " << total_edges << endl;
    cout << fixed << setprecision(6) << "CHECKSUM " << checksum << endl;
    cerr << "Time (ms): " << ms << endl;

    return 0;
}
