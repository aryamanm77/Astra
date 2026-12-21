# C source walkthrough
Read include/city.h and include/ds.h first. Then follow main in src/main.c, step in src/city.c, report and dispatch in src/response.c, and route in src/algorithms.c. The excerpts below are copied from the current files. Line comments explain groups of statements.
## C syntax in brief
`*` in a parameter means the function receives a pointer. `->` selects a field through that pointer. `return` passes a result back. A loop repeats statements. An array stores values at numbered positions.

## enqueue

q is a queue and v is the value. Returns true on insertion or false when full. Example: enqueue 800.

Actual source from `src/ds.c`

```c
bool enqueue(Queue *q, int v) {
    if (q->n >= CAP)
        return false;
    q->v[(q->front + q->n++) % CAP] = v;
    return true;
}
```

Read the statements in order.

- `bool enqueue(Queue *q, int v) {` - Names a function, starts a block, or calls another function.
- `if (q->n >= CAP)` - Checks the condition before executing the following statement.
- `return false;` - Ends this function and returns the shown result.
- `q->v[(q->front + q->n++) % CAP] = v;` - Calculates or stores the value on the right.
- `return true;` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## dequeue

q is a queue. Returns the oldest value or -1 if empty. Example: after adding 800, dequeue returns 800.

Actual source from `src/ds.c`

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

Read the statements in order.

- `int dequeue(Queue *q) {` - Names a function, starts a block, or calls another function.
- `if (!q->n)` - Checks the condition before executing the following statement.
- `return -1;` - Ends this function and returns the shown result.
- `int v = q->v[q->front];` - Calculates or stores the value on the right.
- `q->front = (q->front + 1) % CAP;` - Calculates or stores the value on the right.
- `q->n--;` - Continues the surrounding declaration or block.
- `return v;` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## offer

h is a heap, id is the item and key is its priority. Returns false when full. fix restores heap order.

Actual source from `src/ds.c`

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

Read the statements in order.

- `bool offer(Heap *h, int id, int key) {` - Names a function, starts a block, or calls another function.
- `if (h->n == CAP)` - Checks the condition before executing the following statement.
- `return false;` - Ends this function and returns the shown result.
- `int i = h->n++;` - Calculates or stores the value on the right.
- `h->v[i] = (Entry){id, key, h->serial++};` - Calculates or stores the value on the right.
- `fix(h, i);` - Names a function, starts a block, or calls another function.
- `return true;` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## spawn

c is the city, kind is a vehicle class and node and dest are junctions. Returns a slot or zero on failure.

Actual source from `src/traffic.c`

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

Read the statements in order.

- `int spawn(City *c, int kind, int node, int dest) {` - Names a function, starts a block, or calls another function.
- `if (kind < 0 || kind > RESCUE || node < 0 || node >= N || dest < 0 || dest >= N)` - Checks the condition before executing the following statement.
- `return 0;` - Ends this function and returns the shown result.
- `int id = c->nextId + 1, p = add(&c->fleet, id, c->fleet.n);` - Calculates or stores the value on the right.
- `if (!p)` - Checks the condition before executing the following statement.
- `return 0;` - Ends this function and returns the shown result.
- `c->nextId = id;` - Calculates or stores the value on the right.
- `c->car[p] =` - Calculates or stores the value on the right.
- `(Vehicle){.kind = kind, .node = node, .dest = dest, .e = -1, .from = node, .born = c->tick};` - Calculates or stores the value on the right.
- `note(c, "add", id, c->fleet.n - 1, c->fleet.n, "%s registered at J%d", kinds[kind], node);` - Names a function, starts a block, or calls another function.
- `return p;` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## step

c is the city. Returns nothing. Each call advances 0.1 simulated seconds.

Actual source from `src/city.c`

