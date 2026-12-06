#pragma once
#include "Book.h"
#include <cstddef>

class Catalog {
public:
    virtual bool insert(const Book& b) = 0;
    virtual Book* search(long long isbn) = 0;
    virtual bool remove(long long isbn) = 0;
    virtual int rangeQuery(long long lo, long long hi) = 0;
    virtual size_t memoryBytes() const = 0;
    virtual ~Catalog() {}
};