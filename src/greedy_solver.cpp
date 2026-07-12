#include "quench/greedy_solver.hpp"
#include <algorithm>
#include <vector>

namespace quench
{

    int GreedySolver::solve(const Graph &graph)
    {
        int n = static_cast<int>(graph.size());

        // side[i] = 0 for side A, 1 for side B
        std::vector<int> side(n, -1);

        // Process vertices in order (could sort by degree for better results)
        std::vector<int> vertices(n);
        for (int i = 0; i < n; ++i)
            vertices[i] = i;

        // Optional: sort by descending degree (improves greedy performance)
        std::sort(vertices.begin(), vertices.end(), [&](int a, int b)
                  { return graph[a].size() > graph[b].size(); });

        int cut = 0;

        for (int v : vertices)
        {
            int gainA = 0, gainB = 0;

            // Compute cut increase if v goes to side A
            for (int u : graph[v])
            {
                if (side[u] == -1)
                    continue; // Unassigned vertex
                if (side[u] == 1)
                    gainA++; // Crossing edge
                // If side[u] == 0, no gain
            }

            // Compute cut increase if v goes to side B
            for (int u : graph[v])
            {
                if (side[u] == -1)
                    continue;
                if (side[u] == 0)
                    gainB++; // Crossing edge
            }

            // Place on side with larger gain
            if (gainA >= gainB)
            {
                side[v] = 0;
                cut += gainA;
            }
            else
            {
                side[v] = 1;
                cut += gainB;
            }
        }

        return cut;
    }

} // namespace quench
