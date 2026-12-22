# OS Chat Systems

A C++17 Windows desktop project demonstrating two operating-systems communication models through a simple graphical chat application.

## Implemented systems

- **TCP chat:** a multithreaded server accepts multiple clients over IPv4 and broadcasts UTF-8 messages. Clients can run on the same computer or connect over a trusted local network.
- **Shared-memory chat:** app instances in the same Windows session exchange messages through a named shared-memory ring buffer protected by a named semaphore.
- **GUI:** start either mode, enter a display name, send messages, and view the transcript and connection status.

The project uses native Win32 and WinSock APIs. It currently targets Windows.

## Screenshots

**TCP chat GUI**

![TCP chat application](docs/screenshots/tcp-client-gui.jpg)

**Shared-memory chat GUI**

![Shared-memory chat application](docs/screenshots/shared-memory-gui.jpg)

## Build

Install Visual Studio 2022 with the **Desktop development with C++** workload, then run `build.bat` from this directory. The executable is written to `build/os-chat.exe`.

Alternatively, configure the project with CMake 3.21+ and build with Visual Studio:

```powershell
cmake -S . -B build-cmake
cmake --build build-cmake --config Release
```

## Run TCP chat

1. Start one copy of `build\os-chat.exe` and select **Start TCP Server**, or launch `build\os-chat.exe --server` to start the server automatically.
2. Start one or more additional copies. Enter a display name, use `127.0.0.1` for same-computer testing or the server computer's private IPv4 address for LAN testing, then select **Connect**.
3. Type a message and select **Send**. The server relays it to all connected clients, including the sender.

For LAN testing, allow inbound TCP port `5050` on a trusted private network if Windows Firewall prompts. Do not expose this prototype to the public internet: traffic is not encrypted and clients are not authenticated.

## Run shared-memory chat

1. Start two copies of `build\os-chat.exe`, or launch each with `build\os-chat.exe --shared`.
2. Select **Start Shared Memory Chat** in each window if it did not start automatically.
3. Send a message from either window. Each instance polls the shared ring buffer and displays new messages.

Shared-memory chat is limited to processes in the same Windows session. It does not save chat history to disk.

## Project files

- `src/main.cpp` — Win32 UI, TCP server/client and shared-memory implementation.
- `build.bat` — Visual Studio command-line build script.
- `CMakeLists.txt` — CMake build definition.
- `docs/ARCHITECTURE.md` — system design and communication flows.
- `docs/IMPLEMENTATION.md` — implementation details and current limits.
- `docs/PROJECT_DOCUMENTATION.md` — consolidated project report with design, implementation, run instructions, screenshots, and verification status.
- `docs/TESTING.md` — verification evidence and remaining external checks.
- `docs/DEMO_SCRIPT.md` — suggested flow for the required demo recording.
- `docs/FINAL_SUBMISSION_CHECKLIST.md` — course deliverables and handoff checklist.

## Verification status

The current Windows build succeeds. Local TCP, GUI TCP messaging, UTF-8 Arabic text, concurrent clients, disconnect/reconnect, and shared-memory IPC behavior have been checked. The remaining course-specific checks and recording tasks are listed in [the testing notes](docs/TESTING.md) and [submission checklist](docs/FINAL_SUBMISSION_CHECKLIST.md). Do not treat this repository as the Moodle submission ZIP until those items are completed.

## Course deliverables

The course brief requests a five-student team, C/C++ source, documentation with implementation details and screenshots, a demonstration video, and face-to-face discussion attendance. The Moodle ZIP deadline in the brief is **December 18, 2026 at 11:59 pm**. See [the final submission checklist](docs/FINAL_SUBMISSION_CHECKLIST.md).

## License

No license has been selected. All rights are reserved by the project authors unless a license is added.

## Quick start

1. Run `build.bat` from the repository root.
2. Run `build\os-chat.exe --server` in one terminal.
3. Open another copy of `build\os-chat.exe`, enter a name, and select **Connect**.
4. Open a third copy to see a message reach multiple clients.
5. For local shared memory, close those windows and start two copies with `--shared`.

### CMake output location

With the Visual Studio multi-configuration generator, the Release executable is normally at `build-cmake\Release\os-chat.exe`. If you use a different generator, check the build output for the executable location.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| Enter in the message field | Send the draft |
| Escape in the message field | Clear the draft |
| Ctrl+M | Focus the message field |
| Ctrl+N | Select the display name |
| Ctrl+H | Select the server address |
| F1 | Show keyboard help |

The **Clear view** button clears the transcript in the current window.

Press **Ctrl+L** to clear the current transcript.

Clearing the view leaves the chat connection and other windows unchanged.

Use **Tab** to move between the name, address, chat buttons and message input.

Use **Shift+Tab** to move through those controls in reverse order.
