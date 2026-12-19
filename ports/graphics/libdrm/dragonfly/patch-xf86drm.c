--- xf86drm.c.orig	2026-12-17 11:04:10 UTC
+++ xf86drm.c
@@ -3330,6 +3330,8 @@ static bool drmNodeIsDRM(int maj, int mi
     snprintf(path, sizeof(path), "/sys/dev/char/%d:%d/device/drm",
              maj, min);
     return stat(path, &sbuf) == 0;
+#elif defined(__DragonFly__)
+    return true;	/* DragonFly BSD has no fixed major device numbers */
 #elif defined(__FreeBSD__)
     char name[SPECNAMELEN];
 
@@ -3496,6 +3498,32 @@ static char *drmGetMinorNameForFD(int fd
          id + drmGetMinorBase(type));
 
     return strdup(name);
+#elif defined(__DragonFly__)
+    /*
+     * The generic code below pastes the minor of fd into the name of the
+     * requested node type. That only works when fd already is a node of
+     * that type: for a primary node (card0, minor 0) it returns
+     * "/dev/dri/renderD0" instead of "/dev/dri/renderD128".
+     *
+     * DragonFly has no sysfs to go from one node of a GPU to its other
+     * nodes, so ask drmGetDevice2(): it groups the nodes in /dev/dri by
+     * PCI address and only lists nodes that exist. Like on Linux, return
+     * NULL if the device has no node of the requested type.
+     */
+    drmDevicePtr dev;
+    char *name = NULL;
+
+    if (type < 0 || type >= DRM_NODE_MAX)
+        return NULL;
+
+    if (drmGetDevice2(fd, 0, &dev) != 0)
+        return NULL;
+
+    if (dev->available_nodes & (1 << type))
+        name = strdup(dev->nodes[type]);
+
+    drmFreeDevice(&dev);
+    return name;
 #else
     struct stat sbuf;
     char buf[PATH_MAX + 1];
