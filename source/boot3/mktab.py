"""gk tab in GTA VI's own Settings menu (01.002.001), generated into gk_tab.h.

Same engine mechanism VI-Patch 1.9 uses for its VI-PATCH tab (decoded from its patch bytes and the game code),
built from scratch with gk's own names, rows and memory, so both tabs can be loaded together:
  * text:   the game's text lookup (0x1f6b340, esi = joaat hash) returns our string objects. Hooked one instruction
            later than VI-Patch (0x1f6b348, after the prologue), so both lookups chain.
  * tab:    the tab bar builder calls the tab container's virtual add at 0x51d2085; our cave appends a tab object
            (game class, vtable 0xa0dd8c0) first. VI-Patch hooks the instruction before (0x51d207e).
  * rows:   after the settings registry is built (0x52bf075, one instruction after VI-Patch's 0x52bf070) our member
            descriptors are registered with 0x52c0010. Each member points to a row record (page, section, title,
            description, slider range) and to a u32 value in memory the game never uses. The launcher keeps the
            values and /data/lpz/gk.txt in step.
Memory (page slack after the game's own sections, checked zero and unchanged at runtime, 2026-12-03):
  code   0x8f69380..0x8f69400 and 0x8f6b7d0..0x8f6b880 (.text slack; VI-Patch's caves are around, not here;
         gk's frame-gen blob ends at 0x8f6b7c9)
  rodata 0xa3eda40..0xa3f0000 (RELRO slack; gk's force120 symbols use 0xa3eda00..0xa3eda17)
  rw     0xe7c5500..0xe7c6000 (bss slack; VI-Patch starts at 0xe7c6000, gk's third-buffer record at 0xe7c6f80)
"""
import os, struct, subprocess, sys, tempfile

B = 0x400000
CODE_A, CODE_A_END = 0x8f69380, 0x8f69400
# Everything after gk's frame-gen blob (0x8f6b7c9) up to the page end is overwritten when the frame-gen process
# injects the blob (found with ps5debug-NG 2026-12-04: the page then holds the injector's constant data), so all our
# code lives BEFORE the blob: after gk's force120 cave (0x8f69500 + 111) and below the blob at 0x8f6a600.
CODE_B, CODE_B_END = 0x8f69580, 0x8f69680
CODE_C, CODE_C_END = 0x8f69680, 0x8f696c0
RO, RO_END = 0xa3eda40, 0xa3eff00   # 0xa3eff00..: no-dark-edges constants (gk_patches.h)
RW, RW_END = 0xe7c5500, 0xe7c6000

# game addresses (rva)
H_TEXT, H_TEXT_ORIG, TEXT_RESUME = 0x1f6b348, bytes.fromhex('4155415453'), 0x1f6b34d
H_TAB, H_TAB_ORIG = 0x51d2085, bytes.fromhex('ff9080000000')
H_ROWS, H_ROWS_ORIG = 0x52bf075, bytes.fromhex('418b94241c020000')
H_FLAG, H_FLAG_ORIG, H_FLAG_NEW = 0x52e964a, bytes.fromhex('b102'), bytes.fromhex('b100')
F_NEW, F_TABCTOR, F_ADDTAB, F_REGISTER = 0x6b700, 0xab31a0, 0x21c6600, 0x52c0010
VT_TAB, MEMBER_TYPE, PROVIDER_FN3, TAB_PTR0 = 0xa0dd8c0, 0xa291370, 0x1a1c230, 0xa0ccf00
H_COMMON = 0xe4df46d5   # the game's own constant in tab records


def joaat(s):
    h = 0
    for c in s.lower().encode():
        h = (h + c) & 0xffffffff; h = (h + (h << 10)) & 0xffffffff; h ^= h >> 6
    h = (h + (h << 3)) & 0xffffffff; h ^= h >> 11
    return (h + (h << 15)) & 0xffffffff


