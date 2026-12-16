#pragma once
#include "Catalog.h"
#include <algorithm>


class AVLTree : public Catalog {
private:
    struct Node {
        Book data;
        Node* left;
        Node* right;
        int height;
        Node(const Book& b) : data(b), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root;
    int count;
    long long rotations;   // handy statistic for the report

    int height(Node* n) const { return n ? n->height : 0; }

    void updateHeight(Node* n) {
        n->height = 1 + std::max(height(n->left), height(n->right));
    }

    int balanceFactor(Node* n) const {
        return n ? height(n->left) - height(n->right) : 0;
    }

 
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        updateHeight(y);
        updateHeight(x);
        rotations++;
        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        updateHeight(x);
        updateHeight(y);
        rotations++;
        return y;
    }

    // Fix the node on the way back up the recursion. Returns the new subtree root.
    Node* rebalance(Node* n) {
        updateHeight(n);
        int bf = balanceFactor(n);

        if (bf > 1) {                                   // left heavy
            if (balanceFactor(n->left) < 0)             // left-right case
                n->left = rotateLeft(n->left);
            return rotateRight(n);                      // left-left case
        }
        if (bf < -1) {                                  // right heavy
            if (balanceFactor(n->right) > 0)            // right-left case
                n->right = rotateRight(n->right);
            return rotateLeft(n);                       // right-right case
        }
        return n;
    }

    Node* insertNode(Node* n, const Book& b, bool& inserted) {
        if (n == nullptr) {
            inserted = true;
            return new Node(b);
        }
        if (b.isbn < n->data.isbn)
            n->left = insertNode(n->left, b, inserted);
        else if (b.isbn > n->data.isbn)
            n->right = insertNode(n->right, b, inserted);
        else {
            inserted = false;                           // duplicate ISBN
            return n;
        }
        if (!inserted) return n;                        // nothing changed, no rebalance needed
        return rebalance(n);
    }

    Node* removeNode(Node* n, long long isbn, bool& removed) {
        if (n == nullptr) {
            removed = false;
            return nullptr;
        }
        if (isbn < n->data.isbn)
            n->left = removeNode(n->left, isbn, removed);
        else if (isbn > n->data.isbn)
            n->right = removeNode(n->right, isbn, removed);
        else {
            removed = true;
            if (n->left == nullptr || n->right == nullptr) {
                // 0 or 1 child: splice the node out
                Node* child = (n->left != nullptr) ? n->left : n->right;
                delete n;
                return child;
            }
            // 2 children: copy in-order successor, then delete it from the right subtree
            Node* succ = n->right;
            while (succ->left != nullptr) succ = succ->left;
            n->data = succ->data;
            bool dummy;
            n->right = removeNode(n->right, succ->data.isbn, dummy);
        }
        if (!removed) return n;
        return rebalance(n);
    }

    // Only walks subtrees that can contain keys inside [lo, hi].
    int rangeCount(Node* n, long long lo, long long hi) const {
        if (n == nullptr) return 0;
        int found = 0;
        if (lo < n->data.isbn) found += rangeCount(n->left, lo, hi);
        if (n->data.isbn >= lo && n->data.isbn <= hi) found++;
        if (hi > n->data.isbn) found += rangeCount(n->right, lo, hi);
        return found;
    }

    void destroy(Node* n) {
        if (n == nullptr) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    // Returns height if the subtree is a valid balanced BST in (lo, hi), else -1.
    int validateNode(Node* n, long long lo, long long hi) const {
        if (n == nullptr) return 0;
        if (n->data.isbn <= lo || n->data.isbn >= hi) return -1;
        int lh = validateNode(n->left, lo, n->data.isbn);
        int rh = validateNode(n->right, n->data.isbn, hi);
        if (lh < 0 || rh < 0) return -1;
        if (lh - rh > 1 || rh - lh > 1) return -1;
        if (n->height != 1 + std::max(lh, rh)) return -1;
        return n->height;
    }

public:
    AVLTree() : root(nullptr), count(0), rotations(0) {}

    ~AVLTree() { destroy(root); }

    bool insert(const Book& b) override {
        bool inserted = false;
        root = insertNode(root, b, inserted);
        if (inserted) count++;
        return inserted;
    }

    Book* search(long long isbn) override {
        Node* cur = root;
        while (cur != nullptr) {
            if (isbn == cur->data.isbn) return &cur->data;
            cur = (isbn < cur->data.isbn) ? cur->left : cur->right;
        }
        return nullptr;
    }

    bool remove(long long isbn) override {
        bool removed = false;
        root = removeNode(root, isbn, removed);
        if (removed) count--;
        return removed;
    }

    int rangeQuery(long long lo, long long hi) override {
        return rangeCount(root, lo, hi);
    }

    // Same accounting as LinkedList and HashTable: object + nodes (strings' heap not counted).
    size_t memoryBytes() const override {
        return sizeof(AVLTree) + count * sizeof(Node);
    }

    int getHeight() const { return height(root); }
    long long getRotations() const { return rotations; }
    int getCount() const { return count; }

    // true if BST ordering, stored heights and balance factors are all correct
    bool validate() const {
        return validateNode(root, -9223372036854775807LL - 1, 9223372036854775807LL) >= 0;
    }
};
