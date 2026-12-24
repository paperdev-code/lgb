// shim to serve display _EDID_ on wayland, compiled into shims.so.
// answers randr EDID requests with the kernel EDID for that output.
#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>

// look up the output's name and read the matching sysfs edid.
static unsigned char *read_sysfs_edid(
    Display *display,
    RROutput output,
    size_t *len)
{
  // ensure zero on all non-successful paths
  *len = 0;

  // produce the path on which to find the EDID.
  XRRScreenResources *res = XRRGetScreenResourcesCurrent(
    display,
    DefaultRootWindow(display));
  if (!res)
  {
    return NULL;
  }

  XRROutputInfo *info = XRRGetOutputInfo(display, res, output);
  if (!info)
  {
    XRRFreeScreenResources(res);
    return NULL;
  }

  char pattern[256];
  snprintf(pattern, sizeof pattern, "/sys/class/drm/card*-%s/edid", info->name);
  XRRFreeOutputInfo(info);
  XRRFreeScreenResources(res);

  // find the file itself, when found,
  // read the contents and return that buffer.
  glob_t g;
  if (glob(pattern, 0, NULL, &g) != 0)
  {
    return NULL;
  }

  unsigned char *buf = NULL;
  for (size_t idx = 0; idx < g.gl_pathc && !buf; idx += 1)
  {
    FILE *edid_file = fopen(g.gl_pathv[idx], "rb");
    if (!edid_file)
    {
      continue;
    }

    unsigned char tmp[4096];
    size_t bytes_read = fread(tmp, 1, sizeof tmp, edid_file);
    fclose(edid_file);

    if (bytes_read < 128)
    {
      continue;
    }

    buf = malloc(bytes_read);
    if (buf)
    {
      memcpy(buf, tmp, bytes_read);
      *len = bytes_read;
    }
  }
  globfree(&g);

  return buf;
}

// note: only lists the EDID property
// nothing else is required by LGB.
Atom *XRRListOutputProperties(
    Display *display,
    RROutput output,
    int *props_len)
{
  size_t len = 0;
  *props_len = 0;
  unsigned char *probe = read_sysfs_edid(display, output, &len);

  if (!probe)
  {
    return NULL;
  }
  free(probe);

  Atom *props = malloc(sizeof(Atom));
  if (!props)
  {
    return NULL;
  }
  
  props[0] = XInternAtom(display, "EDID", False);
  *props_len = 1;

  return props;
}

// note: only reads our edid value.
XRRPropertyInfo *XRRQueryOutputProperty(
    Display *display,
    RROutput output,
    Atom /*prop*/)
{
  size_t len = 0;
  unsigned char *edid = read_sysfs_edid(display, output, &len);
  if (!edid)
  {
    return NULL;
  }
  free(edid);

  XRRPropertyInfo *info = calloc(1, sizeof *info);
  if (info) info->immutable = True;
  return info;
}

int XRRGetOutputProperty(
    Display *display,
    RROutput output,
    Atom /*property*/,
    long /*offset*/,
    long /*length*/,
    Bool /*_delete*/,
    Bool /*pending*/,
    Atom /*req_type*/,
    Atom *actual_type,
    int *actual_format,
    unsigned long *nitems,
    unsigned long *bytes_after,
    unsigned char **prop)
{
  size_t len = 0;
  unsigned char *edid = read_sysfs_edid(display, output, &len);
  if (!edid)
  {
    return BadValue;
  }

  *actual_type = XA_INTEGER;
  *actual_format = 8;
  *nitems = len;
  *bytes_after = 0;
  *prop = edid;
  return Success;
}