PAGE = joaat('gk_page')
# test builds: argv[5] = an existing page id (hex) -> rows go into that stock tab, no tab of our own
STOCK_PAGE = int(sys.argv[5], 16) if len(sys.argv) > 5 else 0
if STOCK_PAGE: PAGE = STOCK_PAGE
TAB_NAME = joaat('gklsfg')
TAB_TITLE = joaat('gk_tab')
# sections: (key, title, order; higher shows first)
SECTIONS = [('framegen', 'Frame Generation', 9), ('visual', 'Visual Fixes', 8), ('graphics', 'Graphics and Game Fixes (next start)', 7)]
# rows: (gk.txt key, section, title, description, kind, min, max, step). kind 0 = on/off, 1 = slider
ROWS = [
    ('fg', 'framegen', 'Frame Generation', 'LSFG frame generation. Doubles the frames you see. Added by Amalgam.', 0, 0, 1, 1),
    # sliders follow VI-Patch's convention: 0-based steps of 1, the description says what each number means
    ('fps_target', 'framegen', 'Target FPS', '0 = 30 real frames shown as 60 (most even pacing), 1 = 40 real shown as 80 (smoother, more responsive). Applies at once.', 1, 0, 1, 1),
    ('drs_min', 'framegen', 'Lowest Render Scale', '0 = 40%, 1 = 45%, 2 = 50%, 3 = 55%, 4 = 60%, 5 = 65% of 4K. Dynamic resolution never goes lower. Applies at once.', 1, 0, 5, 1),
    ('drs_max', 'framegen', 'Highest Render Scale', '0 = 50%, 1 = 55%, 2 = 60%, 3 = 65% of 4K. Dynamic resolution climbs back up to this. Applies at once.', 1, 0, 3, 1),
    ('sharp', 'framegen', 'Sharpness', 'Sharpening of the final image. 0 = Off, 4 = default, 6 = strongest.', 1, 0, 6, 1),
    ('fila', 'framegen', 'Latency vs Smoothness', '0 = Unlimited, 1 = Lower lag, 2 = Smoother (default).', 1, 0, 2, 1),
    ('fps_counter', 'framegen', 'FPS Counter', 'Shows real and shown FPS in the corner.', 0, 0, 1, 1),
    ('no_vignette', 'visual', 'No Vignette', 'Removes the dark corners when driving fast or aiming. Applies at once.', 0, 0, 1, 1),
    ('no_dark_edges', 'visual', 'No Dark Edges', 'Removes the darkening at the top, bottom and sides of the screen. Applies at once.', 0, 0, 1, 1),
    ('no_dof', 'visual', 'No Depth of Field', 'Turns off the background blur. Applies at once.', 0, 0, 1, 1),
    ('no_lens_flare', 'visual', 'No Lens Flare', 'Removes lens flares from the sun and lights. Applies at the next start.', 0, 0, 1, 1),
    ('skip_intro', 'visual', 'Skip Intro Logos', 'Skips the Rockstar logo movie. Applies at the next start.', 0, 0, 1, 1),
    ('low_shadows', 'graphics', 'Low Shadows', 'Lighter shadow maps for more FPS. Applies at the next start.', 0, 0, 1, 1),
    ('low_volumetric', 'graphics', 'Low Volumetrics', 'Lighter clouds and fog for more FPS. Applies at the next start.', 0, 0, 1, 1),
    ('low_reflections', 'graphics', 'Low Reflections', 'Smaller reflection map for more FPS. Applies at the next start.', 0, 0, 1, 1),
    ('low_bvh', 'graphics', 'Low RT BVH', 'Lighter ray tracing structure for more FPS. Applies at the next start.', 0, 0, 1, 1),
    ('motion_blur', 'graphics', 'Motion Blur', 'Off is best with frame generation. Applies at the next start.', 0, 0, 1, 1),
    ('weather_fix', 'graphics', 'Weather Fix', 'Rain, clouds, fog and storms come back. Applies at the next start.', 0, 0, 1, 1),
    ('close_fix', 'graphics', 'Close Fix', 'No CE-108255-1 error when closing the game. Applies at the next start.', 0, 0, 1, 1),
]
MEMBER_SZ, ROWREC_SZ = 104, 80
PREFIX = sys.argv[2] if len(sys.argv) > 2 else 'GKT'
if len(sys.argv) > 3:   # test builds: the first N rows, or a comma list of keys, or 'bools'
    sel = sys.argv[3]
    if sel.isdigit(): ROWS = ROWS[:int(sel)]
    elif sel == 'bools': ROWS = [r for r in ROWS if not r[4]]
    else: ROWS = [r for r in ROWS if r[0] in sel.split(',')]


class Area:
    def __init__(s, base, end):
        s.base, s.end, s.buf = base, end, bytearray()
    def alloc(s, n, align=8):
        while (s.base + len(s.buf)) % align: s.buf += b'\0'
        a = s.base + len(s.buf); s.buf += b'\0' * n
        assert s.base + len(s.buf) <= s.end, ('area full', hex(s.base))
        return a
    def put(s, a, data):
        o = a - s.base; s.buf[o:o + len(data)] = data


ro, rw = Area(RO, RO_END), Area(RW, RW_END)
q = lambda v: struct.pack('<Q', v)
abs_ = lambda rva: B + rva

