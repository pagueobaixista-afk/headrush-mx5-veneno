# MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
"""Instalador da VENENO (MX5, Gigboard e Pedalboard).

Monta o firmware neste computador, a partir do atualizador OFICIAL 2.7 baixado do site da inMusic.
Nenhum arquivo da HeadRush vem no pacote. Uso: dois cliques, ou arraste o atualizador oficial (.exe/.zip) para cima dele.
Opcoes: --pt / --en / --es (idioma)."""
import hashlib, json, lzma, os, shutil, struct, sys, tempfile

FROZEN = getattr(sys, 'frozen', False)
HERE = getattr(sys, '_MEIPASS', os.path.dirname(os.path.abspath(__file__)))
BASE = os.path.dirname(os.path.abspath(sys.executable)) if FROZEN else os.getcwd()
sys.path.insert(0, os.path.join(HERE, 'bridge'))
import patcher, ext4, fitpatch, xzblocks, bridgepatch   # MX5 Bridge 0.7 (TicT4x, licenca MIT)

PAYLOAD = os.environ.get('VENENO_PAYLOAD') or os.path.join(HERE, 'payload')
MANIFESTO = json.load(open(os.path.join(PAYLOAD, 'manifest.json'), encoding='utf-8'))
VERSAO, ALVO = MANIFESTO['versao'], MANIFESTO['aparelho']   # mx5, gigboard ou pedalboard
MODELO = bridgepatch.model(ALVO)
AP = MODELO['device']
MOD = '%s VENENO %s' % (AP, VERSAO)
SAIDA, SAIDA_ORIG = '1_INSTALAR_%s_VENENO_%s' % (ALVO.upper(), VERSAO), '2_RESTAURAR_ORIGINAL_2.7'
COR = 'ff1a7f50'
MAGIC_CORE = b'MX5NAMCORE1\0'
sha1 = lambda b: hashlib.sha1(b).hexdigest()


class Falha(Exception):
    pass


