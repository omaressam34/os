# OS Chat Systems

A C++ course project demonstrating two operating-system communication models through a simple Windows graphical chat application.

## Project requirements

The project will include two chat systems:

1. **Network chat** using TCP sockets and multithreading. Clients must be able to communicate over a network, including from different machines.
2. **Local shared-memory chat** using shared memory and synchronization primitives such as semaphores. Users communicate on the same machine.

Both systems provide a straightforward graphical user interface. The current implementation uses C++17 and native Windows APIs, with CMake support.

## Current implementation

- **TCP mode:** Start a server on port `5050`, then connect clients by entering the server computer's IPv4 address. Each accepted client is served on its own thread.
- **Shared-memory mode:** Start this mode in two copies of the app on the same Windows session. The processes share a fixed-size message ring buffer, guarded by a named Windows semaphore.
- **UI:** Enter a display name and message in the window. The transcript shows network and local chat activity.

This is an initial implementation. Local TCP broadcasts and the shared-memory IPC layer have been checked; the complete GUI workflows and communication between separate computers still need to be demonstrated. See [testing notes](docs/TESTING.md).

**Network note:** messages currently have no encryption or authentication. Use TCP mode only on a trusted private network for the course demonstration; do not expose port `5050` to the public internet.

## Build on Windows

Visual Studio 2022 with the Desktop development with C++ workload is required. Run `build.bat` from this directory; the executable is written to `build/os-chat.exe`. Alternatively, configure with CMake and build using Visual Studio 2022.

## Run the chat modes

### TCP network chat

1. Open one copy of the app and select **Start TCP Server**.
2. Open another copy, enter the server's address (`127.0.0.1` for the same computer), and select **Connect**.
3. Open more client copies as needed. Type a message and select **Send**.
4. For another computer, use the server computer's private IPv4 address and allow inbound TCP port `5050` on a trusted private network if Windows Firewall prompts.

For a demonstration or a dedicated server window, launch `build\os-chat.exe --server` to start listening automatically. `build\os-chat.exe --shared` opens directly into shared-memory mode.

### Shared-memory chat

1. Open two copies of the app on the same Windows session.
2. Select **Start Shared Memory Chat** in both copies.
3. Type a message in either copy and select **Send**.

## Repository layout

- `src/main.cpp` — Win32 UI, TCP server/client, and shared-memory chat implementation.
- `CMakeLists.txt` — CMake build definition.
- `build.bat` — convenient build script for Visual Studio 2022.
- `docs/` — architecture notes, build instructions, screenshots, and project documentation.

## Current status

The Windows build completes successfully. TCP fan-out, message framing, Arabic text, and a long payload have been checked with two local clients. Two shared-mode app processes successfully opened the same mapping and semaphore. The app's GUI send/receive flow in both modes and networking between separate computers remain to be demonstrated.

## Team and course deliverables

The course submission requires source code, documentation with implementation details and screenshots, and a demonstration video. The final ZIP will be prepared for Moodle separately; this repository is for version control and project development.

## License

No license has been selected yet. Until one is added, all rights are reserved by the project authors.
