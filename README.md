# BGRS — Defensive C99 Inventory Manager

Command-line inventory management system (*Bureau de Gestion des Ressources de Soin*) written in **defensive C99**, focused on **dynamic memory safety**, **bounded input/buffer handling**, and **tamper-evident persistence**.

## Overview

Built as a low-level secure C99 project, BGRS implements full CRUD operations over a dynamically allocated linked list while protecting against buffer overflows, integer parsing errors, `EOF` loops, `SIGINT` memory leaks, and unauthorized save-file tampering.

## Key Features

- **Dynamic Memory Safety (`malloc` / `free`)**:
  - Linked-list storage (`Produit`) with field-by-field heap allocation (`ajouter_loot_interne()`) and rollback cleanup on partial allocation failure.
  - Full teardown via `inventory_destroy()`, plus an emergency `SIGINT` signal handler (`gestion_arret_urgence()`) ensuring zero heap leaks on `Ctrl+C`.
- **Bounded I/O & Input Validation**:
  - Dedicated `lire_input_safe()` helper wrapping `fgets()` with overflow detection and `stdin` buffer flushing.
  - Clean `EOF` (`Ctrl+D`) termination handling in `main.c` to prevent infinite read loops.
  - Strict numeric parsing via `strtol` / `strtof` (`endptr` validation and range checks), calendar validation (`mktime`), and control-character sanitization (`sanitize_string()`).
- **Encrypted Persistence & Integrity (`storage.c`)**:
  - Tab-delimited persistence (`inventaire.save`) encrypted with an ASCII printable Vigenère cipher and bounds-checked decryption (`vigenere_decrypt(..., max_len)`).
  - Salted `DJB2` checksum verification (`calculer_checksum()` -> `inventaire.chk`) prior to reloading records into memory.
- **Hardened Compilation (`Makefile`)**:
  - Compiled with `-Wall -Wextra -Werror -pedantic -std=c99 -fPIE -fstack-protector-all -D_FORTIFY_SOURCE=2 -Wconversion -Wshadow -Wformat=2`.

## Structure

```text
Projet_BGRS/
├── main.c                      # CLI loop, EOF handling (Ctrl+D), and SIGINT handler
├── fonction.c / .h             # CRUD business logic (display, add, delete, update, search)
├── biblio.c / biblio_Maison.h  # String utilities, lire_input_safe(), validated inputs, linked list
├── storage.c                   # File persistence, bounded Vigenère cipher, DJB2 checksum
├── Makefile                    # Hardened C99 build configuration
├── Doxyfile                    # Doxygen configuration
├── LICENSE
└── .gitignore
```

## Build & Run

### Prerequisites
- `gcc` and `make` (Linux / WSL / MinGW)
- `doxygen` *(optional, to regenerate API docs)*

### Compile & Execute

```bash
make
./bgrs_app
```

Clean build artifacts or regenerate Doxygen documentation:

```bash
make clean
doxygen Doxyfile
```

**Author:** Tao Battarel

## License

This project is licensed under the [MIT](LICENSE) License.
