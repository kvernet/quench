/**
 * @file benchmark.hpp
 * @brief Benchmarking harness for Max-Cut solvers.
 *
 * Runs each solver multiple times with different seeds and computes
 * statistics. Outputs results to CSV for further analysis.
 *
 * This is the core of the quench project — it demonstrates how to
 * design a rigorous benchmarking experiment.
 */

#pragma once

#include "quench/solver.hpp"
#include "quench/graph.hpp"
#include <vector>
#include <string>
#include <chrono>

namespace quench
{

    /**
     * @brief Results from a single solver run.
     */
    struct RunResult
    {
        std::string solver_name;    ///< Name of the solver
        int cut_value;              ///< Cut value found
        double time_ms;             ///< Wall-clock time in milliseconds
        int seed;                   ///< Random seed used
        int graph_size;             ///< Number of vertices
        int graph_edges;            ///< Number of edges
        double approximation_ratio; ///< cut_value / optimal (if known)
    };

    /**
     * @brief Aggregated statistics across multiple runs.
     */
    struct Statistics
    {
        std::string solver_name;
        int graph_size;
        int graph_edges;
        double graph_density;
        int num_runs;
        double mean;
        double std_dev;
        double min;
        double max;
        double confidence_interval_lower; // 95% CI
        double confidence_interval_upper;
        double beat_baseline_rate; // Fraction of runs beating baseline
        double time_ms_mean;
        double time_ms_std_dev;
    };

    /**
     * @brief Benchmarking harness.
     *
     * Runs solvers on a graph multiple times and computes statistics.
     * Designed for reproducibility — every run uses a different seed.
     *
     * Usage:
     * 
     *   BenchmarkHarness harness;
     *   auto stats = harness.benchmark(graph, solver, num_runs);
     *   harness.writeCSV("results.csv", stats);
     */
    class BenchmarkHarness
    {
    public:
        /**
         * @brief Configure the harness.
         *
         * @param num_runs Number of runs per solver (default: 50).
         * @param seed_start Starting seed (each run increments).
         */
        explicit BenchmarkHarness(int num_runs = 50, int seed_start = 42);

        /**
         * @brief Benchmark a single solver on a graph.
         *
         * Runs the solver `num_runs` times with different seeds.
         *
         * @param graph The graph to benchmark on.
         * @param solver The solver to benchmark.
         * @param solver_name Name for output.
         * @param optimal_cut Known optimal cut (optional, for approximation ratio).
         * @return Pair of (aggregated statistics, per-run raw results).
         */
        std::pair<Statistics, std::vector<RunResult>> benchmark(
            const Graph &graph,
            MaxCutSolver &solver,
            const std::string &solver_name,
            int optimal_cut = -1);

        /**
         * @brief Run a complete benchmark suite.
         *
         * Tests multiple solvers across multiple graph sizes.
         * This is the main entry point for the benchmarking experiment.
         *
         * @param graph_sizes Vector of vertex counts to test.
         * @param edge_probability Edge probability for Erdős–Rényi graphs.
         * @param solvers Map of solver name -> solver pointer.
         * @param output_file CSV file to write results to.
         * @param raw_output_file CSV file to write raw results to.
         */
        void runSuite(
            const std::vector<int> &graph_sizes,
            double edge_probability,
            const std::vector<std::pair<std::string, MaxCutSolver *>> &solvers,
            const std::string &output_file = "",
            const std::string &raw_output_file = "");

        /**
         * @brief Write statistics to CSV.
         *
         * @param stats Vector of statistics to write.
         * @param filename Output file name.
         */
        static void writeCSV(const std::vector<Statistics> &stats, const std::string &filename);

        /**
         * @brief Write raw results to CSV.
         *
         * @param results Vector of individual run results.
         * @param filename Output file name.
         */
        static void writeRawCSV(const std::vector<RunResult> &results, const std::string &filename);

    private:
        /**
         * @brief Compute 95% confidence interval using t-distribution.
         *
         * @param data Vector of run results.
         * @param mean Pre-computed mean.
         * @param std_dev Pre-computed standard deviation.
         * @return Pair of (lower, upper) bounds.
         */
        std::pair<double, double> confidenceInterval(
            const std::vector<double> &data, double mean, double std_dev);

        int num_runs_;
        int seed_start_;
    };

} // namespace quench
