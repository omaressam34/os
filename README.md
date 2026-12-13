# OS Chat Systems

A C++ course project demonstrating two operating-system communication models through simple graphical chat applications.

## Project requirements

The project will include two chat systems:

1. **Network chat** using TCP sockets and multithreading. Clients must be able to communicate over a network, including from different machines.
2. **Local shared-memory chat** using shared memory and synchronization primitives such as semaphores. Users communicate on the same machine.

Both systems will provide a straightforward graphical user interface. The implementation will use C++ and Qt Widgets, with CMake for building.

## Planned structure

- `src/network_chat/` — TCP server, client networking, and per-client worker threads.
- `src/shared_memory_chat/` — shared chat buffer and semaphore-based synchronization.
- `src/ui/` — reusable Qt Widgets interface.
- `docs/` — architecture notes, build instructions, screenshots, and project documentation.

## Build status

The repository currently contains the project plan and documentation scaffold. Implementation and build instructions will be added as the application is developed.

## Team and course deliverables

The course submission requires source code, documentation with implementation details and screenshots, and a demonstration video. The final ZIP will be prepared for Moodle separately; this repository is for version control and project development.

## License

No license has been selected yet. Until one is added, all rights are reserved by the project authors.
