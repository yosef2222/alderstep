// Linux compatibility OpenGL backend. The Blood caller owns one open/close pair.
#define _POSIX_C_SOURCE 200809L
#define GL_GLEXT_PROTOTYPES
#include <GL/glx.h>
#include <X11/keysym.h>
#include "drawing.h"
#include <time.h>

static Display *display;
static Window window;
static Colormap colors;
static GLXContext context;
static Atom wm_delete;
static GLuint target, image, depth;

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

void ald_present(void) { glXSwapBuffers(display, window); }
