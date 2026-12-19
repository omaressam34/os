# Demonstration Video Script

Use this as a recording checklist for the required course video. Record the application running; do not use screenshots in place of live demonstrations. If the course requires the second-computer case to be visible, include the client running on that separate computer.

## 1. Introduction

- State the project name, course, team member names, and each member's actual contribution.
- Briefly explain that the project demonstrates TCP sockets with multithreading and shared memory protected by a semaphore.

## 2. TCP chat

- Show the server computer and start `build\\os-chat.exe --server` (or select **Start TCP Server** in the GUI).
- Show the server is listening on port `5050`.
- Connect at least two clients. Use two app instances for the local case; use a second physical computer on the same trusted network for the course's cross-machine case.
- Send a message from one client and show it appears in the other client(s); send a reply in the opposite direction.
- If practical, show an Arabic message to demonstrate UTF-8 handling.
- Briefly explain that each connected client is served by a worker thread and the server broadcasts received messages.

## 3. Shared-memory chat

- Start two app instances on the same Windows session with `build\\os-chat.exe --shared` (or select **Start Shared Memory Chat** in both windows).
- Send a message from each window and show it appears in the other.
- Explain that both processes use the named shared-memory mapping and that a named semaphore protects access to the shared ring buffer.

## 4. Wrap-up

- Show the source tree and point to `src/main.cpp`, `docs/ARCHITECTURE.md`, and `docs/IMPLEMENTATION.md`.
- Mention the prototype's limits: no TCP encryption/authentication, TCP port `5050`, and shared memory restricted to one Windows session.
- Save the recording in a common video format and include it in the Moodle ZIP.

## Recording quality

- Keep application text readable and avoid covering controls with the pointer.
- Capture the actual send and receive events, including both endpoints for each system.
- Make sure names and contribution statements are accurate for the real team.

## Before recording

- Build the executable and open the required windows in advance.
- Pick distinct display names so the sender is clear.
- If using two computers, confirm both are on the same trusted private network.
- Check that the recording captures both the application windows and readable text.

## Suggested recording timeline

| Segment | Suggested time |
| --- | --- |
| Project and team introduction | 30 seconds |
| TCP chat and replies | 90 seconds |
| Shared-memory chat and replies | 60 seconds |
| Source and closing explanation | 30 seconds |

Adjust the timing to the course's video requirements.
