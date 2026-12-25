# Distributed Linked List in C (TCP Sockets)

A star-topology distributed singly linked list implemented in C using POSIX TCP sockets across four **Tiny Core Linux** virtual machines on a VirtualBox Host-Only network (`192.168.56.0/24`).

Instead of storing all nodes in a single machine's memory, data is partitioned by parity (even vs. odd) across two storage servers, coordinated by a central Master node, and accessed via a menu-driven CLI Client.

---

## Architecture

```text
                       ┌──────────────────────────┐
                       │   Server-1 (Even Nodes)  │
                       │   192.168.56.103 : 8081  │
                       └────────────▲─────────────┘
                                    │ TCP Socket (Port 8081)
┌──────────────┐   TCP Socket       │
│    Client    │ ───────────────► ┌─┴────────────────────────┐
│ (CLI Menu)   │   (Port 8080)    │       Master Node        │
└──────────────┘                  │   192.168.56.101 : 8080  │
                                  └─┬────────────────────────┘
                                    │ TCP Socket (Port 8081)
                       ┌────────────▼─────────────┐
                       │   Server-2 (Odd Nodes)   │
                       │   192.168.56.104 : 8081  │
                       └──────────────────────────┘