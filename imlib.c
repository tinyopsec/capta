#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <X11/Xlib.h>
#include <Imlib2.h>

#include "imlib.h"

Display	*dpy  = NULL;
Visual	*vis  = NULL;
Colormap cmap;
Window	root  = 0;
Screen	*scr  = NULL;

void
initx(void)
{
	int idx;

	dpy = XOpenDisplay(NULL);
	if (!dpy) {
		fprintf(stderr, "capta: cannot open display\n");
		exit(1);
	}
	idx  = DefaultScreen(dpy);
	scr  = ScreenOfDisplay(dpy, idx);
	vis  = DefaultVisual(dpy, idx);
	cmap = DefaultColormap(dpy, idx);
	root = RootWindow(dpy, idx);

	imlib_context_set_display(dpy);
	imlib_context_set_visual(vis);
	imlib_context_set_colormap(cmap);
	imlib_context_set_drawable(root);
	imlib_context_set_color_modifier(NULL);
	imlib_context_set_operation(IMLIB_OP_COPY);
}

void
saveimg(Imlib_Image img, const char *path, int qual)
{
	Imlib_Load_Error err;

	imlib_context_set_image(img);
	imlib_image_attach_data_value("quality", NULL, qual, NULL);
	imlib_save_image_with_error_return(path, &err);
	if (err) {
		fprintf(stderr, "capta: failed to save %s\n", path);
		exit(1);
	}
}
