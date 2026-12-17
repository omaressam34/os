# OS Chat Systems — Project Documentation

## 1. Project overview

OS Chat Systems is a C++17 Windows desktop application that demonstrates two ways operating systems support communication between users:

1. **TCP sockets with multithreading** for communication over a network.
2. **Shared memory with semaphore synchronization** for communication between processes in the same Windows session.

Both modes use a simple Win32 graphical interface. Users can enter a display name, send messages, and read the conversation transcript. The project is an educational prototype, not a production chat service.

## 2. Requirements and implementation summary

| Course requirement | Implementation |
| --- | --- |
| Graphical chat interface | Native Windows GUI implemented with the Win32 API. |
| Sockets and multithreading | IPv4 TCP server on port `5050`; a listener accepts clients and a worker thread handles each connected client's receive loop. |
| Clients on the same or different machines | Clients connect to `127.0.0.1` on the server computer or to the server computer's private IPv4 address from another computer on the same trusted network. Cross-computer operation still needs a physical-device demonstration. |
| Shared memory | A named Windows file mapping provides a shared room to app processes in the same Windows session. |
| Synchronization | A named Windows semaphore protects shared-room initialization and access to the message ring buffer. |

## 3. System design

### 3.1 TCP chat

```text
Client GUI ── TCP connection ──> Server listener
                                     │
                         per-client worker threads
                                     │
                          broadcast to connected clients
```

The server listens on IPv4 port `5050` and accepts multiple clients. Each accepted socket is handled by a worker thread so one client's receive operation does not block the others. A mutex protects the active client list while messages are broadcast. The GUI client performs connection and receive work outside the UI thread to keep the window responsive.

Messages are UTF-8 text terminated by a newline. The delimiter allows the receiver to reconstruct a complete message when TCP splits it across network reads. The server rejects complete message lines longer than 4096 bytes; the GUI limits entered messages to 900 UTF-16 code units. Messages are relayed to all connected clients, including the sender.

### 3.2 Shared-memory chat

```text
GUI process A ──┐
                ├── named shared-memory mapping (64-slot ring buffer)
GUI process B ──┘                 │
                         named semaphore guards access
```

Each app process opens the named mapping `Local\\OSChatSystemsRoomV2`. The shared room contains a sequence counter and a 64-slot ring buffer. A writer acquires the named semaphore `Local\\OSChatSystemsSemaphoreV2`, writes the next message slot, increments the sequence counter, and releases the semaphore. Each GUI polls for newer messages every 200 milliseconds and displays them. If more than 64 messages arrive before a process reads the room, it can retrieve only the latest 64.

Shared-memory messages are transient; the application does not save chat history to disk. This mode is limited to processes in the same Windows session.

## 4. Implementation details

- **Language and standard:** C++17.
- **User interface:** Win32 controls and window message handling.
- **Networking:** WinSock IPv4 TCP sockets.
- **Concurrency:** C++ threads, atomics, and mutexes for listener/client work and shared state.
- **Local interprocess communication:** Windows file mapping and named semaphore.
- **Source entry point:** [`src/main.cpp`](../src/main.cpp).
- **Build script:** [`build.bat`](../build.bat).
- **Alternative build:** [`CMakeLists.txt`](../CMakeLists.txt).

When the window closes, the program stops accepting work, closes sockets, joins worker threads, releases shared mapping and semaphore handles, and cleans up WinSock resources.

## 5. Build and run

### Build on Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload. From the repository root, run:

```bat
build.bat
```

The executable is written to `build\\os-chat.exe`.

### Run TCP mode on one computer

1. Start `build\\os-chat.exe --server`, or open the app and select **Start TCP Server**.
2. Start another copy of the app.
3. Enter a display name, use `127.0.0.1` as the server address, and select **Connect**.
4. Send a message from each window and confirm it appears in both transcripts.

### Run TCP mode between two computers

1. Connect both Windows computers to the same trusted private Wi-Fi or LAN.
2. Start the server on one computer using `build\\os-chat.exe --server`.
3. On the server computer, run `ipconfig` and note its private IPv4 address for the active network adapter.
4. If Windows Firewall prompts, allow the app on **Private networks only**. If needed, create an inbound TCP rule for port `5050` limited to the private profile.
5. On the second computer, start `os-chat.exe`, enter the server's private IPv4 address, and select **Connect**.
6. Send messages in both directions and record the observed result, both device names, and any firewall setup in the test notes.

Do not expose this prototype to the public internet. TCP traffic is not encrypted, and clients are not authenticated.

### Run shared-memory mode

1. Start two copies of `build\\os-chat.exe --shared`, or start two copies and select **Start Shared Memory Chat** in each.
2. Send a message from each window and confirm the other process displays it.

Both processes must run in the same Windows session.

## 6. Screenshots

The following screenshots are captured from the running application and are included as implementation evidence. They demonstrate the interfaces; they do not substitute for the required live demo video or the physical two-computer TCP check.

### TCP chat interface

![TCP chat application GUI](screenshots/tcp-client-gui.jpg)

*Figure 1. TCP chat GUI showing the client controls and conversation area.*

### Shared-memory chat interface

![Shared-memory chat application GUI](screenshots/shared-memory-gui.jpg)

*Figure 2. Shared-memory chat GUI showing the local interprocess communication mode.*

## 7. Verification status and evidence

The current project notes record successful Windows compilation and local checks for TCP protocol handling, GUI message exchange, UTF-8 Arabic text, concurrent clients, client reconnect, and shared-memory communication and synchronization. See [`TESTING.md`](TESTING.md) for the detailed test observations and their limits.

**Not yet verified by the recorded local tests:** TCP chat between two physical computers. Complete the network procedure above and add the actual result before claiming the cross-computer requirement has been demonstrated.

## 8. Limitations

- TCP uses IPv4 and fixed port `5050`.
- TCP traffic has no encryption or client authentication; use a trusted private network only.
- Shared memory works only between processes in the same Windows session.
- Shared-memory history is transient and the ring buffer retains only the latest 64 messages.
- A client that falls behind by more than 64 shared-memory messages cannot recover older entries.
- The application is an educational prototype and has not been hardened for public or production use.

## 9. Team and submission information

Add the actual five team members and each member's real implementation contribution before submission. The course also requires a demonstration video, Moodle ZIP upload, and attendance at the face-to-face discussion. Do not mark these deliverables complete until the team has completed and checked them. See [`FINAL_SUBMISSION_CHECKLIST.md`](FINAL_SUBMISSION_CHECKLIST.md).
