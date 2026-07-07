// server.cpp — replaces main.cpp
#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "Ws2_32.lib")
  typedef int socklen_t;
  #define CLOSE_SOCKET(s) closesocket(s)
  #define READ_SOCKET(s,b,l)  recv(s,b,l,0)
  #define WRITE_SOCKET(s,b,l) send(s,(const char*)(b),(int)(l),0)
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  #include <arpa/inet.h>
  #define SOCKET int
  #define INVALID_SOCKET -1
  #define CLOSE_SOCKET(s) close(s)
  #define READ_SOCKET(s,b,l)  read(s,b,l)
  #define WRITE_SOCKET(s,b,l) write(s,b,l)
#endif

#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <cstring>
#include <algorithm>
#include <exception>
#include <iterator>
#include <set>
#include <utility>
#include <vector>
#include "Graph.h"

using namespace std;

static Graph g;  // global graph instance

// ── HTTP helpers ──────────────────────────────────────────────────────────────
string readFile(const string& path) {
    ifstream f(path, ios::binary);
    if (!f) return "";
    return string(istreambuf_iterator<char>(f), {});
}

void sendResponse(SOCKET fd, int code, const string& ct, const string& body) {
    string status = (code==200)?"OK":(code==400)?"Bad Request":"Not Found";
    string headers =
        "HTTP/1.1 " + to_string(code) + " " + status + "\r\n"
        "Content-Type: " + ct + "\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: " + to_string(body.size()) + "\r\n"
        "Connection: close\r\n\r\n";
    WRITE_SOCKET(fd, headers.c_str(), headers.size());
    WRITE_SOCKET(fd, body.c_str(),    body.size());
}

void sendJSON(SOCKET fd, const string& json, int code = 200) {
    sendResponse(fd, code, "application/json", json);
}

int getContentLength(const string& req) {
    auto pos = req.find("Content-Length:");
    if (pos == string::npos) return 0;
    pos += 15;
    while (pos < req.size() && req[pos] == ' ') pos++;
    auto end = req.find("\r\n", pos);
    try { return stoi(req.substr(pos, end-pos)); } catch(...) { return 0; }
}

string readBody(SOCKET fd, int len) {
    string body(len, '\0');
    int total = 0;
    while (total < len) {
        int n = READ_SOCKET(fd, &body[total], len-total);
        if (n <= 0) break;
        total += n;
    }
    return body;
}

// ── JSON helpers ──────────────────────────────────────────────────────────────
string getStr(const string& body, const string& key) {
    auto pos = body.find("\"" + key + "\"");
    if (pos == string::npos) return "";
    pos = body.find('"', pos + key.size() + 3);
    if (pos == string::npos) return "";
    auto end = body.find('"', pos + 1);
    return body.substr(pos + 1, end - pos - 1);
}

int getInt(const string& body, const string& key) {
    auto pos = body.find("\"" + key + "\"");
    if (pos == string::npos) return -1;
    pos = body.find(':', pos);
    if (pos == string::npos) return -1;
    try { return stoi(body.substr(pos + 1)); } catch(...) { return -1; }
}

