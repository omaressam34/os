# Architecture and implementation plan

## Technology

- C++17
- Qt 6 Widgets for the graphical interface
- CMake for configuration and builds
- Qt networking and IPC APIs to keep the project usable on the team's target operating system

## Network chat: TCP sockets and multithreading

- A TCP server accepts multiple client connections.
- Each connected client is handled concurrently so one slow client does not block the others.
- Messages include a sender identity and message text, and the server relays them to connected clients.
- The UI displays connection state, incoming messages, and a message input area.
- Demonstration: run the server once, then connect two clients; test on one computer and, if the network permits, two computers.

## Local chat: shared memory and synchronization

- Two or more local client processes attach to the same shared chat buffer.
- A bounded message queue in shared memory holds sender and message data.
- Semaphore-based synchronization protects queue updates and coordinates readers and writers.
- The UI reports when another local client sends a message.
- Demonstration: start separate client processes on one computer and exchange messages.

## Development milestones

1. Confirm the course team's operating system and Qt/C++ toolchain.
2. Implement and document the shared UI and message format.
3. Implement the TCP server and clients, then verify multi-client communication.
4. Implement shared-memory clients and semaphore synchronization.
5. Capture screenshots, write the implementation guide, and record the demonstration.
6. Prepare the required Moodle ZIP and check that each team member can explain their contribution.

## Portability note

Qt provides cross-platform interfaces for TCP, shared memory, and system semaphores. Exact build and runtime steps will be documented for the operating system used by the team. The chosen IPC API must still demonstrate actual shared-memory communication and explicit synchronization, as required by the assignment.
