#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "Book.h"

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
    if (!books.empty())
        std::cout << books[0].isbn << " " << books[0].title << "\n";
}