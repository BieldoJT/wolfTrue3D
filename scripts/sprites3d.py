"""Renderizador 3D mínimo para sprites em pixel art (Python puro, sem dependências).

Os inimigos são montados com primitivas 3D (caixa, elipsoide, cilindro) e renderizados em pixels a partir
de 8 direções, como os sprites pré-renderizados do Doom. Cada pixel é um raio ortográfico testado contra as
primitivas (só dentro da área que cada uma cobre na tela), com z-buffer, luz em 4 tons, contorno escuro e
linhas nas quinas de profundidade.

Convenções do espaço do modelo (as mesmas do jogo, em "pixels de célula": 1 célula = 128):
- x e z no chão, y para cima; os pés ficam em y = 0, centrados na origem;
- o modelo olha para +x (facing 0). A linha k da folha é a vista de quem está no ângulo k * 45° (atan2(z, x))
  em relação a para onde o modelo olha: 0 de frente, 2 perfil virado para a direita da tela, 4 de costas.

Usado por scripts/inimigos3d.py (modelos e animações) e pelo gerar-assets.py.
"""
import math

# --- Vetores e matrizes (tuplas e listas de linhas) -----------------------------------------------------

IDENTITY = ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))


def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(a):
    length = math.sqrt(dot(a, a))
    return a if length == 0.0 else mul(a, 1.0 / length)


def mat_mul(a, b):
    return tuple(tuple(sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)) for i in range(3))


def mat_vec(m, v):
    return (dot(m[0], v), dot(m[1], v), dot(m[2], v))


def transpose(m):
    return tuple(tuple(m[j][i] for j in range(3)) for i in range(3))


