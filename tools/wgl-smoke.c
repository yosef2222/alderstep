// Standalone Windows probe. Post input only to our own hidden test window.
#define ALD_HIDDEN_TEST
#include "../desktop/wgl.c"
#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "WGL check failed at %d: %s\n", __LINE__, #expr); \
    ald_close(); return 1; \
} } while (0)

int main(void) {
    CHECK(!ald_open(0, 480));
    for (int pass = 0; pass < 2; pass++) {
        CHECK(ald_open(640, 480));
        CHECK(!ald_open(640, 480));
        printf("OpenGL %s / %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
        CHECK(ald_depth_probe());
        ald_resize(800, 540);
        CHECK(ald_poll() == 0);
        CHECK(ald_width() == 800 && ald_height() == 540);
        CHECK(ald_depth_probe());
        CHECK(PostMessageW(window, WM_KEYDOWN, 'W', 0));
        CHECK(PostMessageW(window, WM_KEYDOWN, VK_SPACE, 0));
        CHECK(PostMessageW(window, WM_KEYUP, VK_SPACE, 0));
        CHECK(ald_poll() == (8 | 32));
        CHECK(ald_poll() == 8);
        CHECK(PostMessageW(window, WM_KILLFOCUS, 0, 0));
        ald_test_click(255, 75);
        CHECK(ald_poll() == 0 && ald_click_x() == 255 && ald_click_y() == 75);
        CHECK(ald_poll() == 0 && ald_click_x() == -1);
        CHECK(!ald_target(801, 200));
        for (int w = 333; w <= 444; w += 111) {
            CHECK(ald_target(w, 207));
            CHECK(!ald_target(5, 5));
            ald_begin(0x182f3a, 0, 0, 510, 0);
            ald_box(0, 0, 0, 120, 120, 120, 0x8bc2c3);
            ald_triangle(-60, -60, 100, 60, -60, 100, 0, 60, 100, 0xffcf81);
            ald_composite(222, 90, 0x12202c);
            CHECK(ald_rgb(225, 93) == 0x182f3a);
            CHECK(ald_rgb(221, 93) == 0x12202c);
            CHECK(ald_rgb(222 + w / 2, 193) != 0x182f3a);
            ald_rect(222, 10, 95, 26, 0xffcf81);
            ald_text(230, 27, 0x12202c, (const uint8_t *)"Alderstep", 9);
            CHECK(ald_rgb(224, 14) == 0xffcf81);
            CHECK(ald_pixels() >= 15);
            ald_finish();
            ald_present();
        }
        uint64_t before = ald_now_us();
        ald_wait_us(1000);
        CHECK(ald_now_us() > before);
        ald_request_close();
        CHECK(ald_poll() == 1);
        ald_close();
        CHECK(!wglGetCurrentContext());
        ald_close();
    }
    puts("Windows depth, resize, input, editor pixels, teardown and reopen passed");
    return 0;
}
