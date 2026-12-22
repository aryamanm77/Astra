# How ASTRA moves eight cars

ASTRA is a C program that simulates traffic. The desktop app opens at junction 12 in a fictional grid of 25 junctions. The central question is simple. When two directions want to move, which one gets the next green light?

## Follow a car

1. Two cars start on each of four roads. A lane works like a line at a shop. The first car in line gets the first chance to leave.
2. Every tenth of a second the program checks the lights and the line. The front car needs green, a clear junction and room ahead.
3. When a car enters the crossing, the program adds one to that junction's total. A car that reaches the far side heads back on its next trip.
4. The app draws the new positions and shows three counts. Once a second it records how many cars are stopped for **Trends**.

## Work through an example

Suppose eight cars are in the demo, three are stopped and the crossing count is five. If one stopped car moves through the junction and nothing else changes, the numbers become eight, two and six. Crossings count trips through the junction, so that total can grow beyond eight.

## How the lights decide

With **Fixed timer**, the signal normally stays green for the chosen number of seconds. With **Adaptive lights**, the controller also checks how many cars are in the incoming lanes and how long the front cars have waited. Both modes allow a short amber interval and an all-red interval. The model has a minimum green time and a safeguard for a long wait.

## Where to look next

Use **Learn ASTRA** for a guided example. In **More**, choose **DSA** and **FIFO** to see a lane as a line of car IDs. Choose **Route** to explore which roads connect two junctions. The city and its counts are simulated. This is a classroom example of simplified traffic rules.

The separate academic terminal program uses the same C library and retains its original scenarios. The Windows traffic demo loads only its own traffic sessions.
