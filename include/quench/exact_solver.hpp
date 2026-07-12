/**
 * @file exact_solver.hpp
 * @brief Brute-force exact solver for Max-Cut.
 *
 * Provides ground truth for small graphs (n ≤ 25).
 */

#pragma once

#include "quench/solver.hpp"

namespace quench
{

    /**
     * @brief Exact Max-Cut solver using brute-force enumeration.
     *
     * Iterates over all 2^(n-1) unique bipartitions and returns the maximum cut.
     *
     * Why 2^(n-1) not 2^n?
     * 
     * - A partition and its complement produce the same cut value.
     * 
     * - Fixing vertex 0 to one side eliminates redundant computations.
     * 
     * - This is a common optimization in Max-Cut literature.
     *
     * Complexity: O(E * 2^(n-1)) time, O(n) memory.
     *
     * Note on complexity:
     * 
     * - Straightforward implementation recomputes the cut from scratch for each
     *   partition: O(E) per partition → O(E * 2^(n-1)).
     * 
     * - Could optimize to O(n * 2^n) using Gray-code enumeration, where each
     *   partition differs by one bit and the cut is updated incrementally.
     * 
     * - For sparse Erdős–Rényi graphs (E ≈ n), the difference is small:
     *   O(n * 2^(n-1)) vs O(n * 2^n) → factor of 2.
     * 
     * - I chose simplicity over optimization for clarity and maintainability.
     *
     * Edge cases:
     * 
     * - Complete graph K_n: max cut = floor(n²/4).
     * 
     * - Empty graph: max cut = 0.
     * 
     * - Disconnected graphs: handled correctly (each component independent).
     *
     * @note Only suitable for n ≤ 25 (2^25 ≈ 33M partitions, ~30s runtime).
     */
    class ExactSolver : public MaxCutSolver
    {
    public:
        /**
         * @brief Computes the maximum cut by exhaustive search.
         *
         * Uses bitmasks to represent partitions compactly.
         *
         * @param graph The input graph.
         * @return Maximum cut value.
         */
        int solve(const Graph &graph) override;

    private:
        /**
         * @brief Computes cut size for a given partition.
         *
         * Complexity: O(E) time.
         *
         * @param graph The graph.
         * @param partition Bitmask: bit i = 0 for side A, 1 for side B.
         * @return Number of edges crossing the cut.
         */
        int computeCut(const Graph &graph, uint32_t partition);
    };

} // namespace quench
