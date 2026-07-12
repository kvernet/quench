/**
 * @file main.cpp
 * @brief CLI entry point for the quench benchmarking harness.
 */

#include "quench/graph.hpp"
#include "quench/exact_solver.hpp"
#include "quench/greedy_solver.hpp"
#include "quench/annealing_solver.hpp"
#include "quench/benchmark.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <cmath>

using namespace quench;

/**
 * @brief Create SA configuration appropriate for the graph size.
 */
AnnealingConfig configForSize(int n, double p)
{
    AnnealingConfig config;
    config.initial_temperature = 200.0;
    config.cooling_rate = 0.998;
    // Dense graphs need more sweeps (more edges to consider)
    int base_sweeps = 100 * n;
    int density_multiplier = static_cast<int>(1 + 10 * p); // p=0.15→2.5, p=0.75→8.5
    config.sweeps_per_temperature = base_sweeps * density_multiplier / 2;
    config.max_iterations = 500000 + n * 20000 * density_multiplier / 2;
    config.seed = 42;
    return config;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::cerr << "Usage:"
                  << std::endl
                  << "\t" << argv[0] << " EDGE_PROBABILITY"
                  << std::endl;
        return 1;
    }
    std::cout << "quench — Max-Cut Benchmarking Harness\n";
    std::cout << "Complete Benchmark Suite\n";
    std::cout << "========================================\n\n";

    // === Configuration ===
    std::vector<int> graph_sizes = {10, 15, 20, 25, 30, 35, 40, 45, 50};
    double edge_probability = std::stod(argv[1]);
    int num_runs = 30;

    // === Create deterministic solvers ===
    GreedySolver greedy;

    std::vector<Statistics> all_stats;
    std::vector<RunResult> all_raw;

    for (int n : graph_sizes)
    {
        std::cout << "\nBenchmarking n=" << n << "...\n";

        auto graph = generateErdosRenyi(n, edge_probability, 42 + n);

        // Compute optimal for n <= 25
        int optimal = -1;
        if (n <= 25)
        {
            ExactSolver exact;
            optimal = exact.solve(graph);
            std::cout << "  optimal (exact) = " << optimal << "\n";
        }
        else
        {
            std::cout << "  n > 25: optimal unknown\n";
        }

        // Create SA with size-appropriate config
        auto config = configForSize(n, edge_probability);
        AnnealingSolver sa(config);

        // Benchmark
        BenchmarkHarness harness(num_runs, 42 + n * 100);

        // Greedy
        auto [greedy_stats, greedy_raw] = harness.benchmark(graph, greedy, "greedy", optimal);
        all_stats.push_back(greedy_stats);
        all_raw.insert(all_raw.end(), greedy_raw.begin(), greedy_raw.end());
        std::cout << "  greedy: mean=" << greedy_stats.mean
                  << " ± " << greedy_stats.std_dev << "\n";

        // SA
        auto [sa_stats, sa_raw] = harness.benchmark(graph, sa, "sa", optimal);
        all_stats.push_back(sa_stats);
        all_raw.insert(all_raw.end(), sa_raw.begin(), sa_raw.end());
        std::cout << "  sa: mean=" << sa_stats.mean
                  << " ± " << sa_stats.std_dev << "\n";

        double gap = (sa_stats.mean - greedy_stats.mean) / greedy_stats.mean * 100;
        std::cout << "  gap: " << (gap > 0 ? "+" : "") << gap << "%\n";
    }

    // Write results with density in filename
    std::string suffix = std::to_string(static_cast<int>(edge_probability * 100));
    std::string stats_file = "benchmark_results_p" + suffix + ".csv";
    std::string raw_file = "benchmark_raw_p" + suffix + ".csv";

    BenchmarkHarness::writeCSV(all_stats, stats_file);
    BenchmarkHarness::writeRawCSV(all_raw, raw_file);

    std::cout << "\nAggregate results written to " << stats_file << "\n";
    std::cout << "Raw per-run results written to " << raw_file << "\n";

    return 0;
}