#ifndef DS_H
#define DS_H
#include <stdbool.h>
#include <stdint.h>
#define CAP 256
#define HASH 521
#define N 25
#define E 80
#define INF 100000000
typedef struct {
    int v[CAP], n;
} Array;
bool insert(Array *a, int at, int v);
bool erase(Array *a, int at);
int find(const Array *a, int key, bool binary);
typedef struct {
    int i, j, x, y;
    bool swap;
} Compare;
typedef struct {
    int n;
    Compare event[CAP];
} SortTrace;
void sort(int *a, int n, int method, SortTrace *trace);
bool push(Array *a, int v);
int peek(const Array *a);
int pop(Array *a);
typedef struct {
    int v[CAP], front, n;
} Queue;
bool enqueue(Queue *q, int v);
int dequeue(Queue *q);
int item(const Queue *q, int offset);
bool remove_item(Queue *q, int v);
typedef struct {
    int id, key;
    unsigned seq;
} Entry;
typedef struct {
    Entry v[CAP];
    int n;
    unsigned serial;
} Heap;
bool offer(Heap *h, int id, int key);
int extract(Heap *h);
bool rekey(Heap *h, int id, int key);
bool ordered(const Heap *h);
// Links use one-based handles. Zero is an empty subtree or list terminator.
typedef struct {
    int id, prev, next, left, right;
} Link;
typedef struct {
    Link at[CAP + 1];
    int head, tail, root, n, hash[HASH];
} Registry;
int lookup(const Registry *r, int id);
int bst(const Registry *r, int id, Array *path);
int add(Registry *r, int id, int position);
bool drop(Registry *r, int id);
void walk(const Registry *r, int p, int order, Array *out);
typedef struct {
    int a, b, next, length, cost, extra, speed, flow;
    int closed;
    Queue lane;
} Road;
typedef struct {
    int head[N], n, m;
    Road e[E];
} Graph;
typedef struct {
    int node, d[N], prev[N], open[N], count;
} Relax;
typedef struct {
    int n;
    Relax step[N];
} Trace;
int vertex(Graph *g);
int edge(const Graph *g, int a, int b);
int connect_road(Graph *g, int a, int b, int length, int cost);
bool disconnect(Graph *g, int a, int b);
Array explore(const Graph *g, int s, bool dfs);
int route(const Graph *g, int s, int dest, bool meters, Array *path, Trace *trace);
#endif
