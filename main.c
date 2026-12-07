#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "library.h"

#define DATA_FILE "library_data.txt"

// Variables globales
BList library = NULL;
SList subscribers = NULL;

// Prototypes
void display_menu(void);
void add_book(void);
void display_books(void);
void add_subscriber(void);
void display_subscribers(void);
void borrow_book(void);
void return_book(void);
void clear_buffer(void);
void search_book_by_isbn(void);
void search_subscriber_by_id(void);
void display_subscriber_history(void);
void display_overdue_books(void);
void search_books_by_title_or_author(void);
void edit_book(void);
void delete_book(void);
void edit_subscriber(void);
void delete_subscriber(void);

static int count_book_copies(BList list, int isbn);
static BList find_book_copy(BList list, int isbn, int copy_number);
static SList find_subscriber(SList list, int id);
static int contains_text_case_insensitive(const char* text, const char* query);

static int count_book_copies(BList list, int isbn) {
    int count = 0;
    for (; list; list = list->next) {
        if (list->book.ISBN == isbn) count++;
    }
    return count;
}

static BList find_book_copy(BList list, int isbn, int copy_number) {
    if (copy_number < 1) return NULL;

    int current_copy = 0;
    for (; list; list = list->next) {
        if (list->book.ISBN == isbn && ++current_copy == copy_number) {
            return list;
        }
    }
    return NULL;
}

static SList find_subscriber(SList list, int id) {
    for (; list; list = list->next) {
        if (list->subscriber.id == id) return list;
    }
    return NULL;
}

static int contains_text_case_insensitive(const char* text, const char* query) {
    if (!text || !query) return 0;

    for (; *text; text++) {
        const char* candidate = text;
        const char* search = query;
        while (*candidate && *search &&
               tolower((unsigned char)*candidate) == tolower((unsigned char)*search)) {
            candidate++;
            search++;
        }
        if (!*search) return 1;
    }
    return *query == '\0';
}

int main(void) {
    printf("=============================\n");
    printf("   LIBRARY MANAGEMENT SYSTEM\n");
    printf("=============================\n");

    // Chargement des données sauvegardées
    library = new_list_b();
    subscribers = new_subList();
    if (load_library_data(DATA_FILE, &library, &subscribers)) {
        printf("Saved library data loaded successfully.\n");
    } else {
        printf("No saved data found (or data file is invalid); starting empty.\n");
    }

    display_menu();

    if (save_library_data(DATA_FILE, library, subscribers)) {
        printf("Library data saved to %s.\n", DATA_FILE);
    } else {
        fprintf(stderr, "Could not save library data to %s.\n", DATA_FILE);
    }

    clear_list_b(library);
    clear_list(subscribers);

    return 0;
}

void display_menu(void) {
    int choice;

    do {
        printf("\n========= MAIN MENU =========\n");
        printf("1. Add a book\n");
        printf("2. Display all books\n");
        printf("3. Add a subscriber\n");
        printf("4. Display all subscribers\n");
        printf("5. Borrow a book\n");
        printf("6. Return a book\n");
        printf("7. Search for a book by ISBN\n");
        printf("8. Search for a subscriber by ID\n");
        printf("9. Display subscriber history\n");
        printf("10. Display overdue books\n");
        printf("11. Search books by title or author\n");
        printf("12. Edit a book copy\n");
        printf("13. Delete a book copy\n");
        printf("14. Edit a subscriber\n");
        printf("15. Delete a subscriber\n");
        printf("0. Exit\n");
        printf("=============================\n");
        printf("Your choice: ");

        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) break;
            printf("Invalid input!\n");
            clear_buffer();
            continue;
        }
        clear_buffer();

        switch(choice) {
            case 1: add_book(); break;
            case 2: display_books(); break;
            case 3: add_subscriber(); break;
            case 4: display_subscribers(); break;
            case 5: borrow_book(); break;
            case 6: return_book(); break;
            case 7: search_book_by_isbn(); break;
            case 8: search_subscriber_by_id(); break;
            case 9: display_subscriber_history(); break;
            case 10: display_overdue_books(); break;
            case 11: search_books_by_title_or_author(); break;
            case 12: edit_book(); break;
            case 13: delete_book(); break;
            case 14: edit_subscriber(); break;
            case 15: delete_subscriber(); break;
            case 0: printf("Goodbye!\n"); break;
            default: printf("Invalid choice!\n");
        }
    } while(choice != 0);
}

void add_book(void) {
    printf("\n--- ADD A NEW BOOK ---\n");

    Book new_book;

    // Initialization
    init_book(&new_book); // Call trhough the function pointer to initialize the book

    library = add_last_b(library, &new_book);
    printf("Book added successfully!\n");
}

