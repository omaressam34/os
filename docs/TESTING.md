# Verification notes

## Checks completed

- Built the current Windows GUI executable with the Visual Studio 2022 C++ compiler; the build completed without compiler warnings or errors.
- Started the current app's TCP server through its `--server` startup option.
- Connected two independent local TCP clients. Messages from either client were received by both clients, including the sender.
- Verified that a TCP line split across two network writes is buffered until its newline arrives.
- Verified Arabic UTF-8 delivery and a long 900-character payload to both clients.
- Verified that lines over 4096 bytes are dropped while the connection remains usable.
- Sent 20 messages concurrently from two TCP clients; both clients received the complete set without missing messages.
- Closed one client, connected a replacement, and verified that chat continued for the remaining and replacement clients.
- Started two app processes in `--shared` mode. A separate process opened the app's named mapping and semaphore, wrote an Arabic test record, and confirmed that starting the second app did not reset the shared room or erase the record.
- Ran two independent shared-memory writers concurrently for 200 total updates; the sequence counter had no lost increments.
- The app limits names and message length so a single UI message stays within the current line protocol and shared-memory slot sizes.

## Still to verify

- Send messages through two instances of the application's own TCP GUI client and capture screenshots.
- Verify the app's Send button and transcript update end to end in shared-memory mode, then capture screenshots.
- Test the latest build across two separate computers on a trusted network and document any Windows Firewall setup.
- Verify graceful window-close behavior while the TCP server and client threads are active.

The local TCP check verifies server accept/broadcast behavior; it does not replace testing the complete GUI workflow or the separate-machine requirement.
