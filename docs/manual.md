# ASTRA desktop controls

Start with the [beginner guide](../BEGINNER_GUIDE.md). All numbers come from a fictional simulation.

| Area | What to do |
|---|---|
| Home | Watch the lights and three counters. Click the lights to open Traffic. |
| Traffic | Select Adaptive lights or Fixed timer. A car count starts a fresh run in adaptive mode. |
| Trends | Read up to two minutes of stopped-car counts. Export replaces traffic.csv, events.csv, summary.json and summary.txt in the working directory. The exported crossing total always refers to junction 12. |
| Talk | Navigate six topics with the arrows. Run demonstration resets the city. Notes and C source are optional. |
| Setup | Adjust graphics, weather, labels and motion. The app saves quality, scale, labels and reduced motion on exit. |
| More | Show Cars, Route, DSA, Save and Log. Use Less to collapse them. |
| Cars | Find a car by ID, follow it, add a car or remove it. These edits can change the starting count. |
| Route | Choose endpoints, view the route and try closing a directed road. Inspect graph opens the search steps. |
| DSA | Choose FIFO to read a lane in arrival order. Heap shows route candidates. Practice copy keeps experiments separate from live traffic. |
| Save | Save replaces session.ast. Load replays a traffic session and pauses. Undo reverses the last configuration change. |
| Log | Scroll through the most recent 512 operations. Replay in Learn shows past records without reversing the simulation. |

In Setup, cycle **Sun shadows** through Crisp, Filtered and Soft. Low disables shadow mapping. Use Balanced or higher for reflected facades on wet roads. Try Ultra or Cinematic for a floating-point district buffer on compatible drivers. The filter choice lasts for this session. The street camera faces the nearest grid axis. In full view, move the pointer to the upper-right corner for Restore UI or press H.

## Keyboard and mouse

| Input | Effect |
|---|---|
| Space, period, R | Pause or resume, single tick, restart preset |
| Right drag, wheel | Orbit and zoom |
| WASD or middle drag | Move the camera target |
| C | Cycle orbit, top view, isometric, street, vehicle and cinematic cameras. Select a car before following. |
| Home, B, V | Restore initial camera, store one view, recall it |
| H, O | Hide controls, toggle labels and route arrows |
| G | Toggle guided learning |
| F, L, P | Find vehicle by numeric ID, open laboratory, toggle presentation |
| F9, F11 | Write astra-view.png, toggle borderless fullscreen |
| Esc | Close search or return to the overview |
| 1x button | Cycle 1x, 2x, 4x and 8x |

## Troubleshooting

- For slow rendering choose Low or Performance in Setup. Eco draws the city at 70% scale and keeps text at full resolution.
- Press Home to restore the initial camera. Press H to restore the controls.
- Sessions require a writable folder. Traffic replays support up to 1,024 edits and 360,000 ticks. Earlier full-city recordings belong to the academic program.
- If a route disappears, reopen the road you closed. Press Reset to start the selected example again.
