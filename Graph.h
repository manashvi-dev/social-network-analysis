#ifndef GRAPH_H
#define GRAPH_H

#include "UserProfile.h"
#include "UnionFind.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <queue>
#include <set>
#include <fstream>
#include <sstream>
#include <climits>
using namespace std;

class Graph{
    private:
    unordered_map<string,UserProfile> profiles;
    unordered_map<string,vector<pair<string,int>>> adj;
    public:
    void addUser(const UserProfile& name);
    void displayUser(const string& name);
    void addFriend(string u,string v, int weight=1);
    void removeFriend(string u,string v);
    void display();

    int degreeCentrality(string &u);
    float closenessCentrality(string& u);
    vector<pair<string,int>> topInfluencer(int n);

    vector<string> friendSuggestion(string u);
    vector<string> shortPath(string u,string v);

    unordered_map<string,vector<pair<string,int>>>& getGraph();

    void saveToFile(const string& filename);
    void loadFromFile(const string& filename);

    void detectCommunities();
    pair<int, vector<string>> dijkstra(string& src, string& dst);

    vector<string> mutualFriends(string& u,string &v);
    int mutualFriendCount(string& u,string &v);

    void exportToDot(const string& filename);
};
#endif