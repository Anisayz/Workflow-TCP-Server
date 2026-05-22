# Workflow TCP Server

> A multi-threaded TCP server written in C that powers the backend of the [WorkFlow](https://github.com/Anisayz/WorkFlow) JavaFX application — handling authentication, team management, task tracking, and real-time chat over JSON messaging.

## Overview

This server is the main backend for the WorkFlow project. Every client connection gets its own dedicated thread. Messages are exchanged as JSON packets over a persistent TCP connection. State is loaded from disk on startup and kept in memory for the lifetime of the process.

It is the reliable counterpart to the [Workflow-UDP-Server](https://github.com/Anisayz/Workflow-UDP-Server), which handles voice communication separately.

## Features

- User registration and login with **bcrypt password hashing** (via libsodium)
- Team creation, joining via invite code, and member management
- Task creation and tracking with status (`PENDING`, `IN_PROGRESS`, `DONE`) and priority (`LOW`, `MEDIUM`, `HIGH`)
- Real-time team chat broadcasting
- Session management per connected client
- Persistent state loaded from disk at startup
- Cross-platform: builds on **Windows** (Winsock2) and **Linux/macOS** (POSIX sockets)

## Project Structure

```
.
├── main.c                      # Entry point: init libsodium, load state, start server
├── tcp_server.h/.c             # TCP listener, accept loop, per-client thread dispatch
├── client_handler.h/.c         # Per-client message loop and JSON request routing
├── models.h                    # Shared data structs: User, Team, Task, Message
├── cJSON.h/.c                  # Embedded JSON parser (cJSON library)
├── sodium.h / libsodium.zip    # libsodium bindings for password hashing
│
├── auth/                       # Login and registration handlers
├── chat/                       # Chat service: message storage and broadcast
├── data/                       # Data access layer (in-memory stores)
├── session/                    # Session manager: maps socket → logged-in user
├── state/                      # State loader: persist and restore data from disk
├── team/                       # Team handlers: create, join, list, manage members
└── utils/                      # Password utils (bcrypt wrap), UUID generation, helpers
```

## Data Models

| Model | Key Fields |
|---|---|
| `User` | id, username, email, hashed_password, role (`MEMBER`/`LEADER`), team_id |
| `Team` | id, name, description, invite_code, leader_id, member_ids |
| `Task` | id, title, description, assignee_id, status, priority, due_date |
| `Message` | id, sender_id, sender_name, team_id, content, sent_at |

## Requirements

- C compiler: GCC, Clang, or MSVC (C11)
- **libsodium** (included as `libsodium.zip` — extract before building)
- **pthreads** (native on Linux/macOS; use `winpthreads` or MSYS2 on Windows)
- Windows: Winsock2 (`ws2_32.lib`)

## Build

### Linux / macOS

```bash
gcc -O2 -std=c11 \
    main.c tcp_server.c client_handler.c cJSON.c \
    auth/*.c chat/*.c data/*.c session/*.c state/*.c team/*.c utils/*.c \
    -lpthread -lsodium \
    -o workflow_server
```

### Windows (MinGW / MSYS2)

```bash
gcc -O2 -std=c11 \
    main.c tcp_server.c client_handler.c cJSON.c \
    auth/*.c chat/*.c data/*.c session/*.c state/*.c team/*.c utils/*.c \
    -lpthread -lsodium -lws2_32 \
    -o workflow_server.exe
```

> Make sure libsodium is extracted and its headers/libs are on your include/library paths.

## Usage

```bash
# Start the server (default port: 5000)
./workflow_server
```

The port is defined as `PORT 5000` in `main.c`. Change it there to use a different port.

## Related

- **[WorkFlow](https://github.com/Anisayz/WorkFlow)** — the JavaFX desktop client that connects to this server.
- - **[WorkFlow](https://github.com/Anisayz/WorkFlow-Server)** — Java multi-module Maven project demonstrating distributed server communication: TCP, UDP, RMI, and JMS.
- **[Workflow-UDP-Server](https://github.com/Anisayz/Workflow-UDP-Server)** — the companion UDP server handling real-time voice communication.