```c
void step(City *c) {
    c->tick++;
    int t = c->tick;
    if (t % 10 == 0) {
        int roll = random_n(c, 100), type = random_n(c, 100), a = random_n(c, N),
            b = (a + 1 + random_n(c, N - 1)) % N;
        if (roll < c->density && c->fleet.n < 210)
            spawn(c, type < c->mix ? TRUCK : type % 3, a, b);
        if (t % 300 == 10)
            spawn(c, BUS, 5, 12);
        if (t % 60 == 0) {
            int i = random_n(c, 3);
            enqueue(&c->stops[i], t);
        }
        if (t % 370 == 0) {
            int i = random_n(c, 2);
            enqueue(&c->hosp[i].waiting, t);
        }
        if (t % 970 == 0)
            for (int i = 0; i < 2; i++)
                if (c->hosp[i].used)
                    c->hosp[i].used--;
        if (t % 1800 == 0)
            c->weather = random_n(c, 4);
        if (c->autoEvents && t % 650 == 220) {
            int k = random_n(c, 5), node = random_n(c, N);
            report(c, k, node, 1 + random_n(c, 5));
        }
        costs(c);
    }
    for (int i = 0; i < 2; i++) {
        Hospital *h = &c->hosp[i];
        if (h->waiting.n && h->used + h->reserved < h->beds) {
            int id = dequeue(&h->waiting);
            h->used++;
            c->admissions++;
            note(c, "dequeue", id, h->used - 1, h->used, "Walk-in admitted at J%d", h->node);
        }
    }
    dispatch(c);
    traffic(c);
    people(c);
    if (t % 10 == 0) {
        measure(c);
        for (int i = 0; i < N; i++) {
            Sensor *s = c->sensors + i;
            if (s->failed)
                continue;
            int n = 0;
            for (int e = c->g.head[i]; e >= 0; e = c->g.e[e].next)
                n += c->g.e[e].lane.n;
            s->values[s->samples++ % 60] = n;
        }
    }
}
```

Read the statements in order.

- `void step(City *c) {` - Names a function, starts a block, or calls another function.
- `c->tick++;` - Continues the surrounding declaration or block.
- `int t = c->tick;` - Calculates or stores the value on the right.
- `if (t % 10 == 0) {` - Checks the condition before executing the following statement.
- `int roll = random_n(c, 100), type = random_n(c, 100), a = random_n(c, N),` - Calculates or stores the value on the right.
- `b = (a + 1 + random_n(c, N - 1)) % N;` - Calculates or stores the value on the right.
- `if (roll < c->density && c->fleet.n < 210)` - Checks the condition before executing the following statement.
- `spawn(c, type < c->mix ? TRUCK : type % 3, a, b);` - Names a function, starts a block, or calls another function.
- `if (t % 300 == 10)` - Checks the condition before executing the following statement.
- `spawn(c, BUS, 5, 12);` - Names a function, starts a block, or calls another function.
- `if (t % 60 == 0) {` - Checks the condition before executing the following statement.
- `int i = random_n(c, 3);` - Calculates or stores the value on the right.
- `enqueue(&c->stops[i], t);` - Names a function, starts a block, or calls another function.
- `if (t % 370 == 0) {` - Checks the condition before executing the following statement.
- `int i = random_n(c, 2);` - Calculates or stores the value on the right.
- `enqueue(&c->hosp[i].waiting, t);` - Names a function, starts a block, or calls another function.
- `if (t % 970 == 0)` - Checks the condition before executing the following statement.
- `for (int i = 0; i < 2; i++)` - Repeats the following work under this condition.
- `if (c->hosp[i].used)` - Checks the condition before executing the following statement.
- `c->hosp[i].used--;` - Continues the surrounding declaration or block.
- `if (t % 1800 == 0)` - Checks the condition before executing the following statement.
- `c->weather = random_n(c, 4);` - Calculates or stores the value on the right.
- `if (c->autoEvents && t % 650 == 220) {` - Checks the condition before executing the following statement.
- `int k = random_n(c, 5), node = random_n(c, N);` - Calculates or stores the value on the right.
- `report(c, k, node, 1 + random_n(c, 5));` - Names a function, starts a block, or calls another function.
- `costs(c);` - Names a function, starts a block, or calls another function.
- `for (int i = 0; i < 2; i++) {` - Repeats the following work under this condition.
- `Hospital *h = &c->hosp[i];` - Calculates or stores the value on the right.
- `if (h->waiting.n && h->used + h->reserved < h->beds) {` - Checks the condition before executing the following statement.
- `int id = dequeue(&h->waiting);` - Calculates or stores the value on the right.
- `h->used++;` - Continues the surrounding declaration or block.
- `c->admissions++;` - Continues the surrounding declaration or block.
- `note(c, "dequeue", id, h->used - 1, h->used, "Walk-in admitted at J%d", h->node);` - Names a function, starts a block, or calls another function.
- `dispatch(c);` - Names a function, starts a block, or calls another function.
- `traffic(c);` - Names a function, starts a block, or calls another function.
- `people(c);` - Names a function, starts a block, or calls another function.
- `if (t % 10 == 0) {` - Checks the condition before executing the following statement.
- `measure(c);` - Names a function, starts a block, or calls another function.
- `for (int i = 0; i < N; i++) {` - Repeats the following work under this condition.
- `Sensor *s = c->sensors + i;` - Calculates or stores the value on the right.
- `if (s->failed)` - Checks the condition before executing the following statement.
- `continue;` - Continues the surrounding declaration or block.
- `int n = 0;` - Calculates or stores the value on the right.
- `for (int e = c->g.head[i]; e >= 0; e = c->g.e[e].next)` - Repeats the following work under this condition.
- `n += c->g.e[e].lane.n;` - Calculates or stores the value on the right.
- `s->values[s->samples++ % 60] = n;` - Calculates or stores the value on the right.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## report