# --- text: table {u32 count, pad; {u32 hash, pad, u64 obj}...}, objects {u64 vtable, u64 char*}, vtable 8 slots
texts = [(TAB_TITLE, 'Graphics')] + [(joaat('gk_sec_' + k), t) for k, t, _ in SECTIONS]
for r in ROWS:
    texts += [(joaat('gk_' + r[0]), r[2]), (joaat('gk_' + r[0] + '_desc'), r[3])]
assert len({h for h, _ in texts}) == len(texts), 'hash collision'
text_vt = ro.alloc(64)
text_tbl = ro.alloc(8 + 16 * len(texts))
objs = [ro.alloc(16) for _ in texts]
strs = []
for _, t in texts:
    b = t.encode('utf-8') + b'\0'; a = ro.alloc(len(b), 1); ro.put(a, b); strs.append(a)
ro.put(text_tbl, struct.pack('<II', len(texts), 0))
for i, ((h, _), o, s_) in enumerate(zip(texts, objs, strs)):
    ro.put(text_tbl + 8 + 16 * i, struct.pack('<II', h, 0) + q(abs_(o)))
    ro.put(o, q(abs_(text_vt)) + q(abs_(s_)))

# --- tab record (copied into the game's tab object +0x10..+0x40)
tab_rec = ro.alloc(48)
ro.put(tab_rec, q(abs_(TAB_PTR0)) + q(0) + q(0) + struct.pack('<IIII', PAGE, TAB_NAME, TAB_TITLE, H_COMMON) + q(0))
provider = ro.alloc(24)
# Attribute reader (member +0x58 = {vtable, row record}): the game asks it for row-record fields by the hash held in
# its own attribute-name globals and gets the field's address. Same 17 attributes and offsets as VI-Patch's.
ATTRS = [(0xe799360, 0x0), (0xe79935c, 0x8), (0xe799380, 0x10), (0xe799384, 0x14), (0xe799350, 0x18), (0xe556850, 0x20),
         (0xe799358, 0x24), (0xe5606e8, 0x28), (0xe5606f8, 0x2c), (0xe560708, 0x30), (0xe5606c8, 0x34), (0xe5606d8, 0x38),
         (0xe560718, 0x3c), (0xe75a7f0, 0x40), (0xe75a800, 0x44), (0xe7c4668, 0x48), (0xe79938c, 0x4c)]
attr_tbl = ro.alloc(16 * (len(ATTRS) + 1))
ro.put(attr_tbl, b''.join(q(abs_(a)) + q(o) for a, o in ATTRS) + q(0) + q(0))
row_list = ro.alloc(8 * (len(ROWS) + 1))

# --- rows: value (rw), member (rw), row record (ro)
head = rw.alloc(0x40)
rw.put(head, q(abs_(head + 0x20)) * 2)
vals = [rw.alloc(4, 4) for _ in ROWS]
members = [rw.alloc(MEMBER_SZ) for _ in ROWS]
sec_order = {k: o for k, _, o in SECTIONS}
# Row sort numbers: below 983 the game crashes when the Settings page opens (found by on-console bisection,
# 2026-12-03: 19 rows from 1000 crashed at 982; from 1010 they work; VI-Patch stays within 983..1011).
order = int(sys.argv[4]) if len(sys.argv) > 4 else 1010   # first row's sort number, counting down
assert order - len(ROWS) + 1 >= 983, 'row sort numbers below 983 crash the Settings page'
for r, v, m in zip(ROWS, vals, members):
    key, sec, _, _, kind, lo, hi, st = r
    rr = ro.alloc(ROWREC_SZ)
    w = [PAGE, PAGE, joaat('gk_sec_' + sec), sec_order[sec], joaat('gk_' + key), joaat('gk_' + key + '_desc'), kind, 0, 0, order]
    w += [lo, hi, st] if kind else [0] * 3
    ro.put(rr, struct.pack('<20I', *(w + [0] * (20 - len(w)))))
    order -= 1
    mem = q(abs_(m + 0x18)) + q(0) + q(abs_(v)) + q(abs_(MEMBER_TYPE)) + q(abs_(m + 0x28)) + q(abs_(m + 0x58)) + q(0) + q(0)
    mem += struct.pack('<IBBBB', joaat('gk_' + key + '_m'), 6 if kind else 0, 0, 1, 0) + q(0xffff) + q(0)
    mem += q(abs_(provider)) + q(abs_(rr))
    assert len(mem) == MEMBER_SZ
    rw.put(m, mem)
ro.put(row_list, b''.join(q(abs_(m)) for m in members) + q(0))

