#include <iostream>
#include <print>
#include <string>

#include "graph.hpp"
#include "tree.hpp"

// ─── Helpers ──────────────────────────────────────────────────────────────────

static void separator(std::string_view title) {
    std::print("\n══════════════════════════════════════\n");
    std::print("  {}\n", title);
    std::print("══════════════════════════════════════\n");
}

// ─── BST demo ─────────────────────────────────────────────────────────────────

static void demo_bst() {
    separator("Binary Search Tree");

    // Initializer-list construction
    tng::BST<int> bst{10, 5, 15, 3, 7, 12, 20};
    bst.insert(1);
    bst.insert(8);

    std::print("Size   : {}\n", bst.size());
    std::print("Height : {}\n", bst.height());
    std::print("Min    : {}\n", bst.min().value());
    std::print("Max    : {}\n", bst.max().value());

    // Range-for (in-order iteration)
    std::print("In-order : ");
    for (const int v : bst) std::print("{} ", v);
    std::print("\n");

    // Callback traversals
    std::print("Pre-order  : ");
    bst.pre_order([](const int& v){ std::print("{} ", v); });
    std::print("\n");

    std::print("Post-order : ");
    bst.post_order([](const int& v){ std::print("{} ", v); });
    std::print("\n");

    std::print("Level-order: ");
    bst.level_order([](const int& v){ std::print("{} ", v); });
    std::print("\n");

    // Contains / find
    std::print("contains(7)  : {}\n", bst.contains(7));
    std::print("contains(99) : {}\n", bst.contains(99));
    std::print("find(12)     : {}\n", bst.find(12).value_or(-1));

    // Erase
    bst.erase(5);
    std::print("After erase(5) in-order: ");
    for (const int v : bst) std::print("{} ", v);
    std::print("\n");

    // String BST
    tng::BST<std::string> words{"delta", "alpha", "gamma", "beta"};
    std::print("String BST  : ");
    for (const auto& w : words) std::print("{} ", w);
    std::print("\n");
}

// ─── Undirected graph demo ────────────────────────────────────────────────────

static void demo_undirected_graph() {
    separator("Undirected Weighted Graph  (Dijkstra)");

    //  A -1- B -2- C
    //  |         /
    //  4       3
    //  |     /
    //  D -5- E
    tng::UndirectedGraph<char, int> g;
    g.add_edge('A', 'B', 1)
     .add_edge('B', 'C', 2)
     .add_edge('A', 'D', 4)
     .add_edge('C', 'E', 3)
     .add_edge('D', 'E', 5);

    std::print("Vertices : {}\n", g.vertex_count());
    std::print("Edges    : {}\n", g.edge_count());
    std::print("Connected: {}\n", g.is_connected());
    std::print("Has cycle: {}\n", g.has_cycle());

    std::print("BFS from A: ");
    g.bfs('A', [](const char v){ std::print("{} ", v); });
    std::print("\n");

    std::print("DFS from A: ");
    g.dfs('A', [](const char v){ std::print("{} ", v); });
    std::print("\n");

    // Dijkstra A → E
    auto result = g.dijkstra('A', 'E');
    std::print("Shortest path A→E: ");
    for (char v : result.path) std::print("{} ", v);
    std::print("(cost={})\n", result.distances['E']);

    // Disconnected graph → components
    separator("Connected Components");
    tng::UndirectedGraph<int> comp_graph;
    comp_graph.add_edge(1, 2).add_edge(2, 3);   // component {1,2,3}
    comp_graph.add_vertex(4);                     // isolated vertex
    comp_graph.add_edge(5, 6);                    // component {5,6}

    auto comps = comp_graph.connected_components();
    std::print("Number of components: {}\n", comps.size());
    for (std::size_t i = 0; i < comps.size(); ++i) {
        std::print("  Component {}: ", i + 1);
        for (int v : comps[i]) std::print("{} ", v);
        std::print("\n");
    }
}

// ─── Directed graph demo ──────────────────────────────────────────────────────

static void demo_directed_graph() {
    separator("Directed Graph  (Topological Sort)");

    // Task dependency graph (DAG)
    //  compile → link → run
    //  compile → test
    tng::DirectedGraph<std::string> dag;
    dag.add_edge("compile", "link")
       .add_edge("link",    "run")
       .add_edge("compile", "test")
       .add_edge("test",    "report");

    std::print("Has cycle : {}\n", dag.has_cycle());

    auto order = dag.topological_sort();
    std::print("Topo order: ");
    for (const auto& v : order) std::print("{} → ", v);
    std::print("done\n");

    // ── Cycle in a directed graph ──────────────────────────────────────────
    separator("Directed Graph  (Cycle Detection)");
    tng::DirectedGraph<int> cyclic;
    cyclic.add_edge(0, 1).add_edge(1, 2).add_edge(2, 0); // 0→1→2→0
    std::print("Has cycle : {}\n", cyclic.has_cycle());
}

// ─── main ─────────────────────────────────────────────────────────────────────

int main() {
    demo_bst();
    demo_undirected_graph();
    demo_directed_graph();
    return 0;
}
