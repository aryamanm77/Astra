# Engineering notes

## Module boundaries

The two application entry points link the same static core. Read include/ds.h for reusable containers and include/city.h for model semantics. include/view.h belongs to the graphical build. Inputs are integers in the core. World units are metres and speeds are metres per second. Tick 10 equals one simulated second.

| Module | Interface and ownership |
|---|---|
| src/ds.c | Bounded arrays, FIFO, binary min-heap, stack, linked registry, hash index and BST. No per-node allocation. |
| src/algorithms.c | Graph mutation, reachability, sorting, shortest paths and optional trace output. Borrowed graphs are read-only during searches. |
| src/city.c | init resets all fields. step advances one tick. command validates and appends successful edits. measure samples the current fleet. |
| src/traffic.c | spawn and retire coordinate handles and lanes. signals decides permissions. traffic advances each handle once. |
| src/response.c | report creates cases. allocate_units checks compatibility and cost. dispatch manages the scene and admission. people handles walks and shelter selection. |
| src/io.c | snapshot and restore serialize an event-sourced state. The temporary City is committed only when the full input validates. export_results writes reports. |
| src/main.c, src/input.c | Own the live and practice City values and the window. One main-thread GLFW callback chain retains short presses and forwards them to Raylib. It clears before the next input poll. |
| src/world.c, src/render.c | Upload batched district geometry once. Render the last complete state with fractional motion. The renderer obtains intended turns from the same route routine. |
| src/ui.c | Immediate-mode interface, inspectors, charts, practice copy, presentation and source browser. No external data feeds. |

## Ordering and complexity

- The active list uses one-based handles into 256 slots. A Link contains previous, next, left and right handles. The fleet owns IDs. Tree deletion grafts a subtree without moving another vehicle. add and drop can cost O(n) even though splicing a known link is constant time.
- Linear probing uses multiplicative hashing, 521 buckets and tombstones. Load factor is fleet.n divided by 521. Empty slot 0 stops a probe. A tombstone -1 keeps probing. Tests repeat 10,000 insert and delete cycles.
- Lanes contain handles. Checking space uses the last slot. The current implementation scans the local queue for a vehicle's predecessor. It never scans the entire fleet for each predecessor. A three-second junction lock approximates physical clearance.
- The signal pressure for each incoming lane is four times its size plus the head vehicle's accumulated waiting ticks divided by 20. A competing direction waiting 30 seconds receives preference. The controller can also serve a pedestrian request or emergency. Fixed, adaptive and preferred-direction modes share amber and all-red transitions. Sensor failure activates a timer fallback.
- Each road has a length, speed, occupancy, closure flag, additional penalty and adjacency link. Costs update each simulated second and after configuration edits. The formula in ticks is floor(1000 / speed) + 12 times lane count + added penalty + 9 times weather index.
- A binary heap supports stable priority (5 minus severity, then sequence). Weighted search offers a new entry for an improvement and skips duplicates after settlement. At most E+1 heap entries are needed for this graph. The queue and heap capacities exceed this bound. The distance phase costs O((V+E) log E) with O(V+E) storage. Materializing the path by front insertion or copying the teaching trace adds up to O(V squared). Unreachable returns INF and an empty path.
- Patient admission requires occupied + reserved below capacity. Successful transport converts one reservation into one occupied bed. Scheduled walk-ins use the remaining unreserved beds. A periodic simulated discharge and operator discharge can restore capacity.
- Buses enter at J5 every 30 seconds and continue through J12 to J19. They occupy the same model lanes, board up to 30 riders and dwell for 25 ticks. Passive sensors sample outbound occupancy every 10 ticks into 60-element histories.

## Metric definitions

