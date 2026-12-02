class camera {
    public:
        // Image settings
        double aspect_ratio = 1.0;
        int image_width = 100;

        // Ray settings
        int samples_per_pixel = 10; // random samples for AA
        int max_depth = 10;         // maximum ray bounces

        // Posable camera settings
        double hfov = 90;                   // Horizontal FOV. Vertical feels deeply wrong.
        point3 lookfrom = point3(0,0,0);    // camera origin
        point3 lookat = point3(0,0,-1);     // camera look at point (lookat-lookfrom gets direction)
        vec3 vup = vec3(0,1,0);             // up direction (orthogonal to view direction)
        
        double defocus_angle = 0;   // Variation angle of rays through pixels?
        double focus_dist = 10;     // Distance from camera origin to focus point

        void render(const hittable& world){
            initialize();

            // Render
            std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";
            
            for (int j = 0; j < image_height; j++){
                std::clog << "\rScanlines remaining: " << (image_height - j) << ' ' << std::flush;
                for (int i = 0; i < image_width; i++) {
                    color pixel_color(0,0,0);
                    for (int sample = 0; sample < samples_per_pixel; sample++){
                        ray r = get_ray(i, j);
                        pixel_color += ray_color(r, max_depth, world);

                    }
                    write_color(std::cout, pixel_samples_scale * pixel_color);
                }
            }

            std::clog << "\rDone.                 \n";
        }
    
    private:
        int    image_height;   // Rendered image height
        double pixel_samples_scale; // Color scale factor for sum of pixel samples
        point3 center;         // Camera center
        point3 pixel00_loc;    // Location of pixel 0, 0
        vec3   pixel_delta_u;  // Offset to pixel to the right
        vec3   pixel_delta_v;  // Offset to pixel below
        vec3   u, v, w;        // Camera frame vectors
        vec3   defocus_disk_u; // Defocus disk horizontal radius
        vec3   defocus_disk_v;       // Defocus disk vertical radius

        void initialize(){
            image_height = int(image_width / aspect_ratio);
            image_height = (image_height < 1) ? 1 : image_height;
            
            pixel_samples_scale = 1.0 / samples_per_pixel;

            center = lookfrom;

            // Viewport settings
            auto theta = degrees_to_radians(hfov);
            auto h = std::tan(theta/2);
            auto viewport_width = 2 * h * focus_dist;
            auto viewport_height = viewport_width * (double(image_height)/double(image_width));

            // Camera coordinate frame
            w = unit_vector(lookfrom - lookat);
            u = unit_vector(cross(vup, w));
            v = cross(w, u);

        	// Viewport navigation
	        auto viewport_u = viewport_width * u;
	        auto viewport_v = viewport_height * -v;
            
            pixel_delta_u = viewport_u / image_width;
	        pixel_delta_v = viewport_v / image_height;

	        auto viewport_upper_left = center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
	        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
        
            // Defocus disk basis vectors
            auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
            defocus_disk_u = u * defocus_radius;
            defocus_disk_v = v * defocus_radius;
        }

        ray get_ray(int i, int j){
            // Crete a ray from random point in defocus disk to random point in pixel

            auto offset = sample_square();
            auto pixel_sample = pixel00_loc + ((i + offset.x()) * pixel_delta_u) + ((j + offset.y()) * pixel_delta_v);
            auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
            auto ray_direction = pixel_sample - ray_origin;

            return ray(ray_origin, ray_direction);
        }

        vec3 sample_square() const {
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }

        point3 defocus_disk_sample() const {
            // Returns a random point in the camera defocus disk.
            auto p = random_in_unit_disk();
            return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
        }

        color ray_color(const ray& r, int depth, const hittable& world) {
            if (depth <= 0) return color(0,0,0); // reflection depth reached
            
            hit_record rec;
            if (world.hit(r, interval(0.001, infinity), rec)) {
                //return 0.5 * (rec.normal + color(1,1,1));
                // vec3 direction = random_on_hemisphere(rec.normal); // simple diffuse
                //vec3 direction = rec.normal + random_unit_vector();   // true lambertian
                //return .5 * ray_color(ray(rec.p, direction), depth-1, world); // recurse to absorb light
                
                ray scattered;
                color attenuation;
                if (rec.mat->scatter(r, rec, attenuation, scattered))
                    return attenuation * ray_color(scattered, depth-1, world);
                
                return color(0,0,0);
            }
            vec3 unit_direction = unit_vector(r.direction());
            auto a = 0.5*(unit_direction.y() + 1.0);
            return (1.0-a)*color(1.0, 1.0, 1.0) + a*color(0.5, 0.7, 1.0);
        }
};