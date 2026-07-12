/**
 * @file greedy_solver.hpp
 * @brief Greedy baseline solver for Max-Cut.
 *
 * Provides a simple, fast baseline for comparison.
 * Any serious solver should beat this.
 */

#pragma once

#include "quench/solver.hpp"

namespace quench
{

    /**
     * @brief Greedy Max-Cut solver.
     *
     * Places vertices one by one, assigning each to the side that
     * maximizes the immediate cut increase.
     *
     * Why greedy as baseline?
     * 
     * - Simple to implement and understand.
     * 
     * - Provides a performance "floor" to beat.
     * 
     * - Even greedy often achieves ~0.7-0.8 approximation ratio.
     *
     * Algorithm:
     * 
     * 1. Sort vertices by degree (optional, improves results).
     * 
     * 2. For each vertex, compute cut increase if placed on side A vs B.
     * 
     * 3. Place on the side with larger increase.
     *
     * Complexity: O(V² + E) time, O(V) memory.
     *
     * Edge cases:
     * 
     * - For tie, place on side A (arbitrary but deterministic).
     * 
     * - Works for any graph, including disconnected.
     *
     * @note This is a deterministic algorithm (given the order).
     */
    class GreedySolver : public MaxCutSolver
    {
    public:
        /**
         * @brief Solves Max-Cut using greedy placement.
         *
         * @param graph The input graph.
         * @return Cut value found.
         */
        int solve(const Graph &graph) override;
    };

} // namespace quench
