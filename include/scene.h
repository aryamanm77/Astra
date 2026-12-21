#ifndef ASTRA_SCENE_H
#define ASTRA_SCENE_H
#include "view.h"
// Vertex alpha carries the surface index. Fixed-function fallback uses opaque vertex colours.
enum Surface {
    STONE = 1,
    BRICK,
    GLAZING,
    ROAD,
    GRASS,
    PAVERS,
    LINE_PAINT,
    METAL,
    LEAF,
    SIGN,
    SHOP,
    CAR_PAINT,
    AUTO_GLASS,
    TYRE,
    RIM,
    HEAD,
    TAIL,
    BLINK,
    BEACON,
    LUMINAIRE,
    SOIL,
    VENT,
    PLASTER,
    FRONT_TYRE,
    FRONT_RIM
};
static inline Color surface(Color color, int id) {
    color.a = (unsigned char)id;
    return color;
}
#define MAT(c, m) surface(RGB(c), m)
void face(Batch *b, Vector3 a, Vector3 d, Vector3 e, Vector3 f, Color col, float w, float h);
void box(Batch *b, float x, float z, float w, float d, float y, float h, Color c);
void slab(Batch *b, float x, float z, float w, float d, float y, Color c);
void finish_mesh(Batch *b, bool lit);
void make_vehicles(World *w);
void draw_vehicle(App *a, int index, Vector3 pos, float angle, float distance);
void init_lighting(World *w);
void install_embedded_assets(void);
const unsigned char *embedded_asset(const char *path, int *length);
void prepare_lighting(App *a);
void free_lighting(World *w);
bool outside(BoundingBox bounds, Matrix vp);
void prepare_backdrop(App *a, int width, int height);
bool can_cache(void);
enum Uniform { SUN, SKY, EYE, VP0, VP1, SHADOWS, BODY, DRIVE, LOD, WEATHERLIGHT, HDR_TARGET, WET };
#endif
