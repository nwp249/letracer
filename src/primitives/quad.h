class quad : public hittable {
    public:
        quad(const point3& Q, const vec3& u, const vec3& v, shared_ptr<material> mat)
            : Q(Q), u(u), v(v), mat(mat)
        {
            auto n = cross(u, v);
            normal = unit_vector(n);
            D = dot(normal, Q);
            w = n / dot(n, n);

            set_bounding_box();
        }

        virtual void set_bounding_box(){
            auto bbox_diagonal1 = aabb(Q, Q + u + v);
            auto bbox_diagonal2 = aabb(Q + u, Q + v);
            bbox = aabb(bbox_diagonal1, bbox_diagonal2);
        }

        aabb bounding_box() const override { return bbox; }

        bool hit(const ray& r, interval ray_t, hit_record& rec) const override{
            auto denom = dot(normal, r.direction());

            // No hit if the ray is parallel to the plane
            if (std::fabs(denom) < 1e-8)
                return false;

            // Return false if hit point is outside ray interval
            auto t = (D - dot(normal, r.origin())) / denom;
            if (!ray_t.contains(t))
                return false;

            // Determine if plane hit point is within quad
            auto intersection = r.at(t);
            vec3 planar_hitpt_vector = intersection - Q;
            auto alpha = dot(w, cross(planar_hitpt_vector, v));
            auto beta = dot(w, cross(u, planar_hitpt_vector));

            if (!is_interior(alpha, beta, rec))
                return false;

            rec.t = t;
            rec.p = intersection;
            rec.mat = mat.get();
            rec.set_face_normal(r, normal);

            return true;
        }

        virtual bool is_interior(double a, double b, hit_record& rec) const {
            interval unit_interval = interval(0, 1);
            // Given the hit point in plane coordinates, return false if it is outside the
            // primitive, otherwise set the hit record UV coordinates and return true.

            if (!unit_interval.contains(a) || !unit_interval.contains(b))
                return false;

            rec.u = a;
            rec.v = b;
            return true;
        }

    protected:
        point3 Q;
        vec3 u, v;
        vec3 w;
        shared_ptr<material> mat;
        aabb bbox;
        vec3 normal;
        double D;
};

// I had a seperate triangle class with barycentric coordinate hit checking
// and ray/plane intersection from lecture, etc.. this was hinted at in 
// 6.7 of RTTNW and is way simpler. Mostly because it works with image 
// textures exact same as the quads. 
class triangle : public quad {
    public:
        // Construct same as a quad (point a, b - a, c - a vectors)
        triangle(const point3& a, const vec3& ba, const vec3& ca, shared_ptr<material> mat)
            : quad(a, ba, ca, mat) { set_bounding_box(); }

        // Smooth shade if vertex normals provided
        triangle(const point3& a, const vec3& ba, const vec3& ca,
                 const vec3& na, const vec3& nb, const vec3& nc, shared_ptr<material> mat)
            : quad(a, ba, ca, mat), va(unit_vector(na)), vb(unit_vector(nb)), vc(unit_vector(nc)),
              smooth(true) { set_bounding_box(); }
        
        // hit is the same ray/plane from quad using this is_interior
        bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
            if (!quad::hit(r, ray_t, rec))
                return false;

            // set face normal to interpolated normal of hit
            if (smooth) {
                vec3 n = unit_vector((1 - rec.u - rec.v) * va + rec.u * vb + rec.v * vc);
                rec.normal = rec.front_face ? n : -n;
            }
            return true;
        }

        // bounding box fits to triangle, was full size of quad
        void set_bounding_box() override {
            bbox = aabb(aabb(Q, Q + u), aabb(Q, Q + v));
        }

        // So elegant
        virtual bool is_interior(double a, double b, hit_record& rec) const override {
            if (a < 0 || b < 0 || a + b > 1)
                return false;

            rec.u = a;
            rec.v = b;
            return true;
        }

    private:
        vec3 va, vb, vc;
        bool smooth = false;
};

// box object instance
inline shared_ptr<hittable_list> box(const point3& a, const point3& b, shared_ptr<material> mat)
{
    // Returns the 3D box (six sides) that contains the two opposite vertices a & b.

    auto sides = make_shared<hittable_list>();

    // Construct the two opposite vertices with the minimum and maximum coordinates.
    auto min = point3(std::fmin(a.x(),b.x()), std::fmin(a.y(),b.y()), std::fmin(a.z(),b.z()));
    auto max = point3(std::fmax(a.x(),b.x()), std::fmax(a.y(),b.y()), std::fmax(a.z(),b.z()));

    auto dx = vec3(max.x() - min.x(), 0, 0);
    auto dy = vec3(0, max.y() - min.y(), 0);
    auto dz = vec3(0, 0, max.z() - min.z());

    sides->add(make_shared<quad>(point3(min.x(), min.y(), max.z()),  dx,  dy, mat)); // front
    sides->add(make_shared<quad>(point3(max.x(), min.y(), max.z()), -dz,  dy, mat)); // right
    sides->add(make_shared<quad>(point3(max.x(), min.y(), min.z()), -dx,  dy, mat)); // back
    sides->add(make_shared<quad>(point3(min.x(), min.y(), min.z()),  dz,  dy, mat)); // left
    sides->add(make_shared<quad>(point3(min.x(), max.y(), max.z()),  dx, -dz, mat)); // top
    sides->add(make_shared<quad>(point3(min.x(), min.y(), min.z()),  dx,  dz, mat)); // bottom

    return sides;
}

