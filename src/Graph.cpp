#include "Graph.h"
#include <algorithm>
#include <climits>
#include <fstream>
#include <functional>
#include <iostream>
#include <queue>
#include<stack>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

static vector<string> csvSplit(const string& line);
static string csvEscape(const string& field);

//1 -> Add User
void Graph::addUser(const UserProfile& p){
    if(profiles.find(p.name)!=profiles.end()) return;
    profiles[p.name] = p;
    adj[p.name] = {};
}

//2 Add friend
void Graph::addFriend(const string& u,const string& v,int weight){
    if(profiles.find(u)==profiles.end()) addUser(UserProfile(u,0,"",{}));
    if(profiles.find(v)==profiles.end()) addUser(UserProfile(v,0,"",{}));

    for (auto& p : adj[u])
        if (p.first == v) return;

    adj[u].push_back({v, weight});
    adj[v].push_back({u, weight});
}


//kosaraju_Strongly_Connected_Component
void Graph::addDirectedEdge(const string& u,const string& v,int weight){
    if(profiles.find(u)==profiles.end()) addUser(UserProfile(u,0,"",{}));
    if(profiles.find(v)==profiles.end()) addUser(UserProfile(v,0,"",{}));

    for (auto& p : adj[u])
        if (p.first == v) return;

    adj[u].push_back({v, weight});
}



//3 remove friend
void Graph::removeFriend(const string& u,const string& v){
    auto &v1 = adj[u];
    v1.erase(remove_if(v1.begin(),v1.end(),[&v](const pair<string,int>& p){return p.first == v;}),v1.end());

    auto &v2 = adj[v];
    v2.erase(remove_if(v2.begin(),v2.end(),[&u](const pair<string,int>& p){return p.first == u;}),v2.end());
}

// display network
void Graph::display() const{
    for(auto& it:adj){
        cout<<it.first<<" -> ";
        for(auto& f:it.second){
            cout<<f.first<<"("<<f.second<<")";
        }
        cout<<endl;
    }
}


void Graph::displayUser(const string& name) const{
    auto it = profiles.find(name);
    if (it == profiles.end()) {
        cout << "User not found.\n";
        return;
    }
    it->second.display();
}

void dfsKosara(string u,unordered_map<string,vector<string>>& mp, unordered_set<string>& vis,stack<string>& st){
    for(auto& it:mp[u]){
        if(!vis.count(it)){
            vis.insert(it);
            dfsKosara(it,mp,vis,st);
        }
    }
    st.push(u);
}

vector<string> findscc(string u,unordered_map<string,vector<string>>& trans,unordered_set<string>& vis){
    vis.insert(u);
    vector<string> temp = {u};
    for(auto& it:trans[u]){
        if(!vis.count(it)){
            vector<string> t = findscc(it,trans,vis);
            temp.insert(temp.end(),t.begin(),t.end());
        }
    }

    return temp;
}
vector<vector<string>> Graph::kosarajuSCC(){
    stack<string> st;
    unordered_map<string,vector<string>> mp;
    for(auto& it:adj){
        mp[it.first]; 
        for(auto& i:it.second){
            mp[it.first].push_back(i.first); 
            mp[i.first]; 
        } 
    }
    unordered_set<string> vis;
    for(auto& it:mp){
      if(!vis.count(it.first)){
        vis.insert(it.first);
        dfsKosara(it.first,mp,vis,st);
      }
    }

    unordered_map<string,vector<string>> trans;
    for(auto& it:mp){
        mp[it.first]; 
        for(auto& a:it.second){
            trans[a].push_back(it.first);
            mp[a]; 
        }
    }

    vis.clear();
    vector<vector<string>> scc;
    while(!st.empty()){
        string u = st.top();
        st.pop();
        if(!vis.count(u)){
          vector<string> temp = findscc(u,trans,vis);
          scc.push_back(temp);
        }
    }


  return scc;
}

unordered_map<string, vector<pair<string,int>>>& Graph::getGraph(){
    return adj;
}

