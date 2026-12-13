# Verification notes

## Checks completed

- Built the Windows GUI executable with Visual Studio 2022 C++ compiler.
- Started the application's TCP server on port `5050`.
- Connected two independent local TCP clients. A message sent by either client was received by both clients, including the sender.
- The GUI transcript showed the TCP messages received by the server.

## Still to verify

- Send messages through two instances of the application's own GUI client (the automated desktop-control session lost the target window during this check).
- Test across two separate computers on a trusted network and document any Windows Firewall setup.
- Perform a controlled shared-memory exchange using two app instances and capture screenshots for the final report.
- Check disconnect/reconnect behavior and long messages before the course demonstration.

The local TCP check verifies server accept/broadcast behavior; it does not replace testing the complete GUI workflow or the separate-machine requirement.
