#ifndef IMLIB_H
#define IMLIB_H

#include <Imlib2.h>
#include <X11/Xlib.h>

extern Display	*dpy;
extern Visual	*vis;
extern Colormap	cmap;
extern Window	root;
extern Screen	*scr;

void	initx(void);
void	saveimg(Imlib_Image img, const char *path, int qual);

#endif
