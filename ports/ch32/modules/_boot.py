import gc
import vfs
import ch32

bdev = ch32.Flash()

try:
    fs = vfs.VfsLfs2(bdev, progsize=32, readsize=32, lookahead=16, mtime=False)
except OSError:
    # Blank or corrupt: create an empty filesystem.
    vfs.VfsLfs2.mkfs(bdev, progsize=32, readsize=32, lookahead=16)
    fs = vfs.VfsLfs2(bdev, progsize=32, readsize=32, lookahead=16, mtime=False)
vfs.mount(fs, "/")

del fs, bdev, vfs, ch32
gc.collect()
del gc
