/**
 * @file solver.hpp
 * @brief Abstract interface for Max-Cut solvers.
 *
 * This defines the common interface that all solvers implement.
 * The choice of runtime polymorphism (virtual dispatch) is deliberate
 * and documented below.
 */

#pragma once

#include "quench/graph.hpp"

namespace quench
{

    /**
     * @brief Abstract interface for Max-Cut solvers.
     *
     * Why virtual dispatch (runtime polymorphism) instead of templates?
     *
     * - Allows swapping solvers at runtime via CLI or configuration.
     *
     * - The number of solvers is small and fixed (exact, greedy, SA).
     *
     * - Runtime polymorphism is simple and sufficient for this use case.
     *
     * Why not `std::variant` or CRTP (static polymorphism)?
     *
     * - `std::variant` would require a visitor pattern, more complex.
     *
     * - CRTP is overkill for a small, fixed set of solvers.
     *
     * - Virtual function overhead is negligible for one `solve()` call per run.
     *
     * This design choice demonstrates engineering judgment: picking the
     * simplest adequate solution rather than over-engineering.
     */
    class MaxCutSolver
    {
    public:
        virtual ~MaxCutSolver() = default;

        /**
         * @brief Solves Max-Cut on the given graph.
         *
         * Returns the maximum cut value found by the solver.
         *
         * @param graph The input graph (adjacency list).
         * @return The size of the cut (number of edges crossing the partition).
         */
        virtual int solve(const Graph &graph) = 0;

        /**
         * @brief Reseed the solver's random number generator.
         *
         * For deterministic solvers (exact, greedy), this is a no-op.
         * For stochastic solvers (annealing), this ensures reproducibility.
         *
         * @param seed Random seed.
         */
        virtual void reseed(unsigned int seed)
        {
            (void)seed; // Default: no-op for deterministic solvers
        }
    };

} // namespace quench
