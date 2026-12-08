#include "project/graph.h"

#include <algorithm>
#include <queue>
#include <stack>
#include <unordered_set>

Graph::Graph() = default;

bool Graph::empty() const noexcept {
    return adjacency_.empty();
}

std::size_t Graph::vertexCount() const noexcept {
    return adjacency_.size();
}

std::size_t Graph::edgeCount() const noexcept {
    std::size_t count = 0;
    for (const auto& [vertex, neighbors] : adjacency_) {
        count += neighbors.size();
    }
    return count;
}

bool Graph::addVertex(const Vertex& vertex) {
    if (adjacency_.find(vertex) != adjacency_.end()) {
        return false;
    }

    adjacency_[vertex] = {};
    return true;
}


bool Graph::addEdge(const Vertex& from, const Vertex& to, int weight) {
      if (!containsVertex(from)) {
        addVertex(from);
    }

    if (!containsVertex(to)) {
        addVertex(to);
    }

    if (containsEdge(from, to)) {
        return false;
    }

    adjacency_[from].push_back(to);
    weights_[{from, to}] = weight;

    return true;
}

bool Graph::removeVertex(const Vertex& vertex) {
    if (!containsVertex(vertex)) {
        return false;
    }

    for (const auto& neighbor : adjacency_[vertex]) {
        weights_.erase({vertex, neighbor});
    }

    for (auto& [otherVertex, neighbors] : adjacency_) {
        auto it = std::find(
            neighbors.begin(),
            neighbors.end(),
            vertex
        );

        if (it != neighbors.end()) {
            neighbors.erase(it);
            weights_.erase({otherVertex, vertex});
        }
    }

    adjacency_.erase(vertex);

    return true;
}


bool Graph::removeEdge(const Vertex& from, const Vertex& to) {
     if (!containsEdge(from, to)) {
        return false;
    }

    auto& neighbors = adjacency_[from];

    auto it = std::find(
        neighbors.begin(),
        neighbors.end(),
        to
    );

    neighbors.erase(it);
    weights_.erase({from, to});

    return true;
}

bool Graph::containsVertex(const Vertex& vertex) const {
    return adjacency_.find(vertex) != adjacency_.end();
}

bool Graph::containsEdge(const Vertex& from, const Vertex& to) const {
     if (!containsVertex(from)) {
        return false;
    }

    const auto& neighbors = adjacency_.at(from);

    return std::find(
        neighbors.begin(),
        neighbors.end(),
        to
    ) != neighbors.end();
}

std::vector<Graph::Vertex> Graph::neighbors(const Vertex& vertex) const {
  if (!containsVertex(vertex)) {
        throw std::out_of_range("Vertex does not exist");
    }

    auto result = adjacency_.at(vertex);
    std::sort(result.begin(), result.end());

    return result;
}

int Graph::weight(const Vertex& from, const Vertex& to) const {
  
   if (!containsEdge(from, to)) {
        throw std::out_of_range("Edge does not exist");
    }

    return weights_.at({from, to});
}

std::vector<Graph::Vertex> Graph::vertices() const {
    std::vector<Vertex> result;
    for (const auto& [vertex, _] : adjacency_) {
        result.push_back(vertex);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::pair<Graph::Vertex, Graph::Vertex>> Graph::edges() const {
    std::vector<std::pair<Vertex, Vertex>> result;
    for (const auto& [from, neighbors] : adjacency_) {
        for (const auto& to : neighbors) {
            result.emplace_back(from, to);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<Graph::Vertex> Graph::bfs(const Vertex& start) const {
    std::vector<Vertex> result;
   if (!containsVertex(start)) {
        return result;
    }

    std::queue<Vertex> q;
    std::unordered_set<Vertex> visited;

    q.push(start);
    visited.insert(start);

    while (!q.empty()) {
        Vertex current = q.front();
        q.pop();

        result.push_back(current);

        auto adjacent = neighbors(current);

        for (const auto& neighbor : adjacent) {
            if (visited.find(neighbor) == visited.end()) {
                visited.insert(neighbor);
                q.push(neighbor);
            }
        }
    }

    return result;
}

std::vector<Graph::Vertex> Graph::dfs(const Vertex& start) const {
    std::vector<Vertex> result;
 if (!containsVertex(start)) {
        return result;
    }

    std::stack<Vertex> s;
    std::unordered_set<Vertex> visited;

    s.push(start);

    while (!s.empty()) {
        Vertex current = s.top();
        s.pop();

        if (visited.find(current) != visited.end()) {
            continue;
        }

        visited.insert(current);
        result.push_back(current);

        auto adjacent = neighbors(current);

     
        for (auto it = adjacent.rbegin(); it != adjacent.rend(); ++it) {
            if (visited.find(*it) == visited.end()) {
                s.push(*it);
            }
        }
    }

    return result;
}

bool Graph::hasPath(const Vertex& from, const Vertex& to) const {
   if (!containsVertex(from) || !containsVertex(to)) {
        return false;
    }

    if (from == to) {
        return true;
    }

    std::queue<Vertex> q;
    std::unordered_set<Vertex> visited;

    q.push(from);
    visited.insert(from);

    while (!q.empty()) {
        Vertex current = q.front();
        q.pop();

        for (const auto& neighbor : neighbors(current)) {
            if (neighbor == to) {
                return true;
            }

            if (visited.find(neighbor) == visited.end()) {
                visited.insert(neighbor);
                q.push(neighbor);
            }
        }
    }

    return false;
}


std::vector<Graph::Vertex> Graph::shortestPath(const Vertex& from, const Vertex& to) const {
   std::vector<Vertex> path;

    if (!containsVertex(from) || !containsVertex(to)) {
        return path;
    }

    if (from == to) {
        path.push_back(from);
        return path;
    }

    // Dijkstra requires nonnegative edge weights
    for (const auto& [edge, w] : weights_) {
        if (w < 0) {
            throw std::invalid_argument(
                "Dijkstra requires nonnegative edge weights"
            );
        }
    }

    const int INF = 1000000000;

    
    using Entry = std::pair<int, Vertex>;

    std::priority_queue<
        Entry,
        std::vector<Entry>,
        std::greater<Entry>
    > pq;

    std::unordered_map<Vertex, int> distance;
    std::unordered_map<Vertex, Vertex> previous;

    for (const auto& vertex : vertices()) {
        distance[vertex] = INF;
    }

    distance[from] = 0;
    pq.push({0, from});

    while (!pq.empty()) {
        auto [currentDistance, current] = pq.top();
        pq.pop();

        if (currentDistance != distance[current]) {
            continue;
        }

        if (current == to) {
            break;
        }

        for (const auto& neighbor : neighbors(current)) {
            int edgeWeight = weight(current, neighbor);

            if (currentDistance > INF - edgeWeight) {
                continue;
            }

            int newDistance = currentDistance + edgeWeight;

            if (newDistance < distance[neighbor]) {
                distance[neighbor] = newDistance;
                previous[neighbor] = current;

                pq.push({newDistance, neighbor});
            }
        }
    }

    if (distance[to] == INF) {
        return path;
    }

    // Reconstruct path backwards
    Vertex current = to;

    while (current != from) {
        path.push_back(current);
        current = previous.at(current);
    }

    path.push_back(from);

    std::reverse(path.begin(), path.end());

    return path;
}