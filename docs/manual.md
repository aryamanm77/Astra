# Operator guide

## Navigation

| Area | Controls and effect |
|---|---|
| Home | Click a map dot to focus a junction. Click a nearby vehicle to inspect its ID. The arrow colour reflects permission for the head vehicle's axis. Local spacing or clearance can still delay it. Select the signal panel to edit timing. |
| City | Find a registered ID, follow it, add a car to the Route destination or remove an unassigned vehicle. The inspector falls back to the first current vehicle if the selected ID has left. |
| Traffic | Choose the junction, policy, green time, arrival rate, directed road and added cost. Mode is district-wide. Manual EW and NS request a preferred direction subject to safety and wait rules. |
| Rescue | Choose accident, medical, building fire, obstruction or flood. Set severity from 1 to 5. Select a junction by number or click the ground in the viewport. Report the event. Add units at the chosen location. Select a case to focus it. |
| Hospitals | Review capacity at J6 and J18. Reduce or expand beds, discharge one simulated occupant, or locate a hospital. Occupied or reserved capacity cannot be removed. |
| Fire and rescue, Evacuation | These tabs open the incident editor with a fire or flood selected. Evacuation adds reachability and shelter totals. |
| Route | Set origin and destination. Compare the 100 m link distances with dynamic costs. Frame district for the overhead view. Closing a road affects only its listed direction. Use Inspect graph to step through the weighted search. |
| Sensors, Transit | Select a junction to fail or restore its outbound counter. Review the last 60 successful samples. Transit displays the passenger queues for J5, J12 and J19. |
| Trends | Inspect active waits, completed trips and the busiest directed lanes. Export writes traffic.csv, events.csv, summary.json and summary.txt in the working folder. Existing exports of those names are replaced. |
| DSA | Freeze the city before stepping a search. Switch Live engine to Practice copy for independent heap, list, tree, array and patient FIFO edits. Step tick uses the selected model. The top bar always controls the live model. |
| Build | Cycle the ten presets. Set a seed and restart to apply it. Rate is a percent chance per simulated second. Zero duration means continuous operation. Undo reverses a configuration edit. Save session replaces session.ast. Loading validates the recorded run, replays it and pauses. |
| Log | Scroll in the right panel to browse recent operations. Logs wrap after 512 entries. |
| Talk | Use left/right to navigate 22 topics, Run demonstration to reset into a related case, Notes for timing and C source for the bundled listings. Scroll to read source. Return with P after the laboratory demonstration. |
| Setup | Change graphics, 3D scale, weather, start hour, camera sensitivity, labels and reduced motion. Closing the app saves quality, scale mode, labels and reduced motion to settings.ast. |

Open any inspector such as Traffic to access the extra service tabs above the viewport. The home history chart shows at most two simulated minutes. Early in a run it has only a few points. Hover to see a sample. Response capacity shows available units or unreserved beds divided by total capacity.

In Setup, cycle **Sun shadows** through Crisp, Filtered and Soft. Low disables shadow mapping. Use Balanced or higher for reflected facades on wet roads. Try Ultra or Cinematic for a floating-point district buffer on compatible drivers. The filter choice lasts for this session. The street camera faces the nearest grid axis. In full view, move the pointer to the upper-right corner for Restore UI or press H.

## Keyboard and mouse

| Input | Effect |
|---|---|
| Space, period, R | Pause or resume, single tick, restart preset |
| Right drag, wheel | Orbit and zoom |
| WASD or middle drag | Move the camera target |
| C | Cycle orbit, top view, isometric, street, vehicle, cinematic and incident cameras. Select a vehicle or case before following. |
| Home, B, V | Restore initial camera, store one view, recall it |
| H, O | Hide controls, toggle labels and route arrows |
| F, L, P | Find vehicle by numeric ID, open laboratory, toggle presentation |
| F9, F11 | Write astra-view.png, toggle borderless fullscreen |
| Esc | Close search or return to the overview |
| 1x button | Cycle 1x, 2x, 4x and 8x |

## Laboratory

The array tab starts from lane counts. Choose a method and sort a frozen copy. The trace keeps the first 256 recorded comparisons and swaps. Select Live to discard the sorted view. In Practice, insert a value or remove the first item and search by value. FIFO toggles between a lane and J6's waiting patients. The graph displays a representative directed cost per link, a highlighted path and outgoing tentative values for the selected search step. The operation inspector reads a separate event ring. Its two numbers show the operation's counts, values or endpoints. Replay moves through those events and does not rewind the live city.

## Troubleshooting

- **Blank window or shader failure.** Start from the extracted folder, confirm the shader and font files are present, and check for a working OpenGL driver. A failed custom shader falls back to basic material colours. For a GPU-free demonstration use academic.exe.
- **Slow rendering.** Choose Low or Performance and try Eco under 3D scale. Eco draws the city at 70% of the window width and height, keeping text at full resolution. Auto switches to Eco when performance stays below 26 FPS and returns to full size above 53 FPS. Full keeps the city at native resolution. If scaling is unavailable, use a smaller window and move closer. Large overhead views draw more geometry. Frame rate varies with load.
- **Empty dispatch heap.** A suitable unit can leave the heap in one tick. Pause before reporting, or use the practice heap.
- **No route or no beds.** Reopen the affected directed roads or add capacity. Units wait if there is no reachable destination. Disabling automatic incidents does not cancel existing cases.
- **Unexpected camera position.** Press Home. A foreground block can disappear to keep the central intersection visible.
- **Save fails.** Use a writable directory. Replays support at most 1,024 edits and 360,000 ticks. Reset for another run. A preset is numbered 01 through 10 in the editor and 00 through 09 on disk.
- **Presentation source empty.** Scroll upward and keep src beside the executable. An editor may retain a previous page's scroll offset.
