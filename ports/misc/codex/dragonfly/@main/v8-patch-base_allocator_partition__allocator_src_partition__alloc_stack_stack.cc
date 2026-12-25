diff --git third_party/partition_alloc/src/partition_alloc/stack/stack.cc third_party/partition_alloc/src/partition_alloc/stack/stack.cc
index d1851b5f2da8..59a233b1eab6 100644
--- third_party/partition_alloc/src/partition_alloc/stack/stack.cc
+++ third_party/partition_alloc/src/partition_alloc/stack/stack.cc
@@ -63,7 +63,7 @@ void* GetStackTop() {
   return reinterpret_cast<uint8_t*>(ss.ss_sp);
 }
 
-#elif PA_BUILDFLAG(IS_FREEBSD)
+#elif PA_BUILDFLAG(IS_FREEBSD) || PA_BUILDFLAG(IS_DRAGONFLY)
 
 void* GetStackTop() {
    pthread_attr_t attr;
