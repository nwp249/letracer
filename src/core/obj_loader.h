// reference: https://github.com/Anubhav-Mondal/ray-tracer/blob/main/include/io/obj_loader.h
// but simpler as i dont have a mesh class or anything else this guy made

#define TINYOBJLOADER_IMPLEMENTATION
#define TINYOBJLOADER_USE_DOUBLE
// annoying compiler warnings from fast_float
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-constexpr"
#include "../external/tiny_obj_loader.h"
#pragma GCC diagnostic pop

// loads obj on path, can only assign one material per "scene"
// can also scale objects and use vertex normals for smooth shading
// turns vertices directly into a hittable list of triangles
inline shared_ptr<hittable> load_obj(const std::string& path, shared_ptr<material> mat,
    double scale = 1.0, bool smooth = true){
   
    tinyobj::ObjReaderConfig config;

    // triangulate so we only have 3 vertices per shape
    config.triangulate = true;

    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(path, config)) {
        std::cerr << "Failed to load mesh: " << reader.Error() << '\n';
        return make_shared<hittable_list>();
    }

    // attributes contains vertices as 1d array
    // shapes contains point_t, line_t, mesh_t structs
    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();

    // lambda to turn vertices into point3 and 
    // also scale their position if desired
    auto vertex = [&](const tinyobj::index_t& idx){
        const size_t i = 3 * size_t(idx.vertex_index); // vertex n (x, y, z) starts at n * 3
        return scale * point3(attrib.vertices[i], attrib.vertices[i + 1], attrib.vertices[i + 2]);
    };

    // lambda to turn normals into vec3, same idea
    auto normal = [&](const tinyobj::index_t& idx) {
        const size_t i = 3 * size_t(idx.normal_index);
        return vec3(attrib.normals[i], attrib.normals[i + 1], attrib.normals[i + 2]);
    };

    hittable_list triangles;
    bool has_normals = false;

    // loop through every shape which are all triangles
    // so it can all be hardcoded
    for (const auto& shape : shapes) {
        const auto& idx = shape.mesh.indices;
        for (size_t f = 0; f + 2 < idx.size(); f+= 3){
            const auto& i0 = idx[f];
            const auto& i1 = idx[f+1];
            const auto& i2 = idx[f+2];

            const point3 a = vertex(i0);
            const point3 b = vertex(i1);
            const point3 c = vertex(i2);

            // check if vertex normals were included for smooth shading
            has_normals = i0.normal_index >= 0 && i1.normal_index >= 0 && i2.normal_index >= 0;

            if (smooth && has_normals)
                triangles.add(make_shared<triangle>(a, b-a, c-a, normal(i0), normal(i1), normal(i2), mat));
            else
                triangles.add(make_shared<triangle>(a, b-a, c-a, mat));

        }
    }

    std::clog << "Triangles: " << triangles.objects.size() << ", smooth: " << has_normals << '\n';
    
    if (triangles.objects.empty())
        return make_shared<hittable_list>(); // nothin
    
    return make_shared<bvh_node>(triangles); // otherwise make a bvh tree
}
