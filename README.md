# Messenger Chat System — C++ · Qt · Data Structures

DSA (Lab) project, BS-AI (3B), SZABIST Islamabad.

A desktop chat app for two (or more) computers on the same Wi-Fi/LAN. One PC
hosts, the others join, and messages arrive instantly over TCP. The chat
history, undo, search and sort all run on **hand-written** data structures
(no `std::list`, no `std::vector`, no `std::sort` in the core), and a built-in
**DSA Inspector** panel shows those structures changing live while you chat.

![Chat window with the DSA Inspector](docs/screenshots/chat-user101.png)

**Full documentation (50-page PDF):** [docs/Messenger-Chat-System-Complete-Documentation.pdf](docs/Messenger-Chat-System-Complete-Documentation.pdf)

---

## What it does

Everything in the proposal:

| Proposal item | Where it is |
|---|---|
| Log in with prototype IDs (USER101, USER102…) + password | Login window; passwords are stored salted and hashed (SHA-256) in `data/users.dat` |
| Send/receive between two computers (client-server TCP) | `ChatServer` (host) + `NetworkHandler` (client), JSON-lines protocol |
| Doubly linked list for chat history | `core/DoublyLinkedList.h`, one list per `Conversation` |
| Stack for undo | `core/Stack.h` holding `UndoAction` records |
| Linear search (keyword or sender) | `Conversation::search`, `ChatStore::searchAll` |
| Merge sort of conversations by latest message | `mergeSort` in `core/DynamicArray.h`, used by `ChatStore::sortConversations` |
| Arrays | `core/DynamicArray.h` (growable array of conversation pointers, search hits, word counts) |
| Edit / delete own messages only | Checked in the client **and** enforced again by the server |
| Undo edit, undo delete, undo send | `MessengerApp::undo` |
| Save and load chat with C++ file handling | `core/FileHandler.cpp` (`std::fstream`, tab-separated text, atomic save) |
| Reports: message counts, recent conversations, timestamps | Reports window (Ctrl+R) |
| OOP: encapsulation, inheritance, polymorphism, abstraction | Abstract `Message` → `TextMessage` / `SystemMessage`, virtual `display()` / `clone()` |
| Connection failures reported | Red banner + status bar, automatic reconnect |

Improvements on top of the proposal:

