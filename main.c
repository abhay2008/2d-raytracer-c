#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Canvas resolution, shape capacity, and shadow ray settings
#define WIDTH 800
#define HEIGHT 800
#define MAX_SHAPES 32
#define RAY_EPS 0.001f

// Geometric obstacle types supported by the ray tracer
typedef enum { SHAPE_CIRCLE, SHAPE_BOX } ShapeType;

typedef struct {
    ShapeType type;
    float x, y;
    float r, w, h;
    Color color;
} Shape;

// Add a circle or box obstacle to the scene list
static int add_shape(Shape *shapes, int *count, ShapeType type, float x, float y, float w, float h) {
    if (*count >= MAX_SHAPES) return 0;
    Color col = (type == SHAPE_CIRCLE) ? (Color){ 52, 82, 122, 255 } : (Color){ 122, 58, 76, 255 };
    shapes[*count] = (Shape){ type, x, y, w, w, h, col };
    (*count)++;
    return 1;
}

// Check whether a point (px, py) lies inside a circle or axis-aligned box
static int inside_shape(float px, float py, Shape s) {
    if (s.type == SHAPE_CIRCLE) {
        float dx = px - s.x, dy = py - s.y;
        return (dx * dx + dy * dy) <= (s.r * s.r);
    }
    return fabsf(px - s.x) <= s.w * 0.5f && fabsf(py - s.y) <= s.h * 0.5f;
}

// Solve quadratic intersection for ray P + t*(L - P) against a circle; return t or -1
static float ray_hit_circle(float x0, float y0, float x1, float y1, Shape c) {
    float dx = x1 - x0, dy = y1 - y0;
    float fx = x0 - c.x, fy = y0 - c.y;
    float a = dx * dx + dy * dy;
    if (a < 1e-6f) return -1.0f;

    float b = 2.0f * (fx * dx + fy * dy);
    float cc = (fx * fx + fy * fy) - (c.r * c.r);
    float disc = b * b - 4.0f * a * cc;
    if (disc < 0.0f) return -1.0f;

    float s = sqrtf(disc);
    float t1 = (-b - s) / (2.0f * a);
    float t2 = (-b + s) / (2.0f * a);
    if (t1 > RAY_EPS && t1 < 1.0f - RAY_EPS) return t1;
    if (t2 > RAY_EPS && t2 < 1.0f - RAY_EPS) return t2;
    return -1.0f;
}

// Clip ray interval [tmin, tmax] against one axis slab [pmin, pmax]
static int clip_slab(float p, float d, float pmin, float pmax, float *tmin, float *tmax) {
    if (fabsf(d) < 1e-7f) return (p >= pmin && p <= pmax);
    float t1 = (pmin - p) / d, t2 = (pmax - p) / d;
    if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
    if (t1 > *tmin) *tmin = t1;
    if (t2 < *tmax) *tmax = t2;
    return *tmin <= *tmax;
}

// Compute ray-box intersection t in (eps, 1 - eps) using the 2D slab method, or -1
static float ray_hit_box(float x0, float y0, float x1, float y1, Shape b) {
    float tmin = 0.0f, tmax = 1.0f;
    if (!clip_slab(x0, x1 - x0, b.x - b.w * 0.5f, b.x + b.w * 0.5f, &tmin, &tmax)) return -1.0f;
    if (!clip_slab(y0, y1 - y0, b.y - b.h * 0.5f, b.y + b.h * 0.5f, &tmin, &tmax)) return -1.0f;
    if (tmax <= RAY_EPS || tmin >= 1.0f - RAY_EPS) return -1.0f;
    return (tmin > RAY_EPS) ? tmin : tmax;
}

// Return closest hit t along ray (x0,y0)->(x1,y1) across all shapes, or -1 if clear
static float trace_ray(float x0, float y0, float x1, float y1, Shape *shapes, int count) {
    float best = 2.0f;
    for (int i = 0; i < count; i++) {
        float t = (shapes[i].type == SHAPE_CIRCLE)
            ? ray_hit_circle(x0, y0, x1, y1, shapes[i])
            : ray_hit_box(x0, y0, x1, y1, shapes[i]);
        if (t >= 0.0f && t < best) best = t;
    }
    return (best <= 1.0f) ? best : -1.0f;
}

