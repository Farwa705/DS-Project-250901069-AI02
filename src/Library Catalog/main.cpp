#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "Book.h"
#include "LinkedList.h"
#include "HashTable.h"
#include "AVLTree.h"
#include "Benchmark.h"

// Paths are relative to the folder the program runs from (same as your old loader path).
const std::string DATA_PATH = "../../data_scripts/books.csv";
const std::string CSV_OUT = "../../benchmarks/results.csv";

std::vector<Book> loadBooks(const std::string& path, int limit)
{
    std::vector<Book> books;
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cout << "Could not open " << path << "\n";
        return books;
    }

    std::string line;
    std::getline(file, line);      // skip header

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

// ---------------------------------------------------------------- input helpers
std::string readLine(const std::string& prompt)
{
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}

bool readLL(const std::string& prompt, long long& out)
{
    std::string s = readLine(prompt);
    try { out = std::stoll(s); return true; }
    catch (...) { std::cout << "Invalid number.\n"; return false; }
}

// ---------------------------------------------------------------- correctness test
int check(bool ok, const char* what)
{
    if (!ok) std::cout << "  FAILED: " << what << "\n";
    return ok ? 0 : 1;
}

int selfTest(const std::vector<Book>& books)
{
    if (books.size() < 1000) { std::cout << "Load at least 1000 books first.\n"; return 1; }
    const int N = (int)std::min<size_t>(books.size(), 3000);
    int failures = 0;
    long long ref[3] = { 0, 0, 0 };

    for (int which = 1; which <= 3; which++) {
        std::cout << "Testing " << catalogName(which) << " (N=" << N << ")\n";
        Catalog* c = makeCatalog(which);

        int inserted = 0;
        for (int i = 0; i < N; i++) if (c->insert(books[i])) inserted++;
        failures += check(inserted == N, "all unique books inserted");
        failures += check(!c->insert(books[0]), "duplicate rejected");

        bool allFound = true;
        for (int i = 0; i < N; i++) if (c->search(books[i].isbn) == nullptr) allFound = false;
        failures += check(allFound, "every inserted book found");
        failures += check(c->search(1234) == nullptr, "missing key not found");

        long long lo = books[0].isbn, hi = books[0].isbn;
        for (int i = 0; i < N; i++) { lo = std::min(lo, books[i].isbn); hi = std::max(hi, books[i].isbn); }
        failures += check(c->rangeQuery(lo, hi) == N, "full range returns N");
        ref[which - 1] = c->rangeQuery(books[10].isbn, books[500].isbn);

        for (int i = 0; i < N; i += 2) c->remove(books[i].isbn);
        bool removedGone = true, keptStay = true;
        for (int i = 0; i < N; i++) {
            bool present = c->search(books[i].isbn) != nullptr;
            if (i % 2 == 0 && present) removedGone = false;
            if (i % 2 == 1 && !present) keptStay = false;
        }
        failures += check(removedGone, "removed books are gone");
        failures += check(keptStay, "other books survived removals");
        failures += check(!c->remove(1234), "removing missing key returns false");
        failures += check(c->rangeQuery(lo, hi) == N / 2, "range after removals");

        if (which == 3) {
            AVLTree* t = dynamic_cast<AVLTree*>(c);
            failures += check(t->validate(), "AVL ordering + balance valid");
            std::cout << "  AVL height " << t->getHeight() << ", rotations " << t->getRotations() << "\n";
        }
        delete c;
    }
    failures += check(ref[0] == ref[1] && ref[1] == ref[2], "all structures agree on range query");
    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return failures;
}

// ---------------------------------------------------------------- interactive CLI
void printStats(Catalog* c, int size, int which)
{
    std::cout << "Structure: " << catalogName(which) << "\n";
    std::cout << "Records:   " << size << "\n";
    std::cout << "Memory:    " << c->memoryBytes() / (1024.0 * 1024.0) << " MB\n";
    if (which == 2) {
        HashTable* h = dynamic_cast<HashTable*>(c);
        std::cout << "Table size: " << h->getTableSize() << ", collisions: " << h->getCollisions() << "\n";
    }
    if (which == 3) {
        AVLTree* t = dynamic_cast<AVLTree*>(c);
        std::cout << "Height: " << t->getHeight() << ", rotations: " << t->getRotations() << "\n";
    }
}

void printBook(const Book& b)
{
    std::cout << "  ISBN " << b.isbn << " | " << b.title << " | " << b.author << " | " << b.year << "\n";
}

