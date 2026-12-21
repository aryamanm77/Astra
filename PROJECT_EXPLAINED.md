# ASTRA explained

ASTRA is a fictional smart-city simulation and a C data structures project. It models 25 junctions, directed roads, vehicles, signals, incidents, emergency units and two hospitals. The desktop view shows the state that the C program calculates. It is for learning and demonstration. It does not control real roads or receive real sensor feeds.

## The problem

Imagine an ambulance needs to reach an accident while several roads are crowded. The nearest ambulance by distance may have a slower route. The project combines a waiting list for incidents, a road map and simulated hospital capacity to demonstrate how a computer could organize that problem. Students, teachers and audiences learning about traffic can explore the ideas. Real dispatch requires verified data, safety engineering, medical oversight and much richer models.

## How one incident moves through the program

1. You select Rescue, a junction, a type and a severity, and press Report. `command()` validates the request and `report()` creates an incident record. It offers the case to a priority heap. Severity 5 receives key 0, the smallest and most urgent key.
2. Each 100 ms tick, `step()` updates the model. `dispatch()` uses the priority queue and `allocate_units()` looks for a compatible, available unit. A route search estimates cost on open directed roads. A case that cannot be served waits for retry.
3. The assigned unit follows roads in the same traffic model. Signals can consider an approaching emergency, but the unit still waits in the lane FIFO. Road closures affect subsequent route choices.
4. At a medical scene, the model seeks a reachable hospital with free unreserved capacity. A reservation is made before transport. On arrival, occupancy and admissions increase and the case is resolved.
5. `measure()` samples numbers for the dashboard. The renderer reads the `City` structure and positions the corresponding 3D objects. Animation interpolates between model updates. The renderer does not decide who gets a bed.

The sequence takes multiple ticks. A heap entry may be assigned on the next tick, so pause before reporting if you want to observe it. The operation log contains selected events. It is not a complete recording of every internal instruction.

## Generated data

`init()` starts a reproducible pseudo-random sequence from a seed. C code uses that sequence for starting traffic and later arrivals. A fixed seed, preset and recorded commands enable replay for the same implementation. Sensors sample simulated lane occupancy. None of the traffic, people, patients or incidents are real.

## What the buttons do

| Control | What you see | What happens in C |
|---|---|---|
| Pause / Run or Space | The clock stops or resumes | The main loop stops or resumes calling `step()` |
| Step or period | One small update | One `step()` advances 0.1 simulated seconds |
| Reset | A fresh preset begins | `init()` resets the City and seeded state |
| Traffic | Signal and road controls | `command()` validates edits; the next tick applies model rules |
| Rescue / Report | A new simulated incident | `report()` creates a case and offers it to the pending heap |
| Hospitals | Bed counts and controls | Commands change capacity or discharge a simulated occupant |
| Route | A road path and cost | `route()` searches the graph; a directed closure is skipped |
| Trends / Export | Statistics and files | `export_results()` writes CSV, JSON and text in the working folder |
| DSA / Practice copy | A separate sandbox | Operations apply to a second City instead of the live City |
| Build / Save session | A replay file | `snapshot()` writes the seed, preset, tick and edits |
| Talk | Guided topics | Presentation reads the same model and bundled C listings |
| Learn ASTRA or G | Lessons, live records and practice | The learning panel reads existing state and the event ring |

## Important limits

Each direction has one FIFO, not separate turning lanes. Crossings and vehicle positions are approximations. Junction occupancy uses a timer. Simulated sensors are aggregate lane counts. Buildings and vehicles are stylized, and frame rate depends on the GPU. The BST is unbalanced. The log holds 512 selected operations and can wrap. Replay in Learn browses records and does not reverse the simulation. This application must not be used for actual traffic, medical or emergency decisions.