LANG = 'en'
TEXTO = {   # pt, en, es
    'titulo': ('{0} - instalador (mod não oficial; use por sua conta e risco)', '{0} - installer (unofficial mod; use at your own risk)', '{0} - instalador (mod no oficial; úselo bajo su propio riesgo)'),
    'usando': ('Usando o atualizador oficial já baixado: {0}', 'Using the official updater already downloaded: {0}', 'Usando el actualizador oficial ya descargado: {0}'),
    'baixa': ('Baixando o atualizador oficial 2.7 do site da inMusic ...', 'Downloading the official 2.7 updater from inMusic ...', 'Descargando el actualizador oficial 2.7 del sitio de inMusic ...'),
    'baixa_falhou': ('''Não consegui baixar o atualizador oficial ({0}). Nada foi gravado no aparelho.
  1. Confira a data, a hora e a internet deste computador e tente de novo.
  2. Se continuar, baixe o arquivo oficial pelo navegador, sem descompactar:
     {1}
  3. Arraste esse ZIP para cima do instalador: ele continua sem baixar nada.''', '''Could not download the official updater ({0}). Nothing was written to the device.
  1. Check the date, time and internet connection on this computer and try again.
  2. If it still fails, download the official file with your browser and do not unzip it:
     {1}
  3. Drag that ZIP onto the installer: it continues without downloading anything.''', '''No se pudo descargar el actualizador oficial ({0}). No se grabó nada en el equipo.
  1. Revise la fecha, la hora y la conexión a internet de este ordenador e inténtelo de nuevo.
  2. Si sigue fallando, descargue el archivo oficial con el navegador, sin descomprimirlo:
     {1}
  3. Arrastre ese ZIP encima del instalador: continúa sin descargar nada.'''),
    'abre': ('Abrindo o atualizador oficial ...', 'Opening the official updater ...', 'Abriendo el actualizador oficial ...'),
    'abre_fs': ('Lendo o firmware oficial ...', 'Reading the official firmware ...', 'Leyendo el firmware oficial ...'),
    'grava': ('Aplicando {0} arquivos ...', 'Applying {0} files ...', 'Aplicando {0} archivos ...'),
    'comprime': ('Tudo conferido. Comprimindo (leva um ou dois minutos) ...', 'All verified. Compressing (takes a minute or two) ...', 'Todo verificado. Comprimiendo (tarda uno o dos minutos) ...'),
    'arte': ('Arte do MX-Edit: {0} imagens', 'MX-Edit art: {0} images', 'Arte del MX-Edit: {0} imágenes'),
    'erro': ('ERRO: {0}', 'ERROR: {0}', 'ERROR: {0}'),
    'falta': ('arquivo não encontrado: {0}', 'file not found: {0}', 'archivo no encontrado: {0}'),
    'invalido': ('pacote do instalador incompleto: extraia o ZIP inteiro de novo', 'installer package incomplete: extract the whole ZIP again', 'paquete del instalador incompleto: extraiga otra vez el ZIP entero'),
    'oficial': ('este não é o firmware oficial 2.7 da HeadRush %s' % AP, 'this is not the official HeadRush %s 2.7 firmware' % AP, 'este no es el firmware oficial 2.7 de la HeadRush %s' % AP),
    'danificado': ('o atualizador oficial está danificado: apague o arquivo e tente de novo', 'the official updater is damaged: delete the file and try again', 'el actualizador oficial está dañado: borre el archivo e inténtelo de nuevo'),
    'confere': ('a conferência de {0} falhou', 'verification of {0} failed', 'falló la verificación de {0}'),
    'config': ('Instalar {0}', 'Install {0}', 'Instalar {0}'),
    'fecha': ('Aperte Enter para fechar.', 'Press Enter to close.', 'Pulse Enter para cerrar.'),
    'rec_mx5': ('Se a MX5 não ligar: segure os footswitches 1 e 2 ao ligar e grave o atualizador oficial.', 'If the MX5 does not start: hold footswitches 1 and 2 while powering on and install the official updater.', 'Si la MX5 no arranca: mantenga los footswitches 1 y 2 al encenderla e instale el actualizador oficial.'),
    'rec_pedalboard': ('Se a Pedalboard não ligar: segure os footswitches 1 e 8 ao ligar e grave o atualizador oficial.', 'If the Pedalboard does not start: hold footswitches 1 and 8 while powering on and install the official updater.', 'Si la Pedalboard no arranca: mantenga los footswitches 1 y 8 al encenderla e instale el actualizador oficial.'),
    'rec_gigboard': ('Atenção: a Gigboard não tem modo de recuperação pelos footswitches. Nunca interrompa a gravação.', 'Warning: the Gigboard has no footswitch recovery mode. Never interrupt the installation.', 'Atención: la Gigboard no tiene modo de recuperación con los footswitches. Nunca interrumpa la instalación.'),
    'pronto': ('''PRONTO: {0}

Para gravar:
  1. Feche Wave Link, DAW, MX-Edit e outros programas de áudio. Faça backup dos seus rigs.
  2. Ligue a {1} na tomada e no computador pelo USB, sem hub.
  3. Na {1}: Global Settings > ... > Firmware Update. Espere a tela de atualização aparecer inteira.
  4. Nessa pasta, abra FirmwareUpdater.exe como administrador e clique em "Instalar {2}".
  5. Não desligue nem tire o cabo até terminar.
Para voltar ao original: use o FirmwareUpdater.exe da pasta {3}.''', '''DONE: {0}

To install it:
  1. Close Wave Link, DAWs, MX-Edit and other audio programs. Back up your rigs.
  2. Connect the {1} to power and to the computer over USB, without a hub.
  3. On the {1}: Global Settings > ... > Firmware Update. Wait until the update screen is fully shown.
  4. In that folder, run FirmwareUpdater.exe as administrator and click "Install {2}".
  5. Do not power off or unplug the cable until it finishes.
To go back to stock: use FirmwareUpdater.exe from the folder {3}.''', '''LISTO: {0}

Para instalarlo:
  1. Cierre Wave Link, DAW, MX-Edit y otros programas de audio. Haga una copia de sus rigs.
  2. Conecte la {1} a la corriente y al ordenador por USB, sin hub.
  3. En la {1}: Global Settings > ... > Firmware Update. Espere a que la pantalla de actualización aparezca entera.
  4. En esa carpeta, abra FirmwareUpdater.exe como administrador y pulse "Instalar {2}".
  5. No apague ni desconecte el cable hasta que termine.
Para volver al original: use el FirmwareUpdater.exe de la carpeta {3}.'''),
}