def rot_x(deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return ((1.0, 0.0, 0.0), (0.0, c, -s), (0.0, s, c))


def rot_y(deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return ((c, 0.0, s), (0.0, 1.0, 0.0), (-s, 0.0, c))


def rot_z(deg):
    """Gira x em direção a y: com o modelo olhando para +x, ângulo positivo inclina para a frente o que
    aponta para baixo (perna para a frente) e para trás o que aponta para cima."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return ((c, -s, 0.0), (s, c, 0.0), (0.0, 0.0, 1.0))


def lerp(a, b, t):
    return a + (b - a) * t


def mix(c1, c2, t):
    return tuple(int(round(lerp(c1[i], c2[i], t))) for i in range(3))


# --- Transformações em cadeia (articulações) -------------------------------------------------------------

class Xf:
    """Transformação rígida (rotação + translação). xf.move/turn devolvem uma nova, filha desta."""

    def __init__(self, rot=IDENTITY, pos=(0.0, 0.0, 0.0)):
        self.rot = rot
        self.pos = pos

    def move(self, x, y, z):
        return Xf(self.rot, add(self.pos, mat_vec(self.rot, (x, y, z))))

    def turn(self, m):
        return Xf(mat_mul(self.rot, m), self.pos)

    def point(self, p):
        return add(self.pos, mat_vec(self.rot, p))


class Prim:
    """Primitiva: "box", "ball" (elipsoide) ou "tube" (cilindro no eixo y local), com meia-medida em cada eixo."""

    def __init__(self, kind, xf, half, color, glow=False, wet=False, line=True, fade=0.0):
        self.kind = kind
        self.rot = xf.rot
        self.pos = xf.pos
        self.half = (max(half[0], 0.05), max(half[1], 0.05), max(half[2], 0.05))
        self.color = color
        self.glow = glow	# emissiva: cor cheia, sem sombra (clarão, visor, faísca)
        self.wet = wet		# líquido: brilho especular (sangue, gosma)
        self.line = line	# entra no contorno escuro da silhueta
        self.fade = fade	# 0 = cheia; até 1 some em padrão de pontilhado (fumaça se desfazendo)


class Model:
    """Lista de primitivas com atalhos: model.box(xf, centro, meia-medida, cor, ...)."""

    def __init__(self):
        self.prims = []

    def _add(self, kind, xf, center, half, color, rot, **kw):
        place = xf.move(*center)
        if rot is not None:
            place = place.turn(rot)
        self.prims.append(Prim(kind, place, half, color, **kw))

    def box(self, xf, center, half, color, rot=None, **kw):
        self._add("box", xf, center, half, color, rot, **kw)

    def ball(self, xf, center, half, color, rot=None, **kw):
        if not isinstance(half, tuple):
            half = (half, half, half)
        self._add("ball", xf, center, half, color, rot, **kw)

    def tube(self, xf, center, half, color, rot=None, **kw):
        self._add("tube", xf, center, half, color, rot, **kw)


# --- Render -----------------------------------------------------------------------------------------------

BAYER = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
LEVELS = (0.42, 0.62, 0.82, 1.0)	# 4 tons de luz (cara de pixel art)
OUTLINE = (18, 16, 20)
ELEVATION = 15.0	# câmera um pouco acima, para poças e corpos no chão aparecerem


def _intersect(kind, q, d):
    """Raio local q + t d contra a primitiva unitária. Devolve (t, normal local) do ponto mais próximo."""
    if kind == "ball":
        a = dot(d, d)
        b = 2.0 * dot(q, d)
        c = dot(q, q) - 1.0
        disc = b * b - 4.0 * a * c
        if disc < 0.0:
            return None
        t = (-b - math.sqrt(disc)) / (2.0 * a)
        return t, add(q, mul(d, t))
    if kind == "box":
        tmin, tmax, axis, sign = -1e9, 1e9, 0, 1.0
        for i in range(3):
            if abs(d[i]) < 1e-9:
                if q[i] < -1.0 or q[i] > 1.0:
                    return None
                continue
            t1 = (-1.0 - q[i]) / d[i]
            t2 = (1.0 - q[i]) / d[i]
            s = -1.0
            if t1 > t2:
                t1, t2 = t2, t1
                s = 1.0
            if t1 > tmin:
                tmin, axis, sign = t1, i, s
            tmax = min(tmax, t2)
            if tmin > tmax:
                return None
        n = [0.0, 0.0, 0.0]
        n[axis] = sign
        return tmin, tuple(n)
    # tubo: x² + z² <= 1, |y| <= 1
    best = None
    a = d[0] * d[0] + d[2] * d[2]
    if a > 1e-12:
        b = 2.0 * (q[0] * d[0] + q[2] * d[2])
        c = q[0] * q[0] + q[2] * q[2] - 1.0
        disc = b * b - 4.0 * a * c
        if disc >= 0.0:
            t = (-b - math.sqrt(disc)) / (2.0 * a)
            y = q[1] + d[1] * t
            if -1.0 <= y <= 1.0:
                best = (t, (q[0] + d[0] * t, 0.0, q[2] + d[2] * t))
    if abs(d[1]) > 1e-9:
        for cap in (-1.0, 1.0):
            t = (cap - q[1]) / d[1]
            x = q[0] + d[0] * t
            z = q[2] + d[2] * t
            if x * x + z * z <= 1.0 and (best is None or t < best[0]):
                best = (t, (0.0, cap, 0.0))
    return best


def view_axes(view_deg, elevation):
    """Eixos da câmera: (para a câmera, direita da tela, cima da tela)."""
    a = math.radians(view_deg)
    e = math.radians(elevation)
    toward = (math.cos(a) * math.cos(e), math.sin(e), math.sin(a) * math.cos(e))	# do modelo para a câmera
    right = (math.sin(a), 0.0, -math.cos(a))
    return toward, right, cross(toward, right)


def ground_lift(model, view_deg, elevation=ELEVATION):
    """Quanto subir o desenho para nada ficar abaixo da base do quadro. Com a câmera acima, o que está no chão
    à frente do inimigo (poça, corpo deitado) cairia abaixo da linha dos pés, que é a base do sprite no jogo:
    subindo, a borda da frente encosta na base (o corpo parece um pouco mais para trás, como nos sprites)."""
    toward, right, up = view_axes(view_deg, elevation)
    low = 0.0
    for prim in model.prims:
        local_up = mat_vec(transpose(prim.rot), up)
        reach = [abs(prim.half[i] * local_up[i]) for i in range(3)]
        if prim.kind == "ball":
            extent = math.sqrt(sum(r * r for r in reach))
        else:
            extent = sum(reach)
        low = min(low, dot(prim.pos, up) - extent)
    return -low


def render(model, view_deg, frame=128, span_x=128.0, span_y=128.0, elevation=ELEVATION, lift=0.0):
    """Renderiza o modelo visto do ângulo view_deg (convenção atan2(z, x)) num quadro frame x frame.
    span_x/span_y: quantos pixels de célula o quadro cobre (largura e altura do inimigo no catálogo x 128);
    o jogo estica o quadro para esse tamanho, então o desenho sai na proporção certa.
    lift: sobe o desenho (pixels de célula), ver ground_lift.
    Devolve uma lista de linhas de pixels RGBA."""
    toward, right, up = view_axes(view_deg, elevation)
    light = norm(add(add(mul(right, -0.55), mul(up, 0.75)), mul(toward, 0.55)))
    half_vec = norm(add(light, toward))
    far = 4000.0
    ray = mul(toward, -1.0)
    px_w = span_x / frame	# pixels de célula por pixel do quadro
    px_h = span_y / frame
    # Os pés (y = 0) ficam na linha de baixo; a inclinação da câmera encurta a altura em cos(e).
    color = [[None] * frame for _ in range(frame)]
    depth = [[-1e9] * frame for _ in range(frame)]
    edge = [[False] * frame for _ in range(frame)]

    for prim in model.prims:
        inv = transpose(prim.rot)
        h = prim.half
        # Raio no espaço local: q(u, v) = base + u du + v dv, direção d.
        def local(vec):
            m = mat_vec(inv, vec)
            return (m[0] / h[0], m[1] / h[1], m[2] / h[2])
        base = local(sub(mul(toward, far), prim.pos))
        du = local(right)
        dv = local(up)
        d = local(ray)
        # Área na tela: cantos da caixa local projetados.
        us, vs = [], []
        for cx in (-1.0, 1.0):
            for cy in (-1.0, 1.0):
                for cz in (-1.0, 1.0):
                    w = add(prim.pos, mat_vec(prim.rot, (cx * h[0], cy * h[1], cz * h[2])))
                    us.append(dot(w, right))
                    vs.append(dot(w, up) + lift)
        x0 = max(0, int(math.floor(min(us) / px_w + frame / 2.0)) - 1)
        x1 = min(frame - 1, int(math.ceil(max(us) / px_w + frame / 2.0)) + 1)
        y0 = max(0, int(math.floor(frame - max(vs) / px_h)) - 1)
        y1 = min(frame - 1, int(math.ceil(frame - min(vs) / px_h)) + 1)
        if x0 > x1 or y0 > y1:
            continue
        r, g, b = prim.color
        for y in range(y0, y1 + 1):
            v = (frame - y - 0.5) * px_h - lift
            row_c = color[y]
            row_d = depth[y]
            row_e = edge[y]
            for x in range(x0, x1 + 1):
                if prim.fade > 0.0 and BAYER[(y & 3) * 4 + (x & 3)] < prim.fade * 16.0:
                    continue
                u = (x + 0.5 - frame / 2.0) * px_w
                q = (base[0] + du[0] * u + dv[0] * v, base[1] + du[1] * u + dv[1] * v,
                     base[2] + du[2] * u + dv[2] * v)
                hit = _intersect(prim.kind, q, d)
                if hit is None:
                    continue
                t, n_local = hit
                z = far - t
                if z <= row_d[x]:
                    continue
                row_d[x] = z
                row_e[x] = prim.line
                if prim.glow:
                    row_c[x] = (r, g, b)
                    continue
                n = norm(mat_vec(prim.rot, (n_local[0] / h[0], n_local[1] / h[1], n_local[2] / h[2])))
                lambert = max(0.0, dot(n, light))
                k = 0.38 + 0.62 * lambert
                level = LEVELS[0]
                for step in LEVELS:	# margem 0,06: chão e poças (normal para cima) caem inteiros num tom só
                    if k >= step - 0.06:
                        level = step
                cr, cg, cb = r * level, g * level, b * level
                if prim.wet and dot(n, half_vec) > 0.93:
                    cr, cg, cb = lerp(cr, 255, 0.55), lerp(cg, 255, 0.55), lerp(cb, 255, 0.55)
                row_c[x] = (int(cr), int(cg), int(cb))

    # Quinas de profundidade: pixel bem mais fundo que o vizinho de cima ou da esquerda escurece (separa peças).
    out = [[(0, 0, 0, 0)] * frame for _ in range(frame)]
    for y in range(frame):
        for x in range(frame):
            c = color[y][x]
            if c is None:
                continue
            z = depth[y][x]
            darker = False
            for nx, ny in ((x - 1, y), (x, y - 1), (x + 1, y), (x, y + 1)):
                if 0 <= nx < frame and 0 <= ny < frame and color[ny][nx] is not None and depth[ny][nx] - z > 6.0:
                    darker = True
                    break
            if darker:
                c = (int(c[0] * 0.7), int(c[1] * 0.7), int(c[2] * 0.7))
            out[y][x] = (c[0], c[1], c[2], 255)
    # Contorno escuro de 1 pixel por fora da silhueta (peças com line=True).
    for y in range(frame):
        for x in range(frame):
            if color[y][x] is not None:
                continue
            for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if 0 <= nx < frame and 0 <= ny < frame and color[ny][nx] is not None and edge[ny][nx]:
                    out[y][x] = OUTLINE + (255,)
                    break
    return out
