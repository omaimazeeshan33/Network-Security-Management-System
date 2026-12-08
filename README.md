# Network Security Management System (NSMS)

A console-based C++ project for Data Structures and Algorithms (BS Cyber Security, 3rd Semester). It models a network, analyses attack paths and recommends which device to patch first.

> All devices and connections are simulated. It does not scan real networks or detect real attacks.

## Modules

| Module | Features | Member |
|---|---|---|
| 1. Device Management and Scan Scheduler | Add, update, delete and search devices; scheduled scans | Wadeeda Abassi |
| 2. Network Topology, Undo and Reports | Connections, reachability, undo/redo, sorted reports | Maryam Manzoor |
| 3. Attack Path Analysis | All paths, easiest path, saved scenarios | Omaima Zeeshan |
| 4. Risk Ranking and Patch Advice | Risk ranking and patch recommendation | Hafiza Hina |

## Data structures

Doubly linked list, singly linked list, circular linked list, binary search tree, queue, circular queue, deque, stack, graph (adjacency lists), min-heap, max-heap

## Algorithms

BST search, linear search, in-order traversal, breadth-first search, depth-first search with backtracking, Dijkstra's algorithm, merge sort, heap sort, selection sort

## How to run

**Dev-C++:** open `NSMS_full.cpp` and press F11 (Compile and Run).

**Command line:**

```
g++ NSMS_full.cpp -o NSMS
./NSMS
```

On Windows, run `NSMS.exe`.

A demo network (7 devices, 7 connections, 2 scenarios) loads at startup.