def T(chave, *a):
    return TEXTO[chave][('pt', 'en', 'es').index(LANG)].format(*a)


def diga(*a):
    print(*a, flush=True)


def escolhe_idioma():
    global LANG
    for l in ('pt', 'en', 'es'):
        if '--' + l in sys.argv:
            LANG = l
            return
    auto = 'en'
    try:
        import ctypes
        auto = {0x16: 'pt', 0x0A: 'es'}.get(ctypes.windll.kernel32.GetUserDefaultUILanguage() & 0x3FF, 'en')
    except Exception:
        pass
    padrao = {'pt': '1', 'en': '2', 'es': '3'}[auto]
    print('1 = Português   2 = English   3 = Español', flush=True)
    try:
        r = input('[%s]: ' % padrao).strip() or padrao
    except EOFError:
        r = padrao
    LANG = {'1': 'pt', '2': 'en', '3': 'es'}.get(r, auto)


def aplica_trechos(dados, blob, magic):
    if blob[:12] != magic:
        raise Falha(T('invalido'))
    base, res, n = blob[12:32].hex(), blob[32:52].hex(), struct.unpack_from('<I', blob, 52)[0]
    if sha1(dados) != base:
        raise Falha(T('oficial'))
    out, i = bytearray(dados), 56
    for _ in range(n):
        off, ln = struct.unpack_from('<II', blob, i)
        out[off:off + ln] = blob[i + 8:i + 8 + ln]
        i += 8 + ln
    out = bytes(out)
    if sha1(out) != res:
        raise Falha(T('confere', '/usr/Evil/Evil'))
    return out


def aplica_edicao(texto, linhas):
    src, out, i = texto.splitlines(keepends=True), [], 0
    for op in linhas:
        if op[0] == '=':
            out += src[i:i + op[1]]
            i += op[1]
        elif op[0] == '-':
            i += op[1]
        else:
            out.append(op[1].encode('utf-8'))
    if i != len(src):
        raise Falha(T('oficial'))
    return b''.join(out)


def grava_no_lugar(fs, path, new):
    """arquivo do mesmo tamanho: sobrescreve os blocos que ele ja ocupa (o /usr/Evil/Evil e grande
    demais para o write_file da Bridge)"""
    ino = fs.inode(fs.lookup(path))
    if fs._size(ino) != len(new):
        raise Falha(T('confere', path))
    if not struct.unpack_from('<I', ino, 0x20)[0] & 0x80000:   # EXTENTS_FL
        raise Falha(T('confere', path))
    runs = fs._extents(ino[0x28:0x28 + 60])   # le arvores de qualquer profundidade (so leitura)
    coberto = bytearray(len(new))
    for lblk, pblk, ln in sorted(runs):
        chunk = new[lblk * fs.bs:(lblk + ln) * fs.bs]
        fs.d[pblk * fs.bs:pblk * fs.bs + len(chunk)] = chunk
        coberto[lblk * fs.bs:lblk * fs.bs + len(chunk)] = b'\1' * len(chunk)
    # trechos sem bloco (arquivo esparso) leem como zeros: o conteudo novo tambem tem de ser zero ali
    i = coberto.find(0)
    while i >= 0:
        j = coberto.find(1, i)
        j = len(new) if j < 0 else j
        if new[i:j].strip(b'\0'):
            raise Falha(T('confere', path))
        i = coberto.find(0, j)


def plano(fs):
    man = MANIFESTO
    files = {}
    for e in man['arquivos']:
        p = e['caminho']
        if e['tipo'] == 'pasta':
            continue
        if e['tipo'] == 'novo':
            data = open(os.path.join(PAYLOAD, e['fonte']), 'rb').read()
        else:
            atual = fs.cat(p)
            if sha1(atual) != e['base_sha1']:
                raise Falha(T('oficial') + ' (%s)' % p)
            if e['tipo'] == 'edicao':
                data = aplica_edicao(atual, e['linhas'])
            else:
                data = aplica_trechos(atual, open(os.path.join(PAYLOAD, e['fonte']), 'rb').read(), MAGIC_CORE)
        if sha1(data) != e['sha1']:
            raise Falha(T('confere', p))
        files[p] = (data, e['modo'], e['uid'], e['gid'])
    return man, files


