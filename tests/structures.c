#include "ds.h"
#include <stdio.h>
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            printf("FAIL %d %s\n", __LINE__, #x);                                                  \
            return 1;                                                                              \
        }                                                                                          \
    } while (0)
int main(void) {
    Array a = {0};
    CHECK(!erase(&a, 0) && insert(&a, 0, 7) && insert(&a, 0, 3) && find(&a, 7, true) == 1 &&
          find(&a, 3, false) == 0 && erase(&a, 1));
    for (int i = 0; i < 5; i++) {
        int v[] = {4, 1, -1, 5, 4, 0};
        sort(v, 6, i, NULL);
        for (int j = 1; j < 6; j++)
            CHECK(v[j] >= v[j - 1]);
    }
    CHECK(pop(&a) == 3 && pop(&a) == -1);
    Queue q = {0};
    Heap h = {0};
    for (int i = 0; i < CAP; i++)
        CHECK(push(&a, i) && enqueue(&q, i) && offer(&h, i, CAP - i) && ordered(&h));
    CHECK(!enqueue(&q, 9) && !push(&a, 8) && !offer(&h, 7, 1) && peek(&a) == CAP - 1);
    for (int i = 0; i < CAP; i++) {
        CHECK(dequeue(&q) == i && enqueue(&q, i + 5) && extract(&h) == CAP - i - 1 && ordered(&h));
    }
    for (int i = 0; i < CAP; i++)
        CHECK(dequeue(&q) == i + 5);
    CHECK(dequeue(&q) == -1 && extract(&h) == -1);
    offer(&h, 2, 1);
    offer(&h, 3, 1);
    offer(&h, 4, 9);
    CHECK(rekey(&h, 4, 0) && extract(&h) == 4 && extract(&h) == 2 && extract(&h) == 3);
    puts("PASS arrays, five sorts, stack, FIFO wrap, bounds, stable heap and priority update");
    Registry r = {0};
    int root = add(&r, 4, 0);
    add(&r, 7, 1);
    add(&r, 1, 0);
    add(&r, 3, 1);
    CHECK(!add(&r, 4, 1) && r.at[root].prev == lookup(&r, 3) && bst(&r, 7, NULL) == r.tail);
    for (int i = 0; i < 3; i++) {
        a.n = 0;
        walk(&r, r.root, i, &a);
        CHECK(a.n == 4 && a.v[i == 1 ? 0 : i == 2 ? 3 : 2] == 4);
    }
    CHECK(drop(&r, 4) && !lookup(&r, 4) && bst(&r, 7, NULL) == r.tail && drop(&r, 1) &&
          drop(&r, 7) && drop(&r, 3) && !r.n);
    puts("PASS list indexing, hash, BST insert, search, three traversals and delete");
    Graph g = {0};
    for (int i = 0; i < 4; i++)
        CHECK(vertex(&g) == i);
    CHECK(connect_road(&g, 0, 1, 10, -1) < 0);
    int e = connect_road(&g, 0, 1, 10, 3);
    connect_road(&g, 0, 2, 5, 9);
    connect_road(&g, 1, 2, 10, 2);
    CHECK(explore(&g, 0, false).n == 3 && explore(&g, 0, true).n == 3);
    Trace t;
    CHECK(route(&g, 0, 2, false, &a, &t) == 5 && a.n == 3 && t.n == 3 &&
          route(&g, 0, 2, true, NULL, NULL) == 5);
    g.e[e].closed = true;
    CHECK(route(&g, 0, 2, false, NULL, NULL) == 9 && disconnect(&g, 0, 2) &&
          route(&g, 0, 2, false, NULL, NULL) == INF);
    puts("PASS directed graph, BFS/DFS, weighted and distance Dijkstra, closure and disconnection");
    return 0;
}
