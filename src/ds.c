#include "ds.h"
#include <string.h>
bool insert(Array *a, int at, int v) {
    if (at < 0 || at > a->n || a->n >= CAP)
        return false;
    memmove(a->v + at + 1, a->v + at, (a->n - at) * sizeof(int));
    a->v[at] = v;
    a->n++;
    return true;
}
bool erase(Array *a, int at) {
    if (at < 0 || at >= a->n)
        return false;
    a->n--;
    memmove(a->v + at, a->v + at + 1, (a->n - at) * sizeof(int));
    return true;
}
int find(const Array *a, int key, bool binary) {
    int lo = 0, hi = a->n - 1;
    while (lo <= hi) {
        int m = binary ? (lo + hi) / 2 : lo;
        if (a->v[m] == key)
            return m;
        if (binary && a->v[m] > key)
            hi = m - 1;
        else
            lo = m + 1;
    }
    return -1;
}
bool push(Array *a, int v) {
    return insert(a, a->n, v);
}
int peek(const Array *a) {
    return a->n ? a->v[a->n - 1] : -1;
}
int pop(Array *a) {
    return a->n ? a->v[--a->n] : -1;
}
bool enqueue(Queue *q, int v) {
    if (q->n >= CAP)
        return false;
    q->v[(q->front + q->n++) % CAP] = v;
    return true;
}
int item(const Queue *q, int i) {
    return i < 0 || i >= q->n ? -1 : q->v[(q->front + i) % CAP];
}
int dequeue(Queue *q) {
    if (!q->n)
        return -1;
    int v = q->v[q->front];
    q->front = (q->front + 1) % CAP;
    q->n--;
    return v;
}
bool remove_item(Queue *q, int v) {
    for (int i = 0; i < q->n; i++)
        if (item(q, i) == v) {
            if (!i)
                dequeue(q);
            else {
                for (int j = i; j < q->n - 1; j++)
                    q->v[(q->front + j) % CAP] = item(q, j + 1);
                q->n--;
            }
            return true;
        }
    return false;
}
static bool before(Entry a, Entry b) {
    return a.key == b.key ? a.seq < b.seq : a.key < b.key;
}
static void fix(Heap *h, int i) {
    Entry v = h->v[i];
    while (i && before(v, h->v[(i - 1) / 2])) {
        h->v[i] = h->v[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    while (2 * i + 1 < h->n) {
        int c = i * 2 + 1;
        if (c + 1 < h->n && before(h->v[c + 1], h->v[c]))
            c++;
        if (!before(h->v[c], v))
            break;
        h->v[i] = h->v[c];
        i = c;
    }
    h->v[i] = v;
}
bool offer(Heap *h, int id, int key) {
    if (h->n == CAP)
        return false;
    int i = h->n++;
    h->v[i] = (Entry){id, key, h->serial++};
    fix(h, i);
    return true;
}
int extract(Heap *h) {
    if (!h->n)
        return -1;
    int id = h->v[0].id;
    h->v[0] = h->v[--h->n];
    if (h->n)
        fix(h, 0);
    return id;
}
bool rekey(Heap *h, int id, int key) {
    for (int i = 0; i < h->n; i++)
        if (h->v[i].id == id) {
            h->v[i].key = key;
            fix(h, i);
            return true;
        }
    return false;
}
bool ordered(const Heap *h) {
    for (int i = 1; i < h->n; i++)
        if (before(h->v[i], h->v[(i - 1) / 2]))
            return false;
    return true;
}
// Open addressing with -1 tombstones keeps later collisions reachable.
static int bucket(const Registry *r, int id) {
    int k = (unsigned)id * 2654435761u % HASH, freeAt = -1;
    for (int i = 0; i < HASH; i++, k = (k + 1) % HASH) {
        int p = r->hash[k];
        if (p > 0 && r->at[p].id == id)
            return k;
        if (p <= 0 && freeAt < 0)
            freeAt = k;
        if (!p)
            break;
    }
    return freeAt;
}
int lookup(const Registry *r, int id) {
    int k = bucket(r, id);
    return k >= 0 && r->hash[k] > 0 ? r->hash[k] : 0;
}
int bst(const Registry *r, int id, Array *path) {
    int p = r->root;
    while (p) {
        Link x = r->at[p];
        if (path)
            push(path, x.id);
        if (id == x.id)
            break;
        p = id < x.id ? x.left : x.right;
    }
    return p;
}
static int *branch(Registry *r, int id) {
    int *p = &r->root;
    while (*p && r->at[*p].id != id) {
        Link *x = &r->at[*p];
        p = id < x->id ? &x->left : &x->right;
    }
    return p;
}
int add(Registry *r, int id, int position) {
    if (r->n >= CAP || id <= 0 || position < 0 || position > r->n || lookup(r, id))
        return 0;
    int p = 1;
    while (r->at[p].id)
        p++;
    int b = 0;
    if (position < r->n) {
        b = r->head;
        while (position--)
            b = r->at[b].next;
    }
    int a = b ? r->at[b].prev : r->tail;
    r->at[p] = (Link){id, a, b, 0, 0};
    if (a)
        r->at[a].next = p;
    else
        r->head = p;
    if (b)
        r->at[b].prev = p;
    else
        r->tail = p;
    *branch(r, id) = p;
    r->hash[bucket(r, id)] = p;
    r->n++;
    return p;
}
bool drop(Registry *r, int id) {
    int p = lookup(r, id);
    if (!p)
        return false;
    Link x = r->at[p];
    if (x.prev)
        r->at[x.prev].next = x.next;
    else
        r->head = x.next;
    if (x.next)
        r->at[x.next].prev = x.prev;
    else
        r->tail = x.prev;
    // Graft the right subtree onto the maximum of the left. No handle moves.
    int *b = branch(r, id);
    *b = x.left;
    while (*b)
        b = &r->at[*b].right;
    *b = x.right;
    r->hash[bucket(r, id)] = -1;
    r->at[p] = (Link){0};
    r->n--;
    return true;
}
void walk(const Registry *r, int p, int order, Array *out) {
    if (!p)
        return;
    Link x = r->at[p];
    if (order == 1)
        push(out, x.id);
    walk(r, x.left, order, out);
    if (!order)
        push(out, x.id);
    walk(r, x.right, order, out);
    if (order == 2)
        push(out, x.id);
}
