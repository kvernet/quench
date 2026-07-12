#include "quench/annealing_solver.hpp"
#include <algorithm>
#include <cmath>

namespace quench
{

    AnnealingSolver::AnnealingSolver(const AnnealingConfig &config)
        : config_(config), rng_(config.seed), dist01_(0.0, 1.0)
    {
    }

    int AnnealingSolver::initialCut(const Graph &graph, const std::vector<int> &side)
    {
        int cut = 0;
        int n = static_cast<int>(graph.size());
        for (int u = 0; u < n; ++u)
        {
            for (int v : graph[u])
            {
                if (u < v && side[u] != side[v])
                {
                    ++cut;
                }
            }
        }
        return cut;
    }

    bool AnnealingSolver::metropolisAccept(double delta, double temperature)
    {
        if (delta >= 0)
            return true; // Improvement or neutral: always accept

        // delta < 0: worsening move, accept with probability exp(delta/temperature)
        double p = std::exp(-delta / temperature);
        return dist01_(rng_) < p;
    }

    int AnnealingSolver::solve(const Graph &graph)
    {
        int n = static_cast<int>(graph.size());

        // Initialize random partition
        std::vector<int> side(n);
        std::uniform_int_distribution<int> sideDist(0, 1);
        for (int i = 0; i < n; ++i)
        {
            side[i] = sideDist(rng_);
        }

        int currentCut = initialCut(graph, side);
        int bestCut = currentCut;
        std::vector<int> bestSide = side;

        double temperature = config_.initial_temperature;
        int iterations = 0;

        while (iterations < config_.max_iterations)
        {
            // Perform sweeps at current temperature
            for (int sweep = 0; sweep < config_.sweeps_per_temperature; ++sweep)
            {
                // Pick a random vertex to flip
                std::uniform_int_distribution<int> vertexDist(0, n - 1);
                int v = vertexDist(rng_);

                // Compute change in cut if v is flipped
                int delta = 0;
                for (int u : graph[v])
                {
                    if (side[u] == side[v])
                    {
                        delta += 1; // Edge becomes crossing → cut increases
                    }
                    else
                    {
                        delta -= 1; // Edge becomes non-crossing → cut decreases
                    }
                }

                // Metropolis acceptance
                if (metropolisAccept(delta, temperature))
                {
                    side[v] = 1 - side[v];
                    currentCut += delta;

                    // Track best
                    if (currentCut > bestCut)
                    {
                        bestCut = currentCut;
                        bestSide = side;
                    }
                }

                ++iterations;
                if (iterations >= config_.max_iterations)
                    break;
            }

            // Cool down
            temperature *= config_.cooling_rate;
        }

        return bestCut;
    }

    void AnnealingSolver::reseed(unsigned int seed)
    {
        rng_.seed(seed);
        dist01_ = std::uniform_real_distribution<double>(0.0, 1.0);
    }

} // namespace quench
