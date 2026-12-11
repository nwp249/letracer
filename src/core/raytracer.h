// Raytracer Common Library

#include <cmath>
#include <iostream>
#include <cstdlib>
#include <limits>
#include <memory>
#include <vector>
#include <thread>
#include <atomic>
#include <algorithm>
#include <random>
#include <chrono>
#include <string>


// C++ Std Usings

using std::make_shared;
using std::shared_ptr;

// Constants

const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;

// Utility Functions

inline double degrees_to_radians(double degrees) {
    return degrees * pi / 180.0;
}

inline double random_double() {
    // Returns a random real in [0,1), but using thread local rand generators instead of std::rand
    static std::atomic<unsigned> next_seed{0}; // seed gets incremented every call
    thread_local std::mt19937 generator{next_seed++};
    thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(generator);
}

inline double random_double(double min, double max) {
    // Returns a random real in [min,max).
    return min + (max-min)*random_double();
}

inline int random_int(int min, int max){
    // Random int in [min, max]
    return int(random_double(min, max + 1));
}

// Common Headers (order matters)
#include "../types/vec3.h"
#include "../types/interval.h"
#include "../types/color.h"
#include "../types/ray.h"
#include "../math/aabb.h"
#include "../types/hittable.h"
#include "../types/hittable_list.h"
#include "../math/bvh.h"
#include "../external/rtw_image.h"
#include "../materials/perlin.h"
#include "../materials/texture.h"
#include "../materials/material.h"
#include "../materials/constant_medium.h"
#include "../primitives/quad.h"
#include "../primitives/sphere.h"
#include "camera.h"
#include "obj_loader.h"