// 6 friend suggestion
vector<string> Graph::friendSuggestion(const string& u){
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

//7 recommendations  using jaccard
// time complexity = O(m+n)
double Graph::jaccardSimilarity(const string& u,const string& v){
    if(!adj.count(u) || !adj.count(v)) return 0.0;
  
    unordered_set<string> uFriends,vFriends;

    for(auto& it:adj.at(u)) uFriends.insert(it.first); //m
    for(auto& it:adj.at(v)) vFriends.insert(it.first);  //n  n = degree of v

    vector<string> intersection,unionSet;

    //O(n)
    for(auto& it:vFriends){
        if(uFriends.count(it)){
            intersection.push_back(it);
        }
    }
    //O(m+n)
    for(auto& it:uFriends){
            unionSet.push_back(it);
    }
    for(auto& it:vFriends){
        if(!uFriends.count(it)){
            unionSet.push_back(it);
        }
    }
    
    if(unionSet.size()==0) return 0.0;
    return (double)intersection.size()/unionSet.size();
};

// time complexity = n*mlog(m)
vector<pair<string,double>> Graph::recommendFriends(const string& u,int topN){
    if(!adj.count(u)) return {};

    unordered_set<string> directFriends;
    directFriends.insert(u); 
    for(auto& it:adj[u]) directFriends.insert(it.first);  //O(m); m = degree of u

    vector<pair<string,double>> scores;
    // time complexity = (n*m + E + nlogn)  n=adj.size() E=no. of friendship
    for(auto& it:adj){
        if(directFriends.count(it.first)) continue;
        double score = jaccardSimilarity(u,it.first);
        if(score>0){
            scores.push_back({it.first,score});
        }
    }

    // time complexity = nlog(n)
    sort(scores.begin(),scores.end(),[](auto& a,auto& b){
        return a.second > b.second;
    });

    if(topN< scores.size()) scores.resize(topN); //O(1)

    return scores;

}

//8 mutual friends
vector<string> Graph::mutualFriends(const string& u,const string& v){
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


//9 dijkstra for shortest path
pair<int,vector<string>> Graph::dijkstra(const string& src,const string&dst){
    cout<<adj.count(src)<<" "<<adj.count(dst)<<endl;

    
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


//11 top influencers using page rank
//time complexity = O(V+E)
unordered_map<string,double> Graph::pageRank(int iterations,double damping){
    int n = adj.size();
    unordered_map<string,double> rank,newRank;
    if(n == 0) return rank;

    for(auto& it : adj) rank[it.first] = 1.0 / n; //O(V)

    for(int i = 0; i < iterations; i++){
        for(auto& it : adj) newRank[it.first] = (1.0 - damping) / n; //O(V)

         //O(V+E)
        for(auto& it : adj){
            string u = it.first;
            int outDegree = it.second.size();
            if(outDegree == 0) continue;

            for(auto& nb : it.second){
                newRank[nb.first] +=damping*rank[u]/outDegree;
            }

            
        }

        rank = newRank; //O(v)
        newRank.clear(); //O(V)
    }

    return rank;
}
//12 bitweenness centrality -> how important i am for everyone to reach others
//time complexity = O(V+E)
unordered_map<string,double> Graph::betweennessCentrality(){
    unordered_map<string,double> centrality;
    for(auto& it : adj) centrality[it.first] = 0.0;   //O(V)

    //timme complexity = O(V+E)+O(V)+O(V)
    for(auto &srcIt:adj){
        string s = srcIt.first;

        stack<string> st;
        unordered_map<string,vector<string>> p;
        unordered_map<string,double> sigma,delta;
        unordered_map<string,int> dist;
        
        for(auto &it:adj){
            sigma[it.first] = 0.0;
            delta[it.first] = 0.0;
            dist[it.first] = -1;
            p[it.first] = {};
        }

        sigma[s] = 1.0;
        dist[s] = 0;

        queue<string> q;
        q.push(s);

        //O(V+E)
        while(!q.empty()){
            string w = q.front();
            q.pop();
            st.push(w);

            for(auto& it:adj[w]){
                string v = it.first;
                if(dist[v]==-1){
                    dist[v] = dist[w]+1;
                    q.push(v);
                }

                if(dist[v]==dist[w]+1){
                    sigma[v]+=sigma[w];
                    p[v].push_back(w);
                }
            }
        }
  
        //O(V)
        while(!st.empty()){
            string w = st.top();
            st.pop();
            for(const string& v:p[w]){
                delta[v]+= (sigma[v]/sigma[w])*(1.0 + delta[w]);   
            }
            if(w!=s)
              centrality[w]+=delta[w];
        }
    }

    int n = (int)adj.size();
    if(n>2){
        double denom = (double)(n-1)*(n-2);
        for(auto& it : centrality)
           it.second /= denom;
    }
    return centrality;
}

//13. Closeness centrality = how close i am to everyone 
//time complexity = O(V+E)
float Graph::closenessCentrality(const string& u){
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

// six degree
// time complexity = O(n+m) edge+nodes
int Graph::hopCount(const string& src,const string& dst){
    if(!adj.count(src) || !adj.count(dst)) return -1;
    
    if(src==dst) return 0;

    unordered_map<string,int> mp;
    mp[src] = 0;
    queue<string> q;
    q.push(src);
    while(!q.empty()){
        string node = q.front();
        q.pop();

        for(auto& it:adj[node]){
            if(!mp.count(it.first)){
                mp[it.first]  = mp[node]+1;
                q.push(it.first);
                if(it.first==dst){
                    return mp[it.first];
                }
            }
        }
    }
    return -1;
}

bool Graph::sixDegrees(const string& src,const string& dst){
    int hops = hopCount(src,dst);
    return hops >= 0 && hops <= 6;
}

// 14. Detect communities by union find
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

//15. Strongly connected components (Kosaraju)
//16. Degree distribution
//17  Export to Graphviz (.dot)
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

//18. Load Stanford SNAP dataset



// load from file friends.csv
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


// save to file friends.csv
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



void Graph::loadFromSNAP(const string& filename) {
    ifstream f(filename);
    if (!f) { cerr << "Cannot open SNAP file.\n"; return; }

    string line;
    int edgeCount = 0;

    while (getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;  // skip comments

        istringstream iss(line);
        string u, v;
        if (!(iss >> u >> v)) continue;

        addFriend(u, v, 1);  // unweighted
        edgeCount++;
    }

    cout << "SNAP dataset loaded.\n";
    cout << "Nodes : " << adj.size() << "\n";
    cout << "Edges : " << edgeCount << "\n";
}

void Graph::printStats() {
    int nodes = adj.size();
    int edges = 0;
    int maxDeg = 0;
    double totalDeg = 0;

    for (auto& it : adj) {
        int d = it.second.size();
        edges += d;
        totalDeg += d;
        maxDeg = max(maxDeg, d);
    }
    edges /= 2;  // undirected

    cout << "\nNetwork Statistics:\n";
    cout << "Nodes          : " << nodes << "\n";
    cout << "Edges          : " << edges << "\n";
    cout << "Avg degree     : " << totalDeg / nodes << "\n";
    cout << "Max degree     : " << maxDeg << "\n";
    cout << "Network density: "
         << (double)(2 * edges) / (nodes * (nodes - 1)) << "\n";
}






