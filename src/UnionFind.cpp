#include "UnionFind.h"
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

void UnionFind::makeSet(vector<string> users){
    for(string user:users){
        parent[user] = user;
        rank[user] = 0;
    }
}

string UnionFind::find(string x){
    if(parent[x] == x){
        return x;
    }

    return parent[x] = find(parent[x]);
}

void UnionFind::unite(string x,string y){
      string px = find(x);
      string py = find(y);

       if(px==py) return;

       if(rank[px]>rank[py]){
        parent[py] = px;
       }
       else if(rank[py]>rank[px]){
        parent[px]  = py;
       }
       else{
        parent[px] = py;
        rank[py]++;
       }

}

void UnionFind::showCommunity(){

    unordered_map<string,vector<string>> groups;

    for(auto it:parent){
        string par = find(it.first);
        groups[par].push_back(it.first);
    }

    int id = 1;
    for(auto it:groups){
        cout<<"community "<<id<<":";
        vector<string> v = it.second;
        int n = v.size();
        for(int i=0;i<n;i++){
            cout<<v[i]<<" ";
        }
        cout<<endl;
        id++;
    }
}

unordered_map<string,vector<string>> UnionFind::getCommunities(){
    unordered_map<string,vector<string>> groups;
    for(auto it : parent) {
        string node = it.first;
        string root = find(node);
        groups[root].push_back(node);
    }

    return groups;
}

