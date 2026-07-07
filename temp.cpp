/*
vector<string> Graph::shortPath(string u,string v){
    vector<string> result;

    if (adj.find(u) == adj.end() || adj.find(v) == adj.end())
        return result;

    if (u == v) { result.push_back(u); return result; }

    unordered_map<string,string> prev;
    set<string> visited;
    queue<string> q;
    q.push(u);
    visited.insert(u);

    bool found = false;
    while(!q.empty() && !found){
        string node = q.front();
        q.pop();

        for(auto& pt:adj[node]){
            const string& nbr = pt.first;
            if(visited.find(nbr)==visited.end()){
                visited.insert(nbr);
                prev[nbr] = node;
                if(nbr == v){ found = true; break; }
                q.push(nbr);
            }
        }
    }

    if(!found) return result;

    for(string cur=v; cur!=u; cur=prev[cur])
        result.push_back(cur);
    result.push_back(u);
    reverse(result.begin(),result.end());
    return result;
}
*/
/*
int Graph::degreeCentrality(string &u){
    auto it = adj.find(u);
    if(it==adj.end()) return 0;
    return it->second.size();
}
*/

/*
vector<pair<string,int>> Graph::topInfluencer(int n){
    vector<pair<string,int>> scores;

    for(auto& it : adj)
      scores.push_back({it.first,it.second.size()});

     sort(scores.begin(),scores.end(),
     [](pair<string,int>& a, pair<string,int>& b){
        return a.second > b.second;
         });

         if(n < (int)scores.size()) scores.resize(n);
     return scores;
}
*/
/*





