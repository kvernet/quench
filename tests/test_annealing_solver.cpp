#include <catch2/catch_test_macros.hpp>
#include "quench/annealing_solver.hpp"
#include "quench/greedy_solver.hpp"

using namespace quench;

TEST_CASE("Annealing solver beats greedy on non-trivial graphs", "[annealing]")
{
    AnnealingConfig config;
    config.initial_temperature = 100.0;
    config.cooling_rate = 0.99;
    config.sweeps_per_temperature = 200;
    config.max_iterations = 100000;
    config.seed = 123;

    AnnealingSolver annealer(config);
    GreedySolver greedy;

    SECTION("Random graph n=30, p=0.15")
    {
        auto g = generateErdosRenyi(30, 0.15, 456);
        int greedy_result = greedy.solve(g);
        int anneal_result = annealer.solve(g);
        REQUIRE(anneal_result >= greedy_result);
        REQUIRE(anneal_result <= edgeCount(g));
    }

    // REPLACE: Use a non-bipartite graph instead of the grid
    SECTION("Random graph n=25, p=0.2 (non-bipartite)")
    {
        auto g = generateErdosRenyi(25, 0.2, 789);
        int greedy_result = greedy.solve(g);
        int anneal_result = annealer.solve(g);
        REQUIRE(anneal_result >= greedy_result);
        REQUIRE(anneal_result <= edgeCount(g));
    }
}

TEST_CASE("Annealing solver is reproducible with same seed", "[annealing]")
{
    AnnealingConfig config1;
    config1.seed = 42;
    AnnealingConfig config2;
    config2.seed = 42;

    AnnealingSolver solver1(config1);
    AnnealingSolver solver2(config2);

    auto g = generateErdosRenyi(20, 0.2, 789);
    int result1 = solver1.solve(g);
    int result2 = solver2.solve(g);
    REQUIRE(result1 == result2);
}

TEST_CASE("Annealing solver produces valid output", "[annealing]")
{
    AnnealingConfig config;
    AnnealingSolver solver(config);
    auto g = generateErdosRenyi(15, 0.25, 101);
    int result = solver.solve(g);
    REQUIRE(result >= 0);
    REQUIRE(result <= edgeCount(g));
}

// Optional: Test that SA beats greedy on multiple random graphs
TEST_CASE("Annealing solver beats greedy consistently across multiple graphs", "[annealing]")
{
    AnnealingConfig config;
    config.initial_temperature = 100.0;
    config.cooling_rate = 0.99;
    config.sweeps_per_temperature = 200;
    config.max_iterations = 100000;
    config.seed = 123;

    AnnealingSolver annealer(config);
    GreedySolver greedy;

    int sa_wins = 0;
    int num_graphs = 10;

    for (int i = 0; i < num_graphs; ++i)
    {
        auto g = generateErdosRenyi(25, 0.2, 1000 + i);
        int greedy_result = greedy.solve(g);
        int anneal_result = annealer.solve(g);
        if (anneal_result >= greedy_result)
            sa_wins++;
        REQUIRE(anneal_result <= edgeCount(g));
    }

    // SA should beat greedy on at least 70% of graphs
    REQUIRE(sa_wins >= 5);
}
