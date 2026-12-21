#include "ds.h"
#include <string.h>
static void record(SortTrace *t, int *v, int i, int j, bool swap) {
    if (t && t->n < CAP)
        t->event[t->n++] = (Compare){i, j, v[i], v[j], swap};
    if (swap) {
        int a = v[i];
        v[i] = v[j];
        v[j] = a;
    }
}
static void divide(int *v, int l, int r, bool quick, SortTrace *t, int *tmp) {
    if (l >= r)
        return;
    int m = (l + r) / 2;
    if (quick) {
        int k = l;
        for (int j = l; j < r; j++) {
            record(t, v, j, r, false);
            if (v[j] < v[r]) {
                record(t, v, k, j, true);
                k++;
            }
        }
        record(t, v, k, r, true);
        divide(v, l, k - 1, true, t, tmp);
        divide(v, k + 1, r, true, t, tmp);
        return;
    }
    divide(v, l, m, false, t, tmp);
    divide(v, m + 1, r, false, t, tmp);
    int a = l, b = m + 1;
    for (int i = l; i <= r; i++) {
        if (a <= m && b <= r)
            record(t, v, a, b, false);
        tmp[i] = (b > r || (a <= m && v[a] <= v[b])) ? v[a++] : v[b++];
    }
    memcpy(v + l, tmp + l, (r - l + 1) * sizeof(int));
}
void sort(int *v, int n, int method, SortTrace *t) {
    if (n > CAP || n < 2)
        return;
    if (method >= 3) {
        int tmp[CAP];
        divide(v, 0, n - 1, method == 4, t, tmp);
        return;
    }
    for (int i = 0; i < n; i++) {
        if (method == 0) {
            for (int j = 1; j < n - i; j++)
                record(t, v, j - 1, j, v[j - 1] > v[j]);
        } else if (method == 1) {
            int m = i;
            for (int j = i + 1; j < n; j++) {
                record(t, v, j, m, false);
                if (v[j] < v[m])
                    m = j;
            }
            record(t, v, i, m, true);
        } else
            for (int j = i; j > 0; j--) {
                bool move = v[j] < v[j - 1];
                record(t, v, j, j - 1, move);
                if (!move)
                    break;
            }
    }
}
int vertex(Graph *g) {
    if (g->n >= N)
        return -1;
    g->head[g->n] = -1;
    return g->n++;
}
int edge(const Graph *g, int a, int b) {
    if (a >= 0 && a < g->n)
        for (int i = g->head[a]; i >= 0; i = g->e[i].next)
            if (g->e[i].b == b)
                return i;
    return -1;
}
int connect_road(Graph *g, int a, int b, int length, int cost) {
    if (a < 0 || a >= g->n || b < 0 || b >= g->n || a == b || length <= 0 || cost < 0 ||
        edge(g, a, b) >= 0)
        return -1;
    int i = 0;
    while (i < g->m && g->e[i].length)
        i++;
    if (i == E)
        return -1;
    if (i == g->m)
        g->m++;
    g->e[i] =
        (Road){.a = a, .b = b, .next = g->head[a], .length = length, .cost = cost, .speed = 13};
    g->head[a] = i;
    return i;
}
bool disconnect(Graph *g, int a, int b) {
    int i = edge(g, a, b);
    if (i < 0 || g->e[i].lane.n)
        return false;
    int *link = &g->head[a];
    while (*link != i)
        link = &g->e[*link].next;
    *link = g->e[i].next;
    g->e[i].length = 0;
    return true;
}
Array explore(const Graph *g, int s, bool dfs) {
    Array out = {0}, stack = {0};
    Queue q = {0};
    bool seen[N] = {0};
    if (s < 0 || s >= g->n)
        return out;
    seen[s] = true;
    if (dfs)
        push(&stack, s);
    else
        enqueue(&q, s);
    while (stack.n || q.n) {
        int u = dfs ? pop(&stack) : dequeue(&q);
        push(&out, u);
        for (int i = g->head[u]; i >= 0; i = g->e[i].next) {
            int v = g->e[i].b;
            if (!seen[v] && !g->e[i].closed) {
                seen[v] = true;
                if (dfs)
                    push(&stack, v);
                else
                    enqueue(&q, v);
            }
        }
    }
    return out;
}
// Lazy decrease-key: skip stale entries. At most E successful relaxations.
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
