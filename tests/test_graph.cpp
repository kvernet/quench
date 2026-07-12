#include <catch2/catch_test_macros.hpp>
#include "quench/graph.hpp"

using namespace quench;

TEST_CASE("Graph validation works correctly", "[graph]")
{
    SECTION("Valid graph passes validation")
    {
        auto g = generateErdosRenyi(10, 0.3, 123);
        REQUIRE(validateGraph(g));
    }

    SECTION("Grid graph passes validation")
    {
        auto g = generateGrid(4, 5);
        REQUIRE(validateGraph(g));
    }

    SECTION("Invalid graph with self-loop fails")
    {
        Graph g(2);
        g[0].push_back(0); // Self-loop
        g[0].push_back(1);
        g[1].push_back(0);
        REQUIRE_FALSE(validateGraph(g));
    }

    SECTION("Invalid graph with directed edge fails")
    {
        Graph g(2);
        g[0].push_back(1); // Missing reverse edge
        REQUIRE_FALSE(validateGraph(g));
    }
}

TEST_CASE("Graph generators produce valid graphs", "[graph]")
{
    SECTION("Erdos-Renyi with p=0")
    {
        auto g = generateErdosRenyi(10, 0.0, 42);
        REQUIRE(validateGraph(g));
        REQUIRE(edgeCount(g) == 0);
    }

    SECTION("Erdos-Renyi with p=1")
    {
        auto g = generateErdosRenyi(5, 1.0, 42);
        REQUIRE(validateGraph(g));
        // Complete graph K5 has 10 edges
        REQUIRE(edgeCount(g) == 10);
    }

    SECTION("Grid graph dimensions")
    {
        auto g = generateGrid(3, 4);
        REQUIRE(validateGraph(g));
        REQUIRE(static_cast<int>(g.size()) == 12);
        // 3x4 grid has (3-1)*4 + 3*(4-1) = 8 + 9 = 17 edges
        REQUIRE(edgeCount(g) == 17);
    }
}

TEST_CASE("Edge count works correctly", "[graph]")
{
    SECTION("Empty graph")
    {
        Graph g(5);
        REQUIRE(edgeCount(g) == 0);
    }

    SECTION("Complete graph K4 has 6 edges")
    {
        auto g = generateErdosRenyi(4, 1.0, 42);
        REQUIRE(edgeCount(g) == 6);
    }
}

TEST_CASE("Graph generator throws on invalid input", "[graph]")
{
    SECTION("n < 1")
    {
        REQUIRE_THROWS_AS(generateErdosRenyi(0, 0.5, 42), std::invalid_argument);
    }

    SECTION("p < 0")
    {
        REQUIRE_THROWS_AS(generateErdosRenyi(5, -0.1, 42), std::invalid_argument);
    }

    SECTION("p > 1")
    {
        REQUIRE_THROWS_AS(generateErdosRenyi(5, 1.1, 42), std::invalid_argument);
    }

    SECTION("Grid with invalid dimensions")
    {
        REQUIRE_THROWS_AS(generateGrid(0, 5), std::invalid_argument);
    }
}
