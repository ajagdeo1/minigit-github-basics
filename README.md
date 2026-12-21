# CSC350 MiniGit - Team 6

## Team Members

- Adrian Jagdeo
- Jianhua Liu
- Alvin Ramcharran
- Manuel Salas

## Project Overview

MiniGit is a simplified version control system developed in C++17.
The purpose of this project is to understand how version control
systems manage repositories, stage files, create commits and
maintain commit history.

The project also demonstrates object-oriented programming,
filesystem operations, automated testing, continuous integration
and collaborative software development using GitHub.

## Requirements

- C++17 compatible compiler
- CMake 3.20 or higher
- Git

## Installation

Clone the repository and navigate to the project directory.

```bash
git clone https://github.com/ajagdeo1/minigit-github-basics.git
cd minigit-github-basics
```

## Building the Project

### macOS and Linux

```bash
cmake -S . -B build
cmake --build build
```

### Windows

Install Visual Studio 2022 with **Desktop development with C++** and the CMake tools. Use the CMake configure/build buttons or a Developer PowerShell from the repository root:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Running Tests

The project uses CTest to run unit and integration tests.

### macOS and Linux

```bash
ctest --test-dir build --output-on-failure
```

### Windows

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## Supported Commands

The following examples use the macOS/Linux executable path.
On Windows with Visual Studio, replace `./build/minigit` with
`.\build\Release\minigit.exe`.

### Initialize a Repository

```bash
./build/minigit init
```

Creates a new MiniGit repository in the current directory.
Initializes the .minigit directory, HEAD, index.txt, stage
and commits directories.

### Stage a File

```bash
./build/minigit add example.txt
```

Copies the specified file into the staging area and records
its relative path in the index. Adding the same file again
updates its staged contents without creating duplicate entries.

### Create a Commit

```bash
./build/minigit commit -m "Initial commit"
```

Creates a new commit containing the staged files, commit ID,
parent ID, timestamp and commit message. Updates HEAD and
clears the staging area and index after a successful commit.

### Display Commit History

```bash
./build/minigit log
```

Displays the commit history from newest to oldest, including
each commit's ID, timestamp and message.

## Example Workflow

```bash
./build/minigit init

echo "Hello World" > example.txt

./build/minigit add example.txt

./build/minigit commit -m "Initial commit"

echo "Updated content" > example.txt

./build/minigit add example.txt

./build/minigit commit -m "Updated example file"

./build/minigit log
```

## Repository Storage Format

MiniGit stores its repository information inside a hidden
.minigit directory.

```text
.minigit/
├── HEAD
├── NEXT_ID
├── index.txt
├── stage/
└── commits/
    └── <commit-id>/
        ├── files/
        ├── index.txt
        └── metadata.txt
```

- HEAD: Stores the latest commit ID.
- NEXT_ID: Stores the next available commit ID after a commit.
- index.txt: Stores the paths of staged files.
- stage/: Stores copies of staged files.
- commits/: Stores completed commits.
- files/: Stores the committed file contents.
- metadata.txt: Stores the parent ID, timestamp and message.

Additional documentation is available in
[Storage Format](storage-format.md).

## Error Handling

MiniGit validates commands and repository conditions before
performing operations.

Invalid commands and failed operations print an error message
to standard error and return exit code 1.

Successful commands return exit code 0.

Example errors include:

- Invalid command
- Repository already exists
- File does not exist
- Nothing is staged
- Damaged repository

## Project Milestones

| Milestone | Description | Status |
|---|---|---|
| M1 | RepositoryPaths and FileSystem | Implemented |
| M2 | Repository initialization | Implemented |
| M3 | File staging | Implemented |
| M4 | Commit creation and history | Implemented |
| M5 | Repository status | Optional - Not implemented |

## Continuous Integration

GitHub Actions automatically builds and tests the project
on Windows and Ubuntu for pull requests and pushes to main.

[GitHub Actions](https://github.com/ajagdeo1/minigit-github-basics/actions)

## Known Limitations

- The status command is not implemented.
- Branching, merging, checkout and diff are not supported.
- Commit snapshots only contain staged files. Previously
  committed files are not automatically carried forward
  unless they are staged again.

## Project Links

- [Repository](https://github.com/ajagdeo1/minigit-github-basics)
- [Project Board](https://github.com/users/ajagdeo1/projects/1)
- [Issues](https://github.com/ajagdeo1/minigit-github-basics/issues)
- [Pull Requests](https://github.com/ajagdeo1/minigit-github-basics/pulls)
- [Milestones](https://github.com/ajagdeo1/minigit-github-basics/milestones)
