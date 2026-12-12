#include "core/raytracer.h"
#include "core/scenes.h"

int main() {
    switch(13) {
        case 1: bouncing_spheres(); break;
        case 2: checkered_spheres(); break;
        case 3: earth(); break;
        case 4: perlin_spheres(); break;
        case 5: quads(); break;
        case 6: triangles(); break;
        case 7: simple_light(); break;
        case 8: cornell_box(); break;
        case 9: cornell_smoke(); break;
        case 10: final_scene(800, 1000, 40); break;
        case 11: shiny_horse(); break;
        case 12: room(); break;
        case 13: water_horse(); break;
        default: final_scene(400,   250,  4); break;
    }
}