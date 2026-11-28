#include "../common.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>
#include <string>
#include <stdexcept>

// Generate a random feasible tour of size m = n / 2
inline std::vector<int> generate_random_solution(int n, int m, std::mt19937& rng) {
    std::vector<int> all_nodes(n);
    std::iota(all_nodes.begin(), all_nodes.end(), 0);
    std::shuffle(all_nodes.begin(), all_nodes.end(), rng);
    return std::vector<int>(all_nodes.begin(), all_nodes.begin() + m);
}

// Reverse circular segment [from .. to] in solution of size m
inline void reverse_segment(std::vector<int>& solution, int from, int to, int m) {
    if (m <= 1) return;
    int len = (to - from + m) % m + 1;
    for (int k = 0; k < len / 2; ++k) {
        int l = (from + k) % m;
        int r = (to - k + m) % m;
        std::swap(solution[l], solution[r]);
    }
}

// Fast Zero-Allocation Greedy Local Search (First-Improvement with Randomized Scan Order)
std::vector<int> greedy_local_search(
    const std::vector<std::vector<int>>& matrix,
    const std::vector<int>& costs,
    const std::vector<int>& initial_solution,
    int m,
    std::mt19937& rng
) {
    std::vector<int> solution = initial_solution;
    int n = static_cast<int>(matrix.size());
    if (m < 2 || n < 2) return solution;

    // Pre-allocate reusable buffers once per LS call (zero allocations in main loop)
    std::vector<uint8_t> is_selected(n, 0);
    std::vector<int> order_i(m);
    std::vector<int> order_j(m);
    std::vector<int> order_v(n);
    std::iota(order_i.begin(), order_i.end(), 0);
    std::iota(order_j.begin(), order_j.end(), 0);
    std::iota(order_v.begin(), order_v.end(), 0);

    std::uniform_int_distribution<int> coin(0, 1);

    bool improved = true;
    while (improved) {
        improved = false;

        std::fill(is_selected.begin(), is_selected.end(), 0);
        for (int node : solution) {
            is_selected[node] = 1;
        }

        // Shuffle small index arrays in-place instead of building/shuffling 15,000+ move structs
        std::shuffle(order_i.begin(), order_i.end(), rng);
        std::shuffle(order_j.begin(), order_j.end(), rng);
        std::shuffle(order_v.begin(), order_v.end(), rng);

        // Randomize whether intra-route or inter-route neighborhood is checked first
        int first_neighborhood = coin(rng);

        for (int pass = 0; pass < 2 && !improved; ++pass) {
            int mode = (first_neighborhood + pass) % 2;

            if (mode == 0) {
                // 1. Intra-route 2-opt (first improving move)
                for (int idx_i = 0; idx_i < m && !improved; ++idx_i) {
                    int i = order_i[idx_i];
                    int u1 = solution[i];
                    int next_i = (i + 1 == m) ? 0 : (i + 1);
                    int u2 = solution[next_i];
                    int base_u = matrix[u1][u2];

                    for (int idx_j = 0; idx_j < m; ++idx_j) {
                        int j = order_j[idx_j];
                        if (j <= i) continue;
                        int next_j = (j + 1 == m) ? 0 : (j + 1);
                        if (j == next_i || i == next_j) continue;

                        int v1 = solution[j];
                        int v2 = solution[next_j];

                        int delta = (matrix[u1][v1] + matrix[u2][v2]) - (base_u + matrix[v1][v2]);
                        if (delta < 0) {
                            reverse_segment(solution, next_i, j, m);
                            improved = true;
                            break;
                        }
                    }
                }
            } else {
                // 2. Inter-route node exchange (first improving move)
                for (int idx_i = 0; idx_i < m && !improved; ++idx_i) {
                    int i = order_i[idx_i];
                    int w = solution[i];
                    int pred = solution[(i == 0) ? (m - 1) : (i - 1)];
                    int succ = solution[(i + 1 == m) ? 0 : (i + 1)];
                    int old_cost = costs[w] + matrix[pred][w] + matrix[w][succ];

                    for (int idx_v = 0; idx_v < n; ++idx_v) {
                        int v = order_v[idx_v];
                        if (is_selected[v]) continue;

                        int new_cost = costs[v] + matrix[pred][v] + matrix[v][succ];
                        if (new_cost < old_cost) {
                            solution[i] = v;
                            improved = true;
                            break;
                        }
                    }
                }
            }
        }
    }
    return solution;
}