void display_books(void) {
    printf("\n--- ALL BOOKS ---\n");
    if (is_empty_list_b(library)) {
        printf("No books in the library.\n");
    } else {
        print_list_b(library);
    }
}

void add_subscriber(void) {
    printf("\n--- ADD A NEW SUBSCRIBER ---\n");

    // Création d'un abonné
    Subscriber new_subscriber;

    // Initialisation
    init_subscriber(&new_subscriber);

    // Ajout à la liste
    if (searchSubs(subscribers, new_subscriber.id)) {
        printf("Subscriber ID already exists; subscriber was not added.\n");
        return;
    }
    subscribers = add_last(subscribers, &new_subscriber);
    printf("Subscriber added successfully!\n");
}

void display_subscribers(void) {
    printf("\n--- ALL SUBSCRIBERS ---\n");
    if (is_empty_list(subscribers)) {
        printf("No subscribers registered.\n");
    } else {
        print_list(subscribers);
    }
}

void borrow_book(void) {
    printf("\n--- BORROW A BOOK ---\n");

    if (is_empty_list_b(library)) {
        printf("No books available.\n");
        return;
    }

    if (is_empty_list(subscribers)) {
        printf("No subscribers available.\n");
        return;
    }

    // Afficher les livres disponibles
    printf("Available books:\n");
    BList temp_book = library;
    int book_count = 0;
    while (temp_book != NULL) {
        if (temp_book->book.availability == True) {
            printf("%d. ", ++book_count);
            temp_book->book.info(&temp_book->book);
        }
        temp_book = temp_book->next;
    }

    if (book_count == 0) {
        printf("No books available for borrowing.\n");
        return;
    }

    // Afficher les abonnés
    printf("\nAvailable subscribers:\n");
    SList temp_sub = subscribers;
    int sub_count = 0;
    while (temp_sub != NULL) {
        printf("%d. %s %s (ID: %d)\n", ++sub_count,
               temp_sub->subscriber.name,
               temp_sub->subscriber.surname,
               temp_sub->subscriber.id);
        temp_sub = temp_sub->next;
    }

    int book_choice, sub_choice;
    printf("\nSelect book number: ");
    if (scanf("%d", &book_choice) != 1) {
        printf("Invalid input!\n");
        clear_buffer();
        return;
    }

    printf("Select subscriber number: ");
    if (scanf("%d", &sub_choice) != 1) {
        printf("Invalid input!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    // Vérifier si le choix du livre est valide
    if (book_choice < 1 || book_choice > book_count) {
        printf("Invalid book selection!\n");
        return;
    }

    // Vérifier si le choix de l'abonné est valide
    if (sub_choice < 1 || sub_choice > sub_count) {
        printf("Invalid subscriber selection!\n");
        return;
    }

    // Trouver le livre sélectionné
    BList selected_book = library;
    int current_book = 0;
    while (selected_book != NULL) {
        if (selected_book->book.availability == True) {
            current_book++;
            if (current_book == book_choice) break;
        }
        selected_book = selected_book->next;
    }

    // Trouver l'abonné sélectionné
    SList selected_sub = subscribers;
    int current_sub = 0;
    while (selected_sub != NULL) {
        current_sub++;
        if (current_sub == sub_choice) break;
        selected_sub = selected_sub->next;
    }

    if (selected_book != NULL && selected_sub != NULL) {
        selected_sub->subscriber.borrow_book(&selected_sub->subscriber, &selected_book->book);
    } else {
        printf("Selection error!\n");
    }
}

void return_book(void) {
    printf("\n--- RETURN A BOOK ---\n");

    if (is_empty_list_b(library)) {
        printf("No books in library.\n");
        return;
    }

    if (is_empty_list(subscribers)) {
        printf("No subscribers available.\n");
        return;
    }

    // Afficher les livres empruntés
    printf("Borrowed books:\n");
    BList temp_book = library;
    int book_count = 0;

    while (temp_book != NULL) {
        if (temp_book->book.availability == False) {
            printf("%d. ", ++book_count);
            temp_book->book.info(&temp_book->book);
        }
        temp_book = temp_book->next;
    }

    if (book_count == 0) {
        printf("No books currently borrowed.\n");
        return;
    }

    // Afficher les abonnés
    printf("\nAvailable subscribers:\n");
    SList temp_sub = subscribers;
    int sub_count = 0;
    while (temp_sub != NULL) {
        printf("%d. %s %s (ID: %d)\n", ++sub_count,
               temp_sub->subscriber.name,
               temp_sub->subscriber.surname,
               temp_sub->subscriber.id);
        temp_sub = temp_sub->next;
    }

    int book_choice, sub_choice;
    printf("\nSelect book number to return: ");
    if (scanf("%d", &book_choice) != 1) {
        printf("Invalid input!\n");
        clear_buffer();
        return;
    }

    printf("Select subscriber number: ");
    if (scanf("%d", &sub_choice) != 1) {
        printf("Invalid input!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    // Vérifier si le choix du livre est valide
    if (book_choice < 1 || book_choice > book_count) {
        printf("Invalid book selection!\n");
        return;
    }

    // Vérifier si le choix de l'abonné est valide
    if (sub_choice < 1 || sub_choice > sub_count) {
        printf("Invalid subscriber selection!\n");
        return;
    }

    // Trouver le livre sélectionné
    BList selected_book = library;
    int current_book = 0;
    while (selected_book != NULL) {
        if (selected_book->book.availability == False) {
            current_book++;
            if (current_book == book_choice) break;
        }
        selected_book = selected_book->next;
    }

    // Trouver l'abonné sélectionné
    SList selected_sub = subscribers;
    int current_sub = 0;
    while (selected_sub != NULL) {
        current_sub++;
        if (current_sub == sub_choice) break;
        selected_sub = selected_sub->next;
    }

    if (selected_book != NULL && selected_sub != NULL) {
        selected_sub->subscriber.giveback_book(&selected_sub->subscriber, &selected_book->book);
    } else {
        printf("Selection error!\n");
    }
}

void search_book_by_isbn(void) {
    printf("\n--- SEARCH BOOK BY ISBN ---\n");

    if (is_empty_list_b(library)) {
        printf("No books in the library.\n");
        return;
    }

    int isbn;
    printf("Enter ISBN: ");
    if (scanf("%d", &isbn) != 1) {
        printf("Invalid ISBN!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    if (searchBook_b(library, isbn)) {
        printf("Book with ISBN %d is in the library.\n", isbn);
    } else {
        printf("Book with ISBN %d is not found.\n", isbn);
    }
}

void search_books_by_title_or_author(void) {
    printf("\n--- SEARCH BOOKS BY TITLE OR AUTHOR ---\n");
    if (is_empty_list_b(library)) {
        printf("No books in the library.\n");
        return;
    }

    int field;
    char query[MAX_TITLE];
    printf("Search by 1. title or 2. author: ");
    if (scanf("%d", &field) != 1 || (field != 1 && field != 2)) {
        printf("Invalid search field!\n");
        clear_buffer();
        return;
    }
    printf("Enter search text: ");
    if (scanf("%63s", query) != 1) {
        printf("Invalid search text!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    int matches = 0;
    for (BList current = library; current; current = current->next) {
        const char* value = field == 1 ? current->book.title : current->book.author;
        if (contains_text_case_insensitive(value, query)) {
            printf("%d. ", ++matches);
            current->book.info(&current->book);
        }
    }
    if (matches == 0) printf("No matching books found.\n");
}

void edit_book(void) {
    printf("\n--- EDIT A BOOK COPY ---\n");
    int isbn;
    printf("Enter ISBN: ");
    if (scanf("%d", &isbn) != 1) {
        printf("Invalid ISBN!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    int copies = count_book_copies(library, isbn);
    if (copies == 0) {
        printf("Book with ISBN %d is not found.\n", isbn);
        return;
    }

    for (int i = 1; i <= copies; i++) {
        BList copy = find_book_copy(library, isbn, i);
        printf("%d. ", i);
        copy->book.info(&copy->book);
    }

    int choice;
    printf("Select copy number to edit: ");
    if (scanf("%d", &choice) != 1) {
        printf("Invalid copy selection!\n");
        clear_buffer();
        return;
    }
    clear_buffer();
    BList selected = find_book_copy(library, isbn, choice);
    if (!selected) {
        printf("Invalid copy selection!\n");
        return;
    }

    char title[MAX_TITLE];
    char author[MAX_AUTHOR];
    int new_isbn;
    int year;
    printf("New title: ");
    if (scanf("%63s", title) != 1) {
        printf("Invalid title!\n");
        clear_buffer();
        return;
    }
    printf("New author: ");
    if (scanf("%31s", author) != 1) {
        printf("Invalid author!\n");
        clear_buffer();
        return;
    }
    printf("New ISBN: ");
    if (scanf("%d", &new_isbn) != 1) {
        printf("Invalid ISBN!\n");
        clear_buffer();
        return;
    }
    printf("New publication year: ");
    if (scanf("%d", &year) != 1) {
        printf("Invalid year!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    strcpy(selected->book.title, title);
    strcpy(selected->book.author, author);
    selected->book.ISBN = new_isbn;
    selected->book.pubYear = year;
    printf("Book copy updated successfully.\n");
}

void delete_book(void) {
    printf("\n--- DELETE A BOOK COPY ---\n");
    int isbn;
    printf("Enter ISBN: ");
    if (scanf("%d", &isbn) != 1) {
        printf("Invalid ISBN!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    int copies = count_book_copies(library, isbn);
    if (copies == 0) {
        printf("Book with ISBN %d is not found.\n", isbn);
        return;
    }
    for (int i = 1; i <= copies; i++) {
        BList copy = find_book_copy(library, isbn, i);
        printf("%d. ", i);
        copy->book.info(&copy->book);
    }

    int choice;
    printf("Select copy number to delete: ");
    if (scanf("%d", &choice) != 1) {
        printf("Invalid copy selection!\n");
        clear_buffer();
        return;
    }
    clear_buffer();
    BList selected = find_book_copy(library, isbn, choice);
    if (!selected) {
        printf("Invalid copy selection!\n");
        return;
    }
    if (!selected->book.availability) {
        printf("A borrowed copy cannot be deleted. Return it first.\n");
        return;
    }

    BList* link = &library;
    while (*link != selected) link = &(*link)->next;
    *link = selected->next;
    free(selected);
    printf("Book copy deleted successfully.\n");
}

void edit_subscriber(void) {
    printf("\n--- EDIT A SUBSCRIBER ---\n");
    int id;
    printf("Enter subscriber ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    SList selected = find_subscriber(subscribers, id);
    if (!selected) {
        printf("Subscriber with ID %d is not found.\n", id);
        return;
    }

    char name[MAX_NAME];
    char surname[MAX_SURNAME];
    printf("New first name: ");
    if (scanf("%31s", name) != 1) {
        printf("Invalid name!\n");
        clear_buffer();
        return;
    }
    printf("New last name: ");
    if (scanf("%31s", surname) != 1) {
        printf("Invalid surname!\n");
        clear_buffer();
        return;
    }
    clear_buffer();
    strcpy(selected->subscriber.name, name);
    strcpy(selected->subscriber.surname, surname);
    printf("Subscriber updated successfully.\n");
}

void delete_subscriber(void) {
    printf("\n--- DELETE A SUBSCRIBER ---\n");
    int id;
    printf("Enter subscriber ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    SList selected = find_subscriber(subscribers, id);
    if (!selected) {
        printf("Subscriber with ID %d is not found.\n", id);
        return;
    }
    for (BList current = library; current; current = current->next) {
        if (!current->book.availability && current->book.borrower_id == id) {
            printf("Subscriber has books on loan; return them before deletion.\n");
            return;
        }
    }

    SList* link = &subscribers;
    while (*link != selected) link = &(*link)->next;
    *link = selected->next;
    selected->subscriber.history = clear_stack(selected->subscriber.history);
    free(selected);
    printf("Subscriber deleted successfully.\n");
}

void search_subscriber_by_id(void) {
    printf("\n--- SEARCH SUBSCRIBER BY ID ---\n");

    if (is_empty_list(subscribers)) {
        printf("No subscribers registered.\n");
        return;
    }

    int id;
    printf("Enter subscriber ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    if (searchSubs(subscribers, id)) {
        printf("Subscriber with ID %d is registered.\n", id);
    } else {
        printf("Subscriber with ID %d is not found.\n", id);
    }
}

void display_subscriber_history(void) {
    printf("\n--- DISPLAY SUBSCRIBER HISTORY ---\n");

    if (is_empty_list(subscribers)) {
        printf("No subscribers registered.\n");
        return;
    }

    // Afficher les abonnés
    printf("Subscribers:\n");
    SList temp_sub = subscribers;
    int sub_count = 0;
    while (temp_sub != NULL) {
        printf("%d. %s %s (ID: %d)\n", ++sub_count,
               temp_sub->subscriber.name,
               temp_sub->subscriber.surname,
               temp_sub->subscriber.id);
        temp_sub = temp_sub->next;
    }

    int sub_choice;
    printf("\nSelect subscriber number: ");
    if (scanf("%d", &sub_choice) != 1) {
        printf("Invalid input!\n");
        clear_buffer();
        return;
    }
    clear_buffer();

    // Vérifier si le choix est valide
    if (sub_choice < 1 || sub_choice > sub_count) {
        printf("Invalid subscriber selection!\n");
        return;
    }

    // Trouver l'abonné sélectionné
    SList selected_sub = subscribers;
    int current_sub = 0;
    while (selected_sub != NULL) {
        current_sub++;
        if (current_sub == sub_choice) break;
        selected_sub = selected_sub->next;
    }

    if (selected_sub != NULL) {
        printf("\nHistory of %s %s:\n",
               selected_sub->subscriber.name,
               selected_sub->subscriber.surname);
        print_stack((Stack)selected_sub->subscriber.history);
    } else {
        printf("Subscriber not found!\n");
    }
}

void display_overdue_books(void) {
    printf("\n--- OVERDUE BOOKS ---\n");
    print_overdue_books(library);
}

void clear_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}
