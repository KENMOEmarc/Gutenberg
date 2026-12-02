#include "library.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STORED_RECORDS 100000

static void configure_book(Book* book)
{
    book->init_book = init_book;
    book->set_availability = set_avail;
    book->info = book_info;
    book->is_available = is_available;
}

static void configure_subscriber(Subscriber* subscriber)
{
    subscriber->introduce_yourself = introduce;
    subscriber->borrow_book = borrow;
    subscriber->giveback_book = give_back;
}

static void format_date(time_t timestamp, char* buffer, size_t buffer_size)
{
    struct tm* date = localtime(&timestamp);
    if (!date || strftime(buffer, buffer_size, "%Y-%m-%d", date) == 0)
    {
        snprintf(buffer, buffer_size, "unknown");
    }
}

// ===========================================
// FONCTIONS POUR LES LIVRES
// ===========================================

void init_book(Book* book)
{
    configure_book(book);

    printf("Title (max %d chars): ", MAX_TITLE - 1);
    scanf("%63s", book->title);

    printf("Author (max %d chars): ", MAX_AUTHOR - 1);
    scanf("%31s", book->author);

    printf("ISBN: ");
    scanf("%d", &book->ISBN);

    printf("Publication year: ");
    scanf("%d", &book->pubYear);

    book->availability = True;
    book->borrower_id = -1;
    book->borrowed_at = 0;
    book->due_at = 0;
}

void book_info(const Book* book)
{
    printf("|| Title: %s | Author: %s | ISBN: %d | Year: %d | Status: %s",
           book->title, book->author, book->ISBN, book->pubYear,
           book->availability ? "Available" : "Unavailable");
    if (!book->availability)
    {
        char due_date[16];
        format_date(book->due_at, due_date, sizeof(due_date));
        printf(" | Borrower ID: %d | Due: %s", book->borrower_id, due_date);
    }
    printf(" ||\n");
}

void set_avail(Boolean boolean, Book* book)
{
    book->availability = boolean;
}

Boolean is_available(const Book* book)
{
    return book->availability;
}

// ===========================================
// FONCTIONS POUR LES ABONNÉS
// ===========================================

void init_subscriber(Subscriber* subscriber)
{
    configure_subscriber(subscriber);

    printf("First name (max %d chars): ", MAX_NAME - 1);
    scanf("%31s", subscriber->name);

    printf("Last name (max %d chars): ", MAX_SURNAME - 1);
    scanf("%31s", subscriber->surname);

    printf("ID: ");
    scanf("%d", &subscriber->id);

    subscriber->history = new_stack();
}

void introduce(const Subscriber* subscriber)
{
    printf("Name: %s %s | ID: %d\n",
           subscriber->name,
           subscriber->surname,
           subscriber->id);

    printf("History:\n");
    print_stack(subscriber->history);
}

Boolean borrow(Subscriber* subscriber, Book* book)
{
    if (!book->availability)
    {
        printf("Book not available!\n");
        return False;
    }

    time_t now = time(NULL);
    if (now == (time_t)-1)
    {
        printf("Could not determine the current date.\n");
        return False;
    }

    book->availability = False;
    book->borrower_id = subscriber->id;
    book->borrowed_at = now;
    book->due_at = now + (time_t)LOAN_PERIOD_DAYS * 24 * 60 * 60;
    subscriber->history = push_stack(subscriber->history, book, Borrow);
    printf("Book borrowed successfully. Due date: ");
    {
        char due_date[16];
        format_date(book->due_at, due_date, sizeof(due_date));
        printf("%s\n", due_date);
    }
    return True;
}

Boolean give_back(Subscriber* subscriber, Book* book)
{
    if (book->availability)
    {
        printf("Book already in library!\n");
        return False;
    }

    if (book->borrower_id != subscriber->id)
    {
        printf("This book is borrowed by subscriber ID %d. Only that subscriber can return it.\n",
               book->borrower_id);
        return False;
    }

    book->availability = True;
    book->borrower_id = -1;
    book->borrowed_at = 0;
    book->due_at = 0;
    subscriber->history = push_stack(subscriber->history, book, Revert);
    printf("Book returned successfully.\n");
    return True;
}

// ===========================================
// FONCTIONS POUR LA PILE
// ===========================================

