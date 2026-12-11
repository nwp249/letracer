class camera {
    public:
        // Image settings
        double aspect_ratio = 1.0;
        int image_width = 100;
        color background;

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

        // Parallelism
        int tile_size = 16;     // split image into 16x16 tiles
        

        void render(const hittable& world){
            initialize();

            // Keep track of tiles
            std::atomic<int> next_tile{0};
            std::atomic<int> tiles_done{0};

            auto worker = [&] {
                for (int t; (t = next_tile++) < w_cnt * h_cnt;) {
                    // x0 and y0 for this the tile the worker thread grabs
                    const int x0 = (t % w_cnt) * tile_size;
                    const int y0 = (t / w_cnt) * tile_size;

                    // same as single thread but only through pixels of tile, capping at image size, save into image buffer
                    for (int j = y0; j < std::min(y0 + tile_size, image_height); j++){
                        for (int i = x0; i < std::min(x0 + tile_size, image_width); i++){
                            color pixel_color(0,0,0);
                            for (int s_j = 0; s_j < sqrt_spp; s_j++) {
                                for (int s_i = 0; s_i < sqrt_spp; s_i++) {
                                    ray r = get_ray(i, j, s_i, s_j);
                                    pixel_color += ray_color(r, max_depth, world);
                                }
                            }
                            image[j * image_width + i] = pixel_samples_scale * pixel_color;
                        }
                    }
                    tiles_done++;
                }
            };

            // worker thread pool
            std::vector<std::thread> pool;
            for (unsigned k = 0; k < std::max(1u, n_threads); k++)
                pool.emplace_back(worker);

            // use this thread to log progress like the single threaded render, but per tile
            // wakes 10 times a second to check, any added time is negligible for the task at hand
            const int total = w_cnt * h_cnt;
            for (int done; (done = tiles_done) < total;) {
                std::clog << "\rProgress: " << (100 * done / total) << "% " << std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            for (auto& t : pool) t.join();

            // write out image buffer
            std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";
            for (const auto& c : image)
                write_color(std::cout, c);


            /* Single thread render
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
            
            */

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
        vec3   defocus_disk_v; // Defocus disk vertical radius

        int w_cnt;       // tiles across
        int h_cnt;       // tiles down
        unsigned int n_threads;   // number of worker threads
        std::vector<color> image; // image buffer

        int sqrt_spp;        // sqrt of samples_per_pixel
        double recip_sqrt_spp; // 1/sqrt_spp

        void initialize(){
            image_height = int(image_width / aspect_ratio);
            image_height = (image_height < 1) ? 1 : image_height;

            // parallelism
            w_cnt = (image_width + tile_size - 1) / tile_size;
            h_cnt = (image_height + tile_size - 1) / tile_size;
            n_threads = std::thread::hardware_concurrency();
            image = std::vector<color>(image_width * image_height);
            
            sqrt_spp = int(std::sqrt(samples_per_pixel));
            pixel_samples_scale = 1.0 / (sqrt_spp * sqrt_spp);
            recip_sqrt_spp = 1.0 / sqrt_spp;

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

        ray get_ray(int i, int j, int si, int sj){
            // Crete a ray from random point in defocus disk to random point around pixel for 
            // stratified sample square si, sj

            auto offset = sample_square_stratified(si, sj);
            auto pixel_sample = pixel00_loc + ((i + offset.x()) * pixel_delta_u) + ((j + offset.y()) * pixel_delta_v);
            auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
            auto ray_direction = pixel_sample - ray_origin;
            auto ray_time = random_double();

            return ray(ray_origin, ray_direction, ray_time);
        }

        vec3 sample_square() const {
            return vec3(random_double() - 0.5, random_double() - 0.5, 0);
        }

        vec3 sample_square_stratified(int s_i, int s_j) const {
            // Returns the vector to a random point in the square sub-pixel specified by grid
            // indices s_i and s_j, for an idealized unit square pixel [-.5,-.5] to [+.5,+.5].

            auto px = ((s_i + random_double()) * recip_sqrt_spp) - 0.5;
            auto py = ((s_j + random_double()) * recip_sqrt_spp) - 0.5;

            return vec3(px, py, 0);
        }

        point3 defocus_disk_sample() const {
            // Returns a random point in the camera defocus disk.
            auto p = random_in_unit_disk();
            return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
        }

        color ray_color(const ray& r, int depth, const hittable& world) {
            if (depth <= 0) return color(0,0,0); // reflection depth reached
            
            hit_record rec;
            if (!world.hit(r, interval(0.001, infinity), rec))
                return background;
        
                
            ray scattered;
            color attenuation;
            color color_from_emission = rec.mat->emitted(rec.u, rec.v, rec.p);
            if (!rec.mat->scatter(r, rec, attenuation, scattered))
                return color_from_emission;

            color color_from_scatter = attenuation * ray_color(scattered, depth-1, world);
            
            return color_from_emission + color_from_scatter;
        }
};