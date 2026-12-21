# Evaluation guide

## Faculty traceability matrix

The report section numbers refer to the printed headings. Test names match CTest. The interactive demonstration and explanations require a presenter. Automated checks cover the underlying behavior.

| Faculty requirement | Working feature | C file and function | Structure | Check | Demonstration | Report |
|---|---|---|---|---|---|---|
| 1. Select a real-time DSA application | Clocked traffic and dispatch | src/city.c, step | Arrays, graph, queues | scenario_tests | Run Morning rush and pause at a queue | 1–3 |
| 2. Identify a real-world problem | Road closure during a medical trip | src/response.c, report and dispatch | Incident array, heap | integration | Explain the R20 detour | 1, 8 |
| 3. Design a solution | Reachable ambulance, route and bed | src/response.c, allocate_units and dispatch. src/algorithms.c, route | List, weighted graph, heap, hospital array | integration | Report a crash and observe unit release | 2–4 |
| 4. Implement in C | Desktop and terminal share one core | src/main.c, main. cli/main.c, run | City, Registry | academic_demo, scenario_tests | Run the desktop client and terminal | 2, 5 |
| 5a. Insert | Vehicle and FIFO admission | src/ds.c, insert, add and enqueue | Array, list, BST, FIFO | structures, academic_demo | Enter 1 1 9 and 4 800 | 5–6 |
| 5b. Delete | Remove from the lane and indexes | src/traffic.c, retire. src/ds.c, drop, erase and dequeue | FIFO, array, list, hash, BST | structures, integration | Delete the inserted ID, then option 5 | 5–6 |
| 5c. Search | ID lookup, binary and linear search | src/ds.c, bst, lookup and find | BST, hash, array | structures, scenario_tests | Enter 3 188 before deleting | 3, 5–6 |
| 5d. Sort | Rank lane occupancy and compare five methods | src/algorithms.c, sort and divide. src/city.c, measure | Arrays | structures | Enter 12 3 and compare the array trace | 3, 5 |
| 5e. Traverse | List, tree and graph traversal | src/ds.c, walk. src/algorithms.c, explore. cli/main.c, run | Doubly linked list, BST, stack, queue, graph | structures | Options 7, 9 and 10 | 3–6 |
| 6. Prepare a project report | Problem, methods, flowcharts, source, examples, evidence and conclusion | src/ds.c, enqueue. src/algorithms.c, route | Queue and graph | academic_demo plus document review | Compare page 10 against benchmarks/academic.txt | 1–10 |
| 7. Demonstrate the application | Native presentation and GPU-free menu | src/ui.c, talk. cli/main.c, main | Shared simulation state | academic_demo, integration, captured presentation | Follow the timed script below | 6–8 |
| 8. Explain the implementation | Practice mode, operation history and source viewer | src/ui.c, laboratory and talk | Event ring, search trace, heap | structures, scenario_tests, inspection | Show a heap extraction and a relaxation | 3–5, 7–9 |

## Nine-minute presentation

Use Talk or P. The 22 topics have previous and next controls. Each Run demonstration starts a fresh preset. Leave a demonstration running by advancing without pressing Run again. The following timing is a rehearsal target.

| Time | Topics | Presentation cue |
|---|---|---|
| 0:00–1:00 | 1–5 | Introduce the fictional district. Ask what happens if a road closes after an ambulance starts. Explain the baseline timer. |
| 1:00–2:00 | 6–9 | Explain the shared City, the 100 ms clock and the difference between a FIFO and a heap. Use C source to identify step. |
| 2:00–3:15 | 10–13 | Run normal traffic, then rush hour. Close Talk temporarily with P. Click Traffic. Explain the green time and EW/NS demand. Return with P. |
| 3:15–4:45 | 14–16 | Run the medical scenario. Show the route. Pause and close one downstream edge in Traffic. Describe why the current lane drains. Reopen it. |
| 4:45–5:45 | 17–18 | Start Bed shortage. Add a bed at South General. Run the fire scenario and describe the bounded heat counter. |
| 5:45–7:25 | 19 | Run the laboratory demonstration. Pause. Choose Heap and switch to Practice copy. Show the lowest key and step a tick. In Graph inspect predecessor updates. Return with P. |
| 7:25–8:25 | 20 | Explain the measured 636 and 639 completed journeys, and nine versus eight resolved incidents. Distinguish active wait from total travel time. |
| 8:25–9:00 | 21–22 | Explain the single queue per direction, report one limitation of the tree and summarize why a bed must be reserved. |

For a longer technical defence, add five minutes tracing the queue and BST operations below. Spend another three minutes walking through the route loop and two minutes demonstrating invalid input and the sanitizer log. Use the separate 12-slide PowerPoint for a shorter illustrated explanation with speaker notes.

## GPU-free walkthrough

Start a fresh academic.exe with no file argument. Type each line separately. The new ID is 188 in the supplied default run. If the starting state changes, use the printed ID.

```text
1 1 9
3 188
7
9 0
9 1
9 2
2 188
4 800
5
8 80
8 -1
10 6 0
10 6 1
11 6 2
12 3
6 2 5
14 1
13 7
16 20 1
11 7 2
15 0 14
14 1200
15 0 14
18
0
```

The scripted --demo uses a shorter sequence. See benchmarks/academic.txt for its exact transcript. For the isolated R20 test with background arrivals and incidents disabled, run the integration target. The scripted demonstration leaves them enabled.

## Viva questions and answers

1. **Why use a FIFO for vehicles?** A new vehicle must join behind the vehicle already waiting. Only the front can cross, even if the vehicle behind is an ambulance.
2. **How is a full ring different from an empty one?** Store the number of items. The rear slot for the next insertion is (front + count) modulo capacity. Check count before indexing.
3. **How are ties resolved in the heap?** The lower key wins. Equal keys compare increasing insertion sequence. The scheduler retries requests it could not serve in extraction order.
4. **What if the highest-priority incident has no unit?** Save it for retry and continue examining other requests. A fire can still receive an engine when all ambulances are busy.
5. **Why not use BFS for fastest travel?** BFS minimizes edge count. Equal-length roads have different congestion penalties, so the least-cost trip may use more edges.
6. **What happens if a road closes mid-trip?** New route searches skip that directed edge. Existing vehicles drain it and choose their next hop at the junction.
7. **How does the implementation avoid duplicate assignment?** Each active case owns one unit slot. Allocation skips any unit with a nonzero incident field. Deletion of assigned units is rejected.
8. **Why keep a hash table and a BST?** Hashing gives direct ID lookup under light load. The tree gives ordered traversal, exposes the search path and demonstrates degeneration with sequential keys.
9. **Can undo reverse a collision?** Undo changes configuration only. A saved replay reconstructs a run from its seed and timed edits.
10. **What does the experiment prove?** It reproduces a particular workload. Several independent seeds and a richer motion model would be needed before drawing general conclusions.
11. **Why is a negative edge invalid?** A later path through a negative edge could improve a vertex already settled by Dijkstra. ASTRA rejects negative weights.
12. **What is the role of the stack in DFS?** It expands the last discovered pending vertex first. A visited array prevents repeat discovery.
