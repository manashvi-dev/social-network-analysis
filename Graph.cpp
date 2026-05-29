#include "Graph.h" 
#include <algorithm>

void Graph::addUser(const UserProfile& p){
    if(profiles.find(p.name)!=profiles.end()) return;
    profiles[p.name] = p;
    adj[p.name] = {};
}



void Graph::addFriend(string u,string v,int weight){
    if(profiles.find(u)==profiles.end()) addUser(UserProfile(u,0,"",{}));
    if(profiles.find(v)==profiles.end()) addUser(UserProfile(v,0,"",{}));

    for (auto& p : adj[u])
        if (p.first == v) return;

    adj[u].push_back({v, weight});
    adj[v].push_back({u, weight});
}

void Graph::removeFriend(string u,string v){
    auto &v1 = adj[u];
    v1.erase(remove_if(v1.begin(),v1.end(),[&v](const pair<string,int>& p){return p.first == v;}),v1.end());

    auto &v2 = adj[v];
    v2.erase(remove_if(v2.begin(),v2.end(),[&u](const pair<string,int>& p){return p.first == u;}),v2.end());
}

void Graph::display(){
    for(auto& it:adj){
        cout<<it.first<<" -> ";
        for(auto& f:it.second){
            cout<<f.first<<"("<<f.second<<")";
        }
        cout<<endl;
    }
}

void Graph::displayUser(const string& name){
    auto it = profiles.find(name);
    if (it == profiles.end()) {
        cout << "User not found.\n";
        return;
    }
    it->second.display();
}

unordered_map<string, vector<pair<string,int>>>& Graph::getGraph(){
    return adj;
}


vector<string> Graph::friendSuggestion(string u){
    vector<string> suggestion;

    if(adj.find(u)==adj.end()) return suggestion;

    set<string> visited;
    queue<pair<string,int>> q;
    q.push({u,0});
    while(!q.empty()){
        string user = q.front().first;
        int level = q.front().second;
        
        q.pop();
        visited.insert(user);
        if(level>2) continue;

        for(auto pt:adj[user]){
            string it = pt.first;
            if(visited.find(it)==visited.end()){
                q.push({it,level+1});
                if(level==1){
                    suggestion.push_back(it);
                }
            }
        }
    }

    return suggestion;

}


vector<string> Graph::shortPath(string u,string v){
    vector<string> con;

     if (adj.find(u) == adj.end() || adj.find(v) == adj.end())
        return con;

     queue<vector<string>> q;
     set<string> vis;
     q.push({u});
     while(!q.empty()){
        vector<string> path = q.front();
        q.pop();
        string node = path[path.size()-1];
        if(node==v){
            return path;
        }

        vis.insert(node);

        for(auto pt:adj[node]){
            string it = pt.first;
            if(vis.find(it)==vis.end()){
                vector<string> newPath = path;
               newPath.push_back(it);
               q.push(newPath);
            }
        }
     }   
     return con;
}


int Graph::degreeCentrality(string &u){
    auto it = adj.find(u);
    if(it==adj.end()) return 0;

    return it->second.size();
}

vector<pair<string,int>> Graph::topInfluencer(int n){
    vector<pair<string,int>> scores;

    for(auto& it : adj)
      scores.push_back({it.first,it.second.size()});

     sort(scores.begin(),scores.end(),
     [](pair<string,int>& a, pair<string,int>& b){
        return a.second > b.second;
         });
      
         if(n< (int)scores.size()) scores.resize(n);
     return scores;    
}

float Graph::closenessCentrality(string& u){
    if(adj.find(u)==adj.end()) return 0.0f;

    unordered_map<string,int> dist;
    queue<string> q;
    q.push(u);
    dist[u] = 0;

    while(!q.empty()){
        string node = q.front();
        q.pop();

        for(auto it:adj[node]){
            string name = it.first;
            if(dist.find(name)==dist.end()){
                dist[name] = dist[node]+1;
                q.push(name);
            }
        }
    }

    int total = 0;
    for(auto it:dist){
        if(it.first==u) continue;
        total+=it.second;
    }

    int reachable = dist.size()-1;
    if(reachable==0) return 0.0f;

    return (float)reachable/total;
}



