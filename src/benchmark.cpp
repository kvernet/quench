#include "quench/benchmark.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>

#include "quench/exact_solver.hpp"

namespace quench
{

    /**
     * @brief Approximate two-tailed 95% Student's-t quantile.
     *
     * A coarse lookup table, not a real t-distribution evaluation: for
     * n >= 30 it uses the normal approximation (1.96); below that it steps
     * through a handful of buckets rather than interpolating exactly. That
     * makes the resulting interval slightly *wider* than a precise table
     * would give in the middle of each bucket (e.g. df=9 gets the same
     * value as df=5, whose true quantile is larger) -- conservative, not
     * dangerous, but worth knowing if asked to justify the exact numbers.
     */
    static double t95(int df)
    {
        if (df >= 30)
            return 1.96;
        if (df >= 20)
            return 2.09;
        if (df >= 10)
            return 2.23;
        if (df >= 5)
            return 2.57;
        return 2.78; // df in [1, 4]
    }

    BenchmarkHarness::BenchmarkHarness(int num_runs, int seed_start)
        : num_runs_(num_runs), seed_start_(seed_start) {}

    std::pair<double, double> BenchmarkHarness::confidenceInterval(
        const std::vector<double> &data, double mean, double std_dev)
    {
        const int n = static_cast<int>(data.size());
        if (n < 2)
            return {mean, mean};
        const double t = t95(n - 1);
        const double margin = t * std_dev / std::sqrt(static_cast<double>(n));
        return {mean - margin, mean + margin};
    }

    std::pair<Statistics, std::vector<RunResult>> BenchmarkHarness::benchmark(
        const Graph &graph, MaxCutSolver &solver, const std::string &solver_name,
        int optimal_cut)
    {
        const int n = static_cast<int>(graph.size());
        const int e = static_cast<int>(edgeCount(graph));

        std::vector<double> cut_values;
        std::vector<double> times_ms;
        std::vector<RunResult> raw_results;
        cut_values.reserve(static_cast<std::size_t>(num_runs_));
        times_ms.reserve(static_cast<std::size_t>(num_runs_));
        raw_results.reserve(static_cast<std::size_t>(num_runs_));

        for (int i = 0; i < num_runs_; ++i)
        {
            const int seed = seed_start_ + i;

            // Reseed before every run. Without this, a solver with internal
            // randomness (annealing) just continues drawing from one long
            // stream across "runs" -- the recorded seed would be fictional,
            // and re-running with that seed later wouldn't reproduce this
            // result. Deterministic solvers no-op on reseed().
            solver.reseed(static_cast<unsigned>(seed));

            const auto start = std::chrono::high_resolution_clock::now();
            const int cut = solver.solve(graph);
            const auto end = std::chrono::high_resolution_clock::now();
            const double time_ms =
                std::chrono::duration<double, std::milli>(end - start).count();

            cut_values.push_back(static_cast<double>(cut));
            times_ms.push_back(time_ms);

            RunResult result;
            result.solver_name = solver_name;
            result.cut_value = cut;
            result.time_ms = time_ms;
            result.seed = seed;
            result.graph_size = n;
            result.graph_edges = e;
            result.approximation_ratio =
                (optimal_cut > 0) ? static_cast<double>(cut) / optimal_cut : 0.0;
            raw_results.push_back(result);
        }

        Statistics stats;
        stats.solver_name = solver_name;
        stats.num_runs = num_runs_;
        stats.graph_size = n;
        stats.graph_edges = e;
        stats.graph_density = density(graph);

        const double sum = std::accumulate(cut_values.begin(), cut_values.end(), 0.0);
        stats.mean = sum / num_runs_;

        double sq_sum = 0.0;
        for (double v : cut_values)
        {
            const double diff = v - stats.mean;
            sq_sum += diff * diff;
        }
        stats.std_dev = (num_runs_ > 1) ? std::sqrt(sq_sum / (num_runs_ - 1)) : 0.0;

        stats.min = *std::min_element(cut_values.begin(), cut_values.end());
        stats.max = *std::max_element(cut_values.begin(), cut_values.end());

        const auto ci = confidenceInterval(cut_values, stats.mean, stats.std_dev);
        stats.confidence_interval_lower = ci.first;
        stats.confidence_interval_upper = ci.second;

        const double time_sum = std::accumulate(times_ms.begin(), times_ms.end(), 0.0);
        stats.time_ms_mean = time_sum / num_runs_;

        double time_sq_sum = 0.0;
        for (double t : times_ms)
        {
            const double diff = t - stats.time_ms_mean;
            time_sq_sum += diff * diff;
        }
        stats.time_ms_std_dev =
            (num_runs_ > 1) ? std::sqrt(time_sq_sum / (num_runs_ - 1)) : 0.0;

        stats.beat_baseline_rate = 0.0;
        if (optimal_cut > 0)
        {
            int beat = 0;
            for (double v : cut_values)
            {
                if (v >= optimal_cut * 0.95)
                    ++beat;
            }
            stats.beat_baseline_rate = static_cast<double>(beat) / num_runs_;
        }

        return {stats, raw_results};
    }

