# Services for a million clients

What it takes, and how to test that a service grows and stays predictable when it gets more work than it can do. Written
on 1 January 2027, from two projects:

- [apsiod](https://github.com/abbyssoul/apsiod), a file server: many clients, each with a TLS connection to one process.
- [libtribe](https://github.com/abbyssoul/libtribe), group membership: many peers over UDP, and each knows only a few.

**Neither has served 1,000,000 real clients yet.** apsiod held 500,000, and only a throwaway prototype of it held
1,000,000. libtribe ran with 100,000 real peers and 1,000,000 simulated ones.

To test a new service, begin with [its profile](#1-write-the-profile-first) and go through [the
stages](#2-go-through-the-stages).

## What it takes

Multiply first. Most limits can be found on paper, before any code:

| For 1,000,000 clients | One client | All | What we learned |
| --- | --- | --- | --- |
| Memory, idle | 61 KiB, later 5.3 KiB with the kernel's part | 58 GiB, later 5 GiB | The first limit of apsiod, long before speed. OpenSSL's connection and fixed buffers were most of it |
| Memory, all send at once | up to 32 KiB for one waiting packet, with one network driver | 31 GiB | No counter of the process or its control group shows it |
| File descriptors | 1 idle, about 3 at work | 1 to 3 million | Linux allows 1,048,576 for a process by default (`fs.nr_open`), our units 524,288 |
| Connecting again | 2,900/s on a desktop, 755/s on a Raspberry Pi 5 | 6 and 22 minutes | One thread. Every restart of the server needs it |
| One request a second | 13 µs of the whole computer | 13 cores | And a network card with several queues: with one, about 350,000 small requests/s were the limit |
| Gossip of a peer | 2 messages/s, 231 bytes/s, 8 KiB | nothing central | About the same with 1,000 and 1,000,000 peers (simulated). That is why it grows |

Then design by these rules. We broke most of them at first, and each time it cost us a fault:

1. **The cost of one client must not depend on how many there are.** A search through all sessions took half of the
   thread's time at 100,000. Walks through all members made overload in libtribe worse, until there was an index.
2. **An idle client keeps nothing that it only needs while it works.** Buffers belong to the thread, not to the session.
3. **Count all memory that a client causes,** and refuse before it is gone. apsiod once counted 16 KiB for clients that
   took 54, and the kernel killed it.
4. **Begin only what can be finished in time.** In a storm, apsiod accepted 163,857 connections and finished 11,513.
   With a limit for handshakes under way, it finished 97% to 100% of those that it began, with 100,000 clients on one
   computer.
5. **Let work wait for a shorter time than its sender does.** A queue is a time and not a number of places. Libtribe's
   nodes ask again after 2 s. In the simulator, slow nodes with room for 3 s of work did 14 joins/s of 40 possible. With
   0.8 s it was 38.
6. **Those who have to wait try again after a random and growing time.**
7. **The server never waits for anybody:** not for a disk, a slow client, its log or its metrics. A log that nobody read
   and a slow disk each stopped a server for everybody.
8. **Small limits are found in the kernel:** the accept queue, `rmem_max`, `tcp_mem`, connection tracking with Docker
   (262,144 entries), the transmit queue. Look at its counters before you blame the service.
9. **Whatever detects failures faster also spreads mistakes faster.** Test it with loss and overload, not only with
   deaths.

## When there is too much work

Decide this before the first test, as it is a promise to clients. In this order:

1. **Refuse at the door,** with a clear answer and before any expensive work.
2. **Limit what is under way,** and let the rest wait in a short queue.
3. **Close the newest clients** if memory still runs out, and keep those who were there first.
4. **Never end the process.** All clients coming back at once is a worse load than the one that it could not bear.

Predictable means that all of these hold:

- With more load, the work done stays near its highest. It does not fall.
- Who was let in gets answers within the limit of the profile.
- Who was not let in learns it at once, and not from a timeout.
- After the load ends, the service is back to normal within a known time. apsiod once refused newcomers for 105 s after
  an overload, as freed memory was not given back. Only a test that goes on after the load shows this.

## How to test

### 1. Write the profile first

Copy this into `docs/` of the service and fill it in. Without limits written down before the run, any result looks good.

```
Service, and who its clients are:
Goal:              clients connected at once, and how many of them are active
Load of a client:  requests/s, their kinds and sizes, how long a client stays
Computer:          memory, cores, network, queues of the network card
Budget:            KiB for an idle client and for an active one, processor time for a request, descriptors
Delay:             99% within ... ms at half load, ... ms for clients that were let in at 8 times the possible load
Who may be lost:   at which load clients may be refused or closed, and which ones
Recovery:          normal again ... s after the load ends, all clients back ... minutes after a restart
Never:             the process ends, data is lost, a healthy client is declared dead, ...
```

### 2. Go through the stages

Each stage is cheaper than the next one, so do not go on before it passes. Three runs at least, as the same storm lost
500 datagrams in one run and 43,000 in another.

| | Stage | How | Passes when |
| --- | --- | --- | --- |
| 1 | **One client** | Memory for an idle and a busy client, processor cycles and system calls for a request, no allocation on the hot path | Within the budget |
| 2 | **Growth** | 1,000, 10,000, 100,000 clients, then the goal. The same total load each time | The cost of a client and of a request changes by less than 10%, or you can say why |
| 3 | **Too much load** | Offer 0.5, 1, 2, 4 and 8 times what is possible | Twice the load never does less than 95% of the work before. At 8 times, 90% of what is possible is done |
| 4 | **Storms** | All connect at once, all send at once, all leave at once, restart with all clients | Nothing crashes, 95% of what begins is finished, the reserve of memory is never touched |
| 5 | **Faults** | Clients that vanish, that stop half way, lost packets, a slow disk, no descriptors, little memory, a log or collector that nobody reads | The others notice nothing. Places of lost clients are free again in time |
| 6 | **Recovery** | After stages 3 to 5, go on with normal load | Memory, delay and the number of clients are back within the profile's time |
| 7 | **Real computers** | Stages 2 to 6 again, over a real network, also on a small computer | The same limits, now measured on the whole computer |

- **Offer load at a fixed pace,** and measure delay from when a request was due. Clients that wait for an answer before
  they ask again slow down with the server, and hide exactly what stage 3 looks for.
- **Find out what is possible first,** from stage 1 or a run at full speed, or "8 times" means nothing.
- **Simulate if you can.** A protocol without sockets and clocks can run with 1,000,000 nodes on a notebook. But a
  simulator counts messages and not their cost: two changes that helped there made real computers lose 157,000 datagrams
  and more, instead of 37,000 at most.
- **Stages 1 to 6 belong in the repository,** as one command that ends with an error if a limit is missed. Check once
  that it can fail: break the service on purpose.

### 3. Do not trust the result yet

Each of these has misled us:

- **Our own clients were the limit.** Record their processor time too. A client with OpenSSL took 38 KiB, and with a
  small TLS of its own 2 KiB. One address has about 28,000 ports towards each port of the server.
- **The computer changed its clock.** Compare cycles for a request, or run old and new by turns. A notebook varied by a
  factor of 2.
- **Old binaries or results.** Build from a commit, write it into the result, and delete old results before a run.
- **One of several computers had crashed,** and the sum still looked plausible. Check all exit codes.
- **Requests without an answer** may never have arrived. Count at both ends, and look at the kernel's counters for
  drops.
- **A single good run** was luck more than once.

### 4. Do not harm the computers

- Run the service with a limit for its memory, and beside it a watchdog that ends it when the memory of the **computer**
  gets low. `MemoryMax` alone did not see 3 GiB that the kernel took.
- Watch connection tracking where other services run, stop at 200,000 entries, and wait 2 minutes before the next run.
- Look at free disk space before, and remove files, keys and changed settings afterwards.

### 5. Write the result down

In `docs/` of the service: date, commit, computers, settings, one table with a limit beside each value, what broke and
why, and what was not tested. Keep host names and addresses out of public repositories. Repeat what broke after the fix,
with the same load.

## Where our services stand

| Stage | libtribe | apsiod |
| --- | --- | --- |
| 1 One client | Done: [view sizes](https://github.com/abbyssoul/libtribe/blob/master/docs/scaling-to-1m.md#size-of-a-view), `make flood` | Done, with tools that are not in the repository |
| 2 Growth | `make scale-gates` to 100,000, by hand to 1,000,000, simulated | 500,000 idle or with small requests, by hand |
| 3 Too much load | `make scale-gates`, for joining only | **Not done.** Only clients that wait for answers were used, or all at once |
| 4 Storms | Simulated, and 100,000 real peers | By hand. 100,000 writers at once were not repeated since the server was rebuilt |
| 5 Faults | `make scale-gates`: loss, deaths, partition, churn | By hand: vanished and silent clients, full memory, slow disk |
| 6 Recovery | `make scale-gates`, after a storm of joins | By hand, once |
| 7 Real computers | 100,000 peers, by hand | By hand. Steps 4 to 6 of the rebuild only ran on one computer |

**The gap:** apsiod has no command that repeats its load tests. The programs for them were written again for each round,
lie outside the repository, and one set was deleted.

## How we got here

| | apsiod | libtribe |
| --- | --- | --- |
| **Goal at first** | Safe access to files over a network, then as fast as NFS, then 10,000 clients | Small views, for clusters of any size |
| **Goal now** | 1,000,000 clients | 1,000,000 peers in total |
| **Began with** | One thread, Asio, OpenSSL for each connection, 61 KiB for a client | A tested protocol, without sockets or clocks. With 10,000 nodes, 17 joined |
| **First large test** | 25 December 2026: 100,000 clients, and five faults. 10,000 at once: 3,798 connected | 28 December: four faults, none of which the tests with 30 nodes had shown |
| **Turning point** | The next limit was memory. A prototype of 500 lines showed 4.7 instead of 60.7 KiB, before anything was rewritten | The simulator in the repository, and then real computers, which contradicted it |
| **Ended up with** | An own Reactor, sessions without buffers, own TLS records after OpenSSL's handshake, a limit for handshakes, a guard for memory | Full nodes that make room, one entry point at a time, holders that tell each other of deaths, an index for members |
| **Result** | 5 to 7 KiB for a client. A Raspberry Pi 5 held 500,000 instead of 100,000 | 1,000,000 simulated nodes join in 60 s, 4,928 messages/s at the busiest. Deaths are found in 7 s (median, 100,000 real peers) |
| **Still open** | A real million, several threads for connections, a review of the TLS code by others | A real million, wider ids and protection against replays |

**Kept from the beginning:** no hidden allocation, fixed capacities, and threads that belong to the application. They
made it possible to count memory, and to run a million nodes in one process.

**Changed our minds:** we first said that one thread for all files would be too slow and io_uring not worth it. The
prototype refuted both. Small receive windows, a single descriptor for each file and a fixed time limit for handshakes
looked right as well, and measuring ended them.
