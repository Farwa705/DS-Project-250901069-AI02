import csv
import random

random.seed(42)  # same data every run, so results are reproducible

NUM_BOOKS = 120000
FIRST = ["The", "A", "Secret", "Lost", "Silent", "Golden", "Hidden", "Last",
         "Broken", "Distant", "Modern", "Ancient", "Quiet", "Bright", "Dark"]
SECOND = ["River", "Garden", "Empire", "Journey", "Mirror", "Kingdom", "Voice",
          "Shadow", "Window", "Forest", "Ocean", "City", "Letter", "Dream", "Road"]
NAMES = ["Ahmed", "Fatima", "Ali", "Sara", "Usman", "Ayesha", "Hassan", "Zainab",
         "Bilal", "Hira", "Omar", "Noor", "Hamza", "Maryam", "Taha", "Iqra"]

def make_isbn_list(n):
    # unique 13-digit numbers starting with 978
    seen = set()
    while len(seen) < n:
        seen.add(random.randint(9780000000000, 9789999999999))
    return list(seen)

def random_row(isbn):
    title = random.choice(FIRST) + " " + random.choice(SECOND)
    author = random.choice(NAMES) + " " + random.choice(NAMES)
    year = random.randint(1950, 2025)
    return [isbn, title, author, year]

isbns = make_isbn_list(NUM_BOOKS)
random.shuffle(isbns)  # random order file

with open("books.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["isbn", "title", "author", "year"])
    for isbn in isbns:
        w.writerow(random_row(isbn))

# sorted version: worst case for a plain BST, good test for AVL
with open("books_sorted.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["isbn", "title", "author", "year"])
    for isbn in sorted(isbns):
        w.writerow(random_row(isbn))

print("Generated", NUM_BOOKS, "books")