Stack new_stack(void)
{
    return NULL;
}

Boolean is_empty_stack(Stack stack)
{
    return stack == NULL ? True : False;
}

Stack push_stack(Stack stack, const Book* book, Transaction transaction)
{
    StackElement* element = malloc(sizeof(StackElement));
    if (!element)
    {
        fprintf(stderr, "Stack allocation failed.\n");
        exit(EXIT_FAILURE);
    }

    element->book = *book;
    element->transaction = transaction;
    element->next = stack;
    return element;
}

Stack pop_stack(Stack stack)
{
    if (is_empty_stack(stack)) return NULL;

    Stack next = stack->next;
    free(stack);
    return next;
}

Stack clear_stack(Stack stack)
{
    while (stack)
    {
        stack = pop_stack(stack);
    }
    return NULL;
}

void print_stack(Stack stack)
{
    if (is_empty_stack(stack))
    {
        printf("No history.\n");
        return;
    }

    while (stack)
    {
        stack->book.info(&stack->book);
        printf("Transaction: %s\n",
               stack->transaction == Borrow ? "Borrow" : "Return");
        stack = stack->next;
    }
}

Boolean contains(Stack stack, int ISBN)
{
    while (stack)
    {
        if (stack->book.ISBN == ISBN) return True;
        stack = stack->next;
    }
    return False;
}

// ===========================================
// FONCTIONS POUR LA LISTE DE LIVRES
// ===========================================

BList new_list_b(void) { return NULL; }

Boolean is_empty_list_b(BList list) { return list == NULL ? True : False; }

int list_size_b(BList list)
{
    int size = 0;
    while (list)
    {
        size++;
        list = list->next;
    }
    return size;
}

void print_list_b(BList list)
{
    if (is_empty_list_b(list))
    {
        printf("No books in list.\n");
        return;
    }

    printf("=== Book list (%d) ===\n", list_size_b(list));
    int copy_number = 0;
    while (list)
    {
        printf("Copy %d: ", ++copy_number);
        list->book.info(&list->book);
        list = list->next;
    }
}

Boolean searchBook_b(BList list, int ISBN)
{
    while (list)
    {
        if (list->book.ISBN == ISBN) return True;
        list = list->next;
    }
    return False;
}

BList add_last_b(BList list, const Book* book)
{
    BookList* node = malloc(sizeof(BookList));
    if (!node) exit(EXIT_FAILURE);

    node->book = *book;
    node->next = NULL;

    if (!list) return node;

    BList cur = list;
    while (cur->next) cur = cur->next;
    cur->next = node;
    return list;
}

BList add_first_b(BList list, const Book* book)
{
    BookList* node = malloc(sizeof(BookList));
    if (!node) exit(EXIT_FAILURE);

    node->book = *book;
    node->next = list;
    return node;
}

BList remove_last_b(BList list)
{
    if (!list) return NULL;

    if (!list->next)
    {
        free(list);
        return NULL;
    }

    BList prev = list;
    BList cur = list->next;
    while (cur->next)
    {
        prev = cur;
        cur = cur->next;
    }
    prev->next = NULL;
    free(cur);
    return list;
}

BList remove_first_b(BList list)
{
    if (!list) return NULL;
    BList next = list->next;
    free(list);
    return next;
}

void clear_list_b(BList list)
{
    while (list) list = remove_first_b(list);
}

void print_overdue_books(BList list)
{
    time_t now = time(NULL);
    int overdue_count = 0;

    if (now == (time_t)-1)
    {
        printf("Could not determine the current date.\n");
        return;
    }

    while (list)
    {
        if (!list->book.availability && list->book.due_at > 0 &&
            difftime(now, list->book.due_at) > 0)
        {
            printf("%d. ", ++overdue_count);
            list->book.info(&list->book);
        }
        list = list->next;
    }

    if (overdue_count == 0) printf("No overdue books.\n");
}

// ===========================================
// FONCTIONS POUR LA LISTE D'ABONNÉS
// ===========================================

SList new_subList(void) { return NULL; }

Boolean is_empty_list(SList list) { return list == NULL ? True : False; }

int list_size(SList list)
{
    int size = 0;
    while (list)
    {
        size++;
        list = list->next;
    }
    return size;
}

