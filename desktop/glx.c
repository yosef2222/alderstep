// Linux compatibility OpenGL backend. The Blood caller owns one open/close pair.
#define _POSIX_C_SOURCE 200809L
#define GL_GLEXT_PROTOTYPES
#include <GL/glx.h>
#include <X11/keysym.h>
#include <math.h>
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
static int click_x, click_y, target_w, target_h;
static GLuint target, image, depth;
static bool offscreen;

void ald_close(void) {
    if (!display) return;
    if (context) {
        if (target) glDeleteFramebuffers(1, &target);
        if (depth) glDeleteRenderbuffers(1, &depth);
        if (image) glDeleteTextures(1, &image);
        if (font) glDeleteLists(font, 128);
        glXMakeCurrent(display, None, NULL);
        glXDestroyContext(display, context);
    }
    if (window) XDestroyWindow(display, window);
    if (colors) XFreeColormap(display, colors);
    XCloseDisplay(display);
    display = NULL;
    window = colors = font = keys = 0;
    target = image = depth = 0;
    target_w = target_h = 0;
    offscreen = false;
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
        .event_mask = KeyPressMask | KeyReleaseMask | StructureNotifyMask | FocusChangeMask | ButtonPressMask
    };
    window = XCreateWindow(display, root, 0, 0, w, h, 0, v->depth, InputOutput,
                           v->visual, CWColormap | CWEventMask, &wa);
    context = glXCreateContext(display, v, NULL, True);
    XFree(v);
    if (!context || !glXMakeCurrent(display, window, context)) { ald_close(); return false; }
    XStoreName(display, window, "Alderstep   /   Field trials");
    XSizeHints hints = {.flags = PMinSize, .min_width = 640, .min_height = 480};
    XSetWMNormalHints(display, window, &hints);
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
    case XK_F5: return 131072;
    default: return 0;
    }
}

uint32_t ald_poll(void) {
    uint32_t pressed = 0;
    click_x = click_y = -1;
    while (XPending(display)) {
        XEvent e;
        XNextEvent(display, &e);
        if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == wm_delete) return 1;
        if (e.type == ConfigureNotify) {
            width = e.xconfigure.width;
            height = e.xconfigure.height;
        }
        if (e.type == FocusOut) keys = pressed = 0;
        if (e.type == ButtonPress && e.xbutton.button == Button1) {
            click_x = e.xbutton.x;
            click_y = e.xbutton.y;
        }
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
int ald_click_x(void) { return click_x; }
int ald_click_y(void) { return click_y; }
void ald_test_click(int x, int y) {
    XEvent e = {0};
    e.xbutton.type = ButtonPress;
    e.xbutton.window = window;
    e.xbutton.button = Button1;
    e.xbutton.x = x;
    e.xbutton.y = y;
    XSendEvent(display, window, False, ButtonPressMask, &e);
    XSync(display, False);
}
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

// One context owns both passes. Commands issued before sampling the texture
// complete in GL order, without a host readback or a cross-context fence.
bool ald_target(int w, int h) {
    if (w <= 0 || h <= 0 || w > width || h > height || offscreen) return false;
    if (!target) {
        glGenFramebuffers(1, &target);
        glGenRenderbuffers(1, &depth);
        glGenTextures(1, &image);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, target);
    if (w != target_w || h != target_h) {
        glBindTexture(GL_TEXTURE_2D, image);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, image, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE || glGetError()) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        target_w = target_h = 0;
        return false;
    }
    target_w = w;
    target_h = h;
    offscreen = true;
    return true;
}

static void ui_projection(void) {
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void ald_composite(int x, int y, uint32_t background) {
    if (!offscreen) return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    offscreen = false;
    ald_begin(background, 0, 0, 1, 0);
    ui_projection();
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, image);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2i(0,1); glVertex2i(x, y);
    glTexCoord2i(1,1); glVertex2i(x + target_w, y);
    glTexCoord2i(1,0); glVertex2i(x + target_w, y + target_h);
    glTexCoord2i(0,0); glVertex2i(x, y + target_h);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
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