// Compute per-pixel obstacle fill, ray-traced shadows, and inverse-square light falloff
static void render_scene(Color *pixels, Vector2 light, Shape *shapes, int count) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            float px = (float)x, py = (float)y;
            int idx = y * WIDTH + x;

            // Check if the pixel is inside any obstacle first
            int hit = -1;
            for (int i = 0; i < count; i++) {
                if (inside_shape(px, py, shapes[i])) { hit = i; break; }
            }
            if (hit >= 0) {
                pixels[idx] = shapes[hit].color;
                continue;
            }

            // Trace a shadow ray from pixel to light source
            if (trace_ray(px, py, light.x, light.y, shapes, count) >= 0.0f) {
                pixels[idx] = (Color){ 16, 19, 28, 255 };
            } else {
                float dx = px - light.x, dy = py - light.y;
                float intensity = 1.0f / (1.0f + 0.000018f * (dx * dx + dy * dy));
                pixels[idx] = (Color){
                    (unsigned char)(255.0f * intensity),
                    (unsigned char)(220.0f * intensity),
                    (unsigned char)(148.0f * intensity),
                    255
                };
            }
        }
    }
}

// Export pixel buffer as a compact binary P6 PPM file
static void save_ppm(const char *path, Color *pixels, int w, int h) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return;
    fprintf(fp, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        unsigned char rgb[3] = { pixels[i].r, pixels[i].g, pixels[i].b };
        fwrite(rgb, 1, 3, fp);
    }
    fclose(fp);
}

// Cast and draw one visual ray from light along angle ang, stopping at nearest obstacle
static void draw_ray_angle(Vector2 light, float ang, Shape *shapes, int count) {
    float tx = light.x + cosf(ang) * 1200.0f;
    float ty = light.y + sinf(ang) * 1200.0f;
    float t = trace_ray(light.x, light.y, tx, ty, shapes, count);

    if (t >= 0.0f) {
        Vector2 hit = { light.x + t * (tx - light.x), light.y + t * (ty - light.y) };
        DrawLineV(light, hit, (Color){ 255, 225, 110, 150 });
        DrawLineV(hit, (Vector2){ tx, ty }, (Color){ 255, 90, 90, 40 });
        DrawCircleV(hit, 3.0f, (Color){ 255, 175, 65, 230 });
    } else {
        DrawLineV(light, (Vector2){ tx, ty }, (Color){ 255, 225, 110, 105 });
    }
}

// Draw 24 radial rays plus rays aimed at obstacle edges and box corners
static void draw_sample_rays(Vector2 light, Shape *shapes, int count) {
    for (int i = 0; i < 24; i++) {
        draw_ray_angle(light, i * (2.0f * PI / 24.0f), shapes, count);
    }
    for (int i = 0; i < count; i++) {
        Shape s = shapes[i];
        if (s.type == SHAPE_CIRCLE) {
            float dx = s.x - light.x, dy = s.y - light.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > s.r + 1.0f) {
                float base = atan2f(dy, dx), span = asinf(s.r / dist) * 0.99f;
                draw_ray_angle(light, base - span, shapes, count);
                draw_ray_angle(light, base + span, shapes, count);
            }
        } else {
            float sx[2] = { -s.w * 0.5f, s.w * 0.5f };
            float sy[2] = { -s.h * 0.5f, s.h * 0.5f };
            for (int ix = 0; ix < 2; ix++) {
                for (int iy = 0; iy < 2; iy++) {
                    draw_ray_angle(light, atan2f(s.y + sy[iy] - light.y, s.x + sx[ix] - light.x), shapes, count);
                }
            }
        }
    }
}

