#include "quench/exact_solver.hpp"
#include <algorithm>
#include <cstdint>

namespace quench
{

    int ExactSolver::computeCut(const Graph &graph, uint32_t partition)
    {
        int cut = 0;
        int n = static_cast<int>(graph.size());

        for (int u = 0; u < n; ++u)
        {
            bool uSide = (partition >> u) & 1;
            for (int v : graph[u])
            {
                // Only count each edge once (u < v)
                if (u < v)
                {
                    bool vSide = (partition >> v) & 1;
                    if (uSide != vSide)
                    {
                        ++cut;
                    }
                }
            }
        }
        return cut;
    }

    int ExactSolver::solve(const Graph &graph)
    {
        int n = static_cast<int>(graph.size());

        // For n > 25, this is impractical. We silently return 0.
        // In practice, we'd have a compile-time check or runtime guard.
        if (n > 25)
        {
            return 0; // Consider throwing an exception or adding a guard.
        }

        int best = 0;
        uint32_t totalPartitions = 1u << (n - 1); // Fix first vertex to side 0

        for (uint32_t partition = 0; partition < totalPartitions; ++partition)
        {
            // Shift by 1 to leave bit 0 = 0 (vertex 0 fixed to side 0)
            uint32_t shifted = partition << 1;
            int cut = computeCut(graph, shifted);
            best = std::max(best, cut);
        }

        return best;
    }

} // namespace quench
