#ifndef UNIONFIND_H
#define UNIONFIND_H

#include <string>
#include <vector>
#include <unordered_map>

class UnionFind{

    private:
    std::unordered_map<std::string,std::string> parent;
    std::unordered_map<std::string, int> rank;

    public:
    void makeSet(std::vector<std::string> users);
    std::string find(std::string x);
    void unite(std::string x,std::string y);
    void showCommunity();
    std::unordered_map<std::string,std::vector<std::string>> getCommunities();
};
#endif
