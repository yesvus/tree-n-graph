#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <queue>
#include <stack>
#include <stdexcept>
#include <vector>

namespace tng {

// ────────────────────────────────────────────────────────────────────────────
// Binary Search Tree
//
// Requirements on T:
//   • std::totally_ordered  (supports <, ==, etc.)
//   • std::copyable
//
// Features:
//   • insert / erase / contains / find
//   • min / max
//   • size / height / empty / clear
//   • In-order forward iterator (range-for compatible)
//   • Pre-order, post-order, level-order traversal via callbacks
// ────────────────────────────────────────────────────────────────────────────

template <std::totally_ordered T>
class BST {
private:
    struct Node {
        T value;
        std::unique_ptr<Node> left{};
        std::unique_ptr<Node> right{};

        explicit Node(T val) : value(std::move(val)) {}
    };

    std::unique_ptr<Node> root_{};
    std::size_t size_{0};

    // ── Private helpers ─────────────────────────────────────────────────────

    static std::unique_ptr<Node>& find_node(std::unique_ptr<Node>& node, const T& value) {
        if (!node || node->value == value) return node;
        return (value < node->value) ? find_node(node->left, value)
                                     : find_node(node->right, value);
    }

    static const std::unique_ptr<Node>& find_node(const std::unique_ptr<Node>& node,
                                                   const T& value) {
        if (!node || node->value == value) return node;
        return (value < node->value) ? find_node(node->left, value)
                                     : find_node(node->right, value);
    }

    static std::size_t height(const std::unique_ptr<Node>& node) noexcept {
        if (!node) return 0;
        return 1 + std::max(height(node->left), height(node->right));
    }

    // Hibbard deletion: replace with in-order successor
    static std::unique_ptr<Node> erase_node(std::unique_ptr<Node> node) {
        if (!node->left)  return std::move(node->right);
        if (!node->right) return std::move(node->left);

        // Find in-order successor (leftmost node in right subtree)
        Node* successor = node->right.get();
        while (successor->left) successor = successor->left.get();
        node->value = std::move(successor->value);
        node->right = erase_node_value(std::move(node->right), node->value);
        return node;
    }

    static std::unique_ptr<Node> erase_node_value(std::unique_ptr<Node> node, const T& value) {
        if (!node) return nullptr;
        if (value < node->value)
            node->left  = erase_node_value(std::move(node->left),  value);
        else if (value > node->value)
            node->right = erase_node_value(std::move(node->right), value);
        else
            return erase_node(std::move(node));
        return node;
    }

    // ── In-order iterator ────────────────────────────────────────────────────
public:
    class iterator {
    public:
        using value_type        = T;
        using reference         = const T&;
        using pointer           = const T*;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;

        iterator() = default;
        explicit iterator(const Node* root) { push_left(root); }

        reference operator*()  const { return stack_.top()->value; }
        pointer   operator->() const { return &stack_.top()->value; }

        iterator& operator++() {
            const Node* node = stack_.top();
            stack_.pop();
            push_left(node->right.get());
            return *this;
        }

        iterator operator++(int) {
            auto tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const iterator& other) const = default;

    private:
        std::stack<const Node*> stack_;

        void push_left(const Node* node) {
            while (node) {
                stack_.push(node);
                node = node->left.get();
            }
        }
    };

    // ── Public interface ─────────────────────────────────────────────────────

    BST()  = default;
    ~BST() = default;

    BST(const BST&)             = delete; // non-copyable (use clone() if needed)
    BST& operator=(const BST&)  = delete;
    BST(BST&&)                  = default;
    BST& operator=(BST&&)       = default;

    /// Construct from initializer list: BST<int> bst{5, 3, 7};
    BST(std::initializer_list<T> values) {
        for (auto& v : values) insert(v);
    }

    // ─── Modifiers ────────────────────────────────────────────────────────────

    /// Insert a value. Returns true if inserted, false if already present.
    bool insert(T value) {
        auto& slot = find_node(root_, value);
        if (slot) return false;          // duplicate
        slot = std::make_unique<Node>(std::move(value));
        ++size_;
        return true;
    }

    /// Remove a value. Returns true if the value was found and removed.
    bool erase(const T& value) {
        if (!contains(value)) return false;
        root_ = erase_node_value(std::move(root_), value);
        --size_;
        return true;
    }

    /// Remove all elements.
    void clear() noexcept { root_.reset(); size_ = 0; }

    // ─── Queries ──────────────────────────────────────────────────────────────

    [[nodiscard]] bool contains(const T& value) const noexcept {
        return static_cast<bool>(find_node(root_, value));
    }

    /// Returns a const reference to the value if found.
    [[nodiscard]] std::optional<T> find(const T& value) const noexcept {
        const auto& node = find_node(root_, value);
        if (node) return node->value;
        return std::nullopt;
    }

    [[nodiscard]] std::optional<T> min() const noexcept {
        if (!root_) return std::nullopt;
        const Node* cur = root_.get();
        while (cur->left) cur = cur->left.get();
        return cur->value;
    }

    [[nodiscard]] std::optional<T> max() const noexcept {
        if (!root_) return std::nullopt;
        const Node* cur = root_.get();
        while (cur->right) cur = cur->right.get();
        return cur->value;
    }

    [[nodiscard]] std::size_t size()   const noexcept { return size_; }
    [[nodiscard]] std::size_t height() const noexcept { return height(root_); }
    [[nodiscard]] bool        empty()  const noexcept { return size_ == 0; }

    // ─── Traversals (callback-based) ─────────────────────────────────────────

    /// Visit every element in ascending order.
    void in_order(std::invocable<const T&> auto visitor) const {
        in_order_impl(root_.get(), visitor);
    }

    /// Visit root, then left, then right.
    void pre_order(std::invocable<const T&> auto visitor) const {
        pre_order_impl(root_.get(), visitor);
    }

    /// Visit left, right, then root.
    void post_order(std::invocable<const T&> auto visitor) const {
        post_order_impl(root_.get(), visitor);
    }

    /// Breadth-first / level-order traversal.
    void level_order(std::invocable<const T&> auto visitor) const {
        if (!root_) return;
        std::queue<const Node*> q;
        q.push(root_.get());
        while (!q.empty()) {
            const Node* cur = q.front(); q.pop();
            visitor(cur->value);
            if (cur->left)  q.push(cur->left.get());
            if (cur->right) q.push(cur->right.get());
        }
    }

    /// Collect all elements into a sorted vector.
    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> result;
        result.reserve(size_);
        in_order([&](const T& v) { result.push_back(v); });
        return result;
    }

    // ─── Iterator interface ───────────────────────────────────────────────────

    [[nodiscard]] iterator begin() const { return iterator(root_.get()); }
    [[nodiscard]] iterator end()   const { return iterator();             }

private:
    static void in_order_impl(const Node* node, const auto& visitor) {
        if (!node) return;
        in_order_impl(node->left.get(), visitor);
        visitor(node->value);
        in_order_impl(node->right.get(), visitor);
    }
    static void pre_order_impl(const Node* node, const auto& visitor) {
        if (!node) return;
        visitor(node->value);
        pre_order_impl(node->left.get(), visitor);
        pre_order_impl(node->right.get(), visitor);
    }
    static void post_order_impl(const Node* node, const auto& visitor) {
        if (!node) return;
        post_order_impl(node->left.get(), visitor);
        post_order_impl(node->right.get(), visitor);
        visitor(node->value);
    }
};

} // namespace tng
