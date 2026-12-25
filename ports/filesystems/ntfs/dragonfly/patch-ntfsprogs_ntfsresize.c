--- ntfsprogs/ntfsresize.c.orig
+++ ntfsprogs/ntfsresize.c
@@ -4427,6 +4427,8 @@
 		    && !write_bitmap(expand)
 		    && !copy_mftmirr(expand)
 		    && !copy_boot(expand)) {
+			if (!opt.ro_flag)
+				dev = expand->vol->dev;
 			free(expand->vol);
 			expand->vol = (ntfs_volume*)NULL;
 			free(expand->mft_bitmap);
@@ -4434,26 +4436,30 @@
 			if (!opt.ro_flag) {
 				/* the volume must be dirty, do not check */
 				opt.force++;
-				vol = mount_volume();
-				if (vol) {
-					dev = vol->dev;
-					ntfs_log_verbose("Remounting the updated volume\n");
-					expand->vol = vol;
-					ntfs_log_verbose("Delayed runlist updatings\n");
-					delayed_expand(vol, expand->delayed_runlists,
-						expand->progress);
-					expand->delayed_runlists
-						= (struct DELAYED*)NULL;
-					expand_index_sizes(expand);
-		/* rewriting the backup bootsector, no return ticket now ! */
-					res = write_bootsector(expand);
-					if (dev->d_ops->sync(dev) == -1) {
-						printf("Could not sync\n");
-						res = -1;
+				if ((*dev->d_ops->close)(dev)) {
+					printf("Could not close\n");
+				} else {
+					vol = mount_volume();
+					if (vol) {
+						dev = vol->dev;
+						ntfs_log_verbose("Remounting the updated volume\n");
+						expand->vol = vol;
+						ntfs_log_verbose("Delayed runlist updatings\n");
+						delayed_expand(vol, expand->delayed_runlists,
+							expand->progress);
+						expand->delayed_runlists
+							= (struct DELAYED*)NULL;
+						expand_index_sizes(expand);
+			/* rewriting the backup bootsector, no return ticket now ! */
+						res = write_bootsector(expand);
+						if (dev->d_ops->sync(dev) == -1) {
+							printf("Could not sync\n");
+							res = -1;
+						}
+						ntfs_umount(vol,0);
+						if (!res)
+							printf("\nResizing completed successfully\n");
 					}
-					ntfs_umount(vol,0);
-					if (!res)
-						printf("\nResizing completed successfully\n");
 				}
 			} else {
 				ntfs_log_verbose("Delayed runlist updatings\n");
@@ -4522,7 +4528,8 @@
 					ret = really_expand(&expand);
 				}
 			}
-			(*dev->d_ops->close)(dev);
+			if (NDevOpen(dev))
+				(*dev->d_ops->close)(dev);
 		} else {
 			err_exit("Couldn't open volume '%s'!\n", opt.volume);
 		}
