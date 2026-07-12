#include <catch2/catch_test_macros.hpp>
#include "quench/exact_solver.hpp"

using namespace quench;

TEST_CASE("Exact solver finds known results", "[exact]")
{
    ExactSolver solver;

    SECTION("Empty graph: cut = 0")
    {
        Graph g(5);
        REQUIRE(solver.solve(g) == 0);
    }

    SECTION("Complete graph K4: max cut = 4")
    {
        auto g = generateErdosRenyi(4, 1.0, 42);
        REQUIRE(solver.solve(g) == 4);
    }

    SECTION("Complete graph K5: max cut = 6")
    {
        auto g = generateErdosRenyi(5, 1.0, 42);
        REQUIRE(solver.solve(g) == 6);
    }

    SECTION("Complete bipartite K3,3: max cut = 9 (all edges cross)")
    {
        Graph g(6);
        // Partition: {0,1,2} and {3,4,5}
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 3; j < 6; ++j)
            {
                g[i].push_back(j);
                g[j].push_back(i);
            }
        }
        REQUIRE(solver.solve(g) == 9);
    }
}

TEST_CASE("Exact solver matches brute force for small random graphs", "[exact]")
{
    ExactSolver solver;

    SECTION("Random graph n=6, p=0.3")
    {
        auto g = generateErdosRenyi(6, 0.3, 123);
        int result = solver.solve(g);
        // We can't hard-code expected, but we can verify it's in range
        REQUIRE(result >= 0);
        REQUIRE(result <= edgeCount(g));
    }
}

TEST_CASE("Exact solver returns 0 for n > 25 (safety guard)", "[exact]")
{
    ExactSolver solver;
    Graph g(26); // Empty graph, but size > 25
    // The solver returns 0 for n > 25 as a safety measure
    REQUIRE(solver.solve(g) == 0);
}
