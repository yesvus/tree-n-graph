#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <ranges>
#include <span>
#include <stack>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace tng {

// ────────────────────────────────────────────────────────────────────────────
// Concepts
// ────────────────────────────────────────────────────────────────────────────

template <typename V>
concept Hashable = requires(V v) {
    { std::hash<V>{}(v) } -> std::convertible_to<std::size_t>;
} && std::equality_comparable<V>;

template <typename W>
concept Numeric = std::is_arithmetic_v<W>;

// ────────────────────────────────────────────────────────────────────────────
// Graph
//
// Template parameters:
//   Vertex    – vertex label type; must satisfy Hashable
//   Weight    – edge weight type (default: int); must satisfy Numeric
//   Directed  – true for a directed graph, false for undirected (default)
//
// Features:
//   • add_vertex / remove_vertex / has_vertex
//   • add_edge / remove_edge / has_edge / edge_weight
//   • vertex_count / edge_count / neighbors / degree
//   • BFS / DFS (callback-based visitors)
//   • Dijkstra shortest path
//   • Cycle detection (works for both directed/undirected)
//   • Topological sort (directed only, Kahn's algorithm)
//   • Connected components (undirected) / strongly connected detection
// ────────────────────────────────────────────────────────────────────────────

template <Hashable Vertex, Numeric Weight = int, bool Directed = false>
class Graph {
public:
    struct Edge {
        Vertex to;
        Weight weight;
    };

    struct PathResult {
        std::vector<Vertex>                        path;
        std::unordered_map<Vertex, Weight>         distances;
    };

private:
    using AdjList = std::unordered_map<Vertex, std::vector<Edge>>;
    AdjList adj_;
    std::size_t edge_count_{0};

    // ── Private helpers ──────────────────────────────────────────────────────

    void add_edge_directed(const Vertex& from, const Vertex& to, Weight w) {
        ensure_vertex(from);
        ensure_vertex(to);
        adj_[from].push_back({to, w});
    }

    bool remove_edge_directed(const Vertex& from, const Vertex& to) {
        auto it = adj_.find(from);
        if (it == adj_.end()) return false;
        auto& edges = it->second;
        auto  pos   = std::ranges::find_if(edges, [&](const Edge& e){ return e.to == to; });
        if (pos == edges.end()) return false;
        edges.erase(pos);
        return true;
    }

    // DFS helper for cycle detection in directed graphs (coloring: 0=white,1=gray,2=black)
    bool has_cycle_directed_dfs(const Vertex& v,
                                std::unordered_map<Vertex, int>& color) const {
        color[v] = 1;
        for (const Edge& e : adj_.at(v)) {
            if (color.count(e.to) == 0) color[e.to] = 0;
            if (color[e.to] == 1) return true;
            if (color[e.to] == 0 && has_cycle_directed_dfs(e.to, color)) return true;
        }
        color[v] = 2;
        return false;
    }

    // DFS helper for cycle detection in undirected graphs
    bool has_cycle_undirected_dfs(const Vertex& v,
                                  const Vertex* parent,
                                  std::unordered_set<Vertex>& visited) const {
        visited.insert(v);
        for (const Edge& e : adj_.at(v)) {
            if (!visited.count(e.to)) {
                if (has_cycle_undirected_dfs(e.to, &v, visited)) return true;
            } else if (parent == nullptr || e.to != *parent) {
                return true;
            }
        }
        return false;
    }

public:
    // ─── Constructors ─────────────────────────────────────────────────────────

    Graph() = default;

    /// Construct from a list of edges: {{from, to, weight}, ...}
    Graph(std::initializer_list<std::tuple<Vertex, Vertex, Weight>> edges) {
        for (auto& [from, to, w] : edges)
            add_edge(from, to, w);
    }

    // ─── Vertex operations ────────────────────────────────────────────────────

    /// Add a vertex (no-op if already present). Returns *this for chaining.
    Graph& add_vertex(const Vertex& v) {
        adj_.emplace(v, std::vector<Edge>{});
        return *this;
    }

    /// Remove a vertex and all incident edges.
    bool remove_vertex(const Vertex& v) {
        if (!adj_.count(v)) return false;
        // Count & remove edges pointing to v from other vertices
        for (auto& [u, edges] : adj_) {
            if (u == v) continue;
            auto prev = edges.size();
            std::erase_if(edges, [&](const Edge& e){ return e.to == v; });
            edge_count_ -= (prev - edges.size());
        }
        edge_count_ -= adj_[v].size();
        adj_.erase(v);
        return true;
    }

