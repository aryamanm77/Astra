# Viva questions

Answer each statement True or False, then explain why. These are based on the implemented model.

1. **ASTRA uses real traffic cameras.**  
   False. The district and its sensor counts are simulated.

2. **ASTRA can help demonstrate traffic and emergency algorithms.**  
   True. The model links signals, routing, units and beds.

3. **ASTRA is safe for real emergency dispatch.**  
   False. It is an educational simulation and has simplified rules.

4. **The city advances in fixed 0.1-second ticks.**  
   True. HZ is 10, so each simulation step represents 100 ms.

5. **A seed helps repeat the same starting conditions.**  
   True. The same seed and commands produce a repeatable model run.

6. **The city graph has 25 junctions.**  
   True. N is 25 in include/ds.h.

7. **Each road connection works in both directions automatically.**  
   False. Each directed road is a separate graph edge.

8. **A closed road is skipped by new route searches.**  
   True. The route function ignores edges with the closed flag.

9. **Traffic already on a closed road can drain.**  
   True. The model permits existing lane occupants to leave.

10. **Changing a traffic signal happens instantly without clearance.**  
   False. Amber and all-red phases separate green directions.

11. **A FIFO serves the earliest arrival first.**  
   True. The front is removed before later entries.

12. **A stack removes the most recently pushed item.**  
   True. Push and pop act at the same end.

13. **The heap gives lower keys higher priority.**  
   True. The before comparison orders lower keys first.

14. **Equal-priority incidents use arrival order.**  
   True. The heap compares increasing sequence numbers for ties.

15. **Dijkstra requires nonnegative route weights.**  
   True. Settled shortest distances rely on nonnegative edge costs.

16. **BFS minimizes weighted travel cost on every graph.**  
   False. BFS minimizes the number of edges in an unweighted graph.

17. **DFS uses a stack in ASTRA.**  
   True. explore uses an array as a stack when dfs is true.

18. **Dijkstra always chooses the route with the fewest roads.**  
   False. It minimizes the chosen nonnegative weight, which can include congestion.

19. **An array supports direct indexing.**  
   True. An element can be accessed by its position.

20. **Inserting at the front of an array can shift other values.**  
   True. insert uses memmove to make space.

21. **A queue in ASTRA can hold more than 256 entries.**  
   False. Its fixed capacity CAP is 256.

22. **Removing the front of the circular queue shifts all entries.**  
   False. dequeue advances the front index modulo CAP.

23. **Searching the hash table handles deleted slots.**  
   True. Tombstones keep later collisions reachable.

24. **The binary search tree is automatically balanced.**  
   False. Its height can grow to n for ordered IDs.

25. **Inorder traversal visits BST IDs in ascending order.**  
   True. It visits left subtree, node and then right subtree.

26. **A linked-list handle is a pointer to unrelated heap memory.**  
   False. ASTRA uses one-based indexes into a fixed slot array.

27. **Vehicle removal updates its lane and registry.**  
   True. retire removes the lane entry and then drops the registry ID.

28. **Assigned emergency vehicles may be deleted immediately.**  
   False. retire rejects a vehicle with an active incident.

29. **A heap insertion always takes linear time.**  
   False. Heap insertion takes O(log n) in the worst case.

30. **Rekey searches the heap for an incident ID.**  
   True. The current implementation searches before restoring heap order.

31. **Selection sort is one of the included sorting methods.**  
   True. The laboratory also offers bubble, insertion, merge and quick sort.

32. **Quick sort has O(n log n) worst-case time here.**  
   False. This implementation can take O(n squared) on unfavorable inputs.

33. **Merge sort uses a temporary array.**  
   True. divide merges into a bounded temporary array.

34. **The graph stores outgoing adjacency links.**  
   True. Each road links to the next outgoing edge.

35. **Dijkstra uses a priority heap for its frontier.**  
   True. route offers tentative distances and extracts the minimum.

36. **A zero result from add always means a valid slot.**  
   False. Registry handles start at one, and zero indicates failure.

37. **The live city and CLI use separate unrelated algorithms.**  
   False. Both executables link the same C core.

38. **The 3D renderer is the authoritative traffic controller.**  
   False. The C simulation updates state and the renderer reads it.

39. **Space pauses or resumes the simulation.**  
   True. The top-bar Pause button provides the same control.

40. **The period key advances one simulation tick.**  
   True. It pauses and calls step once.

41. **The graph lab can show Dijkstra search steps.**  
   True. It displays settled nodes, tentative distances and predecessor data.

42. **Practice changes always modify the live city.**  
   False. Practice copy is a separate City value.

43. **The operation log stores every detail of every tick.**  
   False. It records selected operations in a bounded ring.

44. **Replaying logged operations rewinds the live simulation.**  
   False. The inspector moves through recorded events without rewinding state.

45. **A hospital bed can be reserved before transport.**  
   True. Reservation prevents another case from taking that capacity.

46. **The hospital admission converts a reservation to occupancy.**  
   True. Arrival decreases reservations and increases used beds.

47. **One ambulance can be assigned to two incidents at once.**  
   False. Allocation skips a unit with a nonzero incident field.

48. **A failed sensor makes the signal controller use a timer fallback.**  
   True. The controller chooses its timer branch when that sensor fails.

49. **An unreachable route returns INF and an empty path.**  
   True. route reports the sentinel when no route can be constructed.

50. **Saving a session records every screen pixel.**  
   False. The replay stores a seed, preset, final tick and timed edits.

51. **Undo restores the entire city to an earlier moment.**  
   False. The stack reverses configuration edits, not every simulation event.

52. **The model guarantees collision-free realistic vehicle geometry.**  
   False. Traffic uses simplified lane and junction approximations.

53. **A simulated count should be treated as a real-world measurement.**  
   False. All counts originate from the local fictional model.

54. **Tests prove the system works on every GPU and operating system.**  
   False. The provided test evidence has specific platform and coverage limits.

55. **The route cost includes weather and lane occupancy.**  
   True. costs adds terms for occupancy, extra penalty and weather.

56. **A person waiting at a junction can request a walking phase.**  
   True. people sets a request and the controller later serves WALK.

57. **An empty queue returns minus one on dequeue.**  
   True. dequeue returns -1 when the queue contains no items.

58. **Every algorithm operation allocates a new node from the heap.**  
   False. The central containers use bounded arrays and slot pools.

59. **Severity five is more urgent than severity one.**  
   True. The scheduler uses 5 minus severity as the heap key.

60. **A closed road always cancels all incidents.**  
   False. It affects route choice and can make destinations unreachable.

