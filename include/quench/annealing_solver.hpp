/**
 * @file annealing_solver.hpp
 * @brief Simulated Annealing solver for Max-Cut.
 *
 * The solver under test. This is where the actual performance
 * characterization happens.
 */

#pragma once

#include "quench/solver.hpp"
#include <random>
#include <vector>

namespace quench
{

    /**
     * @brief Configuration for the Simulated Annealing solver.
     *
     * All parameters are exposed for benchmarking purposes.
     * This allows exploring the effect of each parameter on solution quality.
     */
    struct AnnealingConfig
    {
        double initial_temperature = 100.0; ///< Starting temperature
        double cooling_rate = 0.99;         ///< Multiplicative cooling factor
        int sweeps_per_temperature = 100;   ///< Metropolis steps per temperature
        int max_iterations = 100000;        ///< Total steps cap
        int seed = 42;                      ///< Random seed

        /**
         * Default configuration is reasonable for graphs with n ≈ 50-100.
         * For larger graphs, increase sweeps_per_temperature and max_iterations.
         */
        AnnealingConfig() = default;
    };

    /**
     * @brief Simulated Annealing for Max-Cut.
     *
     * Simulated annealing is a Monte Carlo method for global optimization.
     * It explores the solution space by allowing moves that decrease the
     * objective with a probability that depends on temperature.
     *
     * Why simulated annealing?
     *
     * - One of the best classical heuristics for Max-Cut.
     *
     * - Directly comparable to quantum annealing conceptually.
     *
     * - Provides a strong baseline for "what a classical solver can do."
     *
     * Algorithm:
     *
     * 1. Start with random partition.
     *
     * 2. For each temperature step, perform Metropolis sweeps.
     *
     * 3. Accept worse moves with probability exp(-Δ/T).
     *
     * 4. Cool down and repeat.
     *
     * 5. Track the best solution found.
     *
     * Complexity: O(iterations * avg_degree) time, O(V) memory.
     *
     * @note The solver maintains a "best" solution separately because
     *       SA can "unlearn" good solutions at high temperatures.
     */
    class AnnealingSolver : public MaxCutSolver
    {
    public:
        /**
         * @brief Construct with configuration.
         *
         * @param config Solver parameters.
         */
        explicit AnnealingSolver(const AnnealingConfig &config = AnnealingConfig());

        /**
         * @brief Solves Max-Cut using simulated annealing.
         *
         * @param graph The input graph.
         * @return Best cut value found.
         */
        int solve(const Graph &graph) override;

        /**
         * @brief Reseed the random number generator.
         *
         * Called before every benchmark run to ensure reproducibility.
         * Without this, runs would be correlated.
         */
        void reseed(unsigned int seed) override;

    private:
        /**
         * @brief Computes the initial cut for a random partition.
         */
        int initialCut(const Graph &graph, const std::vector<int> &side);

        /**
         * @brief Metropolis acceptance criterion.
         *
         * Accepts worse moves with probability exp(-Δ/T).
         *
         * @param delta Energy change (new - old, > 0 for worse).
         * @param temperature Current temperature.
         * @return true if move is accepted.
         */
        bool metropolisAccept(double delta, double temperature);

        AnnealingConfig config_;
        mutable std::mt19937 rng_;
        mutable std::uniform_real_distribution<double> dist01_;
    };

} // namespace quench
