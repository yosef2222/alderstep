// Linux compatibility OpenGL backend. The Blood caller owns one open/close pair.
#define _POSIX_C_SOURCE 200809L
#include <GL/glx.h>
#include <X11/keysym.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

static Display *display;
static Window window;
static Colormap colors;
static GLXContext context;
static Atom wm_delete;
static GLuint font;
static int width, height;
static uint32_t keys;

void ald_close(void) {
    if (!display) return;
    if (context) {
        if (font) glDeleteLists(font, 128);
        glXMakeCurrent(display, None, NULL);
        glXDestroyContext(display, context);
    }
    if (window) XDestroyWindow(display, window);
    if (colors) XFreeColormap(display, colors);
    XCloseDisplay(display);
    display = NULL;
    window = colors = font = keys = 0;
    context = NULL;
}

bool ald_open(int w, int h) {
    if (display || w <= 0 || h <= 0) return false;
    display = XOpenDisplay(NULL);
    if (!display) return false;
    int attr[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_DEPTH_SIZE, 16, None};
    int screen = DefaultScreen(display);
    XVisualInfo *v = glXChooseVisual(display, screen, attr);
    if (!v) { ald_close(); return false; }
    Window root = RootWindow(display, screen);
    colors = XCreateColormap(display, root, v->visual, AllocNone);
    XSetWindowAttributes wa = {
        .colormap = colors,
        .event_mask = KeyPressMask | KeyReleaseMask | StructureNotifyMask | FocusChangeMask
    };
    window = XCreateWindow(display, root, 0, 0, w, h, 0, v->depth, InputOutput,
                           v->visual, CWColormap | CWEventMask, &wa);
    context = glXCreateContext(display, v, NULL, True);
    XFree(v);
    if (!context || !glXMakeCurrent(display, window, context)) { ald_close(); return false; }
    XStoreName(display, window, "Alderstep   /   Field trials");
    wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &wm_delete, 1);
    XMapWindow(display, window);
    XSync(display, False);
    XFontStruct *face = XLoadQueryFont(display, "fixed");
    if (!face) { ald_close(); return false; }
    font = glGenLists(128);
    if (font) glXUseXFont(face->fid, 0, 128, font);
    XFreeFont(display, face);
    if (!font || glGetError() != GL_NO_ERROR) { ald_close(); return false; }
    width = w;
    height = h;
    return true;
}

static uint32_t key_bit(KeySym k) {
    switch (k) {
    case XK_Escape: return 1;
    case XK_Left: case XK_a: return 2;
    case XK_Right: case XK_d: return 4;
    case XK_Up: case XK_w: return 8;
    case XK_Down: case XK_s: return 16;
    case XK_space: return 32;
    case XK_Shift_L: case XK_Shift_R: return 64;
    case XK_Tab: return 128;
    case XK_r: return 256;
    case XK_t: return 512;
    case XK_p: return 1024;
    case XK_period: return 2048;
    case XK_q: return 4096;
    case XK_e: return 8192;
    case XK_F2: return 16384;
    case XK_z: return 32768;
    case XK_y: return 65536;
    default: return 0;
    }
}

uint32_t ald_poll(void) {
    uint32_t pressed = 0;
    while (XPending(display)) {
        XEvent e;
        XNextEvent(display, &e);
        if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == wm_delete) return 1;
        if (e.type == ConfigureNotify) {
            width = e.xconfigure.width;
            height = e.xconfigure.height;
        }
        if (e.type == FocusOut) keys = pressed = 0;
        if (e.type == KeyPress || e.type == KeyRelease) {
            uint32_t bit = key_bit(XLookupKeysym(&e.xkey, 0));
            if (e.type == KeyPress) { keys |= bit; pressed |= bit; }
            else keys &= ~bit;
        }
    }
    return keys | pressed;
}

void ald_request_close(void) {
    XEvent e = {0};
    e.xclient.type = ClientMessage;
    e.xclient.window = window;
    e.xclient.message_type = XInternAtom(display, "WM_PROTOCOLS", False);
    e.xclient.format = 32;
    e.xclient.data.l[0] = wm_delete;
    XSendEvent(display, window, False, NoEventMask, &e);
    XSync(display, False);
}

void ald_resize(int w, int h) {
    if (w <= 0 || h <= 0) return;
    XResizeWindow(display, window, w, h);
    XSync(display, False);
}
int ald_width(void) { return width; }
int ald_height(void) { return height; }
uint64_t ald_now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}
void ald_wait_us(uint64_t us) {
    struct timespec t = {us / 1000000, (us % 1000000) * 1000};
    nanosleep(&t, NULL);
}

static void tint(uint32_t c, float light) {
    glColor3f(((c >> 16) & 255) * light / 255, ((c >> 8) & 255) * light / 255,
              (c & 255) * light / 255);
}

void ald_begin(uint32_t bg, float pitch, float yaw, float span, float center_y) {
    glViewport(0, 0, width, height);
    glClearColor(((bg >> 16) & 255) / 255.f, ((bg >> 8) & 255) / 255.f, (bg & 255) / 255.f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)width / height;
    float half = span * .5f;
    if (aspect < 1.5f) half *= 1.5f / aspect;
    glOrtho(-half * aspect, half * aspect, center_y - half, center_y + half, -2000, 2000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(pitch, 1, 0, 0);
    glRotatef(yaw, 0, 1, 0);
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
void ald_present(void) { glXSwapBuffers(display, window); }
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
