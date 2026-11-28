# SafeSort

**A Smart File Organizer built using C++ and Qt 6**

SafeSort is a Windows desktop application designed to help users scan, search, identify duplicate files, and organize their files safely.

## Features

- Scan folders and subfolders
- Categorize files
- Detect duplicate files using SHA-256
- Search files by name
- Filter by file extension
- Filter by file size
- Filter by modified date
- Sort files by name, size, and date
- Preview files before organizing
- Copy or move selected files
- Prevent accidental file overwrites
- Track operations in History
- Undo supported file operations
- Refresh scanned files

## Technologies Used

- C++
- Qt 6 Widgets
- CMake
- SQLite
- Git and GitHub

## Requirements

- Windows
- Qt 6
- CMake
- MinGW 64-bit compiler

## Project Structure

```text
SafeSort/
├── screenshots/
│   ├── dashboard.png
│   ├── organize-files.png
│   ├── advanced-search.png
│   └── history.png
├── main.cpp
├── mainwindow.cpp
├── mainwindow.h
├── mainwindow.ui
├── dashboard.cpp
├── dashboard.h
├── database.cpp
├── database.h
├── scanner.cpp
├── scanner.h
├── CMakeLists.txt
└── README.md
