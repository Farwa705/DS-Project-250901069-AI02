#pragma once
#include "Catalog.h"

class HashTable : public Catalog
{
private:
    struct Node
    {
        Book data;
        Node* next;
        Node(const Book& b)
        {
            data = b;
            next = nullptr;
        }
    };

    Node** table;         
    int tableSize;
    int count;
    long long collisions; 

    bool isPrime(int n)
    {
        if (n < 2)
            return false;
        for (int i = 2; i * i <= n; i++)
            if (n % i == 0) 
                return false;
        return true;
    }

     int nextPrime(int n)
    {
        while (!isPrime(n)) n++;
        return n;
    }

    int indexFor(long long isbn, int size) const
    {
        return (int)(isbn % size);
    }

    void rehash()
    {
        int newSize = nextPrime(tableSize * 2);
        Node** newTable = new Node * [newSize];
        for (int i = 0; i < newSize; i++) newTable[i] = nullptr;

        for (int i = 0; i < tableSize; i++) {
            Node* cur = table[i];
            while (cur != nullptr) {
                Node* nextNode = cur->next;           
                int idx = indexFor(cur->data.isbn, newSize);
                cur->next = newTable[idx];           
                newTable[idx] = cur;
                cur = nextNode;
            }
        }
        delete[] table;
        table = newTable;
        tableSize = newSize;
    }

public:
    HashTable(int initialSize = 1009)
    {
        tableSize = nextPrime(initialSize);
        count = 0;
        collisions = 0;
        table = new Node * [tableSize];
        for (int i = 0; i < tableSize; i++) table[i] = nullptr;
    }

    ~HashTable()
    {
        for (int i = 0; i < tableSize; i++)
        {
            Node* cur = table[i];
            while (cur != nullptr)
            {
                Node* temp = cur;
                cur = cur->next;
                delete temp;
            }
        }
        delete[] table;
    }

    bool insert(const Book& b) override
    {
        if (search(b.isbn) != nullptr) return false;      

        if ((double)(count + 1) / tableSize > 0.75) rehash();

        int idx = indexFor(b.isbn, tableSize);
        if (table[idx] != nullptr) collisions++;

        Node* n = new Node(b);
        n->next = table[idx];     
        table[idx] = n;
        count++;
        return true;
    }

    Book* search(long long isbn) override 
    {
        int idx = indexFor(isbn, tableSize);
        Node* cur = table[idx];
        while (cur != nullptr)
        {
            if (cur->data.isbn == isbn) return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    bool remove(long long isbn) override 
    {
        int idx = indexFor(isbn, tableSize);
        Node* cur = table[idx];
        Node* prev = nullptr;
        while (cur != nullptr)
        {
            if (cur->data.isbn == isbn)
            {
                if (prev == nullptr) table[idx] = cur->next;   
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

    int rangeQuery(long long lo, long long hi) override
    {
        int found = 0;
        for (int i = 0; i < tableSize; i++)
        {              
            Node* cur = table[i];
            while (cur != nullptr)
            {                       
                if (cur->data.isbn >= lo && cur->data.isbn <= hi) found++;
                cur = cur->next;
            }
        }
        return found;
    }

    size_t memoryBytes() const override
    {
        return sizeof(HashTable) + tableSize * sizeof(Node*) + count * sizeof(Node);
    }

    long long getCollisions() const { return collisions; }
    int getTableSize() const { return tableSize; }
};