Active fleet includes staged vehicles. The stopped sample counts vehicles on roads below 0.1 m/s. Waiting time accumulates stopped ticks and unsuccessful attempts to enter a lane. Mean active wait uses all registered vehicles as its denominator. Trip time runs from registration through removal at a completed destination. Manual deletion does not count. Emergency response time ends at scene arrival. Resolution includes service and any patient transport. Throughput counts junction crossings, including successive crossings by the same vehicle. Rankings sort the key 100 times lane size plus edge ID. A failure pauses that sensor's sample history. The event ring holds 512 operations, while chart history covers 120 seconds.

## File formats

ASTRA1 is a local ASCII replay. The header contains ASTRA1, unsigned seed, preset 0–9, final tick and edit count, separated by single spaces. Each subsequent line contains tick, Action enum number and three nonnegative operands in command argument order. Timings are nondecreasing. The reader checks field count, numeric bounds, command validity, trailing data and line length. Limits are 360,000 ticks and 1,024 edits. Larger sessions still simulate but cannot save beyond the tick limit. The saved data excludes camera, UI and practice state. A different simulation version may replay differently.

PREF1 contains the quality index, reduced-motion flag, overlay flag and optional resolution mode (0 Auto, 1 Full, 2 Eco). A report export contains the directed roads, recent operations, a versioned JSON summary and a text summary. IDs belong to the simulation. There is no identity database.

## Rendering and timing

See the [renderer implementation and benchmark notes](rendering.md) for the current GPU passes, fallback paths, capture checks and hardware limitations. The original implementation used a single material per static mesh. The upgraded renderer shares geometry between the district, shadow and reflection passes and uses reusable vehicle meshes in src/vehicles.c. The shared C model is unchanged.

The renderer records a bounding box for each mesh before freeing the CPU vertex arrays. Each frame it skips batches beyond the distance budget or entirely outside one clip plane. Auto samples frame time over 1.5 seconds at full size and four seconds in Eco. The distinct thresholds avoid switching every frame. The renderer reuses one offscreen target in Eco and recreates it on a size change. Full resolution remains available on drivers without framebuffer support. The interface is drawn after scaling. All modes use the same simulation ticks.

Run `ASTRA.exe --capture` from a disposable copy of the package to repeat the graphics check. It writes PNGs in the working directory and exits. Each timed interval covers 50 frames at 1280 by 720 in the Performance preset. Both start at the same Morning rush state with a fixed simulation delta of 1/30 second per frame. The reported rate uses elapsed wall time. Capturing the PNG happens after timing. The Setup panel displays an exponentially smoothed moving average of frame time, so instantaneous panel values can differ from the measured interval.

## Control flow

```mermaid
flowchart TD
    A[Validate command] --> B[Generate arrivals and service requests]
    B --> C[Rank incidents in a stable heap]
    C --> D{Reachable compatible unit?}
    D -- No --> E[Retain request for retry]
    D -- Yes --> F[Assign once and search open roads]
    F --> G[Request green and wait in physical FIFO]
    G --> H{At destination?}
    H -- No --> F
    H -- Yes --> I{Patient transport?}
    I -- Yes --> J{Reachable bed available?}
    J -- No --> K[Hold at scene]
    K --> J
    J -- Yes --> L[Reserve bed and transport]
    L --> M[Admit patient]
    I -- No --> N[Complete service]
    M --> O[Release unit]
    N --> O
    O --> P[Update metrics and publish frame]
    E --> P
```

The flowchart condenses repeated ticks. The engine updates already assigned incidents before traffic advances each tick. Arrival is recognized at the next dispatch pass.

## Model boundaries

This educational model has fixed limits of 256 registry slots, 48 case slots and 64 people. A completed case slot can be reused. A single directed queue represents each painted carriageway. Distinct turn lanes, vehicle dimensions in crossings, pedestrian paths at corners, buses and emergency staging are approximations. Vehicles can overlap visually when multiple units stage at one junction. Complete network isolation can strand active trips until a link opens. The graph controls movement between junctions while staging and final placement use visual offsets. No clinical, fire-science or engineering safety inference should be made from the results.
