#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "Book.h"
#include "LinkedList.h"

std::vector<Book> loadBooks(const std::string& path, int limit)
{
    std::vector<Book> books;
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cout << "Could not open " << path << "\n";
        return books;
    }

    std::string line;
    std::getline(file, line);      // header line, skip it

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
    std::vector<Book> books = loadBooks("../../data_scripts/books.csv", 5000);
    std::cout << "Loaded " << books.size() << " books\n";

    LinkedList list;
    int inserted = 0;
    for (const Book& b : books)
        if (list.insert(b)) inserted++;
    std::cout << "Inserted: " << inserted << "\n";

    // 1. search for a book that exists
    Book* found = list.search(books[10].isbn);
    if (found) std::cout << "Found: " << found->title << "\n";
    else std::cout << "Not found\n";

    // 2. search for a book that does not exist
    if (list.search(1234) == nullptr) std::cout << "1234 correctly not found\n";

    // 3. duplicate insert should fail
    std::cout << "Duplicate insert: " << (list.insert(books[0]) ? "WRONG" : "rejected") << "\n";

    // 4. remove an existing first-inserted book, a middle book, and a missing one
    std::cout << "Remove books[0]: " << (list.remove(books[0].isbn) ? "ok" : "WRONG") << "\n";
    std::cout << "Remove books[2500]: " << (list.remove(books[2500].isbn) ? "ok" : "WRONG") << "\n";
    std::cout << "Remove missing: " << (list.remove(1234) ? "WRONG" : "ok") << "\n";

    // 5. removed book should be gone
    std::cout << "books[0] after remove: " << (list.search(books[0].isbn) ? "WRONG" : "gone") << "\n";

    // 6. range query over all possible ISBNs should count what is left
    std::cout << "Range count: " << list.rangeQuery(0, 9999999999999LL)
        << " (expected 4998)\n";
}