#!/usr/bin/env python3
"""Gera as texturas e sprites do jogo em pixel art (quadros de 64x64; armas em 128x128).

Fase 2: portas, saída e itens. Fase 3: folhas de inimigos (512x64, 8 quadros),
armas em primeira pessoa (1536x128, 12 quadros: parada, tiro, recuo e 9 de recarga),
item da metralhadora e o modelo de folha para quem for desenhar um inimigo novo.

Python puro (zlib + struct), sem dependências. Rode da raiz do projeto:

    python3 scripts/gerar-assets.py

Sobrescreve os arquivos em images/. Os assets são próprios do projeto (ver images/CREDITS.md).
"""
import math
import os
import random
import struct
import zlib

SIZE = 64
OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "images")


class Image:
    def __init__(self, fill=(0, 0, 0, 0), width=SIZE, height=SIZE):
        self.width = width
        self.height = height
        self.px = [[fill for _ in range(width)] for _ in range(height)]

    def set(self, x, y, color):
        if 0 <= x < self.width and 0 <= y < self.height:
            if len(color) == 3:
                color = (color[0], color[1], color[2], 255)
            self.px[y][x] = color

    def get(self, x, y):
        return self.px[y][x]

    def rect(self, x0, y0, x1, y1, color):
        """Retângulo preenchido, limites inclusivos."""
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, color)

    def frame(self, x0, y0, x1, y1, light, dark):
        """Borda em relevo: claro em cima/esquerda, escuro em baixo/direita."""
        for x in range(x0, x1 + 1):
            self.set(x, y0, light)
            self.set(x, y1, dark)
        for y in range(y0, y1 + 1):
            self.set(x0, y, light)
            self.set(x1, y, dark)

    def circle(self, cx, cy, r, color):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r + r * 0.6:
                    self.set(x, y, color)

    def noise(self, x0, y0, x1, y1, amount, rng):
        """Variação leve de brilho para não ficar chapado."""
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                r, g, b, a = self.get(x, y)
                if a == 0:
                    continue
                d = rng.randint(-amount, amount)
                self.set(x, y, (clamp(r + d), clamp(g + d), clamp(b + d), a))

    def save(self, name, alpha):
        path = os.path.normpath(os.path.join(OUT_DIR, name))
        rows = b""
        for row in self.px:
            rows += b"\x00"
            for r, g, b, a in row:
                rows += bytes((r, g, b, a)) if alpha else bytes((r, g, b))
        color_type = 6 if alpha else 2

        def chunk(tag, data):
            body = tag + data
            return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body) & 0xFFFFFFFF)

        png = b"\x89PNG\r\n\x1a\n"
        png += chunk(b"IHDR", struct.pack(">IIBBBBB", self.width, self.height, 8, color_type, 0, 0, 0))
        png += chunk(b"IDAT", zlib.compress(rows, 9))
        png += chunk(b"IEND", b"")
        with open(path, "wb") as f:
            f.write(png)
        print("gerado", path)


def clamp(v):
    return max(0, min(255, v))


def shade(color, d):
    return tuple(clamp(c + d) for c in color[:3])


# Fonte 3x5 para letreiros nas texturas.
FONT3 = {
    "S": ["###", "#..", "###", "..#", "###"],
    "A": ["###", "#.#", "###", "#.#", "#.#"],
    "I": ["###", ".#.", ".#.", ".#.", "###"],
    "D": ["##.", "#.#", "#.#", "#.#", "##."],
    "P": ["###", "#.#", "###", "#..", "#.."],
    "R": ["##.", "#.#", "##.", "#.#", "#.#"],
    "O": ["###", "#.#", "#.#", "#.#", "###"],
    "N": ["#.#", "###", "###", "#.#", "#.#"],
    "M": ["#.#", "###", "#.#", "#.#", "#.#"],
    "T": ["###", ".#.", ".#.", ".#.", ".#."],
    "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["##.", "..#", ".#.", "#..", "###"],
    "3": ["##.", "..#", ".#.", "..#", "##."],
}


def text3(img, s, x, y, color, scale=1):
    for ch in s:
        glyph = FONT3[ch]
        for gy, line in enumerate(glyph):
            for gx, c in enumerate(line):
                if c == "#":
                    img.rect(x + gx * scale, y + gy * scale, x + gx * scale + scale - 1, y + gy * scale + scale - 1, color)
        x += 4 * scale


def door_base(base, rng):
    """Porta de metal com dois painéis, rebites e puxador."""
    img = Image()
    img.rect(0, 0, 63, 63, base)
    img.noise(0, 0, 63, 63, 6, rng)
    img.frame(0, 0, 63, 63, shade(base, 40), shade(base, -60))
    img.frame(1, 1, 62, 62, shade(base, 25), shade(base, -40))
    # painéis rebaixados
    for (x0, x1) in ((6, 29), (34, 57)):
        img.frame(x0, 6, x1, 57, shade(base, -45), shade(base, 30))
        for y in range(10, 54, 6):
            img.rect(x0 + 3, y, x1 - 3, y, shade(base, -18))
    # rebites
    for x in (3, 31, 32, 60):
        for y in (3, 20, 43, 60):
            img.set(x, y, shade(base, 60))
            img.set(x + 1, y + 1, shade(base, -70))
    return img