# Recursos Qt do /usr/Evil/Evil 2.7 de cada aparelho (SHA1 conferido antes): (tabela de nomes, arvore, dados)
_RCC = {
    'mx5': ((44006720, 44035336, 25610928), (44021288, 44044000, 30005624), (44024240, 44046096, 36734176)),
    'gigboard': ((43555912, 43584392, 25498800), (43570344, 43592968, 29554816), (43573296, 43595064, 36283368)),
    'pedalboard': ((44950584, 44984480, 25929080), (44970432, 44996000, 30949512), (44973384, 44998096, 37678064)),
}[ALVO]


def exporta_arte_editor(evil, pasta):
    """Copia as imagens 'Pages/ModuleEditors/img/*.png' (pedais, Amp/, Cab/) do programa do MX5
    para a pasta de arte do MX-Edit, com o nome do bloco/modelo."""
    import zlib
    n = 0
    for ns, tree, data in _RCC:
        rec = lambda i: evil[tree + 22 * i:tree + 22 * i + 22]
        def nome(i):
            off = ns + struct.unpack_from('>I', rec(i), 0)[0]
            ln = struct.unpack_from('>H', evil, off)[0]
            return evil[off + 6:off + 6 + 2 * ln].decode('utf-16-be')
        def anda(i, caminho):
            nonlocal n
            fl = struct.unpack_from('>H', rec(i), 4)[0]
            nm = nome(i) if i else ''
            p = caminho + '/' + nm if i else ''
            if fl & 2:
                c, f = struct.unpack_from('>II', rec(i), 6)
                for k in range(c):
                    anda(f + k, p)
            elif '/ModuleEditors/img/' in p and p.endswith('.png'):
                off = data + struct.unpack_from('>I', rec(i), 10)[0]
                d = evil[off + 4:off + 4 + struct.unpack_from('>I', evil, off)[0]]
                if fl & 1:
                    d = zlib.decompress(d[4:])
                if d[:8] != b'\x89PNG\r\n\x1a\n':
                    raise Falha(T('confere', p))
                rel = p.split('/ModuleEditors/img/')[1]
                dest = os.path.join(pasta, *rel.split('/'))
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                open(dest, 'wb').write(d)
                n += 1
        anda(0, '')
    return n


CAPAS = '/usr/Evil/Scripts/capas/'


def capas_do_mod(files, pasta):
    """Poe por cima as capas do mod (as que o aparelho mostra), que ficam em arquivos separados do programa."""
    n = 0
    for p, (d, *_) in sorted(files.items()):
        if not p.startswith(CAPAS) or not p.endswith('.png') or p.endswith('/bloqueio.png'):
            continue
        dest = os.path.join(pasta, *p[len(CAPAS):].split('/'))
        dir_, nome = os.path.split(dest)
        if not os.path.exists(dest) and os.path.isdir(dir_):   # modelo com nome encurtado na capa: usa o nome do aparelho
            a = nome[:-4].split()
            iguais = [x for x in os.listdir(dir_) if len(a) == 2 and x[:-4].split()[0] == a[0] and x[:-4].split()[-1] == a[1]]
            if len(iguais) == 1:
                dest = os.path.join(dir_, iguais[0])
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        open(dest, 'wb').write(d)
        n += 1
    return n


