# Virtual Memory Management Simulator

A virtual memory management simulator written in C that demonstrates how an operating system translates virtual addresses into physical memory using paging techniques.

This project simulates the interaction between a page table, Translation Lookaside Buffer (TLB), physical memory, and a backing store while handling page faults and page replacement. It was developed as part of an Operating Systems course project.

## Features

* Virtual to physical address translation
* Demand paging using a simulated backing store
* Dynamic physical memory allocation (128 or 256 frames)
* Translation Lookaside Buffer (TLB)
* FIFO TLB replacement policy
* Least Recently Used (LRU) page replacement
* Page fault handling
* Physical address generation
* CSV output generation
* Page fault rate and TLB hit rate statistics

## Algorithms Implemented

### Address Translation

Logical addresses are translated into physical addresses using:

* Page Table
* Translation Lookaside Buffer (TLB)
* Physical Memory
* Backing Store

### Memory Management

* Dynamic allocation of physical memory
* Demand paging
* Page fault handling
* Frame allocation
* LRU page replacement
* FIFO TLB replacement

## Project Structure

* `mmu.c` – Main virtual memory simulator implementation
* `BACKING_STORE.bin` – Simulated backing store
* `addresses.txt` – Logical address input
* `Makefile` – Build instructions
* `test.sh` – Automated testing script
* `correct128.csv` – Expected output using 128 frames
* `correct256.csv` – Expected output using 256 frames

## Technologies Used

* C
* Linux
* Make
* VS Code
* Remote Linux Environment

## Concepts Demonstrated

* Operating Systems
* Virtual Memory
* Demand Paging
* Page Tables
* Translation Lookaside Buffer (TLB)
* FIFO Replacement
* Least Recently Used (LRU)
* Dynamic Memory Allocation
* File I/O

## Learning Outcomes

Through this project I gained practical experience implementing core operating system concepts including virtual memory management, paging, address translation, replacement algorithms, dynamic memory allocation, and low-level systems programming in C.