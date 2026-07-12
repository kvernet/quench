# Solver Documentation: `quench`

This document provides a detailed explanation of each Max-Cut solver implemented in `quench`, including the algorithms, design decisions, and complexity analysis.

---

## Notation

Throughout this document, we use the following graph theory notation:

| Symbol | Meaning |
|--------|---------|
| **G** | The graph itself |
| **V** | Set of vertices (nodes) in the graph. \|V\| = number of vertices |
| **E** | Set of edges (connections) in the graph. \|E\| = number of edges |
| **n** | Number of vertices: n = \|V\| |
| **m** | Number of edges: m = \|E\| |
| **S** | One side of the partition (the other side is V\S) |
| **cut(S)** | Number of edges crossing from S to V\S |
| **deg(v)** | Degree of vertex v (number of neighbors) |
| **Δ** | Change in cut value after a flip (improvement if positive) |
| **T** | Temperature in simulated annealing |
| **p** | Edge probability in Erdős–Rényi graphs (edge included with probability p) |

---

## Overview of Max-Cut

**Problem:** Given an undirected graph **G = (V, E)**, partition the vertices **V** into two sets **(S** and **V\S)** to maximize the number of edges **E** crossing between the two sets.

**Formally:** Maximize the cut:
```
cut(S) = |{ (u,v) ∈ E : u ∈ S, v ∈ V\S }|
```

**Applications:** Statistical physics (Ising model ground states), circuit design (VLSI layout), social network analysis, and **quantum computing** (QUBO formulation).