void print_list(SList list)
{
    if (is_empty_list(list))
    {
        printf("No subscribers.\n");
        return;
    }

    printf("=== Subscriber list (%d) ===\n", list_size(list));
    while (list)
    {
        list->subscriber.introduce_yourself(&list->subscriber);
        list = list->next;
    }
}

Boolean searchSubs(SList list, int id)
{
    while (list)
    {
        if (list->subscriber.id == id) return True;
        list = list->next;
    }
    return False;
}

SList add_last(SList list, const Subscriber* subscriber)
{
    if (searchSubs(list, subscriber->id)) return list;

    SubsList* node = malloc(sizeof(SubsList));
    if (!node) exit(EXIT_FAILURE);

    node->subscriber = *subscriber;
    node->next = NULL;

    if (!list) return node;

    SList cur = list;
    while (cur->next) cur = cur->next;
    cur->next = node;
    return list;
}

SList add_first(SList list, const Subscriber* subscriber)
{
    if (searchSubs(list, subscriber->id)) return list;

    SubsList* node = malloc(sizeof(SubsList));
    if (!node) exit(EXIT_FAILURE);

    node->subscriber = *subscriber;
    node->next = list;
    return node;
}

SList remove_last(SList list)
{
    if (!list) return NULL;

    if (!list->next)
    {
        free(list);
        return NULL;
    }

    SList prev = list;
    SList cur = list->next;
    while (cur->next)
    {
        prev = cur;
        cur = cur->next;
    }
    prev->next = NULL;
    free(cur);
    return list;
}

SList remove_first(SList list)
{
    if (!list) return NULL;
    SList next = list->next;
    free(list);
    return next;
}

void clear_list(SList list)
{
    while (list)
    {
        list->subscriber.history = clear_stack(list->subscriber.history);
        list = remove_first(list);
    }
}

static int stack_size(Stack stack)
{
    int size = 0;
    while (stack)
    {
        size++;
        stack = stack->next;
    }
    return size;
}

static Boolean read_book_record(FILE* file, const char* format, Book* book)
{
    int availability;
    long long borrowed_at;
    long long due_at;

    memset(book, 0, sizeof(*book));
    if (fscanf(file, format, book->title, book->author, &book->ISBN,
               &book->pubYear, &availability, &book->borrower_id,
               &borrowed_at, &due_at) != 8)
    {
        return False;
    }

    if (availability != False && availability != True) return False;
    book->availability = (Boolean)availability;
    book->borrowed_at = (time_t)borrowed_at;
    book->due_at = (time_t)due_at;
    configure_book(book);
    return True;
}

Boolean save_library_data(const char* filename, BList library, SList subscribers)
{
    if (!filename) return False;

    int book_count = list_size_b(library);
    int subscriber_count = list_size(subscribers);
    if (book_count > MAX_STORED_RECORDS ||
        subscriber_count > MAX_STORED_RECORDS)
        return False;

    size_t temporary_name_size = strlen(filename) + 5;
    char* temporary_name = malloc(temporary_name_size);
    if (!temporary_name) return False;
    snprintf(temporary_name, temporary_name_size, "%s.tmp", filename);

    FILE* file = fopen(temporary_name, "w");
    if (!file)
    {
        free(temporary_name);
        return False;
    }

    Boolean success = False;
    if (fprintf(file, "LIBRARY_DATA_V1\nBOOKS %d\n", book_count) < 0)
        goto save_finished;

    for (BList current = library; current; current = current->next)
    {
        Book* book = &current->book;
        if (fprintf(file, "B %s %s %d %d %d %d %lld %lld\n",
                    book->title, book->author, book->ISBN, book->pubYear,
                    book->availability, book->borrower_id,
                    (long long)book->borrowed_at, (long long)book->due_at) < 0)
            goto save_finished;
    }

    if (fprintf(file, "SUBSCRIBERS %d\n", subscriber_count) < 0)
        goto save_finished;

    for (SList current = subscribers; current; current = current->next)
    {
        Subscriber* subscriber = &current->subscriber;
        int history_count = stack_size(subscriber->history);
        if (history_count > MAX_STORED_RECORDS ||
            fprintf(file, "S %s %s %d %d\n", subscriber->name,
                    subscriber->surname, subscriber->id, history_count) < 0)
            goto save_finished;

        if (history_count > 0)
        {
            StackElement** history = malloc((size_t)history_count * sizeof(*history));
            if (!history) goto save_finished;

            Stack current_event = subscriber->history;
            for (int i = 0; i < history_count; i++)
            {
                history[i] = current_event;
                current_event = current_event->next;
            }

            for (int i = history_count - 1; i >= 0; i--)
            {
                Book* book = &history[i]->book;
                if (fprintf(file, "H %d %s %s %d %d %d %d %lld %lld\n",
                            history[i]->transaction, book->title, book->author,
                            book->ISBN, book->pubYear, book->availability,
                            book->borrower_id, (long long)book->borrowed_at,
                            (long long)book->due_at) < 0)
                {
                    free(history);
                    goto save_finished;
                }
            }
            free(history);
        }
    }

    if (fprintf(file, "END\n") < 0) goto save_finished;
    if (fclose(file) != 0)
    {
        file = NULL;
        goto save_finished;
    }
    file = NULL;

    if (rename(temporary_name, filename) != 0) goto save_finished;
    success = True;

save_finished:
    if (file) fclose(file);
    if (!success) remove(temporary_name);
    free(temporary_name);
    return success;
}

