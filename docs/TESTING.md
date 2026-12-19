# Verification Notes

These notes distinguish checks performed on the current Windows build from requirements that still need a physical second-computer demonstration or team recording. Local tests do not claim to prove behavior on every Windows configuration.

## Build

- Built `src/main.cpp` with the Visual Studio 2022 C++ compiler using C++17 and `/W4`; the build completed with no warnings or errors.

## TCP server and protocol

- Started the app's TCP server on port `5050` and connected two independent local TCP clients.
- Confirmed that messages were broadcast to both clients, including the sender.
- Confirmed that a message split across network writes is held until its newline delimiter arrives.
- Confirmed delivery of Arabic UTF-8 text and a 900-character message.
- Confirmed that a line larger than 4096 bytes is discarded and the connection remains usable.
- Sent 20 messages concurrently from two clients; both clients received the complete set.
- Disconnected a client, connected a replacement, and confirmed the server continued relaying messages.
- Closed the server while a client was connected; the client observed the connection close and port `5050` was released.

## GUI integration

- Ran the app's own GUI server and connected a separate GUI client. Sent a message from the client and confirmed it appeared in both app transcripts.
- Ran the GUI client against a temporary local echo peer and confirmed a message containing Arabic text appeared in the GUI transcript.
- In shared-memory GUI mode, wrote a record from a separate local process and confirmed the GUI transcript displayed it.
- Sent a message using the shared-memory GUI Send button and confirmed a separate process could read the expected record from the named mapping.
- Screenshots of the TCP GUI and shared-memory GUI are in `docs/screenshots/`.

## Shared-memory IPC

- Started two app processes in `--shared` mode. A separate process opened the named mapping and semaphore, wrote an Arabic test record, and confirmed that starting the second app did not reset the shared room.
- Ran two independent shared-memory writers for 200 total updates under the named semaphore; the sequence counter showed no lost increments.

## Remaining before Moodle submission

- Run the current executable on a second physical computer over a trusted network and confirm both directions of TCP chat. Record any firewall setup needed. Testing two local processes is not a substitute for this requirement.
- Record the required demonstration video showing both chat modes. The screenshots in this repository are documentation images, not a replacement for the video.
- Add the real five team members and accurately identify each member's implementation contribution in the documentation/video as required by the course.
- Prepare and inspect the final Moodle ZIP containing the source, documentation, screenshots, and recorded video.
- Attend the mandatory face-to-face project discussion.

## Known limitations

- TCP mode uses IPv4 and fixed port `5050`.
- TCP traffic has no encryption or authentication. Use only a trusted private LAN for the demonstration.
- Shared memory only works between processes in the same Windows session, and the chat history is transient.
- The app is an educational prototype, not a production messaging service.

## Manual acceptance checklist

- [ ] Start a TCP server and connect two GUI clients.
- [ ] Send a message from each client and check both transcripts.
- [ ] Close one client, reconnect, and send another message.
- [ ] Start two shared-memory windows in the same Windows session.
- [ ] Send a message in each direction and check both transcripts.

## Troubleshooting local demonstrations

- If the server does not start, check whether another instance is already using port 5050.
- If a local client cannot connect, confirm the server is running and the address is `127.0.0.1`.
- If shared-memory messages do not appear, confirm both windows are in shared-memory mode in the same Windows session.
- For LAN testing, confirm the server's private IPv4 address and the network's Windows Firewall settings.

### Send with Enter

In either connected chat mode, type a short message and press Enter in the message field. Confirm the recipient sees it once and the draft is cleared.

### Clear a draft

Type a draft without sending it, then press Escape in the message field. Confirm the field is empty and neither transcript gains a message.

### Navigate input fields

Press Ctrl+M to focus the message field. Press Ctrl+N and Ctrl+H in turn and confirm the name and server address fields are focused with their contents selected.

### Open keyboard help

Press F1 and confirm the help dialog lists the shortcuts. Dismiss it with OK and confirm the chat window remains usable.

### Follow incoming messages

Send enough messages to fill the transcript, then send another from a second window. Confirm the latest line is visible. After sending from the local window, confirm focus returns to the message field.