**Relationship to Quantum Computing:** Max-Cut is equivalent to finding the ground state of an Ising model. This is exactly the problem that quantum annealing (D-Wave's technology) solves natively.

---

## Solver 1: Exact Solver

### Algorithm

**Brute-Force Enumeration:** Iterate over all 2^(n-1) unique bipartitions.

**Why 2^(n-1), not 2^n?** A partition and its complement produce the same cut value. Fixing vertex 0 to side 0 eliminates redundant computation.

**Optimization:** Uses bitmask representation for compactness and speed.

### Complexity

| Metric | Value |
|--------|-------|
| Time | O(m · 2^(n-1)) |
| Space | O(n) |

**Why Not O(n·2^n)?** A Gray-code enumeration would achieve O(n·2^n) by updating the cut incrementally. For sparse graphs, the difference is small, and the simpler implementation was chosen for clarity.

### When to Use

- n ≤ 20 (2^20 ≈ 1M partitions, ~1s runtime)
- Ground truth for validation
- Finding the true optimum for small instances

### Code

```cpp
int ExactSolver::solve(const Graph& graph) {
    int n = graph.size();  // n = |V|
    int best = 0;
    uint32_t totalPartitions = 1u << (n - 1);  // Fix vertex 0 to side A
    
    for (uint32_t partition = 0; partition < totalPartitions; ++partition) {
        uint32_t shifted = partition << 1;  // Leave bit 0 = 0 (side A)
        int cut = computeCut(graph, shifted);
        best = std::max(best, cut);
    }
    return best;
}
```

---

## Solver 2: Greedy Solver

### Algorithm

**Sequential Placement:** Process vertices in descending order of degree.

1. Sort vertices by degree (high-degree first)
2. For each vertex, compute the cut increase if placed on side A vs side B
3. Place on the side with the larger immediate gain

**Why Sort by Degree?** High-degree vertices have more influence on the cut. Placing them first gives later vertices more settled neighbors to react to, improving overall quality.

### Complexity

| Metric | Value |
|--------|-------|
| Time | O(n² + m) |
| Space | O(n) |

### Guarantee

Always finds a cut with at least m/2 edges. This is a tight bound — for bipartite graphs, it finds the optimal cut (all m edges).

### When to Use

- Fast baseline for comparison
- Large graphs where exact solver is infeasible
- Problems where speed matters more than optimality

### Code

```cpp
int GreedySolver::solve(const Graph& graph) {
    int n = graph.size();  // n = |V|
    std::vector<int> side(n, -1);  // side[v] = 0 or 1, -1 = unassigned
    
    // Sort vertices by descending degree
    std::vector<int> vertices(n);
    std::iota(vertices.begin(), vertices.end(), 0);
    std::sort(vertices.begin(), vertices.end(), [&](int a, int b) {
        return graph[a].size() > graph[b].size();  // Compare degree
    });
    
    int cut = 0;
    for (int v : vertices) {
        int gainA = 0, gainB = 0;
        for (int u : graph[v]) {  // All neighbors u of v
            if (side[u] == -1) continue;  // Unassigned vertex
            if (side[u] == 1) gainA++;   // Edge crosses if v goes to A
            if (side[u] == 0) gainB++;   // Edge crosses if v goes to B
        }
        // Place v on side with larger immediate gain
        if (gainA >= gainB) {
            side[v] = 0;
            cut += gainA;
        } else {
            side[v] = 1;
            cut += gainB;
        }
    }
    return cut;
}
```

---

## Solver 3: Simulated Annealing (SA)

### Algorithm

**Simulated Annealing** is a probabilistic optimization technique inspired by the physical process of annealing in metallurgy.

### Steps

1. **Initialize:** Generate a random partition (each vertex assigned to side 0 or 1), set initial temperature T₀
2. **For each temperature T:**
   - Perform **sweeps** (vertex flip attempts)
   - Compute **Δ** = change in cut value (Δ > 0 = improvement)
   - Accept or reject using the **Metropolis criterion**
   - Track best solution found
3. **Cool:** Multiply temperature by `cooling_rate` (T = T × α, where α < 1)
4. **Repeat** until `max_iterations` reached

### Metropolis Criterion

**For a maximization problem (Max-Cut):**
- If Δ ≥ 0 (improvement or neutral): **always accept**
- If Δ < 0 (worsening): accept with probability **exp(Δ/T)**

Since Δ is negative, exp(Δ/T) is between 0 and 1. This allows the algorithm to escape local optima by occasionally accepting worse solutions.

### Complexity

| Metric | Value |
|--------|-------|
| Time | O(iterations · avg_degree) |
| Space | O(n) |

### Parameters

| Parameter | Symbol | Purpose | Typical Value |
|-----------|--------|---------|---------------|
| `initial_temperature` | T₀ | Starting temperature (higher = more exploration) | 100.0 - 200.0 |
| `cooling_rate` | α | Rate at which temperature decreases (slower = more exploration) | 0.99 - 0.998 |
| `sweeps_per_temperature` | — | Attempts per temperature level | 20n to 100n |
| `max_iterations` | — | Total iteration budget (stops even if temperature not reached) | Scales with n |

### Why Simulated Annealing?

1. **Directly comparable to quantum annealing** — both explore the Ising model energy landscape
2. **One of the best classical heuristics** for Max-Cut
3. **Provides a strong baseline** for what a classical solver can achieve
4. **Parameter sensitivity** reveals important insights about optimization

### Code

```cpp
bool AnnealingSolver::metropolisAccept(double delta, double temperature) {
    if (delta >= 0) return true;  // Improvement: always accept
    // Worsening: accept with probability exp(delta/T)
    // delta is negative, so exp(delta/T) is between 0 and 1
    return dist01_(rng_) < std::exp(delta / temperature);
}

int AnnealingSolver::solve(const Graph& graph) {
    int n = graph.size();  // n = |V|
    
    // Initialize random partition
    std::vector<int> side(n);
    for (int i = 0; i < n; ++i) {
        side[i] = randomSide();  // 0 or 1 with equal probability
    }
    
    int currentCut = computeCut(graph, side);
    int bestCut = currentCut;
    
    double temperature = initial_temperature;
    int iterations = 0;
    
    while (iterations < max_iterations) {
        for (int sweep = 0; sweep < sweeps_per_temperature; ++sweep) {
            int v = randomVertex(n);  // Pick a random vertex
            
            // Compute Δ = change in cut if vertex v is flipped
            int delta = computeDelta(graph, side, v);
            
            if (metropolisAccept(delta, temperature)) {
                side[v] = 1 - side[v];  // Flip side
                currentCut += delta;
                if (currentCut > bestCut) bestCut = currentCut;
            }
            ++iterations;
        }
        temperature *= cooling_rate;
    }
    return bestCut;
}
```

---

## Comparison Table

| Metric | Exact | Greedy | SA |
|--------|-------|--------|-----|
| **Type** | Deterministic | Deterministic | Stochastic |
| **Runtime** | Exponential (n ≤ 20) | O(n² + m) | O(iterations · avg_degree) |
| **Memory** | O(n) | O(n) | O(n) |
| **Quality** | Optimal | ≥ m/2 | Near-optimal |
| **Reproducible** | Yes | Yes | Yes (with seed) |
| **Parallelizable** | No | No | Yes |
| **Best Use** | Ground truth | Fast baseline | Quality solutions |

---

## Key Talking Points

### Why Greedy is a Strong Baseline

> "Greedy is surprisingly competitive on sparse graphs. It's deterministic, fast, and always finds a cut with at least m/2 edges. On bipartite graphs, it actually finds the optimal cut — all m edges can cross. This makes it a legitimate baseline: if a stochastic solver can't consistently beat greedy, that tells you something important about the problem instance."

### Parameter Sensitivity

> "SA's performance depends on parameters. My initial parameters (100,000 iterations) gave disappointing results. Once I scaled parameters with graph size — SA became competitive across all sizes. Benchmarking a stochastic solver requires careful parameter tuning."

### Connection to D-Wave

> "Max-Cut is equivalent to finding the ground state of the Ising model. This is the same mathematical framework that D-Wave's quantum annealers solve natively. Benchmarking classical solvers on Max-Cut, is essential to understand the classical performance baseline — which is essential for evaluating any claimed quantum advantage."

### The Importance of Multiple Runs

> "SA's standard deviation grows with graph size — from 0 at n=10 to 1.44 at n=50. This means a single run could give a misleading result. That's why I use 30 runs with different seeds and report confidence intervals."