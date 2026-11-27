# Music Playlist Manager (C Backend)

A beginner-friendly GUI playlist manager. The frontend is HTML/CSS/JavaScript; the backend is a C HTTP server. Songs are stored in a doubly linked list in memory.

## Requirements
- Windows: MinGW-w64 GCC (or MSYS2 GCC) and Visual Studio Code
- macOS/Linux: GCC or Clang
- A modern browser

## Compile and run on Windows (MinGW)
1. Open this folder in VS Code.
2. Open Terminal > New Terminal.
3. Compile:
   `gcc server.c -o playlist_server.exe -lws2_32`
4. Run:
   `.\playlist_server.exe`
5. Open `http://127.0.0.1:8080` in your browser.

If using PowerShell and GCC is not recognized, install MinGW-w64/MSYS2 and add its `bin` directory to PATH, then restart VS Code.

## Compile and run on macOS/Linux
1. Open the project folder in VS Code.
2. Compile:
   `gcc server.c -o playlist_server`
3. Run:
   `./playlist_server`
4. Open `http://127.0.0.1:8080`.

## Features
- Add and delete songs
- Display playlist and song count
- Search by title or artist
- Select current song
- Next and previous navigation
- Shuffle and clear playlist
- Optional browser playback using a direct audio URL

## Data structure and algorithm
The C backend uses a doubly linked list. Each node stores song ID, title, artist, optional audio URL, and pointers to the previous and next songs. This supports moving to next/previous songs and deleting nodes.

## Important notes
- Playlist data is stored in RAM and resets when the server is restarted.
- Audio playback requires a direct, browser-accessible audio file URL (for example a direct MP3 link). A song name alone is metadata and cannot be streamed automatically.
- This simple educational HTTP server is intended for local classroom demonstrations, not public internet deployment.