// ── JSON builders ─────────────────────────────────────────────────────────────
string escapeJSON(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"')  out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

string graphToJSON() {
    auto& adj = g.getGraph();
    string json = "{\"nodes\":[";

    bool first = true;
    for (auto& it : adj) {
        if (!first) json += ",";
        json += "{\"id\":\"" + escapeJSON(it.first) + "\"}";
        first = false;
    }
    json += "],\"edges\":[";

    set<pair<string,string>> written;
    first = true;
    for (auto& it : adj) {
        for (auto& nb : it.second) {
            string a = it.first, b = nb.first;
            if (a > b) swap(a, b);
            if (written.count({a, b})) continue;
            written.insert({a, b});
            if (!first) json += ",";
            json += "{\"source\":\"" + escapeJSON(a) +
                    "\",\"target\":\"" + escapeJSON(b) +
                    "\",\"weight\":" + to_string(nb.second) + "}";
            first = false;
        }
    }
    json += "]}";
    return json;
}

string vecToJSON(const vector<string>& v) {
    string json = "[";
    for (int i = 0; i < (int)v.size(); i++) {
        if (i) json += ",";
        json += "\"" + escapeJSON(v[i]) + "\"";
    }
    return json + "]";
}

string pairVecToJSON(const vector<pair<string,double>>& v) {
    string json = "[";
    for (int i = 0; i < (int)v.size(); i++) {
        if (i) json += ",";
        json += "{\"name\":\"" + escapeJSON(v[i].first) +
                "\",\"score\":" + to_string(v[i].second) + "}";
    }
    return json + "]";
}

// ── Route handler ─────────────────────────────────────────────────────────────
void handleRequest(SOCKET fd, const string& method,
                   const string& path, const string& body) {

    if (method == "OPTIONS") { sendJSON(fd, "{}"); return; }

    // ── GET /api/graph — full graph for visualization
    if (method == "GET" && path == "/api/graph") {
        sendJSON(fd, graphToJSON()); return;
    }

    // ── GET /api/stats
    if (method == "GET" && path == "/api/stats") {
        auto& adj = g.getGraph();
        int nodes = adj.size(), edges = 0, maxDeg = 0;
        double total = 0;
        for (auto& it : adj) {
            int d = it.second.size();
            edges += d; total += d;
            maxDeg = max(maxDeg, d);
        }
        edges /= 2;
        string json = "{\"nodes\":" + to_string(nodes) +
                      ",\"edges\":" + to_string(edges) +
                      ",\"avgDegree\":" + to_string(total/max(1,(int)adj.size())) +
                      ",\"maxDegree\":" + to_string(maxDeg) + "}";
        sendJSON(fd, json); return;
    }

    // ── POST /api/user — add user
    if (method == "POST" && path == "/api/user") {
        string name = getStr(body, "name");
        int    age  = getInt(body, "age");
        string bio  = getStr(body, "bio");
        if (name.empty()) { sendJSON(fd,"{\"error\":\"name required\"}",400); return; }
        g.addUser({name, age < 0 ? 0 : age, bio, {}});
        g.saveToFile("friends.csv");
        sendJSON(fd, "{\"ok\":true}"); return;
    }

    // ── POST /api/friend — add friendship
    if (method == "POST" && path == "/api/friend") {
        string u = getStr(body, "u");
        string v = getStr(body, "v");
        int    w = getInt(body, "weight");
        if (u.empty() || v.empty()) {
            sendJSON(fd,"{\"error\":\"u and v required\"}",400); return;
        }
        g.addFriend(u, v, w < 1 && w>10 ? 1 : w);
        g.addDirectedEdge(u, v, w < 1 && w>10 ? 1 : w);
        g.saveToFile("friends.csv");
        sendJSON(fd, "{\"ok\":true}"); return;
    }

    // ── DELETE /api/friend — remove friendship
    if (method == "DELETE" && path == "/api/friend") {
        string u = getStr(body, "u");
        string v = getStr(body, "v");
        g.removeFriend(u, v);
        g.saveToFile("friends.csv");
        sendJSON(fd, "{\"ok\":true}"); return;
    }

    // ── POST /api/suggest — friend suggestions (BFS)
    if (method == "POST" && path == "/api/suggest") {
        string u = getStr(body, "u");
        if (u.empty()) { sendJSON(fd,"{\"error\":\"u required\"}",400); return; }
        auto suggestions = g.friendSuggestion(u);
        sendJSON(fd, "{\"suggestions\":" + vecToJSON(suggestions) + "}"); return;
    }

    // ── POST /api/recommend — Jaccard recommendations
    if (method == "POST" && path == "/api/recommend") {
        string u = getStr(body, "u");
        int    n = getInt(body, "n");
        if (u.empty()) { sendJSON(fd,"{\"error\":\"u required\"}",400); return; }
        auto recs = g.recommendFriends(u, n < 1 ? 5 : n);
        sendJSON(fd, "{\"recommendations\":" + pairVecToJSON(recs) + "}"); return;
    }

    // ── POST /api/mutual — mutual friends
    if (method == "POST" && path == "/api/mutual") {
        string u = getStr(body, "u");
        string v = getStr(body, "v");
        auto mutual = g.mutualFriends(u, v);
        sendJSON(fd, "{\"mutual\":" + vecToJSON(mutual) + "}"); return;
    }

    // ── POST /api/dijkstra — shortest weighted path
    if (method == "POST" && path == "/api/dijkstra") {
        string src = getStr(body, "src");
        string dst = getStr(body, "dst");
         cout << "Calling dijkstra...\n";
        auto result = g.dijkstra(src, dst);
         cout << "Returned from dijkstra\n";
        string json = "{\"cost\":" + to_string(result.first) +
                      ",\"path\":" + vecToJSON(result.second) + "}";
        sendJSON(fd, json); return;
    }

    // ── POST /api/sixdegrees — six degrees check
    if (method == "POST" && path == "/api/sixdegrees") {
        string u = getStr(body, "u");
        string v = getStr(body, "v");
        int hops = g.hopCount(u, v);
        string json = "{\"hops\":" + to_string(hops) +
                      ",\"holds\":" + (g.sixDegrees(u,v)?"true":"false") + "}";
        sendJSON(fd, json); return;
    }

    // ── GET /api/pagerank — PageRank scores
    if (method == "GET" && path == "/api/pagerank") {
        auto ranks = g.pageRank();
        vector<pair<string,double>> sorted(ranks.begin(), ranks.end());
        sort(sorted.begin(), sorted.end(),
            [](auto& a, auto& b){ return a.second > b.second; });
        sendJSON(fd, "{\"pagerank\":" + pairVecToJSON(sorted) + "}"); return;
    }

    // ── GET /api/betweenness — betweenness centrality
    if (method == "GET" && path == "/api/betweenness") {
        auto cent = g.betweennessCentrality();
        vector<pair<string,double>> sorted(cent.begin(), cent.end());
        sort(sorted.begin(), sorted.end(),
            [](auto& a, auto& b){ return a.second > b.second; });
        sendJSON(fd, "{\"betweenness\":" + pairVecToJSON(sorted) + "}"); return;
    }

    // ── GET /api/communities — Union-Find communities
    if (method == "GET" && path == "/api/communities") {
        UnionFind uf;
        vector<string> users;
        for (auto& it : g.getGraph()) users.push_back(it.first);
        uf.makeSet(users);
        for (auto& it : g.getGraph())
            for (auto& nb : it.second)
                uf.unite(it.first, nb.first);
        auto groups = uf.getCommunities();

        string json = "{\"communities\":[";
        bool first = true;
        for (auto& it : groups) {
            if (!first) json += ",";
            json += vecToJSON(it.second);
            first = false;
        }
        json += "]}";
        sendJSON(fd, json); return;
    }

    // ── Static files
    string filePath = "frontend";
    if (path == "/" || path == "/index.html") filePath += "/index.html";
    else filePath += path;

    string content = readFile(filePath);
    if (content.empty()) { sendResponse(fd,404,"text/plain","Not found"); return; }

    string ct = "text/html";
    if (path.find(".js")  != string::npos) ct = "application/javascript";
    if (path.find(".css") != string::npos) ct = "text/css";
    sendResponse(fd, 200, ct, content);
}

// ── main ──────────────────────────────────────────────────────────────────────
int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        cerr << "WSAStartup failed\n"; return 1;
    }