- **DSA Inspector panel** (Ctrl+I): the current chat's linked list drawn as
  `NULL ← [#1] ⇄ [#2] ⇄ … → NULL`, **prev / next / head / tail** buttons to walk
  the list node by node (this is the "navigate through previous messages"
  requirement made visible), the undo stack top-first, and a live log of every
  operation with its cost (e.g. *"DLL.insertSorted #42: walked back 0 nodes → O(1)
  tail append"*, *"mergeSort 5 conversations: 7 comparisons"*).
- **Delivery ticks**: ✓ sent, ✓✓ delivered, blue ✓✓ read.
- **Online status and "typing…"** indicators.
- **Auto-reconnect** with a heartbeat that detects a dead link even when no error is raised (pulled cable, sleeping laptop).
- **Offline mode**: if the host is unreachable, you can open your saved history read-only; the app keeps retrying and goes live when the host returns.
- **Host from the app itself**: no separate server program needed ("Host on this PC"). A headless `messenger_server.exe` is included too.
- Undo restores a deleted message **in its original position** (sorted insert into the middle of the list).
- Day separators, unread badges, search jump-to-message with highlight, right-click menu (copy / edit / delete / info), **↑ to edit your last message**, sort by name or message count as well as latest activity, word-frequency and hour-of-day chart in Reports, "Save chat" transcript export.
- One session per account: logging in somewhere else signs the old window out cleanly.

---

## Demo accounts

| User ID | Name | Password |
|---|---|---|
| USER101 | Mansoor Rehman | pass101 |
| USER102 | Muhammad Shahrukh | pass102 |
| USER103 | Abdullah Amir | pass103 |
| USER104 | Sheryaar Ahmad | pass104 |
| USER105 | Ameer Abdullah | pass105 |
| USER106 | Sultan Ali Babar | pass106 |

Created automatically the first time a server starts (`data/users.dat`).

---

## Running it on two computers

1. Both PCs on the same Wi-Fi / LAN.
2. **PC 1**: open the app → choose **Host on this PC** → log in (e.g. USER101).
   The login screen and the status bar show this PC's IP address, e.g. `192.168.1.20`.
3. **PC 2**: open the app → choose **Join a host** → type that IP, port `5050` → log in as another user (e.g. USER102).
4. Chat.

If PC 2 times out: when Windows asks on PC 1, click **Allow access** for
*Private networks*. If you missed it, allow `MessengerChatSystem.exe` in
*Windows Defender Firewall → Allow an app through firewall*. Some public /
university Wi-Fi networks block device-to-device traffic; a phone hotspot works.

**On one PC (for testing)**: start the app twice. First window: Host. Second
window: Join `127.0.0.1`. Or from a terminal in the build folder:

```powershell
.\MessengerChatSystem.exe --user USER101 --password pass101 --host --auto
```

```powershell
.\MessengerChatSystem.exe --user USER102 --password pass102 --join 127.0.0.1 --auto
```

---

## Building

### Option A — Qt Creator (easiest for the lab PCs)

1. Install Qt 6 (Qt Online Installer → Qt 6.x → *MinGW 64-bit*, plus *Qt Creator*).
2. Qt Creator → **Open Project** → select `CMakeLists.txt` → Configure → Build → Run.

### Option B — MSYS2 command line (how it was built here)

In an **MSYS2 UCRT64** shell:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
cd "/d/Claude Work/messenger-chat-system"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To run it without building: download `MessengerChatSystem-windows.zip` from
the **Releases** page, unzip, and open `MessengerChatSystem.exe` (all Qt
DLLs are included). To make that folder yourself, run
`windeployqt6 build/MessengerChatSystem.exe` and copy the whole folder.

---

## Project structure

```
src/
  core/                    pure C++17, no Qt: the DSA part
    DoublyLinkedList.h     Node + DoublyLinkedList<T> (insert, insertSorted, removeNode, findFirst/findLast, traversal)
    Stack.h                linked LIFO stack with optional capacity (undo history limit)
    DynamicArray.h         growable array, mergeSort (stable, counts comparisons), linearSearch
    Message.h/.cpp         abstract Message, TextMessage, SystemMessage (OOP)
    User.h                 prototype account
    Conversation.h/.cpp    one chat: its DoublyLinkedList, search, unread count
    ChatStore.h/.cpp       all conversations; sorting and cross-chat search
    UndoAction.h           undo record: type, message id, old text, deleted-message snapshot
    FileHandler.h/.cpp     save/load store and users, export transcript (std::fstream)
    Reports.h/.cpp         statistics for the Reports window
  net/                     Qt Network
    Protocol.h/.cpp        packet names, JSON <-> Message, validation
    ChatServer.h/.cpp      the host: login, IDs, ownership checks, routing, persistence
    NetworkHandler.h/.cpp  the client socket: framing, timeouts, heartbeat
  app/MessengerApp.h/.cpp  coordinator between GUI, store, undo stack and network
  gui/                     Qt Widgets: LoginDialog, MainWindow, InspectorPanel, ReportsDialog, delegates, theme
  main.cpp                 desktop app
  server_main.cpp          optional headless server
tests/
  test_core.cpp            unit tests for the data structures, algorithms and files
  test_network.cpp         real server + real clients over TCP (login, send, receipts, edit/delete/undo, reconnect, offline)
```

### Classes from the proposal

| Proposal class | Implementation |
|---|---|
| User | `core/User.h` |
| Message (abstract base) | `core/Message.h` — pure virtual `kind()`, `display()`, `clone()` |
| TextMessage | `core/Message.h` — overrides `display()` |
| Conversation | `core/Conversation.h` |
| Node | `core/DoublyLinkedList.h` (`Node<T>`) |
| DoublyLinkedList | `core/DoublyLinkedList.h` |
| Stack | `core/Stack.h` |
| MessengerApp | `app/MessengerApp.h` |
| NetworkHandler | `net/NetworkHandler.h` (client) + `net/ChatServer.h` (server) |
| FileHandler | `core/FileHandler.h` |

---

## Data structures and their cost

| Operation | Structure | Cost | Notes |
|---|---|---|---|
| New message arrives | DLL `insertSorted` from the tail | **O(1)** typical | IDs come in order, so it is a tail append |
| Undo a delete | DLL `insertSorted` | O(k), k = nodes newer than it | lands back in its original spot |
| Delete a message | find from tail + `removeNode` | O(k) find, **O(1)** unlink | recent messages are found first |
| Show the chat | forward traversal head → tail | O(n) | |
| ↑ edit last own message | backward traversal tail → head | O(k) | uses `prev` links |
| Search | linear search over every node | O(n) | keyword (case-insensitive) or sender |
| Sort conversations | merge sort on an array of pointers | O(c log c) | stable; latest / name / count |
| Undo push / pop | linked stack | **O(1)** | capped at 50 actions |

## Wire protocol

One JSON object per line over TCP. Client → server: `hello`, `send`, `edit`,
`delete`, `restore`, `typing`, `read`, `ping`. Server → client: `welcome`
(contacts + full history), `auth_fail`, `msg`, `edited`, `deleted`,
`restored`, `presence`, `typing_from`, `status` (delivery/read), `error`,
`kicked`, `pong`. The server assigns every message ID and timestamp, so IDs
are unique and ordered across both computers. Every incoming packet is
validated (size limit, field types, ID format, message length) before use.

## Data files

Next to the executable, in `data/`:

- `users.dat` — accounts (host only)
- `server_store.dat` — all messages (host only; saved within half a second of every change)
- `cache_USER1xx.dat` — each user's local copy, used for offline viewing

They are plain text, one record per line, so you can open them in Notepad.

## Keyboard shortcuts

Enter send · ↑ edit last message · Esc cancel edit · F2 edit selected ·
Del delete selected · Ctrl+Z undo · Ctrl+F search · Ctrl+R reports ·
Ctrl+I DSA Inspector · Ctrl+S save chat

## Limits (by design, as in the proposal)

LAN only; text only; no group chats, files, voice or video; prototype accounts
instead of registration; traffic is not encrypted.