// Draw translucent top control bar and bottom telemetry bar
static void draw_hud(ShapeType mode, float size, Vector2 light, int count, int show_rays, float toast_timer) {
    DrawRectangle(0, 0, WIDTH, 36, (Color){ 12, 15, 22, 205 });
    DrawLine(0, 36, WIDTH, 36, (Color){ 255, 255, 255, 30 });
    DrawText("2D RAYTRACER", 12, 10, 15, (Color){ 250, 185, 85, 255 });

    const char *keys = "Drag: Light | C/B: Circle/Box | Wheel/Arrows: Size | R: Rays | T: Input | Space: Clear | S: Save";
    DrawText(keys, WIDTH - MeasureText(keys, 10) - 12, 13, 10, (Color){ 205, 218, 238, 255 });

    DrawRectangle(0, HEIGHT - 32, WIDTH, 32, (Color){ 12, 15, 22, 205 });
    DrawLine(0, HEIGHT - 32, WIDTH, HEIGHT - 32, (Color){ 255, 255, 255, 30 });

    const char *info = TextFormat("Mode: %s  |  Size: %.0f  |  Light: (%.0f, %.0f)  |  Shapes: %d/%d  |  Rays: %s",
                                  (mode == SHAPE_CIRCLE) ? "Circle" : "Box",
                                  size, light.x, light.y, count, MAX_SHAPES, show_rays ? "ON" : "OFF");
    DrawText(info, 12, HEIGHT - 22, 12, (Color){ 185, 200, 225, 255 });

    const char *fps = TextFormat("%d FPS", GetFPS());
    DrawText(fps, WIDTH - MeasureText(fps, 13) - 12, HEIGHT - 22, 13, (Color){ 125, 235, 165, 255 });

    if (toast_timer > 0.0f) {
        const char *msg = "Saved output.png & output.ppm";
        int tw = MeasureText(msg, 12) + 20;
        DrawRectangle((WIDTH - tw) / 2, 46, tw, 24, (Color){ 20, 30, 45, 220 });
        DrawText(msg, (WIDTH - tw) / 2 + 10, 52, 12, (Color){ 140, 240, 175, 255 });
    }
}

// Read shape or light parameters from stdin when T is pressed
static void handle_terminal_input(Vector2 *light, Shape *shapes, int *count) {
    printf("\n--- TERMINAL INPUT (0..%d) ---\n", WIDTH);
    printf("1: Add Circle (r x y) | 2: Add Box (w h x y) | 3: Move Light (x y)\nChoice: ");
    fflush(stdout);
    int choice = 0;
    if (scanf("%d", &choice) != 1) {
        while (getchar() != '\n' && !feof(stdin));
        return;
    }

    if (choice == 1) {
        float r, x, y;
        printf("Radius X Y: ");
        fflush(stdout);
        if (scanf("%f %f %f", &r, &x, &y) == 3) {
            if (r < 5.0f) r = 5.0f;
            if (add_shape(shapes, count, SHAPE_CIRCLE, x, y, r, r)) printf("[Added Circle] r=%.0f at (%.0f, %.0f)\n", r, x, y);
            else printf("[Full] Max %d shapes reached.\n", MAX_SHAPES);
        }
    } else if (choice == 2) {
        float w, h, x, y;
        printf("Width Height X Y: ");
        fflush(stdout);
        if (scanf("%f %f %f %f", &w, &h, &x, &y) == 4) {
            if (w < 5.0f) w = 5.0f;
            if (h < 5.0f) h = 5.0f;
            if (add_shape(shapes, count, SHAPE_BOX, x, y, w, h)) printf("[Added Box] %.0fx%.0f at (%.0f, %.0f)\n", w, h, x, y);
            else printf("[Full] Max %d shapes reached.\n", MAX_SHAPES);
        }
    } else if (choice == 3) {
        float x, y;
        printf("Light X Y: ");
        fflush(stdout);
        if (scanf("%f %f", &x, &y) == 2) {
            light->x = fminf(fmaxf(x, 0.0f), (float)WIDTH);
            light->y = fminf(fmaxf(y, 0.0f), (float)HEIGHT);
            printf("[Moved Light] (%.0f, %.0f)\n", light->x, light->y);
        }
    }
}

// Clamp coordinate to [lo, hi]
static float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : (v > hi ? hi : v);
}