# --- code
ASM = {
    CODE_A: f'''
gk_text:                       # 0x1f6b348, after the prologue push rbp/mov rbp,rsp/push r15/push r14
    lea r10, [rip + TEXT_TBL]
    mov r11d, dword ptr [r10]
    add r10, 8
1:  test r11d, r11d
    je 3f
    cmp esi, dword ptr [r10]
    je 2f
    add r10, 16
    dec r11d
    jmp 1b
2:  mov rax, qword ptr [r10 + 8]
    pop r14
    pop r15
    pop rbp
    ret
3:  push r13
    push r12
    push rbx
    jmp TEXT_RESUME
gk_rows:                       # called from 0x52bf075 (replaces mov edx, [r12 + 0x21c])
    push rbx
    mov eax, dword ptr [r12 + 0x22c]
    mov dword ptr [rip + HEAD + 0x10], eax
    mov qword ptr [rip + HEAD + 0x18], r12
    lea rbx, [rip + ROW_LIST]
4:  mov rsi, qword ptr [rbx]
    test rsi, rsi
    je 5f
    lea rdi, [rip + HEAD]
    call F_REGISTER
    add rbx, 8
    jmp 4b
5:  pop rbx
    mov edx, dword ptr [r12 + 0x21c]
    ret
''',
    CODE_C: f'''
gk_attr_has:                   # vtable +0: bool, field exists
    call gk_attr_find
    test rax, rax
    setne al
    ret
gk_attr_find:                  # vtable +8: rdi = (vtable, row record), esi = attribute hash -> field address or 0
    mov rax, qword ptr [rdi + 8]
    lea rcx, [rip + ATTR_TBL]
7:  mov rdx, qword ptr [rcx]
    test rdx, rdx
    je 8f
    cmp esi, dword ptr [rdx]
    je 9f
    add rcx, 16
    jmp 7b
9:  add rax, qword ptr [rcx + 8]
    ret
8:  xor eax, eax
    ret
''',
    CODE_B: f'''
gk_ret0:
    xor eax, eax
    ret
gk_getstr:
    mov rax, qword ptr [rdi + 8]
    mov qword ptr [rdx + 0x18], rax
    mov eax, 1
    ret
gk_tab:                        # called from 0x51d2085 (replaces call [rax + 0x80], rax = [r13], rdi = r13)
    push rbx
    push r12
    push r15
    mov r15d, dword ptr [r13 + 0x1c]
    mov rax, qword ptr [rbp - 0x58]
    mov ebx, dword ptr [rax]
    mov edi, 0x40
    call F_NEW
    test rax, rax
    je 6f
    mov r12, rax
    and qword ptr [rax + 8], 0
    mov rdi, rax
    call F_TABCTOR
    lea rax, [rip + VT_TAB]
    mov qword ptr [r12], rax
    vmovups ymm0, ymmword ptr [rip + TAB_REC]
    vmovups ymmword ptr [r12 + 0x10], ymm0
    vmovups xmm0, xmmword ptr [rip + TAB_REC + 0x20]
    vmovups xmmword ptr [r12 + 0x30], xmm0
    vzeroupper
    cmp ebx, r15d
    sete byte ptr [r12 + 0x38]
    mov rdi, r13
    mov rsi, r12
    call F_ADDTAB
6:  pop r15
    pop r12
    pop rbx
    mov rax, qword ptr [r13]
    mov rdi, r13
    jmp qword ptr [rax + 0x80]
''',
}
SYMS = dict(TEXT_TBL=text_tbl, TEXT_RESUME=TEXT_RESUME, HEAD=head, ROW_LIST=row_list, F_REGISTER=F_REGISTER,
            F_NEW=F_NEW, F_TABCTOR=F_TABCTOR, VT_TAB=VT_TAB, TAB_REC=tab_rec, F_ADDTAB=F_ADDTAB, ATTR_TBL=attr_tbl)


def assemble(addr, src):
    d = tempfile.mkdtemp()
    s = '.intel_syntax noprefix\n.text\n' + src   # game addresses come from the linker (--defsym), so rel32 is exact
    open(f'{d}/c.s', 'w').write(s)
    subprocess.check_call(['clang', '-target', 'x86_64-unknown-none', '-c', f'{d}/c.s', '-o', f'{d}/c.o'])
    subprocess.check_call(['ld.lld', '-m', 'elf_x86_64', '--section-start=.text=%#x' % (B + addr), '-e', '0', *[f'--defsym={k}={B + v:#x}' for k, v in SYMS.items()], '-o', f'{d}/c.elf', f'{d}/c.o'])
    subprocess.check_call(['llvm-objcopy', '-O', 'binary', '-j', '.text', f'{d}/c.elf', f'{d}/c.bin'])
    nm = subprocess.check_output(['llvm-nm', f'{d}/c.elf']).decode()
    syms = {l.split()[2]: int(l.split()[0], 16) - B for l in nm.splitlines() if l.split()[2].startswith('gk_')}
    return open(f'{d}/c.bin', 'rb').read(), syms


