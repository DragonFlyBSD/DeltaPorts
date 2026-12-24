--- ntfsprogs/mkntfs.c.orig
+++ ntfsprogs/mkntfs.c
@@ -3490,7 +3490,7 @@
 		goto done;
 	}
 
-#ifndef __FreeBSD__
+#if !defined(__FreeBSD__) && !defined(__DragonFly__)
 	if (!S_ISBLK(sbuf.st_mode)) {
 		ntfs_log_error("%s is not a block device.\n", vol->dev->d_name);
 		if (!opts.force) {
