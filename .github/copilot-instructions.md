# Copilot Instructions

## Project overview

This is a C11 command-line library management system. It uses linked lists for books and subscribers, a linked stack for each subscriber's transaction history, function pointers attached to `Book` and `Subscriber` values, and a text file for persistence.

- `main.c` owns the interactive menu and application globals (`library` and `subscribers`). It loads state at startup and saves it on exit.
- `library.h` defines the public types and API for books, subscribers, lists, stacks, and persistence.
- `library.c` implements the data structures and service operations.
- The executable is named `Library_system`.
- Runtime state is stored in `library_data.txt` in the process working directory.

## Build and run

The project uses CMake and Ninja or another CMake-supported generator.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/Library_system
```

An existing CLion/Ninja build is available at `cmake-build-debug/`. From a shell with CMake and Ninja installed, it can be rebuilt with:

```sh
cmake --build cmake-build-debug
./cmake-build-debug/Library_system
```

There is currently no test framework, `CTest` registration, lint target, or separate test source. Run the executable interactively instead. A single-test command therefore does not exist in this repository.

## Architecture and data model

- `BList` is a singly linked list of `BookList` nodes.
- `SList` is a singly linked list of `SubsList` nodes.
- `Stack` is a singly linked stack of `StackElement` nodes, storing snapshots of books and `Borrow`/`Revert` transactions.
- `Book.availability`, `borrower_id`, `borrowed_at`, and `due_at` describe the active loan state.
- `LOAN_PERIOD_DAYS` in `library.h` is 14 days; overdue reporting compares `due_at` with the current time.
- State is loaded with `load_library_data()` and saved with `save_library_data()`. Saved data uses the `LIBRARY_DATA_V1` text format.
- Saving writes `library_data.txt.tmp` first, then renames it to `library_data.txt`. Keep validation and the atomic-save behavior when changing persistence.
- Loading validates record counts, subscriber IDs, transaction types, and loan references. Invalid input or corruption should return `False` and leave the existing in-memory lists intact.

## Key conventions

- Public types and declarations belong in `library.h`; implementations for those declarations belong in `library.c`.
- Objects are initialized through `init_book()` and `init_subscriber()`. Their function pointers are configured in `configure_book()` and `configure_subscriber()`; preserve this setup for newly created or loaded objects.
- List operations generally return the potentially updated list head. Assign the result back to `library` or `subscribers` for add/remove operations.
- Subscriber IDs are unique. `add_last()` and `add_first()` reject duplicates; subscriber deletion is blocked while that subscriber has any loaned book.
- Borrowed copies remain in the book list and are marked unavailable. Return operations require the selected subscriber ID to match `Book.borrower_id`.
- Text input is line-oriented in the menu but `%s` scans are used for names and titles. Preserve buffer clearing after numeric input and bounded scan widths for character fields.
- Keep menu choices, their `switch` cases, and displayed behavior synchronized. If a menu operation is added to `display_menu()`, add or update its prototype and implementation in `main.c` as appropriate.
- `MAX_STORED_RECORDS` and the header definitions in `library.h` bound persisted and in-memory text fields. Any format change must update both save and load code and keep V1 validation intact.
