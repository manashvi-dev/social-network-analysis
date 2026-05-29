#ifndef UNIONFIND_H
#define UNIONFIND_H

#include <string>
#include <vector>
#include <unordered_map>
using namespace std;

class UnionFind{

    private:
    unordered_map<string,string> parent;
    unordered_map<string, int> rank;

    public:
    void makeSet(vector<string> users);
    string find(string x);
    void unite(string x,string y);
    void showCommunity();
    unordered_map<string,vector<string>> getCommunities();
};
#endif