// Fast Steepest Local Search used inside ILS to generate the high-quality reference solution
std::vector<int> steepest_local_search(
    const std::vector<std::vector<int>>& matrix,
    const std::vector<int>& costs,
    const std::vector<int>& initial_solution,
    int m
) {
    std::vector<int> solution = initial_solution;
    int n = static_cast<int>(matrix.size());
    if (m < 2 || n < 2) return solution;

    std::vector<uint8_t> is_selected(n, 0);

    bool improved = true;
    while (improved) {
        improved = false;
        int best_delta = 0;
        int best_type = -1, best_i = -1, best_j_or_v = -1;

        for (int i = 0; i < m; ++i) {
            int next_i = (i + 1 == m) ? 0 : (i + 1);
            int u1 = solution[i], u2 = solution[next_i];
            int base_u = matrix[u1][u2];

            for (int j = i + 1; j < m; ++j) {
                int next_j = (j + 1 == m) ? 0 : (j + 1);
                if (j == next_i || i == next_j) continue;

                int v1 = solution[j], v2 = solution[next_j];
                int delta = (matrix[u1][v1] + matrix[u2][v2]) - (base_u + matrix[v1][v2]);
                if (delta < best_delta) {
                    best_delta = delta;
                    best_type = 0;
                    best_i = i;
                    best_j_or_v = j;
                }
            }
        }

        std::fill(is_selected.begin(), is_selected.end(), 0);
        for (int node : solution) is_selected[node] = 1;

        for (int i = 0; i < m; ++i) {
            int w = solution[i];
            int pred = solution[(i == 0) ? (m - 1) : (i - 1)];
            int succ = solution[(i + 1 == m) ? 0 : (i + 1)];
            int old_cost = costs[w] + matrix[pred][w] + matrix[w][succ];

            for (int v = 0; v < n; ++v) {
                if (is_selected[v]) continue;
                int delta = (costs[v] + matrix[pred][v] + matrix[v][succ]) - old_cost;
                if (delta < best_delta) {
                    best_delta = delta;
                    best_type = 1;
                    best_i = i;
                    best_j_or_v = v;
                }
            }
        }

        if (best_type == 0) {
            reverse_segment(solution, (best_i + 1) % m, best_j_or_v, m);
            improved = true;
        } else if (best_type == 1) {
            solution[best_i] = best_j_or_v;
            improved = true;
        }
    }
    return solution;
}

// Generate a very good reference solution using Iterated Local Search (ILS)
std::vector<int> generate_best_method_solution(
    const std::vector<std::vector<int>>& matrix,
    const std::vector<int>& costs,
    int n,
    int m,
    double time_limit_ms,
    std::mt19937& rng
) {
    std::vector<int> current_x = steepest_local_search(matrix, costs, generate_random_solution(n, m, rng), m);
    double current_cost = evaluate(matrix, costs, current_x);
    std::vector<int> best_x = current_x;
    double best_cost = current_cost;

    if (!(time_limit_ms > 0.0) || std::isnan(time_limit_ms)) {
        return best_x;
    }

    const auto start_time = std::chrono::steady_clock::now();
    std::uniform_int_distribution<int> dist_m(0, m - 1);

    while (true) {
        const auto now = std::chrono::steady_clock::now();
        const double elapsed_ms = std::chrono::duration<double, std::milli>(now - start_time).count();
        if (elapsed_ms >= time_limit_ms) break;

        std::vector<int> y = current_x;
        for (int step = 0; step < 2; ++step) {
            int i = dist_m(rng), j = dist_m(rng);
            if (i == j || j == (i + 1) % m || i == (j + 1) % m) continue;
            if (i > j) std::swap(i, j);
            reverse_segment(y, (i + 1) % m, j, m);
        }

        std::vector<uint8_t> sel(n, 0);
        for (int u : y) sel[u] = 1;
        std::vector<int> unsel;
        unsel.reserve(std::max(0, n - m));
        for (int v = 0; v < n; ++v) {
            if (!sel[v]) unsel.push_back(v);
        }
        if (!unsel.empty()) {
            std::shuffle(unsel.begin(), unsel.end(), rng);
            int swaps = std::min(2, static_cast<int>(unsel.size()));
            for (int s = 0; s < swaps; ++s) {
                y[dist_m(rng)] = unsel[s];
            }
        }

        y = steepest_local_search(matrix, costs, y, m);
        double y_cost = evaluate(matrix, costs, y);
        if (y_cost < current_cost - 1e-9) {
            current_x = y;
            current_cost = y_cost;
            if (current_cost < best_cost - 1e-9) {
                best_cost = current_cost;
                best_x = current_x;
            }
        }
    }
    return best_x;
}

