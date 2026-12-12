# distributed_system: A Raft Consensus Simulator in C++

A from-scratch implementation of the [Raft](https://raft.github.io/) consensus algorithm in C++17, built on a deterministic single-process simulator. The engine emits a JSON snapshot of the cluster after every step, so a JavaScript visualizer (planned) can replay elections and log replication as an animated diagram.

> **Status:** work in progress. Leader election is implemented and tested. Log replication and the visualizer are next. See the [Roadmap](#roadmap).

## Why this project

Consensus algorithms are hard to understand from the paper alone, and hard to debug on real networks. This project makes the behavior visible and reproducible:

- **Deterministic.** Time is a manual tick counter, not wall-clock time, so a scenario can be replayed and stepped through.
- **Testable.** Hard cases, such as a split vote, are forced on purpose and checked by tests.
- **Observable.** Every state change can be exported as JSON for a separate UI.

## Architecture

```mermaid
flowchart LR
    subgraph Engine["C++ engine"]
        VC[VirtualClock] --> RN[RaftNode]
        MQ[MessageQueue] --> RN
        RN --> N[Node state]
        RN --> SER[MessageSerializer]
    end
    SER -- "cluster_update JSON" --> JS["JS visualizer (planned)"]
    NET["TcpServer / TcpClient (not wired yet)"] -.-> MQ
```

| Component | Responsibility |
|---|---|
| `Node` | State (`Follower`, `Candidate`, `Leader`, `Down`), term, election timeout |
| `RaftNode` | Election logic: starting elections, handling `RequestVote`, counting votes |
| `VirtualClock` | Manual integer tick counter (`tick`, `now`, `reset`) |
| `MessageQueue` | Hand-written FIFO queue of messages |
| `MessageSerializer` | JSON for messages and for cluster snapshots |
| `TcpServer` / `TcpClient` | Length-prefixed TCP framing, for a future real-network mode |

## How the election works

```mermaid
sequenceDiagram
    participant F as Follower (timer expires)
    participant P as Peers
    F->>F: become Candidate, term + 1, vote for self
    F->>P: RequestVote(term, candidateID)
    P-->>F: RequestVoteReply(term, voteGranted)
    Note over F: majority reached, become Leader
```

1. A follower whose randomized election timeout (5 to 10 ticks) expires becomes a candidate, increments its term and votes for itself.
2. It sends `RequestVote` to every peer.
3. A peer grants its vote only if the request's term is not older than its own and it has not already voted for someone else in that term. Granting a vote resets the peer's election timer.
4. A candidate that collects a majority (`totalNodes / 2 + 1`) becomes leader. Replies from older terms are ignored, and a reply with a newer term sends the candidate back to follower.
5. If votes are split and nobody reaches a majority, the timers expire again and a new election starts in a higher term.

## Design decisions

- **Virtual clock instead of real timers.** Makes every run reproducible and lets tests force exact interleavings.
- **JSON as the boundary between engine and UI.** The engine knows nothing about the visualizer. Each step produces one self-describing `cluster_update` document.
- **Length-prefixed framing for TCP.** A 4-byte length header (`htonl`) before each JSON payload avoids the ambiguity of delimiter-based parsing.
- **Strict JSON reads.** Deserialization uses `at()` instead of `operator[]`, so a malformed message throws instead of silently producing defaults.
- **Dependencies kept out of headers.** `nlohmann/json` is included only in `.cpp` files, which keeps compile times down and the public headers clean.

## Getting started

Requirements: Linux (developed on Ubuntu), a C++17 compiler, CMake 3.14 or newer.

```bash
sudo apt install build-essential cmake nlohmann-json3-dev libgtest-dev
```

Build:

```bash
cmake -S . -B build
cmake --build build
```

Run the unit tests:

```bash
cd build && ctest
```

Run the demos:

```bash
./build/raft_sim
./build/split_vote_demo
```

`split_vote_demo` runs four nodes (majority is 3) and forces a real split vote: nodes 1 and 2 both become candidates and each collects two votes. It then lets the clock run until a new election produces a leader. The winner and tick vary because timeouts are randomized:

```
--- Forcing a split vote between Node 1 and Node 2 ---
Node 1 term=1 won=0
Node 2 term=1 won=0
Node 3 term=1 won=0
Node 4 term=1 won=0
OK: split vote, no leader after the first round

--- Running main loop to resolve the split vote ---
[tick 6] Node 2 timed out, starting election (term 2)
[tick 6] Node 2 WON the election! Now Leader (term 2)
```

## Cluster snapshot format

`makeClusterSnapshot(nodes, event, tick)` returns one JSON document per step. The visualizer will read this stream.

```json
{
  "type": "cluster_update",
  "event": "leader_elected",
  "tick": 7,
  "cluster_state": {
    "total_node": 3,
    "leader_id": 3,
    "current_term": 7
  },
  "nodes": [
    { "id": 1, "ip": "192.34.1.10", "port": 8080, "state": "follower", "term": 7 },
    { "id": 3, "ip": "192.34.1.12", "port": 8080, "state": "leader",   "term": 7 }
  ]
}
```

`leader_id` is `null` when the cluster has no leader. The schema example lives in `src/Protocol/message_schema.json`.

## Project structure

```
.
├── CMakeLists.txt
├── include/
│   ├── Node/       Node.h, VirtualClock.h
│   ├── Protocol/   Message.h, MessageQueue.h, MessageSerializer.h, LogEntry.h
│   ├── Raft/       RaftNode.h, RaftLog.h
│   └── Network/    TcpServer.h, TcpClient.h
├── src/            implementations, main.cpp, message_schema.json
└── Tests/          GoogleTest unit tests and the split-vote demo
```

## Roadmap

- [x] **Phase 0: Design.** Message types (`RequestVote`, `RequestVoteReply`, `AppendEntries`, `AppendEntriesReply`), node structure, JSON format.
- [x] **Phase 1: Core simulation.** Node state machine with three roles, message queue, virtual clock, manual terminal test.
- [ ] **Phase 2: Leader election.** `RequestVote` and vote counting, split-vote handling and re-election, JSON output per step. *Logic done; final test cleanup in progress.*
- [ ] **Phase 3: Log replication.** `AppendEntries`, follower log updates, heartbeats, commit index with majority acknowledgement.
- [ ] **Phase 4: JavaScript visualizer.** Nodes as SVG circles, JSON reader with state colors, animated messages between nodes. Can run in parallel with phases 2 and 3.
- [ ] **Phase 5: Interactive controls.** Play, pause and step buttons, speed control, node failure and network partition by click.
- [ ] **Phase 6: Polish.** Architecture write-up, demo GIF of the visualizer, release.

## Known limitations

- No heartbeats yet, so a leader is replaced after a few ticks. This is expected until phase 3.
- The "candidate's log is at least as up to date" check on votes (`lastLogIndex`, `lastLogTerm`) is not enforced yet.
- Votes are counted per reply, not tracked per voter.
- The TCP layer exists, but the simulator still delivers messages in-process.

## References

- Diego Ongaro and John Ousterhout, [In Search of an Understandable Consensus Algorithm](https://raft.github.io/raft.pdf)
- [The Secret Lives of Data: Raft visualization](http://thesecretlivesofdata.com/raft/)