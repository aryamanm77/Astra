# Follow one car through the C code

Begin at junction 12. Pick a car on the road from junction 11. The code represents that road as a queue. Its first entry identifies the car that gets the next chance to cross.

## Reading the notation

A pointer gives a function access to an existing object. In `q->n`, the arrow reads the count stored in the queue that `q` points to. An array uses numbered positions starting at zero. A return statement sends a result back to the caller.

## From a click to a crossing

1. **Start**. In `src/main.c`, `reset` calls `init` in `src/city.c`. For the eight-car example the outer loop visits four roads and the inner loop adds two cars per road.
2. **Advance**. `step` in `src/city.c` advances time by one tenth of a second. The classroom presets skip unrelated city activity. They call `traffic` on each update and sample the stopped count every ten updates.
3. **Choose a direction**. In `src/traffic.c`, `signals` checks the incoming lanes. A longer line and a longer wait at its front increase the score for that direction. The controller also checks minimum green time and clearance.
4. **Move**. In `traffic`, the front car needs a green light and space ahead. A successful crossing increments `s->passed`, removes the front entry and enters the next road. Reaching the other side gives the car a return trip.
5. **Draw**. In `src/ui.c`, `dashboard` reads the fleet size, the live stopped count and the selected light's crossing total. The graph in Trends uses the once-per-second history.

## Read the actual functions

## spawn in `src/traffic.c`

Check the starting junction and destination. Create a unique ID and register the car. A return value of zero means this attempt failed.

```c
int spawn(City *c, int kind, int node, int dest) {
    if (kind < 0 || kind > RESCUE || node < 0 || node >= N || dest < 0 || dest >= N)
        return 0;
    int id = c->nextId + 1, p = add(&c->fleet, id, c->fleet.n);
    if (!p)
        return 0;
    c->nextId = id;
    c->car[p] =
        (Vehicle){.kind = kind, .node = node, .dest = dest, .e = -1, .from = node, .born = c->tick};
    note(c, "add", id, c->fleet.n - 1, c->fleet.n, "%s registered at J%d", kinds[kind], node);
    return p;
}
```

## enqueue in `src/ds.c`

A full queue rejects another item. Otherwise add the car handle at the back. The remainder operator wraps the position around to the beginning of the array.

```c
bool enqueue(Queue *q, int v) {
    if (q->n >= CAP)
        return false;
    q->v[(q->front + q->n++) % CAP] = v;
    return true;
}
```

## dequeue in `src/ds.c`

Return minus one for an empty lane. Otherwise save the first handle, advance the front position, reduce the count and return the saved handle. For a lane containing 1 and 2, the first call returns 1 and leaves 2.

```c
int dequeue(Queue *q) {
    if (!q->n)
        return -1;
    int v = q->v[q->front];
    q->front = (q->front + 1) % CAP;
    q->n--;
    return v;
}
```

## stopped in `src/city.c`

Begin at zero. Visit every registered car. Count it only when it is on a road and moving slower than 0.1 metres per second.

```c
int stopped(const City *c) {
    int n = 0;
    EACH(p, c) if (c->car[p].e >= 0 && c->car[p].speed < .1f) n++;
    return n;
}
```

## costs in `src/city.c`

Update each road cost using speed, cars in the lane, an optional penalty and weather. A longer line makes that road less attractive to later route searches.

```c
void costs(City *c) {
    for (int i = 0; i < E; i++) {
        Road *r = &c->g.e[i];
        r->cost = 1000 / r->speed + 12 * r->lane.n + r->extra + 9 * c->weather;
    }
}
```

## offer in `src/ds.c`

The route search puts candidate junctions in a heap. A new entry moves up until its parent comes first. The smallest cost is at the top.

```c
bool offer(Heap *h, int id, int key) {
    if (h->n == CAP)
        return false;
    int i = h->n++;
    h->v[i] = (Entry){id, key, h->serial++};
    fix(h, i);
    return true;
}
```

## route in `src/algorithms.c`

Start at cost zero. Take the lowest cost candidate, skip closed roads and improve the cost to each reachable neighbour. Follow the stored previous junctions backwards to build the chosen path. Try More, Route, Inspect graph to see these steps.

```c
int route(const Graph *g, int s, int dest, bool meters, Array *path, Trace *trace) {
    if (path)
        path->n = 0;
    if (trace)
        trace->n = 0;
    if (s < 0 || s >= g->n || dest < 0 || dest >= g->n)
        return INF;
    Heap h = {0};
    int d[N], prev[N];
    bool done[N] = {0};
    for (int i = 0; i < N; i++) {
        d[i] = INF;
        prev[i] = -1;
    }
    d[s] = 0;
    offer(&h, s, 0);
    while (h.n) {
        int u = extract(&h);
        if (done[u])
            continue;
        done[u] = true;
        for (int i = g->head[u]; i >= 0; i = g->e[i].next) {
            const Road *r = &g->e[i];
            int w = meters ? r->length : r->cost;
            if (r->closed || w < 0 || w >= INF - d[u])
                continue;
            int v = r->b;
            if (d[u] + w < d[v]) {
                d[v] = d[u] + w;
                prev[v] = u;
                offer(&h, v, d[v]);
            }
        }
        if (trace) {
            Relax *z = &trace->step[trace->n++];
            z->node = u;
            z->count = 0;
            memcpy(z->d, d, sizeof d);
            memcpy(z->prev, prev, sizeof prev);
            for (int k = 0; k < h.n && k < N; k++)
                z->open[z->count++] = h.v[k].id;
        }
        if (u == dest)
            break;
    }
    if (path && d[dest] != INF)
        for (int i = dest; i != -1; i = prev[i])
            insert(path, 0, i);
    return d[dest];
}
```