struct SolutionSignature {
    std::vector<int> route;
    double cost;
    std::vector<uint8_t> has_node;
    std::vector<int> adj1;
    std::vector<int> adj2;

    SolutionSignature(const std::vector<int>& r, double c, int n)
        : route(r), cost(c), has_node(n, 0), adj1(n, -1), adj2(n, -1) {
        int m = static_cast<int>(r.size());
        for (int i = 0; i < m; ++i) {
            int u = r[i];
            int prev = r[(i - 1 + m) % m];
            int next = r[(i + 1) % m];
            if (u >= 0 && u < n) {
                has_node[u] = 1;
                adj1[u] = prev;
                adj2[u] = next;
            }
        }
    }
};

inline int count_common_nodes(const SolutionSignature& a, const SolutionSignature& b) {
    int common = 0;
    int n = static_cast<int>(b.has_node.size());
    for (int u : a.route) {
        if (u >= 0 && u < n && b.has_node[u]) common++;
    }
    return common;
}

inline int count_common_edges(const SolutionSignature& a, const SolutionSignature& b) {
    int common = 0;
    int m = static_cast<int>(a.route.size());
    int n = static_cast<int>(b.has_node.size());
    for (int i = 0; i < m; ++i) {
        int u = a.route[i];
        int v = a.route[(i + 1) % m];
        if (u >= 0 && u < n && b.has_node[u] && (b.adj1[u] == v || b.adj2[u] == v)) {
            common++;
        }
    }
    return common;
}

double pearson_correlation(const std::vector<double>& x, const std::vector<double>& y) {
    size_t N = x.size();
    if (N < 2 || N != y.size()) return 0.0;

    double mean_x = std::accumulate(x.begin(), x.end(), 0.0) / static_cast<double>(N);
    double mean_y = std::accumulate(y.begin(), y.end(), 0.0) / static_cast<double>(N);

    double num = 0.0, den_x = 0.0, den_y = 0.0;
    for (size_t i = 0; i < N; ++i) {
        double dx = x[i] - mean_x;
        double dy = y[i] - mean_y;
        num += dx * dy;
        den_x += dx * dx;
        den_y += dy * dy;
    }

    double denom = std::sqrt(den_x * den_y);
    return (denom > 1e-12) ? (num / denom) : 0.0;
}