c is the city, type is the incident category, node is its junction and severity is its priority. Returns the incident array slot, or -1 on failure. The record has a separate ID.

Actual source from `src/response.c`

```c
int report(City *c, int type, int node, int severity) {
    if (type < 0 || type > FLOOD || node < 0 || node >= N || severity < 1 || severity > 5)
        return -1;
    int k = 0;
    while (k < CASES && c->cases[k].state && c->cases[k].state != DONE)
        k++;
    if (k == CASES)
        return -1;
    Incident *x = &c->cases[k];
    *x = (Incident){.id = ++c->seq,
                    .type = type,
                    .node = node,
                    .severity = severity,
                    .state = PENDING,
                    .start = c->tick,
                    .blocked = -1,
                    .hospital = -1};
    if (type >= OBSTRUCTION) {
        int e = c->g.head[node];
        if (!c->g.e[e].closed) {
            x->blocked = e;
            c->g.e[e].closed = true;
        }
    }
    if (type == FLOOD || type == FIRE) {
        c->zone = node;
        for (int i = 0; i < PEOPLE; i++) {
            Person *p = c->people + i;
            if (!p->safe && abs(p->node / 5 - node / 5) + abs(p->node % 5 - node % 5) <= 2)
                p->evac = 1;
        }
    }
    offer(&c->pending, k, 5 - severity);
    note(c, "offer", x->id, c->pending.n - 1, c->pending.n, "%s J%d  /  severity %d", events[type],
         node, severity);
    return k;
}
```

Read the statements in order.

- `int report(City *c, int type, int node, int severity) {` - Names a function, starts a block, or calls another function.
- `if (type < 0 || type > FLOOD || node < 0 || node >= N || severity < 1 || severity > 5)` - Checks the condition before executing the following statement.
- `return -1;` - Ends this function and returns the shown result.
- `int k = 0;` - Calculates or stores the value on the right.
- `while (k < CASES && c->cases[k].state && c->cases[k].state != DONE)` - Repeats the following work under this condition.
- `k++;` - Continues the surrounding declaration or block.
- `if (k == CASES)` - Checks the condition before executing the following statement.
- `return -1;` - Ends this function and returns the shown result.
- `Incident *x = &c->cases[k];` - Calculates or stores the value on the right.
- `*x = (Incident){.id = ++c->seq,` - Calculates or stores the value on the right.
- `.type = type,` - Calculates or stores the value on the right.
- `.node = node,` - Calculates or stores the value on the right.
- `.severity = severity,` - Calculates or stores the value on the right.
- `.state = PENDING,` - Calculates or stores the value on the right.
- `.start = c->tick,` - Calculates or stores the value on the right.
- `.blocked = -1,` - Calculates or stores the value on the right.
- `.hospital = -1};` - Calculates or stores the value on the right.
- `if (type >= OBSTRUCTION) {` - Checks the condition before executing the following statement.
- `int e = c->g.head[node];` - Calculates or stores the value on the right.
- `if (!c->g.e[e].closed) {` - Checks the condition before executing the following statement.
- `x->blocked = e;` - Calculates or stores the value on the right.
- `c->g.e[e].closed = true;` - Calculates or stores the value on the right.
- `if (type == FLOOD || type == FIRE) {` - Checks the condition before executing the following statement.
- `c->zone = node;` - Calculates or stores the value on the right.
- `for (int i = 0; i < PEOPLE; i++) {` - Repeats the following work under this condition.
- `Person *p = c->people + i;` - Calculates or stores the value on the right.
- `if (!p->safe && abs(p->node / 5 - node / 5) + abs(p->node % 5 - node % 5) <= 2)` - Checks the condition before executing the following statement.
- `p->evac = 1;` - Calculates or stores the value on the right.
- `offer(&c->pending, k, 5 - severity);` - Names a function, starts a block, or calls another function.
- `note(c, "offer", x->id, c->pending.n - 1, c->pending.n, "%s J%d  /  severity %d", events[type],` - Names a function, starts a block, or calls another function.
- `node, severity);` - Continues the surrounding declaration or block.
- `return k;` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