def monta(raw):
    if not fitpatch.verify(raw):
        raise Falha(T('danificado'))
    if sha1(raw) != MANIFESTO['firmware_oficial_sha1']:
        raise Falha(T('oficial'))
    diga(T('abre_fs'))
    fs = ext4.Ext4(lzma.decompress(fitpatch.extract(raw, 'rootfs')))
    fs.check()
    man, files = plano(fs)
    diga(T('grava', len(files)))
    pastas = sorted((e['caminho'], e['modo']) for e in man['arquivos'] if e['tipo'] == 'pasta')
    if pastas:   # pastas novas (capas): libera grupos ext4 e cria as pastas antes dos arquivos
        import ext4_dir
        precisa = sum((len(d) + 200) // fs.bs + 2 for p, (d, m, u, g) in files.items() if p != '/usr/Evil/Evil') + 256
        ext4_dir.init_grupos(fs, precisa)
        for p, m in pastas:
            ext4_dir.mkdir(fs, p, m)
    for p, (data, mode, uid, gid) in files.items():
        if p == '/usr/Evil/Evil':
            grava_no_lugar(fs, p, data)
        else:
            fs.write_file(p, data, mode, uid, gid)
    img = fs.finish()
    chk = ext4.Ext4(img)
    chk.check()
    for p, (data, mode, uid, gid) in files.items():
        m, got = chk.read(chk.lookup(p))
        if got != data or m != mode:
            raise Falha(T('confere', p))
    diga(T('comprime'))
    xz = xzblocks.compress(img)
    if lzma.decompress(xz) != img:
        raise Falha(T('confere', 'xz'))
    new = fitpatch.replace_image(raw, 'rootfs', xz)
    new = fitpatch.replace_image(new, 'splash', open(os.path.join(PAYLOAD, 'splash.xz'), 'rb').read())
    new = fitpatch.replace_image(new, 'recoverysplash', open(os.path.join(PAYLOAD, 'recoverysplash.xz'), 'rb').read())
    if not fitpatch.verify(new):
        raise Falha(T('confere', 'Update.img'))
    return new, files


def main():
    escolhe_idioma()
    diga(T('titulo', MOD) + '\n')
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    work = tempfile.mkdtemp(prefix='veneno_')
    try:
        src = args[0] if args else os.path.join(BASE, patcher.updater_name(MODELO))
        if not args:
            if os.path.exists(src):
                diga(T('usando', os.path.basename(src)))
            else:
                diga(T('baixa'))
                try:
                    patcher.download(src, MODELO)
                except OSError as e:
                    raise Falha(T('baixa_falhou', e, MODELO['url']))
        if not os.path.exists(src):
            raise Falha(T('falta', src))
        diga(T('abre'))
        folder = patcher.unpack(os.path.abspath(src), work)
        new, files = monta(open(os.path.join(folder, 'Update.img'), 'rb').read())
        arte = os.path.join(BASE, 'MX-Edit', 'arte')
        total = exporta_arte_editor(files['/usr/Evil/Evil'][0], arte)
        capas_do_mod(files, arte)
        diga(T('arte', total))
        out = os.path.join(BASE, SAIDA)
        os.makedirs(out, exist_ok=True)
        open(os.path.join(out, 'Update.img'), 'wb').write(new)
        cfg = json.loads(open(os.path.join(folder, 'Config.json'), encoding='utf-8-sig').read())
        cfg['config'].update(appName='%s - unofficial community mod by @JOHNSTARCZ' % MOD, startButtonText=T('config', MOD),
                             startButtonColour=COR, doneButtonColour=COR, startButtonY=0.84, startButtonWidth=0.52, startButtonHeight=0.075)
        open(os.path.join(out, 'Config.json'), 'w', encoding='utf-8', newline='\n').write(
            json.dumps(cfg, indent=4, ensure_ascii=False) + '\n')
        for name in patcher.UPDATER_FILES:
            if name != 'Config.json':
                shutil.copy(os.path.join(folder, name), os.path.join(out, name))
        shutil.copy(os.path.join(PAYLOAD, 'Background.png'), os.path.join(out, 'Background.png'))
        orig = os.path.join(BASE, SAIDA_ORIG)
        shutil.rmtree(orig, ignore_errors=True)
        shutil.copytree(folder, orig)
    except (Falha, patcher.Fail, ext4.Ext4Error, OSError) as e:
        diga('\n' + T('erro', e))
        return 1
    finally:
        shutil.rmtree(work, ignore_errors=True)
    diga('\n' + T('pronto', out, AP, MOD, SAIDA_ORIG))
    diga(T('rec_' + ALVO))
    return 0


if __name__ == '__main__':
    rc = main()
    if FROZEN:
        try:
            input('\n' + T('fecha'))
        except EOFError:
            pass
    sys.exit(rc)
