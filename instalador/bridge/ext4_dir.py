# MX5 VENENO (MX5 NAM A2) - mod comunitario nao oficial por @JOHNSTARCZ (Starcz), 2026. Ver AVISO_IA.md.
# Estude, aprenda e se inspire com credito ao autor; nao copie de forma abusiva.
# Licencas de terceiros continuam valendo.
"""v11.6: cria diretorio numa imagem ext4 usando a biblioteca ext4.py (que so cria arquivos).
Sempre conferir o resultado com e2fsck -fn (WSL) antes de usar a imagem.
"""
import struct
import ext4

def mkdir(fs, path, mode=0o40755):
    parent, _, name = path.rstrip("/").rpartition("/")
    pino = fs.lookup(parent or "/")
    if fs.exists(path):
        return fs.lookup(path)
    g = (pino - 1) // fs.ipg
    n = fs._alloc_inode(g)
    blk = fs._alloc_blocks(1, near=fs._dir_blocks(pino)[0][1])[0][0]
    end_limit = fs.bs - (12 if fs.csum else 0)
    o = blk * fs.bs
    fs.d[o:o + fs.bs] = bytes(fs.bs)
    struct.pack_into("<IHBB", fs.d, o, n, 12, 1, 2); fs.d[o + 8:o + 9] = b"."
    struct.pack_into("<IHBB", fs.d, o + 12, pino, end_limit - 12, 2, 2); fs.d[o + 20:o + 22] = b".."
    if fs.csum:
        struct.pack_into("<IHBB", fs.d, o + fs.bs - 12, 0, 12, 0, 0xDE)
    ino = bytearray(fs.inode_size)
    struct.pack_into("<H", ino, 0x00, mode)
    struct.pack_into("<I", ino, 0x04, fs.bs)
    struct.pack_into("<III", ino, 0x08, fs.now, fs.now, fs.now)   # atime, ctime, mtime
    struct.pack_into("<H", ino, 0x1A, 2)                           # links: "." e a entrada no pai
    struct.pack_into("<I", ino, 0x1C, fs.bs // 512)
    struct.pack_into("<I", ino, 0x20, ext4.EXTENTS_FL)
    fs._set_extents(ino, [(0, blk, 1)])
    fs._put_inode(n, ino)
    fs._dir_csum(n, blk)
    fs._add_dirent(pino, name, n, 2)
    pi = bytearray(fs.inode(pino))
    struct.pack_into("<H", pi, 0x1A, struct.unpack_from("<H", pi, 0x1A)[0] + 1)
    fs._put_inode(pino, pi)
    fs._touch_dir(pino)
    gn = (n - 1) // fs.ipg
    fs._gd_set(gn, 0x10, "H", fs._gd_get(gn, 0x10, "H") + 1)        # bg_used_dirs_count
    fs._gd_finish(gn)
    return n


def init_grupos(fs, blocos):
    """Libera para alocacao grupos com BLOCK_UNINIT que estao 100% livres (sem copia de superbloco/GDT,
    metadados em outro grupo pelo flex_bg): zera o bitmap de blocos, tira a flag e refaz as somas.
    Para quando houver 'blocos' livres em grupos inicializados. Devolve os grupos liberados."""
    BLOCK_UNINIT = 0x2
    livres = sum(fs._gd_get(g, 0x0C, "H") for g in range(fs.groups) if not fs._gd_get(g, 0x12, "H") & BLOCK_UNINIT)
    feitos = []
    for g in range(fs.groups - 1):          # o ultimo grupo pode ser parcial: fica de fora
        if livres >= blocos:
            break
        fl = fs._gd_get(g, 0x12, "H")
        if not fl & BLOCK_UNINIT or fs._gd_get(g, 0x0C, "H") != fs.bpg:
            continue
        bm = fs._bitmap(g)
        if not (fs.first_data_block + g * fs.bpg <= bm // fs.bs < fs.first_data_block + (g + 1) * fs.bpg):
            fs.d[bm:bm + fs.bs] = bytes(fs.bs)
            fs._gd_set(g, 0x12, "H", fl & ~BLOCK_UNINIT)
            fs._bitmap_csum(g)
            fs._gd_finish(g)
            livres += fs.bpg; feitos.append(g)
    if livres < blocos:
        raise ext4.Ext4Error("init_grupos: faltam blocos (%d de %d)" % (livres, blocos))
    return feitos
