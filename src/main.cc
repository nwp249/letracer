#include "raytracer.h"
#include "scenes.h"

int main() {
    switch(8) {
        case 1: bouncing_spheres(); break;
        case 2: checkered_spheres(); break;
        case 3: earth(); break;
        case 4: perlin_spheres(); break;
        case 5: quads(); break;
        case 6: triangles(); break;
        case 7: simple_light(); break;
        case 8: cornell_box(); break;
    }
}