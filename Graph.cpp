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

// FIX (bug #1): previously marked nodes visited only when *popped*, so a
// node already in adj[u] (a direct friend) could still get queued and
// suggested before it was dequeued. Now we mark visited at push time, the
// same instant a node first becomes reachable, which matches standard BFS
// and guarantees direct friends are never suggested.
vector<string> Graph::friendSuggestion(string u){
    vector<string> suggestion;

    if(adj.find(u)==adj.end()) return suggestion;

    set<string> visited;
    queue<pair<string,int>> q;
    q.push({u,0});
    visited.insert(u);

    while(!q.empty()){
        string user = q.front().first;
        int level = q.front().second;
        q.pop();

        if(level>=2) continue;

        for(auto& pt:adj[user]){
            const string& nbr = pt.first;
            if(visited.find(nbr)==visited.end()){
                visited.insert(nbr);
                q.push({nbr,level+1});
                if(level==1){
                    suggestion.push_back(nbr);
                }
            }
        }
    }

    return suggestion;
}

// FIX (bug #2): previously copied the entire path vector into every queue
// entry, which is O(V) extra work per state and O(V^2) overall on dense
// graphs. Now uses a prev-map (parent pointers) and reconstructs the path
// once at the end, same approach as dijkstra(). Visited is also marked at
// push time to avoid redundant re-expansion of the same node.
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

         if(n < (int)scores.size()) scores.resize(n);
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

        for(auto& it:adj[node]){
            const string& name = it.first;
            if(dist.find(name)==dist.end()){
                dist[name] = dist[node]+1;
                q.push(name);
            }
        }
    }

    int total = 0;
    for(auto& it:dist){
        if(it.first==u) continue;
        total+=it.second;
    }

    int reachable = (int)dist.size()-1;
    if(reachable==0 || total==0) return 0.0f;

    return (float)reachable/total;
}

// --- CSV escaping helpers (FIX #3) ---
// Bios/interests/names can legitimately contain commas, which previously
// corrupted rows on reload since the parser split on raw ','. We now quote
// any field containing a comma, quote, or newline, and double up internal
// quotes -- standard RFC4180-style CSV escaping.
static string csvEscape(const string& field){
    bool needsQuote = field.find_first_of(",\"\n") != string::npos;
    if(!needsQuote) return field;
    string out = "\"";
    for(char c : field){
        if(c=='"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

static vector<string> csvSplit(const string& line){
    vector<string> tokens;
    string cur;
    bool inQuotes = false;
    for(size_t i=0;i<line.size();i++){
        char c = line[i];
        if(inQuotes){
            if(c=='"'){
                if(i+1<line.size() && line[i+1]=='"'){ cur+='"'; i++; }
                else inQuotes = false;
            } else cur += c;
        } else {
            if(c=='"') inQuotes = true;
            else if(c==','){ tokens.push_back(cur); cur.clear(); }
            else cur += c;
        }
    }
    tokens.push_back(cur);
    return tokens;
}

void Graph::saveToFile(const string& filename){
    ofstream f(filename);
    if (!f) { cerr << "Cannot open file.\n"; return; }

    for (auto& it : profiles) {
        auto& p = it.second;
        string interestsStr;
        for (int i = 0; i < (int)p.interests.size(); i++) {
            interestsStr += p.interests[i];
            if (i + 1 < (int)p.interests.size()) interestsStr += " ";
        }
        f << csvEscape(p.name) << "," << p.age << "," << csvEscape(p.bio)
          << "," << csvEscape(interestsStr) << "\n";
    }

    f << "\n";

    set<pair<string,string>> written;
    for (auto& it1 : adj) {
        string user = it1.first;
        for (auto& it2 : it1.second) {
            string nb = it2.first;
            int w = it2.second;
            if (!written.count({nb, user})) {
                f << csvEscape(user) << "," << csvEscape(nb) << "," << w << "\n";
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

        vector<string> tokens = csvSplit(line);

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

    for(auto& it:adj){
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

        for(auto& it:adj[node]){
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
    for(auto& it:adj[u]){
        uFriends.insert(it.first);
    }

    for(auto& it:adj[v]){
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
      for(auto& it:adj){
        for(auto& a : it.second){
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
