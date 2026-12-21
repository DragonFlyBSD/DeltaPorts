--- internal/backend/crypto/age/agent/peercred_dragonfly.go.orig
+++ internal/backend/crypto/age/agent/peercred_dragonfly.go
@@ -0,0 +1,57 @@
+//go:build dragonfly
+
+package agent
+
+import (
+	"fmt"
+	"net"
+	"os"
+	"unsafe"
+
+	"golang.org/x/sys/unix"
+)
+
+// struct xucred from sys/ucred.h; x/sys/unix has no Xucred on DragonFly.
+type xucred struct {
+	Version uint32
+	Uid     uint32
+	Ngroups int16
+	Groups  [16]uint32
+	_       uintptr
+}
+
+// verifyPeerCred ensures the remote peer on a Unix domain socket connection
+// belongs to the same UID as the current process using LOCAL_PEERCRED.
+func verifyPeerCred(conn net.Conn) error {
+	uc, ok := conn.(*net.UnixConn)
+	if !ok {
+		return nil
+	}
+
+	rawConn, err := uc.SyscallConn()
+	if err != nil {
+		return fmt.Errorf("failed to access unix socket fd: %w", err)
+	}
+
+	var xuc xucred
+	var sockErr error
+	if err := rawConn.Control(func(fd uintptr) {
+		l := uint32(unsafe.Sizeof(xuc))
+		// level 0, LOCAL_PEERCRED (1), as getpeereid(3) does
+		_, _, e := unix.Syscall6(unix.SYS_GETSOCKOPT, fd, 0, 1,
+			uintptr(unsafe.Pointer(&xuc)), uintptr(unsafe.Pointer(&l)), 0)
+		if e != 0 {
+			sockErr = e
+		}
+	}); err != nil {
+		return fmt.Errorf("failed to inspect peer credentials: %w", err)
+	}
+	if sockErr != nil {
+		return fmt.Errorf("failed to read LOCAL_PEERCRED: %w", sockErr)
+	}
+	if xuc.Version != 0 || xuc.Uid != uint32(os.Getuid()) {
+		return fmt.Errorf("peer UID mismatch: got %d, want %d", xuc.Uid, os.Getuid())
+	}
+
+	return nil
+}
