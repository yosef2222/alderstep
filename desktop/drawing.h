// Shared compatibility OpenGL drawing. Include in exactly one platform bridge
// after selecting the GL headers. The current context owns the font lists.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

static GLuint font;
static int width, height;
static uint32_t keys;
static int click_x, click_y, target_w, target_h;
static bool offscreen;

int ald_width(void) { return width; }
int ald_height(void) { return height; }
int ald_click_x(void) { return click_x; }
int ald_click_y(void) { return click_y; }

static void tint(uint32_t c, float light) {
    glColor3f(((c >> 16) & 255) * light / 255, ((c >> 8) & 255) * light / 255,
              (c & 255) * light / 255);
}

void ald_begin(uint32_t bg, float pitch, float yaw, float span, float center_y) {
    int w = offscreen ? target_w : width, h = offscreen ? target_h : height;
    glViewport(0, 0, w, h);
    glClearColor(((bg >> 16) & 255) / 255.f, ((bg >> 8) & 255) / 255.f, (bg & 255) / 255.f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)w / h;
    float half = span * .5f;
    if (aspect < 1.5f) half *= 1.5f / aspect;
    glOrtho(-half * aspect, half * aspect, center_y - half, center_y + half, -2000, 2000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(pitch, 1, 0, 0);
    glRotatef(yaw, 0, 1, 0);
}

static void ui_projection(void) {
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void ald_rect(int x, int y, int w, int h, uint32_t color) {
    ui_projection();
    tint(color, 1);
    glRecti(x, y, x + w, y + h);
}

uint32_t ald_rgb(int x, int y) {
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;
    uint8_t rgb[4] = {0};
    glReadPixels(x, height - 1 - y, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    return (uint32_t)rgb[0] << 16 | (uint32_t)rgb[1] << 8 | rgb[2];
}

void ald_triangle(float ax, float ay, float az, float bx, float by, float bz,
                  float cx, float cy, float cz, uint32_t color) {
    float ux = bx-ax, uy = by-ay, uz = bz-az;
    float vx = cx-ax, vy = cy-ay, vz = cz-az;
    float nx = uy*vz-uz*vy, ny = uz*vx-ux*vz, nz = ux*vy-uy*vx;
    float length = sqrtf(nx*nx + ny*ny + nz*nz);
    if (!(length > 0)) return;
    float light = (-.36f*nx + .8f*ny + .46f*nz) / length;
    glBegin(GL_TRIANGLES);
    tint(color, .46f + .54f * fmaxf(0, light));
    glVertex3f(ax, ay, az);
    glVertex3f(bx, by, bz);
    glVertex3f(cx, cy, cz);
    glEnd();
}

void ald_box(float x, float y, float z, float w, float h, float d, uint32_t color) {
    static const int faces[6][4] = {{4,5,7,6},{0,2,3,1},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};
    static const float light[6] = {.83f,.57f,.73f,.62f,1.f,.46f};
    glBegin(GL_QUADS);
    for (int i = 0; i < 6; i++) {
        tint(color, light[i]);
        for (int j = 0; j < 4; j++) {
            int p = faces[i][j];
            glVertex3f(x + ((p & 1) ? w : -w) / 2, y + ((p & 2) ? h : -h) / 2,
                       z + ((p & 4) ? d : -d) / 2);
        }
    }
    glEnd();
}

void ald_text(int x, int y, uint32_t color, const uint8_t *s, size_t n) {
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity(); glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();
    tint(color, 1);
    glRasterPos2i(x, y);
    glListBase(font);
    glCallLists((GLsizei)n, GL_UNSIGNED_BYTE, s);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}
void ald_finish(void) { glFinish(); }

// Draw a nearer triangle first and cover it with a farther triangle.
bool ald_depth_probe(void) {
    ald_begin(0, 0, 0, 2, 0);
    glBegin(GL_TRIANGLES);
    for (int z = 1; z >= 0; z--) {
        tint(z ? 0x00ff00 : 0xff0000, 1);
        glVertex3i(-1,-1,z); glVertex3i(1,-1,z); glVertex3i(0,1,z);
    }
    glEnd();
    uint8_t rgb[4] = {0};
    glReadPixels(width/2, height/2, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, rgb);
    return rgb[1] > 240 && rgb[0] < 16 && glGetError() == GL_NO_ERROR;
}

// A small readback for smoke tests. Count samples different from the corner.
uint64_t ald_pixels(void) {
    uint32_t corner, pixel;
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &corner);
    uint64_t count = 0;
    for (int y = 1; y < 16; y++)
        for (int x = 1; x < 20; x++) {
            glReadPixels(x*width/20, y*height/16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &pixel);
            if (pixel != corner) count++;
        }
    return glGetError() == GL_NO_ERROR ? count : 0;
}