void buildStructure(Catalog*& c, int& size, int which, const std::vector<Book>& books)
{
    delete c;
    c = makeCatalog(which);
    size = 0;
    Clock::time_point t0 = Clock::now();
    for (size_t i = 0; i < books.size(); i++) if (c->insert(books[i])) size++;
    std::cout << "Built " << catalogName(which) << " with " << size << " books in " << elapsedMs(t0) << " ms\n";
}

void menu()
{
    std::cout << "\n===== Library Book Catalogue Engine =====\n"
        << " 1. Load dataset\n"
        << " 2. Choose structure and build it\n"
        << " 3. Search by ISBN\n"
        << " 4. Insert a book\n"
        << " 5. Remove by ISBN\n"
        << " 6. Range query (ISBN lo..hi)\n"
        << " 7. Show stats\n"
        << " 8. Run full benchmark suite (writes CSV)\n"
        << " 9. Run correctness self-test\n"
        << " 0. Exit\n";
}

int main()
{
    std::vector<Book> books;
    Catalog* cat = nullptr;
    int size = 0, which = 0;

    while (true) {
        menu();
        std::string choice = readLine("Choice: ");

        if (choice == "0") break;

        else if (choice == "1") {
            long long limit;
            if (!readLL("How many books to load (e.g. 100000): ", limit)) continue;
            books = loadBooks(DATA_PATH, (int)limit);
            std::cout << "Loaded " << books.size() << " books\n";
        }
        else if (choice == "2") {
            if (books.empty()) { std::cout << "Load the dataset first (option 1).\n"; continue; }
            long long w;
            if (!readLL("1 = Linked List, 2 = Hash Table, 3 = AVL Tree: ", w) || w < 1 || w > 3) { std::cout << "Pick 1, 2 or 3.\n"; continue; }
            which = (int)w;
            if (which == 1 && books.size() > 30000)
                std::cout << "Note: linked list insert is O(n) per book, so this will take a while...\n";
            buildStructure(cat, size, which, books);
        }
        else if (cat == nullptr && (choice == "3" || choice == "4" || choice == "5" || choice == "6" || choice == "7")) {
            std::cout << "Build a structure first (option 2).\n";
        }
        else if (choice == "3") {
            long long isbn;
            if (!readLL("ISBN: ", isbn)) continue;
            Clock::time_point t0 = Clock::now();
            Book* b = cat->search(isbn);
            double ms = elapsedMs(t0);
            if (b) printBook(*b); else std::cout << "Not found\n";
            std::cout << "(" << ms << " ms)\n";
        }
        else if (choice == "4") {
            Book b;
            if (!readLL("ISBN: ", b.isbn)) continue;
            b.title = readLine("Title (no commas): ");
            b.author = readLine("Author (no commas): ");
            long long y;
            if (!readLL("Year: ", y)) continue;
            b.year = (int)y;
            if (cat->insert(b)) { size++; std::cout << "Inserted.\n"; }
            else std::cout << "Rejected: ISBN already exists.\n";
        }
        else if (choice == "5") {
            long long isbn;
            if (!readLL("ISBN: ", isbn)) continue;
            if (cat->remove(isbn)) { size--; std::cout << "Removed.\n"; }
            else std::cout << "ISBN not found.\n";
        }
        else if (choice == "6") {
            long long lo, hi;
            if (!readLL("Low ISBN: ", lo) || !readLL("High ISBN: ", hi)) continue;
            Clock::time_point t0 = Clock::now();
            int found = cat->rangeQuery(lo, hi);
            double ms = elapsedMs(t0);
            std::cout << found << " books in range (" << ms << " ms)\n";
        }
        else if (choice == "7") {
            printStats(cat, size, which);
        }
        else if (choice == "8") {
            // needs the full dataset; reload if fewer than 100k are in memory
            if (books.size() < 100000) {
                std::cout << "Loading 100000 books for benchmarking...\n";
                books = loadBooks(DATA_PATH, 100000);
            }
            if (books.empty()) continue;
            std::cout << "Note: the linked list at N=100000 can take several minutes. Results are saved after every run.\n";
            std::vector<int> sizes;
            sizes.push_back(10000); sizes.push_back(25000); sizes.push_back(50000); sizes.push_back(100000);
            runAllBenchmarks(books, sizes, CSV_OUT);
        }
        else if (choice == "9") {
            if (books.empty()) books = loadBooks(DATA_PATH, 100000);
            selfTest(books);
        }
        else std::cout << "Unknown option.\n";
    }

    delete cat;
    return 0;
}