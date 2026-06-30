// tests.cpp — lightweight assertion-based tests, no external framework needed.
// Build: g++ -std=c++17 -I include src/Graph.cpp src/UnionFind.cpp tests/tests.cpp -o run_tests
// Run:   ./run_tests
#include "Graph.h"
#include <cassert>
#include <iostream>

static int passed = 0, failed = 0;

#define CHECK(cond, msg) do { \
    if (cond) { passed++; } \
    else { failed++; cerr << "FAILED: " << msg << " (line " << __LINE__ << ")\n"; } \
} while (0)

void test_shortest_path_direct_friend_not_suggested() {
    Graph g;
    string a = "Alice", b = "Bob", c = "Carol";
    g.addFriend(a, b, 5);
    g.addFriend(b, c, 5);
    // Bob is a direct friend of Alice -> must never appear in suggestions
    auto suggestions = g.friendSuggestion(a);
    bool bobSuggested = false;
    for (auto& s : suggestions) if (s == "Bob") bobSuggested = true;
    CHECK(!bobSuggested, "direct friend Bob should not be suggested to Alice");
    CHECK(!suggestions.empty(), "Carol (friend-of-friend) should be suggested");
}

void test_shortest_path_finds_minimal_hops() {
    Graph g;
    g.addFriend("A", "B");
    g.addFriend("B", "C");
    g.addFriend("C", "D");
    g.addFriend("A", "E");
    g.addFriend("E", "D");
    auto path = g.shortPath("A", "D");
    // Two valid minimal paths exist (A-B-C-D or A-E-D); minimal length is 3 edges -> 3 or fewer
    CHECK(path.size() == 3, "shortest path A->D should be 2 hops (3 nodes), got size " + to_string(path.size()));
    CHECK(path.front() == "A" && path.back() == "D", "path should start at A and end at D");
}

void test_dijkstra_picks_cheaper_weighted_path() {
    Graph g;
    g.addFriend("A", "B", 10);
    g.addFriend("B", "C", 10);
    g.addFriend("A", "C", 1); // direct cheap edge
    string src = "A", dst = "C";
    auto result = g.dijkstra(src, dst);
    CHECK(result.first == 1, "dijkstra should pick direct low-weight edge, cost=1, got " + to_string(result.first));
    CHECK(result.second.size() == 2, "dijkstra path should be A->C directly");
}

void test_union_find_communities_disjoint() {
    UnionFind uf;
    uf.makeSet({"A", "B", "C", "D"});
    uf.unite("A", "B");
    uf.unite("C", "D");
    CHECK(uf.find("A") == uf.find("B"), "A and B should be in the same community");
    CHECK(uf.find("A") != uf.find("C"), "A and C should be in different communities");
}

void test_mutual_friends() {
    Graph g;
    g.addFriend("A", "B");
    g.addFriend("A", "C");
    g.addFriend("X", "B");
    g.addFriend("X", "C");
    string a = "A", x = "X";
    auto mutual = g.mutualFriends(a, x);
    CHECK(mutual.size() == 2, "A and X should share exactly 2 mutual friends (B, C)");
}

void test_no_path_returns_empty() {
    Graph g;
    g.addFriend("A", "B");
    g.addFriend("C", "D"); // disconnected component
    auto path = g.shortPath("A", "D");
    CHECK(path.empty(), "no path should exist between disconnected components");
}

int main() {
    test_shortest_path_direct_friend_not_suggested();
    test_shortest_path_finds_minimal_hops();
    test_dijkstra_picks_cheaper_weighted_path();
    test_union_find_communities_disjoint();
    test_mutual_friends();
    test_no_path_returns_empty();

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