Boolean load_library_data(const char* filename, BList* library, SList* subscribers)
{
    if (!filename || !library || !subscribers) return False;

    FILE* file = fopen(filename, "r");
    if (!file) return False;

    BList loaded_books = new_list_b();
    SList loaded_subscribers = new_subList();
    int count;
    char marker[16];
    Boolean success = False;

    if (fscanf(file, "LIBRARY_DATA_V1\nBOOKS %d\n", &count) != 1 ||
        count < 0 || count > MAX_STORED_RECORDS)
        goto load_finished;

    for (int i = 0; i < count; i++)
    {
        Book book;
        if (!read_book_record(file,
                              " B %63s %31s %d %d %d %d %lld %lld",
                              &book))
            goto load_finished;
        loaded_books = add_last_b(loaded_books, &book);
    }

    if (fscanf(file, " SUBSCRIBERS %d\n", &count) != 1 ||
        count < 0 || count > MAX_STORED_RECORDS)
        goto load_finished;

    for (int i = 0; i < count; i++)
    {
        Subscriber subscriber;
        int history_count;
        memset(&subscriber, 0, sizeof(subscriber));
        if (fscanf(file, " S %31s %31s %d %d", subscriber.name,
                   subscriber.surname, &subscriber.id, &history_count) != 4 ||
            history_count < 0 || history_count > MAX_STORED_RECORDS ||
            searchSubs(loaded_subscribers, subscriber.id))
            goto load_finished;

        configure_subscriber(&subscriber);
        subscriber.history = new_stack();
        for (int j = 0; j < history_count; j++)
        {
            Book book;
            int transaction;
            if (fscanf(file, " H %d", &transaction) != 1 ||
                (transaction != Borrow && transaction != Revert) ||
                !read_book_record(file,
                                  " %63s %31s %d %d %d %d %lld %lld",
                                  &book))
            {
                clear_stack(subscriber.history);
                goto load_finished;
            }
            subscriber.history = push_stack(subscriber.history, &book,
                                             (Transaction)transaction);
        }
        loaded_subscribers = add_last(loaded_subscribers, &subscriber);
    }

    if (fscanf(file, " %15s", marker) != 1 || strcmp(marker, "END") != 0)
        goto load_finished;

    for (BList current = loaded_books; current; current = current->next)
    {
        if (!current->book.availability &&
            (current->book.borrower_id < 0 || current->book.borrowed_at <= 0 ||
             current->book.due_at <= 0 ||
             !searchSubs(loaded_subscribers, current->book.borrower_id)))
            goto load_finished;
    }

    success = True;

load_finished:
    fclose(file);
    if (success)
    {
        clear_list_b(*library);
        clear_list(*subscribers);
        *library = loaded_books;
        *subscribers = loaded_subscribers;
    }
    else
    {
        clear_list_b(loaded_books);
        clear_list(loaded_subscribers);
    }
    return success;
}