#endif

    g.loadFromFile("friends.csv");
  

    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { cerr << "socket failed\n"; return 1; }

    int opt = 1;
#ifdef _WIN32
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) < 0) {
        cerr << "bind failed\n"; return 1;
    }
    listen(srv, 16);
    cout << "Social Network server running at http://localhost:8080\n";

    while (true) {
        SOCKET fd = accept(srv, nullptr, nullptr);
        if (fd == INVALID_SOCKET) continue;

        try {
            string req;
            char buf[4096];
            while (true) {
                int n = READ_SOCKET(fd, buf, sizeof(buf)-1);
                if (n <= 0) break;
                buf[n] = '\0';
                req += buf;
                if (req.find("\r\n\r\n") != string::npos) break;
            }

            istringstream ss(req);
            string method, path, httpver;
            ss >> method >> path >> httpver;

            if (method.empty() || path.empty()) {
                sendJSON(fd,"{\"error\":\"bad request\"}",400);
                CLOSE_SOCKET(fd); continue;
            }

            string body;
            int cl = getContentLength(req);
            auto headerEnd = req.find("\r\n\r\n");
            if (cl > 0 && headerEnd != string::npos) {
                body = req.substr(headerEnd + 4);
                int already = (int)body.size();
                if (already < cl) body += readBody(fd, cl - already);
            }

            handleRequest(fd, method, path, body);
        } catch (const exception& e) {
            cerr << "error: " << e.what() << "\n";
            sendJSON(fd,"{\"error\":\"server error\"}",500);
        } catch (...) {
            sendJSON(fd,"{\"error\":\"server error\"}",500);
        }
        CLOSE_SOCKET(fd);
    }

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