## route

g is the graph, s and dest are junctions, meters selects weight, and path and trace are optional outputs. Returns cost or INF.

Actual source from `src/algorithms.c`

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

Read the statements in order.

- `int route(const Graph *g, int s, int dest, bool meters, Array *path, Trace *trace) {` - Names a function, starts a block, or calls another function.
- `if (path)` - Checks the condition before executing the following statement.
- `path->n = 0;` - Calculates or stores the value on the right.
- `if (trace)` - Checks the condition before executing the following statement.
- `trace->n = 0;` - Calculates or stores the value on the right.
- `if (s < 0 || s >= g->n || dest < 0 || dest >= g->n)` - Checks the condition before executing the following statement.
- `return INF;` - Ends this function and returns the shown result.
- `Heap h = {0};` - Calculates or stores the value on the right.
- `int d[N], prev[N];` - Continues the surrounding declaration or block.
- `bool done[N] = {0};` - Calculates or stores the value on the right.
- `for (int i = 0; i < N; i++) {` - Repeats the following work under this condition.
- `d[i] = INF;` - Calculates or stores the value on the right.
- `prev[i] = -1;` - Calculates or stores the value on the right.
- `d[s] = 0;` - Calculates or stores the value on the right.
- `offer(&h, s, 0);` - Names a function, starts a block, or calls another function.
- `while (h.n) {` - Repeats the following work under this condition.
- `int u = extract(&h);` - Calculates or stores the value on the right.
- `if (done[u])` - Checks the condition before executing the following statement.
- `continue;` - Continues the surrounding declaration or block.
- `done[u] = true;` - Calculates or stores the value on the right.
- `for (int i = g->head[u]; i >= 0; i = g->e[i].next) {` - Repeats the following work under this condition.
- `const Road *r = &g->e[i];` - Calculates or stores the value on the right.
- `int w = meters ? r->length : r->cost;` - Calculates or stores the value on the right.
- `if (r->closed || w < 0 || w >= INF - d[u])` - Checks the condition before executing the following statement.
- `continue;` - Continues the surrounding declaration or block.
- `int v = r->b;` - Calculates or stores the value on the right.
- `if (d[u] + w < d[v]) {` - Checks the condition before executing the following statement.
- `d[v] = d[u] + w;` - Calculates or stores the value on the right.
- `prev[v] = u;` - Calculates or stores the value on the right.
- `offer(&h, v, d[v]);` - Names a function, starts a block, or calls another function.
- `if (trace) {` - Checks the condition before executing the following statement.
- `Relax *z = &trace->step[trace->n++];` - Calculates or stores the value on the right.
- `z->node = u;` - Calculates or stores the value on the right.
- `z->count = 0;` - Calculates or stores the value on the right.
- `memcpy(z->d, d, sizeof d);` - Names a function, starts a block, or calls another function.
- `memcpy(z->prev, prev, sizeof prev);` - Names a function, starts a block, or calls another function.
- `for (int k = 0; k < h.n && k < N; k++)` - Repeats the following work under this condition.
- `z->open[z->count++] = h.v[k].id;` - Calculates or stores the value on the right.
- `if (u == dest)` - Checks the condition before executing the following statement.
- `break;` - Continues the surrounding declaration or block.
- `if (path && d[dest] != INF)` - Checks the condition before executing the following statement.
- `for (int i = dest; i != -1; i = prev[i])` - Repeats the following work under this condition.
- `insert(path, 0, i);` - Names a function, starts a block, or calls another function.
- `return d[dest];` - Ends this function and returns the shown result.

Try the relevant operation in DSA practice or the CLI, then compare the visible state with this code.

