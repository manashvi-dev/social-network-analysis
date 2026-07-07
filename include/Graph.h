#ifndef GRAPH_H
#define GRAPH_H

#include "UserProfile.h"
#include "UnionFind.h"
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
using namespace std;

class Graph {
private:
    unordered_map<string, UserProfile> profiles;
    unordered_map<string, vector<pair<string,int>>> adj; // user, {friend,weight}

public:
    // ── Core ──────────────────────────────────────────
    void addUser(const UserProfile& p);
    void addFriend(const string& u, const string& v, int weight = 1);
    void addDirectedEdge(const string& u, const string& v, int weight = 1);
    void removeFriend(const string& u, const string& v);
    void display() const;
    void displayUser(const string& name) const;
    unordered_map<string, vector<pair<string,int>>>& getGraph();

    // ── Shortest path ──────────────────────────────────
    pair<int, vector<string>> dijkstra(const string& src, const string& dst);

    // ── Friend recommendations ─────────────────────────
    vector<string> friendSuggestion(const string& u);
    vector<string> mutualFriends(const string& u, const string& v);
    double jaccardSimilarity(const string& u, const string& v);
    vector<pair<string,double>> recommendFriends(const string& u, int topN = 5);

    // ── Centrality metrics ─────────────────────────────
    unordered_map<string, double> pageRank(int iterations = 100, double damping = 0.85);
    unordered_map<string, double> betweennessCentrality();
    float closenessCentrality(const string& u);
    vector<pair<string,double>> topInfluencersByPageRank(int n);

    // ── Community detection ────────────────────────────
    void detectCommunities();
    vector<vector<string>> kosarajuSCC();

    // ── Network analysis ───────────────────────────────
    int hopCount(const string& src, const string& dst);
    bool sixDegrees(const string& src, const string& dst);
    void degreeDistribution();
    

    // ── Persistence ───────────────────────────────────
    void saveToFile(const string& filename);
    void loadFromFile(const string& filename);
    void loadFromSNAP(const string& filename);
    void printStats();
    void exportToDot(const string& filename);
};

#endif
