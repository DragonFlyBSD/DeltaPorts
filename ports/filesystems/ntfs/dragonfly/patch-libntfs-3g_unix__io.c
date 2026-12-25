--- libntfs-3g/unix_io.c.orig
+++ libntfs-3g/unix_io.c
@@ -47,6 +47,9 @@
 #ifdef HAVE_FCNTL_H
 #include <fcntl.h>
 #endif
+#if USE_LOCK
+#include <sys/file.h>
+#endif
 #ifdef HAVE_SYS_IOCTL_H
 #include <sys/ioctl.h>
 #endif
@@ -212,9 +215,6 @@
 #if USE_ALIGNED_IO
 	size_t sectsize;
 #endif
-#if USE_LOCK
-	struct flock flk;
-#endif
 	struct stat sbuf;
 	struct unix_filehandle *ufh;
 	int err = 0;
@@ -310,15 +310,6 @@
 	up.up_pwrite	= NULL;
 	up.up_pwritev	= NULL;
 #endif
-#if USE_LOCK
-	memset(&flk, 0, sizeof(flk));
-	if (NDevReadOnly(dev))
-		flk.l_type = F_RDLCK;
-	else
-		flk.l_type = F_WRLCK;
-	flk.l_whence = SEEK_SET;
-	flk.l_start = flk.l_len = 0LL;
-#endif
 #if USE_ALIGNED_IO
 	if (raw_io_get_size(dev) < 0) {
 		err = errno;
@@ -332,7 +323,9 @@
 		NDevSetBlock(dev);
 #endif /* USE_ALIGNED_IO */
 #if USE_LOCK
-	if (!NDevBlock(dev) && fcntl(DEV_FD(dev), F_SETLK, &flk)) {
+	if (!NDevBlock(dev) && flock(DEV_FD(dev),
+	    NDevReadOnly(dev) ? (LOCK_SH | LOCK_NB) : (LOCK_EX | LOCK_NB)) &&
+	    errno != EOPNOTSUPP) {
 		err = errno;
 		ntfs_log_perror("Failed to %s lock '%s'", NDevReadOnly(dev) ? 
 				"read" : "write", dev->d_name);
@@ -370,10 +363,6 @@
 static int ntfs_device_unix_io_close(struct ntfs_device *dev)
 {
 	/* XXX no error if fysnc, fcntl (ublio_close) fails? */
-#if USE_LOCK
-	struct flock flk;
-#endif
-
 	if (!NDevOpen(dev)) {
 		errno = EBADF;
 		ntfs_log_perror("Device %s is not open", dev->d_name);
@@ -386,11 +375,8 @@
 		}
 
 #if USE_LOCK
-	memset(&flk, 0, sizeof(flk));
-	flk.l_type = F_UNLCK;
-	flk.l_whence = SEEK_SET;
-	flk.l_start = flk.l_len = 0LL;
-	if (!NDevBlock(dev) && fcntl(DEV_FD(dev), F_SETLK, &flk))
+	if (!NDevBlock(dev) && flock(DEV_FD(dev), LOCK_UN) &&
+	    errno != EOPNOTSUPP)
 		ntfs_log_perror("Could not unlock %s", dev->d_name);
 #endif
 #if USE_UBLIO
@@ -708,7 +694,7 @@
 #if USE_ALIGNED_IO
 	return aligned_write(dev, buf, count);
 #elif USE_UBLIO
-	if (DEV_HANDLE(dev)->ublio_fh)
+	if (DEV_HANDLE(dev)->ublio_fh) {
 		off_t offset;
 		ssize_t res;
 
