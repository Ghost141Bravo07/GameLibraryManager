# Game Library Manager (C / Windows)

A small Windows desktop application written in C using the Windows API.
It lets a user add, view, search and delete games. Records are saved locally
in `games.txt` in the folder from which the application is launched.

## Requirements
- Windows 10/11
- GCC from MSYS2 UCRT64
- Git (for version control)

## Compile
Open a terminal in this project folder and run:

```bash
gcc main.c -o GameLibraryManager.exe -mwindows -lcomctl32
```

## Run
In Git Bash or the MSYS2 UCRT64 terminal:

```bash
./GameLibraryManager.exe
```

In PowerShell:

```powershell
.\GameLibraryManager.exe
```

Keep the terminal's current directory set to this project folder so that
`games.txt` is created beside the project files.

## Features
- Add a game with name, genre, platform, status and rating (1-10)
- View all saved games in a table
- Search by game name, genre, platform or status
- Delete the selected game
- Save records to `games.txt` and load them when the app starts

## Git quick start
Run these commands from this folder:

```bash
git init
git add main.c README.md
git commit -m "Initial Game Library Manager"
```

Create an empty repository on GitHub (do not add a README there), then connect it
using the repository URL shown by GitHub:

```bash
git branch -M main
git remote add origin YOUR_GITHUB_REPOSITORY_URL
git push -u origin main
```

After editing `main.c` later:

```bash
git add main.c
git commit -m "Describe the change"
git push
```

Do not commit the generated `.exe` or personal game data unless your teacher asks.