def make_door():
    rng = random.Random(1)
    img = door_base((92, 108, 128), rng)
    # puxador vertical no painel direito
    img.rect(37, 26, 39, 38, (40, 40, 44))
    img.rect(37, 26, 37, 38, (150, 150, 160))
    img.save("porta.png", alpha=False)


def make_locked_door():
    rng = random.Random(2)
    img = door_base((120, 92, 52), rng)
    # faixas de alerta amarelas/pretas em cima e embaixo
    for y0 in (8, 52):
        for x in range(7, 57):
            for y in range(y0, y0 + 4):
                img.set(x, y, (230, 190, 40) if ((x + y) // 3) % 2 == 0 else (30, 30, 30))
    # fechadura dourada com buraco de chave
    img.rect(25, 22, 38, 41, (60, 45, 20))
    img.rect(26, 23, 37, 40, (214, 172, 56))
    img.frame(26, 23, 37, 40, (250, 220, 120), (150, 110, 30))
    img.circle(31, 29, 3, (25, 20, 15))
    img.rect(30, 30, 32, 36, (25, 20, 15))
    img.save("porta_trancada.png", alpha=False)


def make_exit():
    """Interruptor de saída: painel metálico, letreiro verde SAIDA e alavanca."""
    rng = random.Random(3)
    base = (88, 88, 92)
    img = Image()
    img.rect(0, 0, 63, 63, base)
    img.noise(0, 0, 63, 63, 8, rng)
    img.frame(0, 0, 63, 63, shade(base, 40), shade(base, -55))
    # letreiro
    img.rect(8, 6, 55, 20, (15, 40, 20))
    img.frame(8, 6, 55, 20, (40, 90, 50), (5, 20, 10))
    text3(img, "SAIDA", 13, 9, (90, 255, 120), scale=2)
    # caixa da alavanca
    img.rect(18, 26, 45, 57, (50, 50, 55))
    img.frame(18, 26, 45, 57, (120, 120, 128), (25, 25, 28))
    img.rect(29, 30, 34, 53, (20, 20, 22))
    # alavanca (para cima) com manopla vermelha
    img.rect(30, 34, 33, 45, (170, 170, 175))
    img.rect(27, 30, 36, 35, (200, 40, 40))
    img.rect(27, 30, 36, 30, (250, 110, 110))
    # luzes
    img.circle(13, 42, 2, (60, 230, 90))
    img.circle(50, 42, 2, (230, 60, 60))
    img.save("saida.png", alpha=False)


def make_ammo():
    """Caixa de munição com balas por cima (fundo transparente)."""
    img = Image()
    box = (96, 110, 60)
    # balas em pé atrás da caixa
    for i, x in enumerate(range(18, 46, 6)):
        img.rect(x, 26, x + 3, 40, (200, 160, 60))
        img.rect(x, 26, x, 40, (240, 210, 120))
        img.rect(x, 22, x + 3, 25, (170, 110, 60))
        img.rect(x + 1, 20, x + 2, 21, (170, 110, 60))
    # caixa
    img.rect(10, 38, 53, 62, box)
    img.frame(10, 38, 53, 62, shade(box, 35), shade(box, -45))
    img.rect(12, 40, 51, 42, shade(box, 20))
    # etiqueta
    img.rect(22, 47, 41, 56, (220, 210, 170))
    img.frame(22, 47, 41, 56, (250, 245, 220), (150, 140, 100))
    for x in range(25, 39, 4):
        img.rect(x, 50, x + 1, 53, (60, 50, 30))
    img.save("municao.png", alpha=True)


def make_health():
    """Kit de primeiros socorros branco com cruz vermelha (fundo transparente)."""
    img = Image()
    white = (225, 228, 230)
    # alça
    img.rect(24, 28, 39, 31, (90, 90, 95))
    img.rect(24, 28, 26, 36, (90, 90, 95))
    img.rect(37, 28, 39, 36, (90, 90, 95))
    # caixa
    img.rect(8, 34, 55, 62, white)
    img.frame(8, 34, 55, 62, (255, 255, 255), (140, 145, 150))
    img.rect(8, 40, 55, 40, (180, 185, 190))
    # cruz
    img.rect(28, 43, 35, 60, (210, 30, 35))
    img.rect(21, 48, 42, 55, (210, 30, 35))
    img.rect(28, 43, 35, 43, (250, 90, 90))
    img.rect(21, 48, 27, 48, (250, 90, 90))
    img.save("vida.png", alpha=True)


def make_key():
    """Chave dourada deitada (fundo transparente)."""
    img = Image()
    gold = (230, 185, 50)
    dark = (150, 105, 20)
    light = (255, 235, 140)
    # argola
    img.circle(18, 48, 10, gold)
    img.circle(18, 48, 5, (0, 0, 0, 0))
    for (x, y) in ((12, 41), (13, 40), (14, 39), (15, 39)):
        img.set(x, y, light)
    # haste
    img.rect(27, 46, 56, 50, gold)
    img.rect(27, 46, 56, 46, light)
    img.rect(27, 50, 56, 50, dark)
    # dentes
    img.rect(46, 51, 49, 57, gold)
    img.rect(52, 51, 55, 55, gold)
    img.rect(49, 51, 49, 57, dark)
    img.rect(55, 51, 55, 55, dark)
    img.save("chave.png", alpha=True)


# ---------------------------------------------------------------- Fase 3

def line(img, x0, y0, x1, y1, color, thick=1):
    """Linha (Bresenham) com espessura quadrada."""
    dx = abs(x1 - x0)
    dy = -abs(y1 - y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx + dy
    while True:
        img.rect(x0, y0, x0 + thick - 1, y0 + thick - 1, color)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy


def ellipse(img, cx, cy, rx, ry, color):
    for y in range(cy - ry, cy + ry + 1):
        for x in range(cx - rx, cx + rx + 1):
            if rx > 0 and ry > 0 and ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                img.set(x, y, color)


def outline(img, x0, y0, x1, y1, color):
    """Contorno escuro em volta do que já foi desenhado na região (lê a transparência)."""
    snapshot = [[img.get(x, y)[3] if 0 <= x < img.width and 0 <= y < img.height else 0
                 for x in range(x0 - 1, x1 + 2)] for y in range(y0 - 1, y1 + 2)]
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if snapshot[y - y0 + 1][x - x0 + 1] != 0:
                continue
            near = (snapshot[y - y0][x - x0 + 1] or snapshot[y - y0 + 2][x - x0 + 1]
                    or snapshot[y - y0 + 1][x - x0] or snapshot[y - y0 + 1][x - x0 + 2])
            if near:
                img.set(x, y, color)


def flash(img, cx, cy, r, core, glow):
    """Clarão de tiro em forma de estrela."""
    for i in range(-r, r + 1):
        img.set(cx + i, cy, glow)
        img.set(cx, cy + i, glow)
        if abs(i) <= r * 2 // 3:
            img.set(cx + i, cy + i, glow)
            img.set(cx + i, cy - i, glow)
    img.circle(cx, cy, max(1, r // 3), core)


# Quadros das folhas de inimigo (ver docs/05-assets.md).
ENEMY_FRAMES = ["PARADO", "ANDAR1", "ANDAR2", "ANDAR3", "MIRAR", "ATIRAR", "DOR", "MORTO"]


def enemy_sheet(draw_frame, name, seed):
    """Folha 512x64: chama draw_frame(img, ox, quadro) para cada um dos 8 quadros."""
    img = Image(width=64 * len(ENEMY_FRAMES), height=SIZE)
    rng = random.Random(seed)
    for f in range(len(ENEMY_FRAMES)):
        ox = f * 64
        draw_frame(img, ox, f, rng)
        outline(img, ox + 1, 1, ox + 62, 62, (20, 18, 16))
    img.save(name, alpha=True)


def soldier_frame(img, ox, f, rng):
    """Soldado genérico: capacete e farda verde-oliva, fuzil. Desenho original do projeto."""
    skin = (214, 168, 128)
    uniform = (88, 104, 58)
    dark = (58, 70, 38)
    helmet = (70, 84, 48)
    boot = (45, 35, 28)
    gun = (50, 50, 54)
    if f == 7:  # morto: deitado no chão
        img.rect(ox + 14, 55, ox + 46, 61, uniform)
        img.rect(ox + 14, 59, ox + 46, 61, dark)
        img.rect(ox + 47, 56, ox + 52, 61, boot)
        img.circle(ox + 11, 57, 4, skin)
        img.rect(ox + 5, 52, ox + 12, 56, helmet)
        line(img, ox + 18, 51, ox + 40, 53, gun, 2)
        return
    bob = 1 if f in (1, 3) else 0
    shift = -2 if f == 6 else 0
    x = ox + shift
    top = 9 + bob
    # pernas
    left_lift = 3 if f == 1 else 0
    right_lift = 3 if f == 3 else 0
    img.rect(x + 26, 44 + bob, x + 30, 58 - left_lift, dark)
    img.rect(x + 34, 44 + bob, x + 38, 58 - right_lift, dark)
    img.rect(x + 25, 58 - left_lift, x + 31, 62 - left_lift, boot)
    img.rect(x + 33, 58 - right_lift, x + 39, 62 - right_lift, boot)
    # tronco
    img.rect(x + 23, 26 + bob, x + 41, 44 + bob, uniform)
    img.rect(x + 31, 27 + bob, x + 32, 41 + bob, dark)
    img.rect(x + 23, 41 + bob, x + 41, 42 + bob, (92, 64, 36))
    img.rect(x + 25, 30 + bob, x + 29, 33 + bob, dark)
    img.rect(x + 35, 30 + bob, x + 39, 33 + bob, dark)
    # cabeça
    img.rect(x + 28, top + 6, x + 36, top + 16, skin)
    img.rect(x + 26, top, x + 38, top + 6, helmet)
    img.rect(x + 25, top + 5, x + 39, top + 6, dark)
    eye = (25, 25, 25)
    if f == 6:
        line(img, x + 29, top + 10, x + 31, top + 10, eye)
        line(img, x + 33, top + 10, x + 35, top + 10, eye)
        img.rect(x + 31, top + 13, x + 33, top + 15, (120, 40, 40))
    else:
        img.set(x + 30, top + 10, eye)
        img.set(x + 34, top + 10, eye)
        img.rect(x + 31, top + 14, x + 33, top + 14, (150, 100, 80))
    # braços e arma
    if f in (4, 5):
        img.rect(x + 20, 28 + bob, x + 24, 36 + bob, uniform)
        img.rect(x + 40, 28 + bob, x + 44, 36 + bob, uniform)
        img.rect(x + 24, 34, x + 40, 37, uniform)
        img.rect(x + 28, 29, x + 36, 37, gun)
        img.circle(x + 32, 33, 2, (15, 15, 18))
        img.rect(x + 26, 35, x + 29, 38, skin)
        img.rect(x + 35, 35, x + 38, 38, skin)
        if f == 5:
            flash(img, x + 32, 33, 8, (255, 255, 220), (255, 200, 60))
    else:
        img.rect(x + 19, 27 + bob, x + 23, 40 + bob, uniform)
        img.rect(x + 41, 27 + bob, x + 45, 40 + bob, uniform)
        img.rect(x + 19, 40 + bob, x + 23, 42 + bob, skin)
        img.rect(x + 41, 40 + bob, x + 45, 42 + bob, skin)
        line(img, x + 17, 44 + bob, x + 46, 30 + bob, gun, 2)
        line(img, x + 44, 30 + bob, x + 48, 28 + bob, (80, 60, 40), 2)
    if f == 6:  # faíscas de impacto
        for (sx, sy) in ((x + 30, 31), (x + 36, 28), (x + 27, 36)):
            img.set(sx, sy, (255, 240, 180))
            img.set(sx + 1, sy, (255, 200, 80))


def robot_frame(img, ox, f, rng):
    """Robô sentinela: corpo de metal azulado, visor vermelho, braços-canhão."""
    metal = (120, 132, 150)
    dark = (70, 78, 92)
    light = (175, 185, 200)
    visor = (230, 40, 40)
    if f == 7:  # destruído: carcaça caída, cabeça solta e fumaça
        img.rect(ox + 12, 50, ox + 44, 61, dark)
        img.rect(ox + 14, 50, ox + 42, 53, metal)
        img.rect(ox + 46, 54, ox + 56, 61, metal)
        img.rect(ox + 48, 57, ox + 54, 58, (60, 20, 20))
        for i in range(6):
            img.circle(ox + 28 + rng.randint(-4, 4), 44 - i * 4, 2 + i % 2, (110, 110, 110, 255))
        return
    bob = 1 if f in (1, 3) else 0
    shift = -2 if f == 6 else 0
    x = ox + shift
    # pernas-pistão
    lift_l = 2 if f == 1 else 0
    lift_r = 2 if f == 3 else 0
    img.rect(x + 24, 46, x + 29, 58 - lift_l, dark)
    img.rect(x + 35, 46, x + 40, 58 - lift_r, dark)
    img.rect(x + 21, 58 - lift_l, x + 31, 62 - lift_l, metal)
    img.rect(x + 33, 58 - lift_r, x + 43, 62 - lift_r, metal)
    # corpo
    img.rect(x + 18, 22 + bob, x + 46, 46 + bob, metal)
    img.frame(x + 18, 22 + bob, x + 46, 46 + bob, light, dark)
    img.rect(x + 26, 30 + bob, x + 38, 38 + bob, dark)
    img.circle(x + 32, 34 + bob, 3, (90, 200, 255) if f != 6 else (255, 210, 80))
    for rx in (x + 21, x + 43):
        img.set(rx, 25 + bob, light)
        img.set(rx, 43 + bob, light)
    # cabeça, visor e antena
    img.rect(x + 24, 8 + bob, x + 40, 21 + bob, metal)
    img.frame(x + 24, 8 + bob, x + 40, 21 + bob, light, dark)
    img.rect(x + 26, 13 + bob, x + 38, 16 + bob, (40, 10, 10))
    vcolor = visor if f not in (4, 5) else (255, 90, 90)
    if f == 6:
        vcolor = (255, 220, 80)
    img.rect(x + 27, 14 + bob, x + 37, 15 + bob, vcolor)
    img.rect(x + 32, 3 + bob, x + 32, 8 + bob, dark)
    img.set(x + 32, 2 + bob, visor)
    # braços-canhão
    if f in (4, 5):
        for cx in (x + 14, x + 50):
            img.rect(cx - 4, 28, cx + 4, 38, dark)
            img.circle(cx, 33, 3, metal)
            img.circle(cx, 33, 1, (20, 20, 25))
        if f == 5:
            flash(img, x + 14, 33, 6, (230, 255, 255), (80, 220, 255))
            flash(img, x + 50, 33, 6, (230, 255, 255), (80, 220, 255))
    else:
        img.rect(x + 11, 24 + bob, x + 17, 42 + bob, dark)
        img.rect(x + 47, 24 + bob, x + 53, 42 + bob, dark)
        img.rect(x + 12, 40 + bob, x + 16, 44 + bob, metal)
        img.rect(x + 48, 40 + bob, x + 52, 44 + bob, metal)
    if f == 6:
        for (sx, sy) in ((x + 22, 26), (x + 44, 30), (x + 30, 20)):
            img.set(sx, sy, (255, 255, 200))
            img.set(sx - 1, sy + 1, (255, 200, 60))


def creature_frame(img, ox, f, rng):
    """Criatura gosmenta verde com olhos grandes e boca cheia de dentes."""
    body = (90, 190, 80)
    dark = (50, 120, 45)
    light = (170, 235, 140)
    if f == 7:  # morta: poça
        ellipse(img, ox + 32, 59, 26, 4, dark)
        ellipse(img, ox + 32, 58, 22, 3, body)
        img.circle(ox + 24, 55, 2, (240, 240, 240))
        img.circle(ox + 38, 56, 2, (240, 240, 240))
        line(img, ox + 23, 54, ox + 25, 56, (20, 20, 20))
        line(img, ox + 37, 55, ox + 39, 57, (20, 20, 20))
        return
    squash = {0: (20, 16), 1: (22, 14), 2: (19, 17), 3: (21, 15), 4: (19, 18), 5: (18, 19), 6: (24, 12)}[f]
    rx, ry = squash
    cy = 63 - ry
    ellipse(img, ox + 32, cy, rx, ry, dark)
    ellipse(img, ox + 32, cy - 1, rx - 2, ry - 2, body)
    ellipse(img, ox + 25, cy - ry // 2, 4, 2, light)
    # olhos
    ey = cy - ry // 3
    for ex in (ox + 25, ox + 39):
        img.circle(ex, ey, 4, (245, 245, 235))
        if f == 6:
            line(img, ex - 2, ey - 2, ex + 2, ey + 2, (20, 20, 20))
            line(img, ex - 2, ey + 2, ex + 2, ey - 2, (20, 20, 20))
        else:
            img.circle(ex + (1 if f in (4, 5) else 0), ey + 1, 2, (25, 15, 30))
    # boca
    my = cy + ry // 3
    if f in (4, 5):
        ellipse(img, ox + 32, my, 9, 5, (60, 10, 20))
        for tx in range(ox + 25, ox + 40, 3):
            img.set(tx, my - 4, (250, 250, 240))
            img.set(tx + 1, my - 4, (250, 250, 240))
            img.set(tx, my + 4, (250, 250, 240))
        if f == 5:  # cuspe ácido vindo na direção do jogador
            img.circle(ox + 32, my - 1, 5, (190, 255, 60))
            img.circle(ox + 32, my - 1, 2, (250, 255, 200))
    else:
        line(img, ox + 26, my, ox + 38, my, (40, 70, 35))
        img.set(ox + 28, my + 1, (250, 250, 240))
        img.set(ox + 36, my + 1, (250, 250, 240))
    # gotas
    if f in (1, 3):
        img.set(ox + 32 - rx, 62, light)
        img.set(ox + 32 + rx, 62, light)


def make_enemy_template():
    """Folha-guia 512x64 para desenhar um inimigo novo: molduras, nomes dos quadros e linha do chão."""
    img = Image(width=64 * len(ENEMY_FRAMES), height=SIZE)
    for f, label in enumerate(ENEMY_FRAMES):
        ox = f * 64
        img.frame(ox, 0, ox + 63, 63, (255, 0, 255), (255, 0, 255))
        text3(img, label, ox + 2, 2, (255, 0, 255))
        for y in range(8, 63, 2):
            img.set(ox + 32, y, (255, 0, 255, 120))
        for x in range(ox + 1, ox + 63, 2):
            img.set(x, 62, (0, 200, 255, 160))
    img.save("modelo_inimigo.png", alpha=True)


# Folhas de arma em primeira pessoa: quadros quadrados, na ordem parada, tiro, recuo e os quadros de recarga.
# As armas são desenhadas em 3/4 para a mão direita (o jogo espelha para a esquerda), num espaço de projeto
# de 128x128 que é amostrado na resolução do quadro. Por convenção, a ponta do cano da pose parada fica no
# ponto WEAPON_MUZZLE do quadro (o jogo alinha a arma por ele).
# Quadros de 128x128; a folha tem 3 + 9 quadros (1536x128). O jogo conta os quadros pela largura da imagem.
WEAPON_FRAME = 128
WEAPON_DESIGN = 128.0
WEAPON_MUZZLE = (48.0, 24.0)

SKIN = (214, 168, 128)
SKIN_DARK = (176, 132, 98)
SKIN2 = (198, 152, 114)		# mão de apoio, um pouco mais escura
SLEEVE = (88, 104, 58)
SLEEVE_DARK = (64, 78, 42)
OUTLINE = (15, 15, 18)


def rotate(pt, angle):
    """Gira em graus no sistema da imagem (y para baixo): ângulo negativo gira no sentido anti-horário."""
    a = math.radians(angle)
    c = math.cos(a)
    s = math.sin(a)
    return (pt[0] * c - pt[1] * s, pt[0] * s + pt[1] * c)


def inside(pts, x, y):
    hit = False
    j = len(pts) - 1
    for i in range(len(pts)):
        xi, yi = pts[i]
        xj, yj = pts[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            hit = not hit
        j = i
    return hit


class Sketch:
    """Desenha polígonos dados no espaço de projeto (128x128) dentro de um quadro da folha."""

    def __init__(self, img, ox, size):
        self.img = img
        self.ox = ox
        self.size = size
        self.k = size / WEAPON_DESIGN

    def poly(self, pts, color):
        k = self.k
        x0 = max(0, int(math.floor(min(p[0] for p in pts) * k)))
        x1 = min(self.size - 1, int(math.ceil(max(p[0] for p in pts) * k)))
        y0 = max(0, int(math.floor(min(p[1] for p in pts) * k)))
        y1 = min(self.size - 1, int(math.ceil(max(p[1] for p in pts) * k)))
        for py in range(y0, y1 + 1):
            for px in range(x0, x1 + 1):
                if inside(pts, (px + 0.5) / k, (py + 0.5) / k):
                    self.img.set(self.ox + px, py, color)

    def blob(self, cx, cy, rx, ry, angle, color):
        """Elipse girada (polígono de 16 lados)."""
        pts = []
        for i in range(16):
            a = 2.0 * math.pi * i / 16
            p = rotate((math.cos(a) * rx, math.sin(a) * ry), angle)
            pts.append((cx + p[0], cy + p[1]))
        self.poly(pts, color)

    def flash(self, x, y, r):
        k = self.k
        flash(self.img, self.ox + int(x * k), int(y * k), max(3, int(r * k)), (255, 255, 230), (255, 190, 60))


class Gun:
    """Peças de uma arma no espaço dela (cano para -y, origem na traseira), giradas em torno da mão.

    A escala (sx, sy) faz a perspectiva: a arma aponta para dentro da tela, então fica mais curta (sy)
    e mais larga perto do jogador (sx).
    """

    def __init__(self, sketch, pivot, angle, scale):
        self.sketch = sketch
        self.pivot = pivot
        self.angle = angle
        self.scale = scale

    def at(self, pt):
        p = rotate((pt[0] * self.scale[0], pt[1] * self.scale[1]), self.angle)
        return (self.pivot[0] + p[0], self.pivot[1] + p[1])

    def poly(self, pts, color, dx=0.0, dy=0.0):
        self.sketch.poly([self.at((p[0] + dx, p[1] + dy)) for p in pts], color)


def pivot_for(muzzle_local, angle, scale):
    """Ponto da mão que deixa a ponta do cano da pose parada em WEAPON_MUZZLE."""
    m = rotate((muzzle_local[0] * scale[0], muzzle_local[1] * scale[1]), angle)
    return (WEAPON_MUZZLE[0] - m[0], WEAPON_MUZZLE[1] - m[1])


def shooting_arm(gun):
    """Manga e mão da arma (direita), que entram pelo canto de baixo à direita."""
    gun.poly([(0, 50), (34, 40), (90, 120), (30, 150)], SLEEVE)
    gun.poly([(2, 54), (34, 44), (38, 52), (6, 62)], SLEEVE_DARK)


def support_hand(sketch, x, y, tilt=0.0):
    """Mão de apoio (esquerda): o braço vem de baixo à esquerda até o punho em (x, y)."""
    angle = 40.0 + tilt
    ax, ay = rotate((0, 1), angle)
    nx, ny = -ay, ax
    far = 140.0
    arm = [(x + nx * 9, y + ny * 9), (x - nx * 9, y - ny * 9),
           (x - nx * 13 + ax * far, y - ny * 13 + ay * far), (x + nx * 13 + ax * far, y + ny * 13 + ay * far)]
    sketch.poly(arm, SLEEVE)
    cuff = [(x + nx * 10 + ax * 18, y + ny * 10 + ay * 18), (x - nx * 10 + ax * 18, y - ny * 10 + ay * 18),
            (x - nx * 11 + ax * 24, y - ny * 11 + ay * 24), (x + nx * 11 + ax * 24, y + ny * 11 + ay * 24)]
    sketch.poly(cuff, SLEEVE_DARK)
    sketch.blob(x, y, 12, 9, angle, SKIN2)
    for i in (-5, 0, 5):	# dedos
        fx = x + nx * i - ax * 6
        fy = y + ny * i - ay * 6
        sketch.blob(fx, fy, 2.6, 4.2, angle, SKIN_DARK)


# Pistola: corpo de polímero escuro, ferrolho de aço visto por trás e pela direita.
PISTOL_MUZZLE = (-2.0, -64.0)
PISTOL_ANGLE = -30.0
PISTOL_SCALE = (1.35, 0.7)


def pistol_mag(gun, off, color_body=(30, 31, 36)):
    gun.poly([(-5, 40), (13, 38), (17, 62), (-1, 64)], color_body, 0, off)
    gun.poly([(-3, 60), (17, 58), (18, 64), (-2, 66)], (95, 98, 108), 0, off)


def draw_pistol(sketch, pose):
    angle = PISTOL_ANGLE + pose.get("angle", 0.0)
    base = pivot_for(PISTOL_MUZZLE, PISTOL_ANGLE, PISTOL_SCALE)
    gun = Gun(sketch, (base[0] + pose.get("dx", 0.0), base[1] + pose.get("dy", 0.0)), angle, PISTOL_SCALE)
    slide = pose.get("slide", 0.0)
    shooting_arm(gun)
    mag = pose.get("mag")
    if mag is not None:
        pistol_mag(gun, mag)
    grip = (38, 40, 46)
    gun.poly([(-10, 0), (12, 0), (12, 7), (-10, 7)], (26, 27, 31))
    gun.poly([(-9, 4), (12, 4), (20, 40), (-1, 44)], grip)
    # mão em volta do cabo
    gun.poly([(-14, 8), (14, 6), (26, 30), (30, 52), (4, 60), (-10, 34)], SKIN)
    gun.poly([(16, 14), (26, 30), (24, 34), (14, 18)], SKIN_DARK)
    gun.poly([(-12, 30), (4, 56), (2, 58), (-13, 34)], SKIN_DARK)
    # ferrolho: face de cima clara, lateral direita mais escura, serrilhado atrás
    top = [(-13, 0), (3, 0), (1, -62), (-6, -62)]
    side = [(3, 0), (13, 0), (6, -62), (1, -62)]
    gun.poly(top, (122, 126, 138), 0, slide)
    gun.poly(side, (74, 77, 86), 0, slide)
    gun.poly([(-13, 0), (-10, 0), (-5, -62), (-6, -62)], (168, 172, 182), 0, slide)
    for y in (-5, -9, -13):
        gun.poly([(4, y), (12, y), (12, y - 1.6), (4, y - 1.6)], (44, 46, 52), 0, slide)
    # janela de ejeção e brilho na quina do ferrolho
    gun.poly([(4, -24), (9, -24), (8, -36), (3.5, -36)], (34, 35, 40), 0, slide)
    gun.poly([(4.5, -25), (8, -25), (7.4, -27), (4.3, -27)], (176, 140, 60), 0, slide)
    gun.poly([(2.4, 0), (3.6, 0), (1.5, -62), (0.8, -62)], (150, 154, 166), 0, slide)
    gun.poly([(-11, -1), (-7, -1), (-7, -7), (-11, -7)], (30, 30, 34), 0, slide)
    gun.poly([(-3, -1), (1, -1), (1, -7), (-3, -7)], (30, 30, 34), 0, slide)
    gun.poly([(-4, -57), (0, -57), (0, -66), (-4, -66)], (30, 30, 34), 0, slide)
    # polegar pelo lado esquerdo e indicador esticado na lateral
    gun.poly([(-17, 6), (-11, 6), (-10, -18), (-15, -16)], SKIN)
    gun.poly([(-17, 6), (-15, 6), (-14, -16), (-15, -16)], SKIN_DARK)
    gun.poly([(-14, -12), (-11, -12), (-10.5, -17), (-14.5, -15.5)], (232, 196, 170))
    gun.poly([(11, 6), (16, 6), (13, -20), (9, -20)], SKIN2)
    for y in (12, 22, 32):	# dobras dos dedos
        gun.poly([(7 + y * 0.35, y), (12 + y * 0.35, y - 1), (12.5 + y * 0.35, y + 0.6), (7.5 + y * 0.35, y + 1.6)],
                 SKIN_DARK)
    held = pose.get("held")
    if held is not None:
        pistol_mag(gun, held)
    hand = pose.get("hand")
    if hand is not None:
        x, y = gun.at(hand)
        support_hand(sketch, x, y)
    if pose.get("flash"):
        x, y = gun.at((PISTOL_MUZZLE[0], PISTOL_MUZZLE[1] - 4))
        sketch.flash(x, y, 16)


PISTOL_POSES = {
    "parada": {},
    "tiro": {"flash": True},
    "recuo": {"angle": 5, "dy": 3, "slide": 6},
    # recarga: inclina, solta o pente, o pente cai, a outra mão traz o novo, encaixa,
    # vai ao ferrolho, puxa e volta.
    "recarga": [
        {"angle": 10, "dx": -5, "dy": -5, "mag": 0},
        {"angle": 16, "dx": -8, "dy": -10, "mag": 8},
        {"angle": 16, "dx": -8, "dy": -10, "mag": 36},
        {"angle": 16, "dx": -8, "dy": -10, "held": 46, "hand": (6, 112)},
        {"angle": 16, "dx": -8, "dy": -10, "held": 18, "hand": (6, 84)},
        {"angle": 15, "dx": -8, "dy": -9, "held": 0, "hand": (6, 66)},
        {"angle": 8, "dx": -5, "dy": -6, "hand": (-2, -2)},
        {"angle": 8, "dx": -5, "dy": -6, "slide": 10, "hand": (-2, 8)},
        {"angle": 2, "dx": -2, "dy": -3},
    ],
}


# Metralhadora: caixa da culatra larga, cano com capa furada e pente saindo pela esquerda.
SMG_MUZZLE = (-2.0, -88.0)
SMG_ANGLE = -26.0
SMG_SCALE = (1.3, 0.6)


def smg_mag(gun, off):
    gun.poly([(-9, -34), (-9, -24), (-38, -21), (-38, -31)], (26, 28, 32), off, 0)
    gun.poly([(-9, -34), (-9, -32), (-38, -29), (-38, -31)], (100, 104, 114), off, 0)
    gun.poly([(-38, -32), (-34, -32), (-34, -20), (-38, -20)], (70, 73, 82), off, 0)


def draw_smg(sketch, pose):
    angle = SMG_ANGLE + pose.get("angle", 0.0)
    base = pivot_for(SMG_MUZZLE, SMG_ANGLE, SMG_SCALE)
    gun = Gun(sketch, (base[0] + pose.get("dx", 0.0), base[1] + pose.get("dy", 0.0)), angle, SMG_SCALE)
    shooting_arm(gun)
    dark = (28, 30, 34)
    # coronha de tubo
    gun.poly([(2, 4), (8, 4), (30, 48), (24, 50)], (46, 48, 54))
    gun.poly([(-10, 6), (14, 4), (24, 28), (26, 48), (2, 54), (-8, 30)], SKIN)
    gun.poly([(14, 12), (24, 28), (22, 32), (12, 16)], SKIN_DARK)
    # culatra
    gun.poly([(-14, 0), (4, 0), (2, -46), (-9, -46)], (104, 108, 118))
    gun.poly([(4, 0), (14, 0), (9, -46), (2, -46)], (60, 63, 70))
    gun.poly([(-14, 0), (-11, 0), (-8, -46), (-9, -46)], (150, 154, 164))
    gun.poly([(-14, 0), (14, 0), (13, 5), (-13, 5)], dark)
    # capa do cano com furos
    gun.poly([(-6, -46), (1, -46), (0, -84), (-4, -84)], (84, 88, 98))
    gun.poly([(1, -46), (6, -46), (4, -84), (0, -84)], (48, 50, 56))
    for y in (-52, -60, -68, -76):
        gun.poly([(1.5, y), (4.5, y), (4.2, y - 3), (1.3, y - 3)], (18, 18, 22))
    gun.poly([(-4, -82), (0, -82), (0, -90), (-4, -90)], dark)
    gun.poly([(-9, -3), (-2, -3), (-2, -10), (-9, -10)], dark)
    gun.poly([(-7, -5), (-4, -5), (-4, -8), (-7, -8)], (70, 73, 82))
    # encaixe do pente e pente
    gun.poly([(-15, -37), (-8, -37), (-8, -21), (-15, -21)], (50, 52, 58))
    mag = pose.get("mag", 0.0)
    if mag is not None:
        smg_mag(gun, mag)
    # alavanca de armar na direita
    cock = pose.get("cock", 0.0)
    gun.poly([(10, -30), (12, -30), (11, -12), (9, -12)], (18, 18, 22))
    gun.poly([(10, -24 + cock), (19, -24 + cock), (19, -19 + cock), (10, -19 + cock)], (150, 154, 164))
    gun.poly([(-16, 6), (-11, 6), (-10, -14), (-15, -12)], SKIN)
    gun.poly([(-14, -9), (-11, -9), (-10.4, -14), (-14.6, -12.5)], (232, 196, 170))
    for y in (12, 22, 32):	# dobras dos dedos
        gun.poly([(5 + y * 0.3, y), (10 + y * 0.3, y - 1), (10.5 + y * 0.3, y + 0.6), (5.5 + y * 0.3, y + 1.6)],
                 SKIN_DARK)
    held = pose.get("held")
    if held is not None:
        smg_mag(gun, held)
    hand = pose.get("hand")
    if hand is not None:
        x, y = gun.at(hand)
        support_hand(sketch, x, y, pose.get("hand_tilt", 0.0))
    if pose.get("flash"):
        x, y = gun.at((SMG_MUZZLE[0], SMG_MUZZLE[1] - 4))
        sketch.flash(x, y, 16)


SMG_POSES = {
    "parada": {},
    "tiro": {"flash": True},
    "recuo": {"angle": 5, "dy": 3},
    # recarga: inclina, pega o pente, tira, traz o novo, encaixa, bate, vai à alavanca, puxa e volta.
    "recarga": [
        {"angle": 12, "dx": 6, "dy": 6},
        {"angle": 14, "dx": 7, "dy": 7, "hand": (-38, -27)},
        {"angle": 14, "dx": 7, "dy": 7, "mag": -22, "hand": (-60, -27)},
        {"angle": 14, "dx": 7, "dy": 7, "mag": None, "held": -44, "hand": (-82, -27)},
        {"angle": 14, "dx": 7, "dy": 7, "mag": None, "held": -14, "hand": (-52, -27)},
        {"angle": 13, "dx": 7, "dy": 6, "hand": (-42, -26)},
        {"angle": 4, "dx": 3, "dy": 4, "hand": (22, -22), "hand_tilt": 20},
        {"angle": 4, "dx": 3, "dy": 4, "cock": 10, "hand": (22, -12), "hand_tilt": 20},
        {"angle": 2, "dx": 1, "dy": 2},
    ],
}


def weapon_sheet(draw, poses, name):
    order = [poses["parada"], poses["tiro"], poses["recuo"]] + poses["recarga"]
    size = WEAPON_FRAME
    img = Image(width=size * len(order), height=size)
    for f, pose in enumerate(order):
        draw(Sketch(img, f * size, size), pose)
        outline(img, f * size + 1, 1, f * size + size - 2, size - 2, OUTLINE)
    img.save(name, alpha=True)


def make_smg_item():
    """Metralhadora deitada no chão (item)."""
    img = Image()
    steel = (55, 58, 64)
    dark = (28, 30, 34)
    light = (115, 120, 130)
    img.rect(10, 46, 46, 52, steel)
    img.rect(10, 46, 46, 46, light)
    img.rect(46, 47, 58, 50, dark)
    img.rect(20, 52, 25, 60, dark)
    img.rect(30, 52, 34, 58, (110, 72, 40))
    img.rect(4, 47, 10, 53, (110, 72, 40))
    outline(img, 1, 1, 62, 62, (15, 15, 18))
    img.save("metralhadora.png", alpha=True)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    make_door()
    make_locked_door()
    make_exit()
    make_ammo()
    make_health()
    make_key()
    enemy_sheet(soldier_frame, "inimigo_soldado.png", 10)
    enemy_sheet(robot_frame, "inimigo_robo.png", 11)
    enemy_sheet(creature_frame, "inimigo_criatura.png", 12)
    make_enemy_template()
    weapon_sheet(draw_pistol, PISTOL_POSES, "arma_pistola.png")
    weapon_sheet(draw_smg, SMG_POSES, "arma_metralhadora.png")
    make_smg_item()


if __name__ == "__main__":
    main()
