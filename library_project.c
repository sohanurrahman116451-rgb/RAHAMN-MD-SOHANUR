#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TITLE_LEN 100
#define AUTHOR_LEN 100
#define DATA_FILENAME "library_data.txt"


typedef struct {
    int id;
    char title[TITLE_LEN];
    char author[AUTHOR_LEN];
    int quantity;
    int isIssued;
} Book;

typedef struct {
    Book *books;
    size_t size;
    size_t capacity;
    int nextId;
} Library;



static void trimNewline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n')
        str[len - 1] = '\0';
}

static void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

static int ensureCapacity(Library *lib) {
    if (lib->size >= lib->capacity) {
        size_t newCap = (lib->capacity == 0) ? 2 : lib->capacity * 2;
        Book *tmp = realloc(lib->books, newCap * sizeof(Book));
        if (!tmp) {
            printf("Memory allocation failed.\n");
            return 0;
        }
        lib->books = tmp;
        lib->capacity = newCap;
    }
    return 1;
}

static int findBookIndexById(const Library *lib, int id) {
    for (size_t i = 0; i < lib->size; i++) {
        if (lib->books[i].id == id)
            return (int) i;
    }
    return -1;
}


//INITIALIZATION

void initLibrary(Library *lib) {
    lib->books = NULL;
    lib->size = 0;
    lib->capacity = 0;
    lib->nextId = 1;
}

void freeLibrary(Library *lib) {
    free(lib->books);
    lib->books = NULL;
    lib->size = 0;
    lib->capacity = 0;
    lib->nextId = 1;
}


//FILE HANDLING

int loadFromFile(Library *lib, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp)
        return 0;  

    char line[512];
    int count = 0, maxId = 0;

    while (fgets(line, sizeof(line), fp)) {
        Book b;

        if (sscanf(line, "%d|%99[^|]|%99[^|]|%d|%d",
                   &b.id, b.title, b.author, &b.quantity, &b.isIssued) == 5) {
            
            if (!ensureCapacity(lib)) {
                fclose(fp);
                return -1;
            }

            lib->books[lib->size++] = b;

            if (b.id > maxId) maxId = b.id;
            count++;
        }
    }

    fclose(fp);
    lib->nextId = maxId + 1;
    return count;
}

int saveToFile(const Library *lib, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Could not open %s for writing.\n", filename);
        return -1;
    }

    for (size_t i = 0; i < lib->size; i++) {
        Book *b = &lib->books[i];
        fprintf(fp, "%d|%s|%s|%d|%d\n",
                b->id, b->title, b->author, b->quantity, b->isIssued);
    }

    fclose(fp);
    return (int) lib->size;
}


//CORE OPERATIONS

void addBook(Library *lib) {
    if (!ensureCapacity(lib))
        return;

    Book b;
    b.id = lib->nextId++;

    clearInputBuffer();
    printf("Enter title: ");
    fgets(b.title, TITLE_LEN, stdin);
    trimNewline(b.title);

    printf("Enter author: ");
    fgets(b.author, AUTHOR_LEN, stdin);
    trimNewline(b.author);

    printf("Enter quantity: ");
    scanf("%d", &b.quantity);

    b.isIssued = 0;

    lib->books[lib->size++] = b;
    printf("Book added with ID %d.\n", b.id);
}

void viewBooks(const Library *lib) {
    if (lib->size == 0) {
        printf("No books available.\n");
        return;
    }

    for (size_t i = 0; i < lib->size; i++) {
        Book *b = &lib->books[i];
        printf("\nID: %d\nTitle: %s\nAuthor: %s\nQuantity: %d\nIssued: %s\n",
               b->id, b->title, b->author,
               b->quantity, b->isIssued ? "Yes" : "No");
    }
}

void searchBook(const Library *lib) {
    int choice;
    printf("\nSearch by:\n1. ID\n2. Title\n3. Author\nChoice: ");
    scanf("%d", &choice);

    if (choice == 1) {
        int id;
        printf("Enter ID: ");
        scanf("%d", &id);

        int idx = findBookIndexById(lib, id);
        if (idx == -1)
            printf("Book not found.\n");
        else {
            Book *b = &lib->books[idx];
            printf("\nFOUND:\nID=%d\nTitle=%s\nAuthor=%s\nQuantity=%d\nIssued=%s\n",
                   b->id, b->title, b->author, b->quantity,
                   b->isIssued ? "Yes":"No");
        }
    } 
    else if (choice == 2 || choice == 3) {
        char key[100];
        clearInputBuffer();
        printf("Enter keyword: ");
        fgets(key, sizeof(key), stdin);
        trimNewline(key);

        int found = 0;
        for (size_t i = 0; i < lib->size; i++) {
            const char *field = (choice == 2) ? lib->books[i].title : lib->books[i].author;

            if (strstr(field, key)) {
                Book *b = &lib->books[i];
                printf("ID %d | %s by %s\n", b->id, b->title, b->author);
                found = 1;
            }
        }
        if (!found)
            printf("No matching results.\n");
    }
}

void issueBook(Library *lib) {
    int id;
    printf("Enter ID to issue: ");
    scanf("%d", &id);

    int idx = findBookIndexById(lib, id);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    Book *b = &lib->books[idx];

    if (b->quantity <= 0) {
        printf("No copies left.\n");
    } else {
        b->quantity--;
        b->isIssued = 1;
        printf("Book issued.\n");
    }
}

void returnBook(Library *lib) {
    int id;
    printf("Enter ID to return: ");
    scanf("%d", &id);

    int idx = findBookIndexById(lib, id);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    Book *b = &lib->books[idx];
    b->quantity++;
    if (b->quantity > 0)
        b->isIssued = 0;

    printf("Book returned.\n");
}


//MENU

void mainMenu(Library *lib) {
    int choice;

    do {
        printf("\n====== Library Management System ======\n");
        printf("1. Add Book\n");
        printf("2. View Books\n");
        printf("3. Search Book\n");
        printf("4. Issue Book\n");
        printf("5. Return Book\n");
        printf("6. Save & Exit\n");
        printf("Enter choice: ");

        scanf("%d", &choice);

        switch (choice) {
            case 1: addBook(lib); break;
            case 2: viewBooks(lib); break;
            case 3: searchBook(lib); break;
            case 4: issueBook(lib); break;
            case 5: returnBook(lib); break;
            case 6: printf("Exiting...\n"); break;
            default: printf("Invalid choice.\n");
        }

    } while (choice != 6);
}


//MAIN FUNCTION

int main() {
    Library lib;

    initLibrary(&lib);

    int loaded = loadFromFile(&lib, DATA_FILENAME);
    printf("%d books loaded.\n", loaded);

    mainMenu(&lib);

    saveToFile(&lib, DATA_FILENAME);

    freeLibrary(&lib);

    return 0;
}