int main(void) {
    // Initialize Raylib window and pixel streaming texture
    InitWindow(WIDTH, HEIGHT, "2D Ray Tracing in C");
    SetTargetFPS(60);

    Color *pixels = (Color *)malloc(WIDTH * HEIGHT * sizeof(Color));
    if (!pixels) { CloseWindow(); return 1; }
    Image img = { pixels, WIDTH, HEIGHT, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    Texture2D tex = LoadTextureFromImage(img);

    // Default light, shapes, and interactive state
    Vector2 light = { 200.0f, 220.0f };
    Shape shapes[MAX_SHAPES];
    int num_shapes = 0;
    add_shape(shapes, &num_shapes, SHAPE_CIRCLE, 440.0f, 380.0f, 80.0f, 80.0f);
    add_shape(shapes, &num_shapes, SHAPE_BOX, 250.0f, 560.0f, 100.0f, 100.0f);

    ShapeType mode = SHAPE_CIRCLE;
    float size = 50.0f, toast_timer = 0.0f;
    int dirty = 1, show_rays = 0, save_next = 0;

    while (!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();
        float mx = clampf(mouse.x, 0.0f, (float)WIDTH);
        float my = clampf(mouse.y, 0.0f, (float)HEIGHT);

        // Move light with left drag/click or L key
        if ((IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_L)) && (mx != light.x || my != light.y)) {
            light = (Vector2){ mx, my };
            dirty = 1;
        }

        // Resize preview shape via scroll wheel or Up/Down keys
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) size = clampf(size + wheel * 5.0f, 15.0f, 160.0f);
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) size = clampf(size + 5.0f, 15.0f, 160.0f);
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) size = clampf(size - 5.0f, 15.0f, 160.0f);
        if (IsKeyPressed(KEY_TAB)) mode = (mode == SHAPE_CIRCLE) ? SHAPE_BOX : SHAPE_CIRCLE;

        // Place obstacles, toggle rays, read terminal input, clear, or save
        if (IsKeyPressed(KEY_C)) {
            mode = SHAPE_CIRCLE;
            if (add_shape(shapes, &num_shapes, SHAPE_CIRCLE, mx, my, size, size)) dirty = 1;
        }
        if (IsKeyPressed(KEY_B)) {
            mode = SHAPE_BOX;
            if (add_shape(shapes, &num_shapes, SHAPE_BOX, mx, my, size, size)) dirty = 1;
        }
        if (IsKeyPressed(KEY_R)) show_rays = !show_rays;
        if (IsKeyPressed(KEY_T)) { handle_terminal_input(&light, shapes, &num_shapes); dirty = 1; }
        if (IsKeyPressed(KEY_SPACE)) { num_shapes = 0; dirty = 1; }
        if (IsKeyPressed(KEY_S)) save_next = 1;

        // Re-raytrace pixel buffer only when light or obstacles changed
        if (dirty) {
            render_scene(pixels, light, shapes, num_shapes);
            UpdateTexture(tex, pixels);
            dirty = 0;
        }

        // Render scene texture, obstacle outlines, rays, light, ghost preview, and HUD
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(tex, 0, 0, WHITE);

        for (int i = 0; i < num_shapes; i++) {
            Shape s = shapes[i];
            if (s.type == SHAPE_CIRCLE) DrawCircleLinesV((Vector2){ s.x, s.y }, s.r, (Color){ 130, 175, 225, 140 });
            else DrawRectangleLinesEx((Rectangle){ s.x - s.w * 0.5f, s.y - s.h * 0.5f, s.w, s.h }, 1.0f, (Color){ 220, 130, 150, 140 });
        }

        if (show_rays) draw_sample_rays(light, shapes, num_shapes);

        DrawCircleV(light, 16.0f, (Color){ 255, 225, 120, 75 });
        DrawCircleV(light, 6.5f, (Color){ 255, 250, 220, 255 });
        DrawCircleLinesV(light, 6.5f, (Color){ 255, 175, 50, 255 });

        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && mouse.y > 36 && mouse.y < HEIGHT - 32) {
            if (mode == SHAPE_CIRCLE) {
                DrawCircleV(mouse, size, (Color){ 120, 180, 255, 22 });
                DrawCircleLinesEx(mouse, size, 1.5f, (Color){ 170, 210, 255, 135 });
            } else {
                Rectangle preview = { mouse.x - size * 0.5f, mouse.y - size * 0.5f, size, size };
                DrawRectangleRec(preview, (Color){ 255, 140, 160, 22 });
                DrawRectangleLinesEx(preview, 1.5f, (Color){ 255, 175, 190, 135 });
            }
        }

        if (toast_timer > 0.0f) toast_timer -= GetFrameTime();
        draw_hud(mode, size, light, num_shapes, show_rays, toast_timer);
        EndDrawing();

        // Save both PPM buffer and PNG screenshot cleanly after frame finishes
        if (save_next) {
            save_ppm("output.ppm", pixels, WIDTH, HEIGHT);
            TakeScreenshot("output.png");
            printf("[Saved] output.png and output.ppm\n");
            toast_timer = 2.0f;
            save_next = 0;
        }
    }

    // Free texture, pixel buffer, and window resources
    UnloadTexture(tex);
    free(pixels);
    CloseWindow();
    return 0;
}
