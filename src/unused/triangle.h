class triangle : public hittable {
	public:
		// construct from coords
		triangle(const point3& a, const point3& b, const point3& c, shared_ptr<material> mat) 
		: a(a), b(b), c(c) 
		{ 
			u = t.b() - t.a();
			v = t.c() - t.a();
			normal = unit_vector(cross(u, v));
			D = dot(normal, a); 

			set_bounding_box();
		}

		// construct like a quad
		triangle(const point3& a, const vec3& ab, const vec3& ac, shared_ptr<material> mat)
		: triangle(a, a + ab, a + ac, mat) {}

		const point3& a() const { return a; }
		const point3& b() const { return b; }
		const point3& c() const { return c; }

		virtual void set_bounding_box(){
			auto x_interval = interval(std::fmin(std::fmin(a[0], b[0]), c[0]), std::fmax(std::fmax(a[0], b[0]), c[0]));
			auto y_interval = interval(std::fmin(std::fmin(a[1], b[1]), c[1]), std::fmax(std::fmax(a[1], b[1]), c[1]));
			auto z_interval = interval(std::fmin(std::fmin(a[2], b[2]), c[2]), std::fmax(std::fmax(a[2], b[2]), c[2]));
			
            bbox = aabb(x_interval, y_interval, z_interval);
        }

		aabb bounding_box() const override { return bbox; }

		
		// Barycentric coordinate hit checking. 
		// The implementation hinted in RTTNW is ridiculuously simpler.
		// Considering i'm still texturing with u, v vectors, i shouldve just used it.
		bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
			auto denom = dot(normal, r.direction());

			// No hit if the ray is parallel to the plane
            if (std::fabs(denom) < 1e-8)
                return false;

			// Return false if hit point is outside ray interval
            auto t = (D - dot(normal, r.origin())) / denom;
            if (!ray_t.contains(t))
                return false;

			// Calculate barycentric coordinates
			auto P = r.at(t);
			auto na = cross(c - b, p - b);
			auto nb = cross (a - c, p - c);
			auto nc = cross(b - a, p - a);

			auto bary_a = dot(normal, na) / length_squared(normal);
			auto bary_b = dot(normal, nb) / length_squared(normal);
			auto bary_c = dot(normal, nc) / length_squared(normal);

			if (bary_a < 0 || bary_b < 0 || bary_c < 0)
				return false;

			rec.t = t;
			rec.p = P;
			rec.mat = mat.get();
			rec.set_face_normal(r, normal);

			return true;
		}

	// yeah you probably dont need to change any of this after creating the triangle
	private:
		point3 a, b, c; // coords
		vec3 u, v; // use as texture coordinates
		vec3 normal;
		double D;
		aabb bbox;
		shared_ptr<material> mat;
};