code = {}
labels = {}
for addr, src in ASM.items():
    b, sy = assemble(addr, src); code[addr] = b; labels.update(sy)
assert len(code[CODE_A]) <= CODE_A_END - CODE_A, ('code A too big', len(code[CODE_A]))
assert len(code[CODE_B]) <= CODE_B_END - CODE_B, ('code B too big', len(code[CODE_B]))
assert len(code[CODE_C]) <= CODE_C_END - CODE_C, ('code C too big', len(code[CODE_C]))
ro.put(text_vt, b''.join(q(abs_(labels['gk_getstr' if i == 2 else 'gk_ret0'])) for i in range(8)))
ro.put(provider, q(abs_(labels['gk_attr_has'])) + q(abs_(labels['gk_attr_find'])) + q(abs_(PROVIDER_FN3)))


def rel(op, at, to, n):
    return bytes([op]) + struct.pack('<i', to - (at + 5)) + b'\x90' * (n - 5)


# patch lines: (rva, new bytes, expected old bytes or None = must be zero/int3)
lines = [(RO, bytes(ro.buf), None), (RW, bytes(rw.buf), None)]
lines += [(a, b, None) for a, b in code.items()]
lines += [(H_TEXT, rel(0xe9, H_TEXT, labels['gk_text'], 5), H_TEXT_ORIG),
          *([] if STOCK_PAGE else [(H_TAB, rel(0xe8, H_TAB, labels['gk_tab'], 6), H_TAB_ORIG)]),
          (H_ROWS, rel(0xe8, H_ROWS, labels['gk_rows'], 8), H_ROWS_ORIG)]

with open(sys.argv[1] if len(sys.argv) > 1 else 'gk_tab.h', 'w', newline='\n') as f:
    f.write('/* generated by mktab.py: gk tab in GTA VI Settings. Do not edit. */\n#pragma once\n#include <stdint.h>\n')
    for i, (a, b, o) in enumerate(lines):
        f.write(f'static const uint8_t GKT_NEW{i}[{len(b)}] = {{{",".join(str(x) for x in b)}}};\n')
        if o: f.write(f'static const uint8_t GKT_OLD{i}[{len(o)}] = {{{",".join(str(x) for x in o)}}};\n')
    f.write('struct gkt_line { uint32_t rva, len; const uint8_t *new_, *old; };\n')
    f.write('static const struct gkt_line GKT_LINES[] = {\n')
    for i, (a, b, o) in enumerate(lines):
        f.write(f'  {{{a:#x}, {len(b)}, GKT_NEW{i}, {f"GKT_OLD{i}" if o else "0"}}},\n')
    f.write('};\n#define GKT_NLINES %d\n' % len(lines))
    f.write(f'#define GKT_FLAG_RVA {H_FLAG:#x}\nstatic const uint8_t GKT_FLAG_OLD[2] = {{{H_FLAG_ORIG[0]},{H_FLAG_ORIG[1]}}}, GKT_FLAG_NEW[2] = {{{H_FLAG_NEW[0]},{H_FLAG_NEW[1]}}};\n')
    f.write('/* row values (u32 in game memory) for each gk.txt key; sliders hold the shown number, fila uses 0..2 */\n')
    f.write('struct gkt_val { const char *key; uint32_t rva; };\nstatic const struct gkt_val GKT_VALS[] = {\n')
    for r, v in zip(ROWS, vals): f.write(f'  {{"{r[0]}", {v:#x}}},\n')
    f.write('};\n#define GKT_NVALS %d\n' % len(ROWS))
if PREFIX != 'GKT':
    path = sys.argv[1]; t = open(path).read().replace('GKT_', PREFIX + '_').replace('struct gkt_line', 'struct ' + PREFIX.lower() + '_line').replace('struct gkt_val', 'struct ' + PREFIX.lower() + '_val')
    t = t.replace('#define GKT_', '#define ' + PREFIX + '_')
    open(path, 'w', newline='\n').write(t)
print(f'gk tab: {len(ROWS)} rows, {len(texts)} strings, ro {len(ro.buf)} B, rw {len(rw.buf)} B, code {len(code[CODE_A])}+{len(code[CODE_B])}+{len(code[CODE_C])} B', file=sys.stderr)
