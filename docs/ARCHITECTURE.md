# Architecture and implementation plan

## Technology

- C++17
- Win32 API for the graphical interface
- WinSock TCP sockets and C++ threads for network chat
- Windows file mapping and a named Windows semaphore for local IPC
- CMake or the included Visual Studio build script

## Network chat: TCP sockets and multithreading

- A TCP server accepts multiple client connections on port `5050`.
- Each connected client's receive loop runs on its own thread. The shared client list is protected while broadcasts are sent.
- Messages include a sender identity and message text, and the server relays them to connected clients.
- The UI displays connection state, incoming messages, and a message input area.
- Demonstration: run the server once, then connect two clients; test on one computer and, if the network permits, two computers.

## Local chat: shared memory and synchronization

- Two or more local app processes attach to the same named shared chat buffer.
- A bounded message queue in shared memory holds sender and message data.
- Semaphore-based synchronization protects queue updates and coordinates readers and writers.
- The UI reports when another local client sends a message.
- Demonstration: start separate client processes on one computer and exchange messages.

## Development milestones

1. Confirm the course team's target operating system and C++ toolchain; the current version targets Windows.
2. Implement and document the shared UI and message format.
3. Implement the TCP server and clients, then verify multi-client communication.
4. Implement shared-memory clients and semaphore synchronization.
5. Capture screenshots, write the implementation guide, and record the demonstration.
6. Prepare the required Moodle ZIP and check that each team member can explain their contribution.

## Platform and current limitations

The current implementation targets Windows because that is the development environment. The shared room is available to processes in the same Windows session. Network clients on other computers may need an inbound firewall rule for TCP port `5050`; only allow it on a trusted private network. The current single-file implementation is a first working milestone and can be split into modules as features stabilize.