    void BenchmarkHarness::runSuite(
        const std::vector<int> &graph_sizes, double edge_probability,
        const std::vector<std::pair<std::string, MaxCutSolver *>> &solvers,
        const std::string &output_file, const std::string &raw_output_file)
    {
        std::vector<Statistics> all_stats;
        std::vector<RunResult> all_raw;

        std::cout << "Running benchmark suite...\n";
        std::cout << "  Graph sizes: ";
        for (int n : graph_sizes)
            std::cout << n << " ";
        std::cout << "\n  Edge probability: " << edge_probability << "\n";
        std::cout << "  Solvers: ";
        for (const auto &[name, ptr] : solvers)
        {
            (void)ptr;
            std::cout << name << " ";
        }
        std::cout << "\n";

        for (int n : graph_sizes)
        {
            std::cout << "\nBenchmarking n=" << n << "...\n";

            const Graph graph = generateErdosRenyi(
                n,
                edge_probability,
                static_cast<unsigned>(42 + n));

            // Exact solver gives the true optimum whenever it's tractable.
            // No circular dependency: ExactSolver doesn't depend on
            // BenchmarkHarness, so it can just be included and used
            // directly here.
            int optimal = -1;
            if (n <= 25)
            {
                ExactSolver exact;
                optimal = exact.solve(graph);
                std::cout << "  optimal (exact) = " << optimal << "\n";
            }
            else
            {
                std::cout << "  n > 25: optimal unknown for this size --"
                             " approximation_ratio / beat_baseline_rate will read 0\n";
            }

            for (const auto &[name, solver] : solvers)
            {
                auto [stats, raw] = benchmark(graph, *solver, name, optimal);
                all_stats.push_back(stats);
                all_raw.insert(all_raw.end(), raw.begin(), raw.end());

                std::cout << "    " << name << ": mean=" << stats.mean
                          << " +/- " << stats.std_dev << "  (95% CI "
                          << stats.confidence_interval_lower << " - "
                          << stats.confidence_interval_upper << ")"
                          << "  time=" << stats.time_ms_mean << "ms\n";
            }
        }

        if (!output_file.empty())
        {
            writeCSV(all_stats, output_file);
            std::cout << "\nAggregate results written to " << output_file << "\n";
        }
        if (!raw_output_file.empty())
        {
            writeRawCSV(all_raw, raw_output_file);
            std::cout << "Raw per-run results written to " << raw_output_file << "\n";
        }
    }

    void BenchmarkHarness::writeCSV(
        const std::vector<Statistics> &stats,
        const std::string &filename)
    {
        std::ofstream file(filename);
        if (!file.is_open())
        {
            throw std::runtime_error("Could not open file: " + filename);
        }

        file << "solver,graph_size,graph_edges,graph_density,num_runs,mean,std_dev,"
                "min,max,ci_lower,ci_upper,beat_baseline_rate,"
                "time_ms_mean,time_ms_std_dev\n";

        for (const auto &s : stats)
        {
            file << s.solver_name << "," << s.graph_size << "," << s.graph_edges << ","
                 << std::fixed << std::setprecision(4) << s.graph_density << ","
                 << s.num_runs << "," << s.mean << "," << s.std_dev << "," << s.min
                 << "," << s.max << "," << s.confidence_interval_lower << ","
                 << s.confidence_interval_upper << "," << s.beat_baseline_rate << ","
                 << s.time_ms_mean << "," << s.time_ms_std_dev << "\n";
        }
    }

    void BenchmarkHarness::writeRawCSV(
        const std::vector<RunResult> &results,
        const std::string &filename)
    {
        std::ofstream file(filename);
        if (!file.is_open())
        {
            throw std::runtime_error("Could not open file: " + filename);
        }

        file << "solver,graph_size,graph_edges,seed,cut_value,time_ms,"
                "approximation_ratio\n";
        for (const auto &r : results)
        {
            file << r.solver_name << "," << r.graph_size << "," << r.graph_edges << ","
                 << r.seed << "," << r.cut_value << "," << std::fixed
                 << std::setprecision(4) << r.time_ms << "," << r.approximation_ratio
                 << "\n";
        }
    }

} // namespace quench
