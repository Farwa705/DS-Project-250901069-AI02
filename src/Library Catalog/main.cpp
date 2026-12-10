#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "Book.h"
#include "LinkedList.h"
#include "HashTable.h"

std::vector<Book> loadBooks(const std::string& path, int limit)
{
    std::vector<Book> books;
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cout << "Could not open " << path << "\n";
        return books;
    }

    std::string line;
    std::getline(file, line);      

    while ((int)books.size() < limit && std::getline(file, line)) {
        std::stringstream ss(line);
        std::string isbn, title, author, year;

        std::getline(ss, isbn, ',');
        std::getline(ss, title, ',');
        std::getline(ss, author, ',');
        std::getline(ss, year, ',');

        Book b;
        b.isbn = std::stoll(isbn);
        b.title = title;
        b.author = author;
        b.year = std::stoi(year);

        books.push_back(b);
    }
    return books;
}
int main()
{
    std::vector<Book> books = loadBooks("../../data_scripts/books.csv", 100000);
    std::cout << "Loaded " << books.size() << " books\n";

    HashTable table;
    int inserted = 0;
    for (const Book& b : books)
        if (table.insert(b)) inserted++;
    std::cout << "Inserted: " << inserted << "\n";
    std::cout << "Table size: " << table.getTableSize()
        << ", collisions: " << table.getCollisions() << "\n";

    Book* found = table.search(books[10].isbn);
    if (found) std::cout << "Found: " << found->title << "\n";
    else std::cout << "Not found\n";

    if (table.search(1234) == nullptr) std::cout << "1234 correctly not found\n";

    std::cout << "Duplicate insert: " << (table.insert(books[0]) ? "WRONG" : "rejected") << "\n";

    std::cout << "Remove books[0]: " << (table.remove(books[0].isbn) ? "ok" : "WRONG") << "\n";
    std::cout << "Remove books[50000]: " << (table.remove(books[50000].isbn) ? "ok" : "WRONG") << "\n";
    std::cout << "Remove missing: " << (table.remove(1234) ? "WRONG" : "ok") << "\n";
    std::cout << "books[0] after remove: " << (table.search(books[0].isbn) ? "WRONG" : "gone") << "\n";

    std::cout << "Range count: " << table.rangeQuery(0, 9999999999999LL)
        << " (expected 99998)\n";
}