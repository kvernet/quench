#include <catch2/catch_test_macros.hpp>
#include "quench/greedy_solver.hpp"

using namespace quench;

TEST_CASE("Greedy solver works on known graphs", "[greedy]")
{
    GreedySolver solver;

    SECTION("Empty graph: cut = 0")
    {
        Graph g(5);
        REQUIRE(solver.solve(g) == 0);
    }

    SECTION("Single edge: cut = 1")
    {
        Graph g(2);
        g[0].push_back(1);
        g[1].push_back(0);
        REQUIRE(solver.solve(g) == 1);
    }

    SECTION("Complete graph K4: should get at least some cut")
    {
        auto g = generateErdosRenyi(4, 1.0, 42);
        // Greedy on K4 should find cut >= 3 (usually 4)
        REQUIRE(solver.solve(g) >= 3);
    }
}

TEST_CASE("Greedy solver is deterministic for same graph", "[greedy]")
{
    GreedySolver solver;
    auto g = generateErdosRenyi(10, 0.3, 123);
    int result1 = solver.solve(g);
    int result2 = solver.solve(g);
    REQUIRE(result1 == result2);
}

TEST_CASE("Greedy solver produces valid output", "[greedy]")
{
    GreedySolver solver;
    auto g = generateErdosRenyi(8, 0.4, 456);
    int result = solver.solve(g);
    REQUIRE(result >= 0);
    REQUIRE(result <= edgeCount(g));
}