    [[nodiscard]] bool has_vertex(const Vertex& v) const noexcept {
        return adj_.count(v) > 0;
    }

    void ensure_vertex(const Vertex& v) { adj_.emplace(v, std::vector<Edge>{}); }

    // ─── Edge operations ──────────────────────────────────────────────────────

    /// Add a weighted edge. For undirected graphs, adds both directions.
    Graph& add_edge(const Vertex& from, const Vertex& to, Weight weight = Weight{1}) {
        add_edge_directed(from, to, weight);
        ++edge_count_;
        if constexpr (!Directed) {
            add_edge_directed(to, from, weight);
        }
        return *this;
    }

    /// Remove an edge. For undirected graphs removes both directions.
    bool remove_edge(const Vertex& from, const Vertex& to) {
        bool removed = remove_edge_directed(from, to);
        if (removed) {
            --edge_count_;
            if constexpr (!Directed) remove_edge_directed(to, from);
        }
        return removed;
    }

    [[nodiscard]] bool has_edge(const Vertex& from, const Vertex& to) const noexcept {
        auto it = adj_.find(from);
        if (it == adj_.end()) return false;
        return std::ranges::any_of(it->second, [&](const Edge& e){ return e.to == to; });
    }

    [[nodiscard]] std::optional<Weight> edge_weight(const Vertex& from,
                                                    const Vertex& to) const noexcept {
        auto it = adj_.find(from);
        if (it == adj_.end()) return std::nullopt;
        auto pos = std::ranges::find_if(it->second, [&](const Edge& e){ return e.to == to; });
        if (pos == it->second.end()) return std::nullopt;
        return pos->weight;
    }

    // ─── Queries ──────────────────────────────────────────────────────────────

    [[nodiscard]] std::size_t vertex_count() const noexcept { return adj_.size(); }
    [[nodiscard]] std::size_t edge_count()   const noexcept { return edge_count_; }
    [[nodiscard]] bool        empty()        const noexcept { return adj_.empty(); }

    /// Outgoing neighbors of v.
    [[nodiscard]] std::span<const Edge> neighbors(const Vertex& v) const {
        static const std::vector<Edge> empty_vec{};
        auto it = adj_.find(v);
        if (it == adj_.end()) return std::span<const Edge>(empty_vec);
        return std::span<const Edge>(it->second);
    }

    /// Out-degree (both in and out for undirected).
    [[nodiscard]] std::size_t degree(const Vertex& v) const {
        auto it = adj_.find(v);
        if (it == adj_.end()) return 0;
        return it->second.size();
    }

    /// All vertices.
    [[nodiscard]] std::vector<Vertex> vertices() const {
        std::vector<Vertex> vs;
        vs.reserve(adj_.size());
        for (const auto& [v, _] : adj_) vs.push_back(v);
        return vs;
    }

    // ─── BFS ──────────────────────────────────────────────────────────────────

    /// Breadth-first traversal from `start`. Calls visitor(vertex) for each node.
    void bfs(const Vertex& start, std::invocable<const Vertex&> auto visitor) const {
        if (!adj_.count(start)) return;
        std::unordered_set<Vertex> visited;
        std::queue<Vertex>         queue;
        visited.insert(start);
        queue.push(start);
        while (!queue.empty()) {
            Vertex cur = queue.front(); queue.pop();
            visitor(cur);
            for (const Edge& e : adj_.at(cur)) {
                if (!visited.count(e.to)) {
                    visited.insert(e.to);
                    queue.push(e.to);
                }
            }
        }
    }

    // ─── DFS ──────────────────────────────────────────────────────────────────

    /// Depth-first traversal from `start` (iterative). Calls visitor(vertex).
    void dfs(const Vertex& start, std::invocable<const Vertex&> auto visitor) const {
        if (!adj_.count(start)) return;
        std::unordered_set<Vertex> visited;
        std::stack<Vertex>         stack;
        stack.push(start);
        while (!stack.empty()) {
            Vertex cur = stack.top(); stack.pop();
            if (visited.count(cur)) continue;
            visited.insert(cur);
            visitor(cur);
            for (const Edge& e : adj_.at(cur)) {
                if (!visited.count(e.to)) stack.push(e.to);
            }
        }
    }

    // ─── Dijkstra ─────────────────────────────────────────────────────────────