void Graph::saveToFile(const string& filename){
    ofstream f(filename);
    if (!f) { cerr << "Cannot open file.\n"; return; }

    
    for (auto& it : profiles) {
        auto& p = it.second;
        f << p.name << "," << p.age << "," << p.bio << ",";
        for (int i = 0; i < (int)p.interests.size(); i++) {
            f << p.interests[i];
            if (i + 1 < (int)p.interests.size()) f << " ";
        }
        f << "\n";
    }

    f << "\n";  

   
    set<pair<string,string>> written;
    for (auto& it1 : adj) {
        string user = it1.first;
        for (auto& it2 : it1.second) {
            string nb = it2.first;
            int w = it2.second;
            if (!written.count({nb, user})) {
                f << user << "," << nb << "," << w << "\n";
                written.insert({user, nb});
            }
        }
    }
}

void Graph::loadFromFile( const string& filename) {
    ifstream f(filename);
    if (!f) { cerr << "Cannot open file.\n"; return; }

    string line;
    bool edgeSection = false;

    while (getline(f, line)) {
        if (line.empty()) { edgeSection = true; continue; }

        stringstream ss(line);
        vector<string> tokens;
        string token;
        while (getline(ss, token, ',')) tokens.push_back(token);

        if (!edgeSection) {
            
            if (tokens.size() < 4) continue;
            vector<string> interests;
            stringstream is(tokens[3]);
            string word;
            while (is >> word) interests.push_back(word);
            addUser(UserProfile(tokens[0], stoi(tokens[1]), tokens[2], interests));
        } else {
            
            if (tokens.size() < 3) continue;
            addFriend(tokens[0], tokens[1], stoi(tokens[2]));
        }
    }
}

void Graph::detectCommunities(){
    vector<string> users;
    for (auto& it : adj) users.push_back(it.first);

    UnionFind uf;
    uf.makeSet(users);

    for (auto& it1 : adj)
        for (auto& it2 : it1.second)
            uf.unite(it1.first, it2.first);

    uf.showCommunity();
}



pair<int,vector<string>> Graph::dijkstra(string& src,string&dst){
    if(!adj.count(src)||!adj.count(dst)) return {-1,{}};


    priority_queue<pair<int,string>,vector<pair<int,string>>,greater<>> pq;

    unordered_map<string,int> dist;
    unordered_map<string,string> prev;

    for(auto it:adj){
        dist[it.first] = INT_MAX;
    }

    dist[src] = 0;
    pq.push({0,src});

    while(!pq.empty()){
        int d = pq.top().first;
        string node  = pq.top().second;
        pq.pop();

        if(d>dist[node]) continue;
        if(node==dst) break;

        for(auto it:adj[node]){
           int nd = it.second + d;
           if(nd<dist[it.first]){
            dist[it.first] = nd;
            prev[it.first] = node;
            pq.push({nd,it.first});
           }
        }
    }

    if(dist[dst]==INT_MAX) return {-1,{}};

    vector<string> path;

    for(string cur=dst;cur!=src;cur=prev[cur]) {
      path.push_back(cur);
    }
      path.push_back(src);
      reverse(path.begin(),path.end());

      return {dist[dst],path};
}



vector<string> Graph::mutualFriends(string& u,string &v){
    vector<string> result = {};

    if(!adj.count(u) || !adj.count(v)) return result;

    set<string> uFriends;
    for(auto it:adj[u]){
        uFriends.insert(it.first);
    }

    for(auto it:adj[v]){
        if(uFriends.count(it.first)){
            result.push_back(it.first);
        }
    }

    return result;
}

int Graph::mutualFriendCount(string &u,string& v){
    return mutualFriends(u,v).size();
}


void Graph::exportToDot(const string& filename){
    ofstream f(filename);
    if(!f) {cerr<<"Cannot open file.\n"; return;}

    f<<"graph SocialNetwork {\n";
    f<<" graph [layout=neato overlap=false splines=true];\n";
    f<<"node [shape=circle style=filled fillcolor=lightblue fontname=Arial];\n";
    f<<"edge [fontname=Arial fontsize=10];\n\n";

    for(auto& it:profiles){
        f<<"\""<<it.first<<"\"[tooltip=\""<<it.second.bio<<"\"]\n";
      }

      f<<"\n";


      set<pair<string,string>> written;
      for(auto it:adj){
        for(auto a : it.second){
            if(!written.count({a.first,it.first})){
                f<<"\""<<it.first<<"\"--\""<<a.first<<"\"[label=\""<<a.second<<"\"];\n";
                written.insert({it.first,a.first});
            }
        }
      }


    f << "}\n";
    f.close();
    cout << "Graph exported to " << filename << "\n";
    cout << "Render with: dot -Tpng " << filename << " -o network.png\n";
    }
