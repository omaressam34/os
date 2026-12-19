# Implementation notes

## Overview

The application is a single C++17 Windows desktop program. The UI is built with the Win32 API. The two chat modes use Windows networking and interprocess communication APIs directly, so the current build targets Windows.

## TCP chat

The server listens for IPv4 TCP connections on port `5050` and binds to the available network interfaces. Each accepted client gets a worker thread that receives messages independently. A mutex protects the server's active-client list while messages are broadcast to connected clients.

The wire format is UTF-8 text followed by a newline. This delimiter lets the receiver assemble a message even when TCP splits it across multiple reads. The UI limits messages to 900 UTF-16 code units; the server rejects complete lines over 4096 bytes and drops an unfinished line if its buffer exceeds that limit. Client connection attempts use a short timeout, and sends have a timeout to avoid waiting forever on a stalled peer.

To test on one computer, start the app with `--server`, open another app copy, leave the server address as `127.0.0.1`, and select **Connect**. To test on a second computer, enter the server computer's private IPv4 address. Allow inbound port `5050` only on a trusted private network if the firewall asks.

## Shared-memory chat

Local clients attach to the named mapping `Local\\OSChatSystemsRoomV2`. It contains a magic value, a sequence counter, and a 64-slot ring buffer. Each slot stores a sender name and message text. The next slot is chosen using `(sequence - 1) % 64`.

The named semaphore `Local\\OSChatSystemsSemaphoreV2` protects initialization and all reads or writes to the shared room. A client writes its message while holding the semaphore, increments the sequence number, and releases the semaphore. Each UI polls the room every 200 ms and displays messages newer than its last observed sequence. If more than 64 messages arrive before a client polls, it reads the most recent 64.

Start this mode in two app copies on the same Windows session with **Start Shared Memory Chat** or `--shared`. Messages are transient and remain only while an app process holds the shared mapping; no chat history is saved to disk.

## Concurrency and shutdown

The TCP server owns a listener thread and one receive thread per connected client. The client connection and receive loop run on a separate thread so the UI remains responsive. On window close, the app stops accepting new work, closes sockets, joins its worker threads, releases the mapping and semaphore handles, and then cleans up WinSock.

## Current limits

- IPv4 only; the server uses a fixed port (`5050`).
- TCP messages are not encrypted or authenticated. Use only a trusted private network for the course demo.
- Shared-memory communication is limited to processes in the same Windows session.
- The app is an educational prototype, not a production chat service.
- A GUI-to-GUI TCP message was verified locally and screenshots are included. A physical second-computer network test and the recorded course demo remain outstanding.

## Build

Run `build.bat` from the repository root using Visual Studio 2022 with the Desktop development with C++ workload. The executable is written to `build/os-chat.exe`.

## Launch modes

| Command | Intended use |
| --- | --- |
| `build\os-chat.exe` | Open the GUI and choose a mode. |
| `build\os-chat.exe --server` | Start the TCP server automatically. |
| `build\os-chat.exe --shared` | Start local shared-memory chat automatically. |
