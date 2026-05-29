#include "Graph.h"

int main() {
    Graph g;

    g.addFriend("Alice", "Bob");
    g.addFriend("Bob", "Carol");
    g.addFriend("Carol", "Dave");
    g.addFriend("Eve", "Frank");

    g.display();

    cout << "\nFriend Suggestions for Alice:\n";
    for (auto x : g.friendSuggestion("Alice"))
        cout << x << endl;

    cout << "\nShortest Path Alice to Dave:\n";
    auto path = g.shortPath("Alice", "Dave");

    for (auto x : path)
        cout << x << " ";

    return 0;
}