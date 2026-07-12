#include "quench/graph.hpp"
#include <stdexcept>
#include <unordered_set>

namespace quench
{

    Graph generateErdosRenyi(int n, double p, unsigned int seed)
    {
        if (n < 1)
        {
            throw std::invalid_argument("generateErdosRenyi: n must be >= 1");
        }
        if (p < 0.0 || p > 1.0)
        {
            throw std::invalid_argument("generateErdosRenyi: p must be in [0,1]");
        }

        Graph graph(n);
        std::mt19937 rng(seed);
        std::uniform_real_distribution<double> dist(0.0, 1.0);

        for (int i = 0; i < n; ++i)
        {
            for (int j = i + 1; j < n; ++j)
            {
                if (dist(rng) < p)
                {
                    graph[i].push_back(j);
                    graph[j].push_back(i);
                }
            }
        }

        return graph;
    }

    Graph generateGrid(int rows, int cols)
    {
        if (rows < 1 || cols < 1)
        {
            throw std::invalid_argument("generateGrid: rows and cols must be >= 1");
        }

        int n = rows * cols;
        Graph graph(n);

        auto index = [cols](int r, int c)
        { return r * cols + c; };

        for (int r = 0; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                int v = index(r, c);
                // Right neighbor
                if (c + 1 < cols)
                {
                    int u = index(r, c + 1);
                    graph[v].push_back(u);
                    graph[u].push_back(v);
                }
                // Down neighbor
                if (r + 1 < rows)
                {
                    int u = index(r + 1, c);
                    graph[v].push_back(u);
                    graph[u].push_back(v);
                }
            }
        }

        return graph;
    }

    bool validateGraph(const Graph &graph)
    {
        int n = static_cast<int>(graph.size());

        for (int u = 0; u < n; ++u)
        {
            std::unordered_set<int> seen;
            for (int v : graph[u])
            {
                // No self-loops
                if (v == u)
                    return false;

                // No duplicates within a vertex's adjacency list
                if (seen.find(v) != seen.end())
                    return false;
                seen.insert(v);

                // Undirected: if u has v, v must have u
                bool found = false;
                for (int w : graph[v])
                {
                    if (w == u)
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                    return false;
            }
        }
        return true;
    }

    int edgeCount(const Graph &graph)
    {
        int count = 0;
        for (const auto &neighbors : graph)
        {
            count += neighbors.size();
        }
        return count / 2; // Each edge counted twice
    }

    double density(const Graph &graph)
    {
        int n = static_cast<int>(graph.size());
        if (n < 2)
            return 0.0;
        int e = edgeCount(graph);
        int possible = n * (n - 1) / 2;
        return static_cast<double>(e) / possible;
    }

    int degree(const Graph &graph, int v)
    {
        return static_cast<int>(graph[v].size());
    }

} // namespace quench
