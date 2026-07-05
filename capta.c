#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/Xatom.h>
#include <Imlib2.h>

#include "imlib.h"

#define MAXPATH 512

typedef struct {
	int	delay;
	int	sel;
	int	focused;
	int	qual;
	char	outpath[MAXPATH];
} Opts;

static Opts opt;

static void
die(const char *msg)
{
	fprintf(stderr, "capta: %s\n", msg);
	exit(1);
}

static void
usage(void)
{
	fprintf(stderr,
		"usage: capta [-s] [-u] [-d sec] [-q 1-100] [file]\n"
		"  -s        select region/window with mouse\n"
		"  -u        capture focused window\n"
		"  -d sec    delay before capture\n"
		"  -q num    image quality 1-100 (default 75)\n"
	);
	exit(0);
}

static void
mkdefname(char *buf, size_t sz)
{
	time_t t;
	struct tm *tm;

	time(&t);
	tm = localtime(&t);
	strftime(buf, sz, "%Y-%m-%d_%H%M%S.png", tm);
}

static Imlib_Image
grabfull(void)
{
	return imlib_create_image_from_drawable(0, 0, 0,
		scr->width, scr->height, 1);
}

static Window
clientwin(Window w)
{
	Atom wms, type = None;
	int fmt, st;
	unsigned char *data = NULL;
	unsigned long ni, ba;
	Window c;

	wms = XInternAtom(dpy, "WM_STATE", True);
	if (wms == None)
		return w;
	st = XGetWindowProperty(dpy, w, wms, 0L, 0L, False,
		(Atom)AnyPropertyType, &type, &fmt, &ni, &ba, &data);
	if (data)
		XFree(data);
	if (st == Success && type != None)
		return w;

	unsigned int nc;
	Window par, rr, *ch = NULL;
	if (!XQueryTree(dpy, w, &rr, &par, &ch, &nc))
		return w;
	c = w;
	for (unsigned int i = 0; i < nc && c == w; i++) {
		st = XGetWindowProperty(dpy, ch[i], wms, 0L, 0L, False,
			(Atom)AnyPropertyType, &type, &fmt, &ni, &ba, &data);
		if (data)
			XFree(data);
		if (st == Success && type != None)
			c = ch[i];
	}
	if (ch)
		XFree(ch);
	return c;
}

static Imlib_Image
grabwin(Window w)
{
	Window cw, pr;
	int rx, ry, wx, wy, ww, wh, bw;
	XWindowAttributes attr;

	cw = clientwin(w);
	if (!XGetWindowAttributes(dpy, cw, &attr))
		return NULL;

	XTranslateCoordinates(dpy, cw, root, 0, 0, &wx, &wy, &pr);
	ww = attr.width;
	wh = attr.height;
	bw = attr.border_width;

	rx = wx - bw;
	ry = wy - bw;
	ww += bw * 2;
	wh += bw * 2;

	if (rx < 0) { ww += rx; rx = 0; }
	if (ry < 0) { wh += ry; ry = 0; }
	if (rx + ww > scr->width)  ww = scr->width  - rx;
	if (ry + wh > scr->height) wh = scr->height - ry;

	if (ww <= 0 || wh <= 0)
		return NULL;

	return imlib_create_image_from_drawable(0, rx, ry, ww, wh, 1);
}

static Imlib_Image
grabfocused(void)
{
	Window fwin = None;
	int rev;

	XGetInputFocus(dpy, &fwin, &rev);
	if (fwin == None || fwin == PointerRoot)
		die("no focused window");
	return grabwin(fwin);
}