    /// Shortest path from `source` to all reachable vertices.
    /// Returns distances map and, optionally, the reconstructed path to `target`.
    [[nodiscard]] PathResult dijkstra(const Vertex& source,
                                      std::optional<Vertex> target = std::nullopt) const {
        constexpr Weight INF = std::numeric_limits<Weight>::max();

        std::unordered_map<Vertex, Weight>  dist;
        std::unordered_map<Vertex, Vertex>  prev;

        for (const auto& [v, _] : adj_) dist[v] = INF;
        dist[source] = Weight{0};

        // Min-heap: (distance, vertex)
        using P = std::pair<Weight, Vertex>;
        std::priority_queue<P, std::vector<P>, std::greater<P>> pq;
        pq.emplace(Weight{0}, source);

        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop();
            if (d > dist[u]) continue;
            if (target && u == *target) break;

            for (const Edge& e : adj_.at(u)) {
                Weight nd = dist[u] + e.weight;
                if (nd < dist[e.to]) {
                    dist[e.to] = nd;
                    prev[e.to] = u;
                    pq.emplace(nd, e.to);
                }
            }
        }

        PathResult result;
        result.distances = dist;

        // Reconstruct path to target if requested
        if (target && dist.count(*target) && dist.at(*target) != INF) {
            Vertex cur = *target;
            while (cur != source) {
                result.path.push_back(cur);
                if (!prev.count(cur)) { result.path.clear(); break; }
                cur = prev[cur];
            }
            result.path.push_back(source);
            std::ranges::reverse(result.path);
        }

        return result;
    }

    // ─── Cycle detection ──────────────────────────────────────────────────────

    [[nodiscard]] bool has_cycle() const {
        if constexpr (Directed) {
            std::unordered_map<Vertex, int> color;
            for (const auto& [v, _] : adj_) color[v] = 0;
            for (const auto& [v, _] : adj_) {
                if (color[v] == 0 && has_cycle_directed_dfs(v, color)) return true;
            }
            return false;
        } else {
            std::unordered_set<Vertex> visited;
            for (const auto& [v, _] : adj_) {
                if (!visited.count(v)) {
                    if (has_cycle_undirected_dfs(v, nullptr, visited)) return true;
                }
            }
            return false;
        }
    }

    // ─── Topological sort (directed only, Kahn's BFS algorithm) ──────────────

    /// Returns vertices in topological order. Throws if a cycle is detected.
    /// Only meaningful for directed acyclic graphs (DAGs).
    [[nodiscard]] std::vector<Vertex> topological_sort() const
        requires Directed
    {
        std::unordered_map<Vertex, int> in_degree;
        for (const auto& [v, _] : adj_) in_degree[v] = 0;
        for (const auto& [v, edges] : adj_)
            for (const Edge& e : edges) ++in_degree[e.to];

        std::queue<Vertex> q;
        for (const auto& [v, d] : in_degree)
            if (d == 0) q.push(v);

        std::vector<Vertex> order;
        order.reserve(adj_.size());
        while (!q.empty()) {
            Vertex cur = q.front(); q.pop();
            order.push_back(cur);
            for (const Edge& e : adj_.at(cur)) {
                if (--in_degree[e.to] == 0) q.push(e.to);
            }
        }

        if (order.size() != adj_.size())
            throw std::runtime_error("Graph contains a cycle; topological sort not possible.");
        return order;
    }

    // ─── Connected components (undirected) ────────────────────────────────────

    /// Returns each connected component as a vector of vertices.
    [[nodiscard]] std::vector<std::vector<Vertex>> connected_components() const
        requires (!Directed)
    {
        std::unordered_set<Vertex>        visited;
        std::vector<std::vector<Vertex>>  components;

        for (const auto& [start, _] : adj_) {
            if (visited.count(start)) continue;
            std::vector<Vertex>& comp = components.emplace_back();
            bfs(start, [&](const Vertex& v) {
                visited.insert(v);
                comp.push_back(v);
            });
        }
        return components;
    }

    /// True if the undirected graph is fully connected.
    [[nodiscard]] bool is_connected() const
        requires (!Directed)
    {
        if (adj_.empty()) return true;
        return connected_components().size() == 1;
    }
};

// ────────────────────────────────────────────────────────────────────────────
// Convenience aliases
// ────────────────────────────────────────────────────────────────────────────

template <Hashable Vertex, Numeric Weight = int>
using UndirectedGraph = Graph<Vertex, Weight, false>;

template <Hashable Vertex, Numeric Weight = int>
using DirectedGraph = Graph<Vertex, Weight, true>;

} // namespace tng