void analyze_instance(const std::string& instance_file, const std::string& tag, double ils_time_ms) {
    auto data = read_file(instance_file);
    auto matrix = get_matrix(data);
    auto costs = get_costs(data);

    int n = static_cast<int>(data.size());
    int m = n / 2;
    if (n < 4 || m < 2) {
        throw std::runtime_error("Instance too small for cycle similarity analysis: " + instance_file);
    }

    const int NUM_OPTIMA = 1000;
    std::mt19937 rng(42);

    std::cout << "=== Analyzing Instance: " << instance_file << " (n=" << n << ", m=" << m << ") ===" << std::endl;
    auto t0 = std::chrono::steady_clock::now();

    std::vector<SolutionSignature> optima;
    optima.reserve(NUM_OPTIMA);

    int best_1000_idx = 0;
    for (int k = 0; k < NUM_OPTIMA; ++k) {
        if(k % 100 == 0) {
          std::cout << "\tLS " << k << "/" << "NUM_OPTIMA\n";
        }
        auto init_sol = generate_random_solution(n, m, rng);
        auto lo = greedy_local_search(matrix, costs, init_sol, m, rng);
        double c = evaluate(matrix, costs, lo);
        optima.emplace_back(lo, c, n);

        if (c < optima[best_1000_idx].cost) {
            best_1000_idx = k;
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    double gen_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "Generated " << NUM_OPTIMA << " Greedy Local Optima in " << gen_ms << " ms." << std::endl;
    std::cout << "Best of 1000 Greedy Local Optima Cost: " << optima[best_1000_idx].cost << std::endl;

    std::cout << "Generating best-so-far reference solution via ILS (" << ils_time_ms << " ms)..." << std::endl;
    auto ils_route = generate_best_method_solution(matrix, costs, n, m, ils_time_ms, rng);
    double ils_cost = evaluate(matrix, costs, ils_route);
    SolutionSignature best_ils(ils_route, ils_cost, n);
    std::cout << "Best ILS Reference Cost: " << best_ils.cost << std::endl << std::endl;

    std::vector<double> x_avg, y_avg_edges, y_avg_nodes;
    std::vector<double> x_best1000, y_best1000_edges, y_best1000_nodes;
    std::vector<double> x_ils, y_ils_edges, y_ils_nodes;

    for (int i = 0; i < NUM_OPTIMA; ++i) {
        long long sum_edges = 0;
        long long sum_nodes = 0;

        for (int j = 0; j < NUM_OPTIMA; ++j) {
            if (i == j) continue;
            sum_edges += count_common_edges(optima[i], optima[j]);
            sum_nodes += count_common_nodes(optima[i], optima[j]);
        }

        x_avg.push_back(optima[i].cost);
        y_avg_edges.push_back(static_cast<double>(sum_edges) / (NUM_OPTIMA - 1));
        y_avg_nodes.push_back(static_cast<double>(sum_nodes) / (NUM_OPTIMA - 1));

        if (i != best_1000_idx) {
            int ce = count_common_edges(optima[i], optima[best_1000_idx]);
            int cn = count_common_nodes(optima[i], optima[best_1000_idx]);
            x_best1000.push_back(optima[i].cost);
            y_best1000_edges.push_back(ce);
            y_best1000_nodes.push_back(cn);
        }

        int ce_ils = count_common_edges(optima[i], best_ils);
        int cn_ils = count_common_nodes(optima[i], best_ils);
        if (!(ce_ils == m && cn_ils == m)) {
            x_ils.push_back(optima[i].cost);
            y_ils_edges.push_back(ce_ils);
            y_ils_nodes.push_back(cn_ils);
        }
    }

    std::cout << "--- Pearson Correlation Coefficients (" << tag << ") ---" << std::endl;
    std::cout << "1. Avg Similarity vs Cost (Common Edges):           r = "
              << pearson_correlation(x_avg, y_avg_edges) << std::endl;
    std::cout << "2. Avg Similarity vs Cost (Common Nodes):           r = "
              << pearson_correlation(x_avg, y_avg_nodes) << std::endl;
    std::cout << "3. Sim to Best-of-1000 vs Cost (Common Edges):      r = "
              << pearson_correlation(x_best1000, y_best1000_edges) << std::endl;
    std::cout << "4. Sim to Best-of-1000 vs Cost (Common Nodes):      r = "
              << pearson_correlation(x_best1000, y_best1000_nodes) << std::endl;
    std::cout << "5. Sim to Best-Method (ILS) vs Cost (Common Edges): r = "
              << pearson_correlation(x_ils, y_ils_edges) << std::endl;
    std::cout << "6. Sim to Best-Method (ILS) vs Cost (Common Nodes): r = "
              << pearson_correlation(x_ils, y_ils_nodes) << std::endl << std::endl;

    auto write_csv = [](const std::string& fname, const std::string& y_header,
                        const std::vector<double>& xs, const std::vector<double>& ys) {
        std::ofstream out(fname);
        if (!out) {
            throw std::runtime_error("Failed to open output CSV file: " + fname);
        }
        out << "objective_cost," << y_header << "\n";
        for (size_t i = 0; i < xs.size(); ++i) {
            out << xs[i] << "," << ys[i] << "\n";
        }
    };

    write_csv(tag + "_1_avg_edges.csv",      "avg_common_edges",      x_avg,      y_avg_edges);
    write_csv(tag + "_2_avg_nodes.csv",      "avg_common_nodes",      x_avg,      y_avg_nodes);
    write_csv(tag + "_3_best1000_edges.csv", "best1000_common_edges", x_best1000, y_best1000_edges);
    write_csv(tag + "_4_best1000_nodes.csv", "best1000_common_nodes", x_best1000, y_best1000_nodes);
    write_csv(tag + "_5_bestILS_edges.csv",  "bestILS_common_edges",  x_ils,      y_ils_edges);
    write_csv(tag + "_6_bestILS_nodes.csv",  "bestILS_common_nodes",  x_ils,      y_ils_nodes);
}

int main(int argc, char* argv[]) {
    std::string instance1 = (argc > 1) ? argv[1] : "TSPA.csv";
    std::string instance2 = (argc > 2) ? argv[2] : "TSPB.csv";
    double ils_reference_time_ms = 5000.0;

    try {
        analyze_instance(instance1, "instance1", ils_reference_time_ms);
        analyze_instance(instance2, "instance2", ils_reference_time_ms);
        std::cout << "All 12 CSV datasets generated successfully. Exiting." << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
