#include "Graph.h"
#include <limits>

void printMenu() {
    cout << "\n===== Social Network Menu =====\n";
    cout << "1.  Add User\n";
    cout << "2.  Add Friend\n";
    cout << "3.  Remove Friend\n";
    cout << "4.  Display Network\n";
    cout << "5.  Friend Suggestions\n";
    cout << "6.  Shortest Path (BFS)\n";
    cout << "7.  Shortest Path (Dijkstra)\n";
    cout << "8.  Mutual Friends\n";
    cout << "9.  Top Influencers\n";
    cout << "10. Show Communities\n";
    cout << "11. Closeness Centrality\n";
    cout << "12. Export to Graphviz\n";
    cout << "0.  Exit\n";
    cout << "================================\n";
    cout << "Enter choice: ";
}

int main() {
    Graph g;
    g.loadFromFile("friends.csv");

    if (g.getGraph().empty()) {
        g.addUser({"Alice", 30, "Engineer",       {"coding", "hiking"}});
        g.addUser({"Bob",   25, "Designer",        {"art", "music"}});
        g.addUser({"Carol", 28, "Data scientist",  {"ml", "hiking"}});
        g.addUser({"Dave",  32, "Backend dev",     {"coding", "chess"}});
        g.addUser({"Eve",   26, "Product manager", {"travel", "reading"}});
        g.addUser({"Frank", 24, "ML engineer",     {"ml", "coding"}});

        g.addFriend("Alice", "Bob",   8);
        g.addFriend("Bob",   "Carol", 5);
        g.addFriend("Carol", "Dave",  7);
        g.addFriend("Eve",   "Frank", 4);
        g.addFriend("Frank", "Carol", 6);

        g.saveToFile("friends.csv");
        cout << "Sample data loaded and saved.\n";
    } else {
        cout << "Data loaded from friends.csv\n";
    }

    int choice;
    do {
        printMenu();
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 1) {
            string name, bio;
            int age;
            vector<string> interests;
            cout << "Name: ";    getline(cin, name);
            cout << "Age: ";     cin >> age;
            cin.ignore();
            cout << "Bio: ";     getline(cin, bio);
            cout << "Interests (space separated): ";
            string line;
            getline(cin, line);
            stringstream ss(line);
            string word;
            while (ss >> word) interests.push_back(word);
            g.addUser({name, age, bio, interests});
            g.saveToFile("friends.csv");
            cout << "User added.\n";

        } else if (choice == 2) {
            string u, v;
            int w;
            cout << "User 1: ";   getline(cin, u);
            cout << "User 2: ";   getline(cin, v);
            cout << "Weight (friendship strength 1-10): "; cin >> w;
            cin.ignore();
            g.addFriend(u, v, w);
            g.saveToFile("friends.csv");
            cout << "Friendship added.\n";

        } else if (choice == 3) {
            string u, v;
            cout << "User 1: "; getline(cin, u);
            cout << "User 2: "; getline(cin, v);
            g.removeFriend(u, v);
            g.saveToFile("friends.csv");
            cout << "Friendship removed.\n";

        } else if (choice == 4) {
            cout << "\n";
            g.display();

        } else if (choice == 5) {
            string u;
            cout << "Username: "; getline(cin, u);
            auto suggestions = g.friendSuggestion(u);
            if (suggestions.empty()) cout << "No suggestions found.\n";
            else {
                cout << "Suggestions for " << u << ":\n";
                for (auto& s : suggestions) cout << "  - " << s << "\n";
            }

        } else if (choice == 6) {
            string u, v;
            cout << "From: "; getline(cin, u);
            cout << "To:   "; getline(cin, v);
            auto path = g.shortPath(u, v);
            if (path.empty()) cout << "No path found.\n";
            else {
                for (auto& node : path) cout << node << " ";
                cout << "\n";
            }

        } else if (choice == 7) {
            string u, v;
            cout << "From: "; getline(cin, u);
            cout << "To:   "; getline(cin, v);
            auto result = g.dijkstra(u, v);
            int cost = result.first;
            auto path = result.second;
            if (cost == -1) cout << "No path found.\n";
            else {
                for (auto& node : path) cout << node << " ";
                cout << "\nTotal cost: " << cost << "\n";
            }

        } else if (choice == 8) {
            string u, v;
            cout << "User 1: "; getline(cin, u);
            cout << "User 2: "; getline(cin, v);
            auto mutual = g.mutualFriends(u, v);
            if (mutual.empty()) cout << "No mutual friends.\n";
            else {
                cout << "Mutual friends:\n";
                for (auto& m : mutual) cout << "  - " << m << "\n";
            }

        } else if (choice == 9) {
            int n;
            cout << "How many top influencers: "; cin >> n;
            cin.ignore();
            cout << "\nTop " << n << " Influencers:\n";
            for (auto& it : g.topInfluencer(n))
                cout << "  " << it.first << " - degree: " << it.second << "\n";

        } else if (choice == 10) {
            cout << "\n";
            g.detectCommunities();

        } else if (choice == 11) {
            string u;
            cout << "Username: "; getline(cin, u);
            cout << "Closeness centrality of " << u
                 << ": " << g.closenessCentrality(u) << "\n";

        } else if (choice == 12) {
            string filename;
            cout << "Output filename (e.g. network.dot): ";
            getline(cin, filename);
            g.exportToDot(filename);

        } else if (choice != 0) {
            cout << "Invalid choice.\n";
        }

    } while (choice != 0);

    cout << "Goodbye!\n";
    return 0;
}