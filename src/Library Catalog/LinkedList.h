#pragma once
#include "Catalog.h"

class LinkedList : public Catalog {
private:
    struct Node {
        Book data;
        Node* next;
        Node(const Book& b) : data(b), next(nullptr) {}
    };

    Node* head;
    int count;

public:
    LinkedList() : head(nullptr), count(0) {}

    ~LinkedList() {
        while (head != nullptr) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
    }

    bool insert(const Book& b) override {
        // duplicate ISBN check
        if (search(b.isbn) != nullptr) return false;

        Node* n = new Node(b);
        n->next = head;      // naya node purane head ke aage
        head = n;            // ab head naya node hai
        count++;
        return true;
    }

    Book* search(long long isbn) override {
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->data.isbn == isbn) return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    bool remove(long long isbn) override {
        Node* cur = head;
        Node* prev = nullptr;
        while (cur != nullptr) {
            if (cur->data.isbn == isbn) {
                if (prev == nullptr) head = cur->next;   // head hata rahe hain
                else prev->next = cur->next;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    int rangeQuery(long long lo, long long hi) override {
        int found = 0;
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->data.isbn >= lo && cur->data.isbn <= hi) found++;
            cur = cur->next;
        }
        return found;
    }

    size_t memoryBytes() const override {
        return sizeof(LinkedList) + count * sizeof(Node);
    }
}; 
