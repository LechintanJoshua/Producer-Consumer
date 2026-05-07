# Producer-Consumer Problem

This project implements the classic Producer-Consumer synchronization problem in C using the POSIX threads library.

## Features
* Solves the Producer-Consumer problem using **Mutexes** and **Condition Variables**.
* Synchronizes **2 Producer threads** and **3 Consumer threads**.
* Uses an efficient **Ring Buffer** (circular queue) to handle data without the need for array shifting.
* Implements a shutdown mechanism using a timer (5 seconds) and a `pthread_cond_broadcast` signal to safely terminate all threads.