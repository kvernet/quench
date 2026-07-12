/**
 * @file graph.hpp
 * @brief Graph representation and generators for Max-Cut benchmarking.
 *
 * This module provides the graph data structure and generators for the
 * quench benchmarking harness. The graph is represented as an adjacency
 * list, which is memory-efficient for sparse graphs.
 *
 * Design decisions documented here are interview talking points.
 */

#pragma once

#include <vector>
#include <random>
#include <cstdint>

namespace quench
{

    /**
     * @brief Graph representation using adjacency lists.
     *
     * graph[i] = vector of vertex indices adjacent to vertex i.
     *
     * Why adjacency list over matrix:
     *
     * - Erdős–Rényi random graphs with p = 0.05-0.2 are sparse.
     *
     * - Memory: O(V + E) vs O(V²) for matrix.
     *
     * - Iteration over neighbors is O(degree) vs O(V) for matrix.
     *
     * - For dense graphs (p > 0.5), a flat matrix would be better.
     *
     * This design choice demonstrates understanding of data structure
     * selection based on problem properties.
     *
     * @note Undirected graphs only. For each edge (u,v), both u∈adj[v] and v∈adj[u].
     */
    using Graph = std::vector<std::vector<int>>;

    /**
     * @brief Generates Erdős–Rényi random graphs.
     *
     * Each edge (i,j) for i < j is included with probability p.
     *
     * Why Erdős–Rényi?
     *
     * - Canonical random graph model in the literature.
     *
     * - Provides a controlled parameter (p) for varying sparsity.
     *
     * - Allows testing how graph density affects solver performance.
     *
     * Complexity: O(V²) time, O(V + E) memory.
     *
     * @param n Number of vertices.
     * @param p Edge probability (0.0 to 1.0).
     * @param seed Random seed for reproducibility.
     * @return Graph adjacency list.
     *
     * @throws std::invalid_argument if n < 1 or p < 0 or p > 1.
     */
    Graph generateErdosRenyi(int n, double p, unsigned int seed = 42);

    /**
     * @brief Generates a grid graph (rectangular lattice).
     *
     * Why a grid?
     *
     * - Structured graph with known properties (planar, bipartite, treewidth min(n,m)).
     *
     * - Contrast with random graphs: structure may affect solver performance.
     *
     * - Provides a benchmark baseline with different topological properties.
     *
     * Complexity: O(rows*cols) time and memory.
     *
     * @param rows Number of rows (≥ 1).
     * @param cols Number of columns (≥ 1).
     * @return Grid graph as adjacency list.
     *
     * @throws std::invalid_argument if rows < 1 or cols < 1.
     */
    Graph generateGrid(int rows, int cols);

    /**
     * @brief Validates a graph for consistency.
     *
     * Checks:
     *
     * 1. Graph is undirected: if u ∈ adj[v], then v ∈ adj[u].
     *
     * 2. No self-loops: u ∉ adj[u].
     *
     * 3. No duplicate edges.
     *
     * Why validation?
     *
     * - Catches bugs in graph generation early.
     *
     * - Ensures benchmark results are meaningful (bad inputs = bad outputs).
     *
     * - Simple to implement, high payoff.
     *
     * Complexity: O(V + E) time.
     *
     * @param graph The graph to validate.
     * @return true if valid.
     */
    bool validateGraph(const Graph &graph);

    /**
     * @brief Returns the number of edges in a graph.
     *
     * Complexity: O(V) time (counts first half of adjacency).
     *
     * @param graph The graph.
     * @return Number of undirected edges.
     */
    int edgeCount(const Graph &graph);

    /**
     * @brief Density of the graph (edges / possible edges).
     *
     * @param graph The graph.
     * @return Density of the graph.
     */
    double density(const Graph &graph);

    /**
     * @brief Returns the degree of a vertex.
     *
     * Complexity: O(1) time.
     *
     * @param graph The graph.
     * @param v Vertex index.
     * @return Degree of vertex v.
     */
    int degree(const Graph &graph, int v);

} // namespace quench