static void
selrect(int *ox, int *oy, int *ow, int *oh)
{
	XEvent ev;
	Cursor cur;
	GC gc;
	XGCValues gcv;
	int x1 = 0, y1 = 0, x2 = 0, y2 = 0, btn = 0, done = 0;
	int rx, ry, rw, rh;

	cur = XCreateFontCursor(dpy, XC_crosshair);
	XGrabPointer(dpy, root, False,
		ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
		GrabModeAsync, GrabModeAsync, root, cur, CurrentTime);

	gcv.function   = GXxor;
	gcv.foreground = XWhitePixel(dpy, DefaultScreen(dpy));
	gcv.subwindow_mode = IncludeInferiors;
	gcv.line_width = 1;
	gc = XCreateGC(dpy, root,
		GCFunction | GCForeground | GCSubwindowMode | GCLineWidth, &gcv);

	while (!done) {
		XNextEvent(dpy, &ev);
		switch (ev.type) {
		case ButtonPress:
			btn = 1;
			x1 = x2 = ev.xbutton.x_root;
			y1 = y2 = ev.xbutton.y_root;
			break;
		case MotionNotify:
			if (!btn)
				break;
			rx = (x1 < x2) ? x1 : x2;
			ry = (y1 < y2) ? y1 : y2;
			rw = abs(x2 - x1);
			rh = abs(y2 - y1);
			if (rw > 0 && rh > 0)
				XDrawRectangle(dpy, root, gc, rx, ry, rw, rh);
			x2 = ev.xmotion.x_root;
			y2 = ev.xmotion.y_root;
			rx = (x1 < x2) ? x1 : x2;
			ry = (y1 < y2) ? y1 : y2;
			rw = abs(x2 - x1);
			rh = abs(y2 - y1);
			if (rw > 0 && rh > 0)
				XDrawRectangle(dpy, root, gc, rx, ry, rw, rh);
			XFlush(dpy);
			break;
		case ButtonRelease:
			rx = (x1 < x2) ? x1 : x2;
			ry = (y1 < y2) ? y1 : y2;
			rw = abs(x2 - x1);
			rh = abs(y2 - y1);
			if (rw > 0 && rh > 0) {
				XDrawRectangle(dpy, root, gc, rx, ry, rw, rh);
				XFlush(dpy);
			}
			done = 1;
			break;
		default:
			break;
		}
	}

	XUngrabPointer(dpy, CurrentTime);
	XFreeGC(dpy, gc);
	XFreeCursor(dpy, cur);
	XSync(dpy, False);

	*ox = (x1 < x2) ? x1 : x2;
	*oy = (y1 < y2) ? y1 : y2;
	*ow = abs(x2 - x1);
	*oh = abs(y2 - y1);
}

static Window
winat(int x, int y)
{
	Window w = root, c = root;
	int cx, cy;

	while (c) {
		w = c;
		XTranslateCoordinates(dpy, root, w, x, y, &cx, &cy, &c);
	}
	return w;
}

static Imlib_Image
grabsel(void)
{
	int x, y, w, h;

	selrect(&x, &y, &w, &h);

	if (w < 2 && h < 2) {
		Window target = winat(x, y);
		if (target && target != root)
			return grabwin(target);
		return grabfull();
	}

	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > scr->width)  w = scr->width  - x;
	if (y + h > scr->height) h = scr->height - y;
	if (w <= 0 || h <= 0)
		die("invalid selection");

	return imlib_create_image_from_drawable(0, x, y, w, h, 1);
}

static void
parseargs(int argc, char **argv)
{
	int i;

	opt.qual  = 75;
	opt.delay = 0;
	opt.sel   = 0;
	opt.focused = 0;
	opt.outpath[0] = '\0';

	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			switch (argv[i][1]) {
			case 's':
				opt.sel = 1;
				break;
			case 'u':
				opt.focused = 1;
				break;
			case 'd':
				if (++i >= argc) die("-d requires argument");
				opt.delay = atoi(argv[i]);
				break;
			case 'q':
				if (++i >= argc) die("-q requires argument");
				opt.qual = atoi(argv[i]);
				if (opt.qual < 1)   opt.qual = 1;
				if (opt.qual > 100) opt.qual = 100;
				break;
			case 'h':
				usage();
				break;
			default:
				usage();
				break;
			}
		} else {
			if (strlen(argv[i]) >= MAXPATH)
				die("filename too long");
			strncpy(opt.outpath, argv[i], MAXPATH - 1);
		}
	}
}

int
main(int argc, char **argv)
{
	Imlib_Image img;
	char def[MAXPATH];

	parseargs(argc, argv);
	initx();

	if (opt.delay > 0)
		sleep((unsigned int)opt.delay);

	if (opt.focused)
		img = grabfocused();
	else if (opt.sel)
		img = grabsel();
	else
		img = grabfull();

	if (!img)
		die("failed to grab image");

	if (opt.outpath[0] == '\0') {
		mkdefname(def, sizeof(def));
		saveimg(img, def, opt.qual);
	} else {
		saveimg(img, opt.outpath, opt.qual);
	}

	imlib_context_set_image(img);
	imlib_free_image();
	XCloseDisplay(dpy);
	return 0;
}
