"""Modelos 3D e animações dos inimigos, renderizados em folhas de sprites de 8 direções.

Folha (ver docs/05-assets.md): quadros de 128x128; colunas = parado, andar 1-3, mirar, atirar, dor,
6 de morte e 6 do corpo em laço; linhas = 8 direções (linha k = vista do ângulo k * 45°).
Cada modelo é uma função pose(tipo, i, n) -> Model, com tipo em POSES.
Os desenhos são originais do projeto. Usado por scripts/gerar-assets.py.
"""
import math
import random

from sprites3d import Model, Xf, ground_lift, lerp, mix, render, rot_x, rot_y, rot_z

FRAME = 128
DEATH = 6
CORPSE = 6
# (tipo, índice dentro do tipo, total do tipo) de cada coluna
COLUMNS = ([("idle", 0, 1), ("walk", 0, 3), ("walk", 1, 3), ("walk", 2, 3), ("aim", 0, 1), ("shoot", 0, 1),
            ("pain", 0, 1)] + [("death", i, DEATH) for i in range(DEATH)] + [("corpse", i, CORPSE) for i in range(CORPSE)])
DIRECTIONS = 8


def elevation(kind, i, n):
    """Inclinação da câmera em graus: 15 em pé; na morte sobe até 24 para o corpo e a poça no chão aparecerem."""
    if kind == "death":
        return lerp(15.0, 24.0, i / (n - 1.0))
    if kind == "corpse":
        return 24.0
    return 15.0

ROOT = Xf()


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3.0 - 2.0 * t)


def arc(start, velocity, gravity, tau):
    """Ponto de um jato balístico: start + velocity tau + gravidade (para baixo) tau²."""
    return (start[0] + velocity[0] * tau, start[1] + velocity[1] * tau - gravity * tau * tau,
            start[2] + velocity[2] * tau)


# --- Soldado ----------------------------------------------------------------------------------------------

UNIFORM = (92, 110, 62)
UNIFORM_DARK = (62, 74, 42)
HELMET = (74, 88, 52)
SKIN = (214, 168, 128)
BOOT = (48, 38, 30)
GUN = (54, 54, 60)
WOOD = (110, 74, 42)
BELT = (96, 66, 38)
BLOOD = (150, 14, 16)
BLOOD_DARK = (104, 8, 12)


def soldier_body(m, root, legs, torso_tilt, arms, rifle, head_tilt=0.0, face="normal", flash=False):
    """Corpo do soldado a partir dos quadris. legs: [(quadril, joelho)] em graus para esquerda/direita;
    arms: [(ombro, cotovelo)] em graus; rifle: "baixo", "mira" ou None (caído)."""
    hip = root.move(0, 52, 0)
    for side, (thigh_deg, knee_deg) in zip((-1, 1), legs):
        thigh = hip.move(0, 0, side * 8).turn(rot_z(thigh_deg))
        m.box(thigh, (0, -12, 0), (5.5, 13, 5.5), UNIFORM_DARK)
        shin = thigh.move(0, -25, 0).turn(rot_z(-knee_deg))
        m.box(shin, (0, -11, 0), (5, 12, 5), UNIFORM_DARK)
        m.box(shin, (3, -24, 0), (8.5, 3.5, 6), BOOT)
    body = hip.turn(rot_z(torso_tilt))
    m.box(body, (0, 2, 0), (9, 4, 14), BELT)
    m.box(body, (0, 21, 0), (9, 17, 15), UNIFORM)
    m.box(body, (8.6, 24, -7), (1, 4, 4), UNIFORM_DARK)		# bolsos do peito
    m.box(body, (8.6, 24, 7), (1, 4, 4), UNIFORM_DARK)
    m.box(body, (5, 21, 0), (5, 15, 1.5), UNIFORM_DARK, rot=rot_x(20))	# correia
    neck = body.move(0, 39, 0).turn(rot_z(head_tilt))
    m.tube(neck, (0, 1, 0), (4, 3, 4), SKIN)
    m.ball(neck, (1, 10, 0), (8.5, 9.5, 8.5), SKIN)
    m.ball(neck, (0, 15, 0), (11, 7, 11), HELMET)
    m.box(neck, (0, 10.5, 0), (11.5, 1.2, 11.5), UNIFORM_DARK)	# aba do capacete
    if face == "dor":
        m.box(neck, (8.4, 8, -3.5), (1, 0.8, 2), (30, 20, 20))
        m.box(neck, (8.4, 8, 3.5), (1, 0.8, 2), (30, 20, 20))
        m.box(neck, (8.6, 3, 0), (1, 1.6, 2), (120, 40, 40))
    elif face == "morto":
        m.box(neck, (8.4, 8, -3.5), (1, 0.6, 2), (40, 30, 30))
        m.box(neck, (8.4, 8, 3.5), (1, 0.6, 2), (40, 30, 30))
    else:
        m.box(neck, (8.4, 8, -3.5), (1, 1.3, 1.3), (25, 25, 25))
        m.box(neck, (8.4, 8, 3.5), (1, 1.3, 1.3), (25, 25, 25))
        m.box(neck, (8.6, 3, 0), (1, 0.6, 2.5), (150, 100, 80))
    hands = []
    for side, (shoulder_deg, elbow_deg) in zip((-1, 1), arms):
        upper = body.move(0, 34, side * 18).turn(rot_z(shoulder_deg))
        m.box(upper, (0, -9, 0), (4.5, 10, 4.5), UNIFORM)
        fore = upper.move(0, -19, 0).turn(rot_z(elbow_deg))
        m.box(fore, (0, -8, 0), (4, 9, 4), UNIFORM)
        m.ball(fore, (0, -18, 0), 4.2, SKIN)
        hands.append(fore.point((0, -18, 0)))
    if rifle == "mira":
        gun = body.move(10, 32, 9)
        m.box(gun, (12, 0, 0), (20, 3, 2.5), GUN)
        m.box(gun, (36, 0.5, 0), (6, 1.5, 1.5), GUN)
        m.box(gun, (-10, -2, 0), (7, 4, 2.5), WOOD)
        m.box(gun, (8, -6, 0), (3, 5, 2), GUN)		# pente
        if flash:
            m.ball(gun, (47, 0.5, 0), 7, (255, 236, 150), glow=True, line=False)
            m.ball(gun, (47, 0.5, 0), 3.5, (255, 255, 235), glow=True, line=False)
    elif rifle == "baixo":
        gun = body.move(14, 10, 4).turn(rot_z(28))
        m.box(gun, (6, 0, 0), (20, 3, 2.5), GUN)
        m.box(gun, (30, 0.5, 0), (6, 1.5, 1.5), GUN)
        m.box(gun, (-16, -2, 0), (7, 4, 2.5), WOOD)
        m.box(gun, (2, -6, 0), (3, 5, 2), GUN)
    return body


WALK_LEGS = [[(22, 10), (-18, 24)], [(2, 18), (2, 4)], [(-18, 24), (22, 10)]]
WALK_ARMS = [[(-16, 30), (14, 30)], [(0, 30), (0, 30)], [(14, 30), (-16, 30)]]


def soldier(kind, i, n):
    m = Model()
    if kind in ("idle", "walk", "aim", "shoot", "pain"):
        bob = 0.0
        legs = [(0, 4), (0, 4)]
        arms = [(10, 70), (-14, 80)]	# segura o fuzil baixo
        rifle = "baixo"
        tilt = 0.0
        head = 0.0
        face = "normal"
        if kind == "walk":
            legs = WALK_LEGS[i]
            bob = -1.5 if i == 1 else 0.0
            arms = [(10 + (6 if i == 0 else -6 if i == 2 else 0), 70), (-14, 80)]
        if kind in ("aim", "shoot"):
            arms = [(78, 20), (70, 40)]
            rifle = "mira"
            legs = [(8, 10), (-8, 6)]
        if kind == "pain":
            tilt = 14.0
            head = 18.0
            face = "dor"
            arms = [(-30, 40), (-24, 50)]
            legs = [(-6, 12), (10, 8)]
        root = ROOT.move(-2 if kind == "pain" else 0, bob, 0)
        body = soldier_body(m, root, legs, tilt, arms, rifle, head, face, flash=(kind == "shoot"))
        if kind == "pain":	# respingo no peito
            for k, (dx, dy, dz) in enumerate(((10, 28, -4), (13, 33, 3), (12, 24, 6))):
                m.ball(body, (dx, dy, dz), 2.2 - 0.4 * k, BLOOD, wet=True, line=False)
        return m

    chest_local = (10, 26, 0)
    lying_legs = [(60, 110), (28, 46)]	# deitado de costas com os joelhos dobrados (cabe no quadro)
    lying_arms = [(-150, 30), (-110, 50)]
    if kind == "death":
        t = i / (n - 1.0)
        # 0: leva o tiro; 1-2: joelhos dobram; 3-5: cai de costas e assenta.
        kneel = smooth(t / 0.4)
        fall = smooth((t - 0.3) / 0.7)
        knees = (lerp(0, 40, kneel), lerp(4, 80, kneel))
        legs = [(lerp(knees[0], lying_legs[k][0], fall), lerp(knees[1], lying_legs[k][1], fall)) for k in range(2)]
        arms = [(lerp(-30, lying_arms[k][0], smooth(t)), lerp(40, lying_arms[k][1], t)) for k in range(2)]
        drop = 12.0 * kneel
        # Gira para trás em volta do pé (rot_z positivo leva a cabeça para -x) e escorrega: no fim o quadril
        # fica em x = 16, como no corpo.
        root = ROOT.move(68 * fall, lerp(-drop, 9, fall), 0).turn(rot_z(90 * fall))
        body = soldier_body(m, root, legs, 10 * (1 - t), arms, None, 20 * t, "dor" if t < 0.5 else "morto")
        chest = body.point(chest_local)
        # Jato do peito durante a queda.
        for k in range(8):
            tau = t * 1.2 - k * 0.07
            if 0.0 < tau < 0.9:
                q = arc(chest, (40, 60, (k - 3.5) * 5), 80, tau)
                if q[1] > 1:
                    m.ball(ROOT, q, 3.6 - 0.25 * k, BLOOD, wet=True, line=False)
        if t > 0.5:	# a poça começa
            grow = smooth((t - 0.5) / 0.5)
            m.ball(ROOT, (-18, 0.6, 0), (lerp(4, 30, grow), 1.2, lerp(4, 22, grow)), BLOOD_DARK, wet=True, line=False)
        return m

    # Corpo: deitado de costas (cabeça para -x), poça embaixo do tronco e jatos curtos do peito em laço.
    t = i / float(n)
    root = ROOT.move(68, 9, 0).turn(rot_z(90))
    body = soldier_body(m, root, lying_legs, 0, lying_arms, None, 20, "morto")
    m.box(ROOT, (8, 2.5, -32), (22, 2.5, 3), GUN, rot=rot_y(14))	# fuzil caído ao lado
    m.box(ROOT, (-18, 2.5, -38), (7, 2.5, 3), WOOD, rot=rot_y(14))
    pulse = 0.5 + 0.5 * math.cos(2 * math.pi * t)
    m.ball(ROOT, (-18, 0.5, 0), (46, 1.0, 36), BLOOD_DARK, wet=True, line=False)
    m.ball(ROOT, (-22, 0.9, 4), (lerp(32, 38, pulse), 1.0, lerp(25, 30, pulse)), BLOOD, wet=True, line=False)
    for k in range(3):	# ondinhas na poça, uma de cada vez
        q = (t + k / 3.0) % 1.0
        m.ball(ROOT, (-44 + 16 * k - 10 * q, 1.4, -22 + 20 * k), (lerp(1.5, 9, q), 0.6, lerp(1.5, 6, q)),
               mix(BLOOD, (235, 110, 110), 1 - q), line=False, fade=q * 0.8)
    chest = body.point(chest_local)
    for k in range(8):	# jato: pulsa na primeira metade do laço, as gotas caem na segunda
        tau = ((t - k * 0.05) % 1.0) * 1.1
        if tau < 0.8:
            q = arc(chest, (14 + 3 * k, 70 - 3 * k, (k - 3.5) * 4), 105, tau)
            if q[1] > 1.5:
                m.ball(ROOT, q, 3.4 - 0.2 * k, BLOOD, wet=True, line=False)
    return m



# --- Robô -------------------------------------------------------------------------------------------------

METAL = (124, 136, 154)
METAL_DARK = (74, 82, 96)
METAL_LIGHT = (178, 188, 202)
VISOR = (245, 52, 40)
CORE = (90, 205, 255)
SPARK = (255, 228, 130)
FIRE = (255, 140, 40)
SMOKE_DARK = (70, 70, 76)
SMOKE_LIGHT = (196, 196, 204)


def robot_body(m, root, steps=(0.0, 0.0), cannons=-35.0, tilt=0.0, head=True, visor=VISOR, core=CORE,
               flash=False, head_xf=None):
    """Robô a partir dos pés. steps: quanto cada pé está levantado/adiantado (0 a 1); cannons: ângulo dos
    braços-canhão (0 = para a frente); tilt: inclinação do corpo para trás (graus); head_xf: cabeça solta."""
    for side, lift in zip((-1, 1), steps):
        foot = root.move(8 * lift, 5 * lift, side * 16)
        m.box(foot, (2, 4, 0), (11, 4, 7.5), METAL_DARK)
        m.tube(foot, (0, 20, 0), (4.5, 13, 4.5), METAL_LIGHT)
        m.box(foot, (0, 38, 0), (6.5, 8, 6.5), METAL)
    body = root.move(0, 48, 0).turn(rot_z(tilt))
    m.box(body, (0, 2, 0), (12, 6, 23), METAL_DARK)
    m.box(body, (0, 28, 0), (17, 20, 25), METAL)
    m.box(body, (17.6, 30, 0), (1.2, 12, 16), METAL_DARK)		# placa do peito
    m.ball(body, (18.5, 30, 0), (3.5, 5, 5), core, glow=True)
    for z in (-9, 9):
        m.box(body, (17.8, 15, z), (1, 2, 5), METAL_LIGHT)	# grade
    m.box(body, (-17.6, 30, 0), (1.2, 14, 12), METAL_DARK)	# mochila de ventilação
    for side in (-1, 1):
        shoulder = body.move(0, 42, side * 30)
        m.ball(shoulder, (0, 0, 0), 8.5, METAL_LIGHT)
        arm = shoulder.turn(rot_z(cannons))
        m.tube(arm, (10, -4, 0), (5.5, 15, 5.5), METAL_DARK, rot=rot_z(-90))
        m.tube(arm, (26, -4, 0), (6.5, 2.5, 6.5), METAL, rot=rot_z(-90))	# boca do canhão
        m.tube(arm, (27.5, -4, 0), (3, 2, 3), (20, 20, 26), rot=rot_z(-90))
        if flash:
            m.ball(arm, (34, -4, 0), 7, (200, 250, 255), glow=True, line=False)
            m.ball(arm, (34, -4, 0), 3.5, (255, 255, 255), glow=True, line=False)
    neck = body.move(0, 50, 0)
    if head:
        head_xf = neck if head_xf is None else head_xf
        m.tube(head_xf, (0, 1, 0), (4, 3, 4), METAL_DARK)
        m.box(head_xf, (0, 12, 0), (11, 9, 13), METAL)
        m.box(head_xf, (11.4, 12, 0), (1, 3, 10), (40, 12, 12))
        if visor is not None:
            m.box(head_xf, (11.8, 12, 0), (1, 1.8, 8.5), visor, glow=True)
        m.tube(head_xf, (-3, 25, 6), (0.9, 5, 0.9), METAL_DARK)
        m.ball(head_xf, (-3, 30.5, 6), 1.8, VISOR, glow=True)
    return body, neck


def robot_smoke(m, source, t, puffs=5, rise=56.0):
    """Nuvens de fumaça subindo, crescendo e se espalhando com o vento, em laço (t de 0 a 1)."""
    for k in range(puffs):
        q = (t + k / float(puffs)) % 1.0
        sway = 6 * math.sin(6.28 * (q + k * 0.37))
        p = (source[0] + 4 + 26 * q + sway, source[1] + 4 + rise * q, source[2] - 12 * q + sway)
        m.ball(ROOT, p, lerp(6, 19, q), mix(SMOKE_DARK, SMOKE_LIGHT, q), line=q < 0.6,
               fade=smooth((q - 0.55) / 0.45) * 0.8)


def robot(kind, i, n):
    m = Model()
    if kind in ("idle", "walk", "aim", "shoot", "pain"):
        steps = (0.0, 0.0)
        bob = 0.0
        if kind == "walk":
            steps = [(1.0, 0.0), (0.3, 0.3), (0.0, 1.0)][i]
            bob = 2.0 if i == 1 else 0.0
        cannons = -35.0
        if kind in ("aim", "shoot"):
            cannons = 0.0
        if kind == "pain":
            body, neck = robot_body(m, ROOT.move(-3, bob, 0), (0.2, 0.0), -50.0, 12.0, visor=(255, 220, 80),
                                    core=(255, 210, 80))
            for (dx, dy, dz) in ((18, 36, -12), (14, 46, 14), (8, 20, 20), (19, 26, 4)):
                m.ball(body, (dx, dy, dz), 2.2, SPARK, glow=True, line=False)
            return m
        robot_body(m, ROOT.move(0, bob, 0), steps, cannons, flash=(kind == "shoot"))
        return m

    if kind == "death":
        t = i / (n - 1.0)
        # 0: faíscas; 1: a cabeça salta; 2-4: tomba de lado com um clarão; 5: no chão.
        fall = smooth((t - 0.3) / 0.6)
        root = ROOT.move(0, 27 * fall, -48 * fall).turn(rot_x(90 * fall))
        flying = t > 0.15
        head_xf = None
        if flying:	# a cabeça voa para trás e cai no chão
            h = smooth((t - 0.15) / 0.85)
            head_xf = ROOT.move(lerp(0, 30, h), lerp(98, 0, h) + 46 * math.sin(math.pi * h), lerp(0, 50, h)).turn(
                rot_y(160 * h)).turn(rot_z(lerp(0, 70, h)))
        visor = VISOR if i % 2 == 0 else None
        body, neck = robot_body(m, root, (0.0, 0.0), lerp(-35, -80, fall), 0.0, True, visor, (255, 200, 80),
                                head_xf=head_xf)
        stump = neck.point((0, 0, 0))
        rng = random.Random(100 + i)
        for k in range(10 if t < 0.7 else 4):	# faíscas
            p = (stump[0] + rng.uniform(-18, 18), stump[1] + rng.uniform(-6, 26), stump[2] + rng.uniform(-18, 18))
            m.ball(ROOT, p, rng.uniform(1.2, 2.4), SPARK, glow=True, line=False)
        if 0.35 < t < 0.95:	# clarão da explosão
            boom = 1.0 - abs((t - 0.6) / 0.35)
            center = body.point((0, 28, 0))
            for k, (dx, dy, dz) in enumerate(((0, 0, 0), (9, 7, 6), (-7, 10, -5), (5, -6, -8))):
                c = (center[0] + dx * boom, center[1] + dy * boom, center[2] + dz * boom)
                m.ball(ROOT, c, lerp(4, 15 - 2 * k, boom), FIRE, glow=True, line=False)
            m.ball(ROOT, center, lerp(2, 10, boom), (255, 236, 150), glow=True, line=False)
        if t > 0.6:
            robot_smoke(m, stump, t * 0.5, 2, 40.0)
        return m

    # Corpo: carcaça de lado, cabeça solta no chão, fumaça subindo do pescoço, faíscas e visor falhando.
    t = i / float(n)
    root = ROOT.move(0, 27, -48).turn(rot_x(90))
    head_xf = ROOT.move(30, 0, 50).turn(rot_y(160)).turn(rot_z(70))
    visor = VISOR if i in (0, 1, 3) else None
    body, neck = robot_body(m, root, (0.0, 0.0), -80.0, 0.0, True, visor, (60, 70, 80), head_xf=head_xf)
    stump = neck.point((0, 0, 0))
    robot_smoke(m, stump, t)
    flame = 0.5 + 0.5 * math.sin(2 * math.pi * t * 2)
    m.ball(ROOT, (stump[0], stump[1] + 3, stump[2]), lerp(3, 5.5, flame), FIRE, glow=True, line=False)
    rng = random.Random(7)
    for k in range(6):
        p = (stump[0] + rng.uniform(-14, 14), stump[1] + rng.uniform(0, 18), stump[2] + rng.uniform(-12, 12))
        if (i + k) % 3 == 0:
            m.ball(ROOT, p, 1.6, SPARK, glow=True, line=False)
    return m


# --- Criatura (slime) -------------------------------------------------------------------------------------

SLIME = (98, 198, 86)
SLIME_DARK = (54, 126, 48)
SLIME_LIGHT = (176, 238, 146)
EYE = (246, 246, 236)
PUPIL = (26, 16, 32)
MOUTH = (64, 12, 24)
ACID = (196, 255, 70)


def slime_eyes(m, center_x, eye_y, spread, size, look=(1.0, 0.0), cross=False):
    for side in (-1, 1):
        e = ROOT.move(center_x, eye_y, side * spread)
        m.ball(e, (0, 0, 0), size, EYE)
        if cross:
            for ang in (45, -45):
                m.box(e, (size * 0.95, 0, 0), (0.8, size * 0.9, 1.1), PUPIL, rot=rot_x(ang))
        else:
            m.ball(e, (size * 0.75 * look[0], size * 0.25 + look[1], 0), size * 0.42, PUPIL)


def slime_body(m, rx, ry, rz, lean=0.0, mouth="fechada", cross=False, spit=False):
    body = ROOT.move(0, ry, 0).turn(rot_z(-lean))
    m.ball(body, (0, 0, 0), (rx, ry, rz), SLIME, wet=True)
    m.ball(body, (-rx * 0.15, -ry * 0.72, 0), (rx * 1.02, ry * 0.3, rz * 1.02), SLIME_DARK, wet=True, line=False)
    for (fx, fy, fz, r) in ((-0.3, 0.55, 0.45, 0.12), (0.15, 0.7, -0.5, 0.09), (-0.6, 0.2, -0.6, 0.1)):
        m.ball(body, (fx * rx, fy * ry, fz * rz), r * rx, SLIME_LIGHT, wet=True, line=False)	# bolhas na pele
    eye_y = ry * 1.45
    eye_x = rx * 0.55
    slime_eyes(m, eye_x, eye_y, rz * 0.36, max(5.0, rx * 0.2), cross=cross)
    my = ry * 0.85
    if mouth == "aberta":
        mouth_xf = ROOT.move(rx * 0.9, my, 0)
        m.ball(mouth_xf, (0, 0, 0), (5, ry * 0.3, rz * 0.42), MOUTH)
        for k in range(-3, 4):
            m.box(mouth_xf, (3.5, ry * 0.26, k * 4.2), (1.2, 1.5, 1.2), EYE)
            m.box(mouth_xf, (3.5, -ry * 0.26, k * 4.2 + 2), (1.2, 1.5, 1.2), EYE)
        if spit:
            m.ball(mouth_xf, (16, 0, 0), 7.5, ACID, glow=True)
            m.ball(mouth_xf, (16, 1, 0), 3.5, (250, 255, 210), glow=True, line=False)
    else:
        m.box(ROOT.move(rx * 0.97, my, 0), (0, 0, 0), (1, 1.2, rz * 0.35), (40, 80, 36))


def slime_puddle(m, rx, rz, height, t=0.0):
    m.ball(ROOT, (0, 0.4, 0), (rx + 4, 1.2, rz + 4), SLIME_DARK, wet=True, line=False)
    m.ball(ROOT, (0, 0.6, 0), (rx, height, rz), SLIME, wet=True, line=False)


def creature(kind, i, n):
    m = Model()
    if kind == "idle":
        slime_body(m, 40, 30, 36)
    elif kind == "walk":
        rx, ry, lean = [(46, 25, 8), (38, 33, 0), (43, 28, -6)][i]
        slime_body(m, rx, ry, 36, lean)
    elif kind == "aim":
        slime_body(m, 38, 34, 34, -6, "aberta")
    elif kind == "shoot":
        slime_body(m, 42, 31, 35, 8, "aberta", spit=True)
    elif kind == "pain":
        slime_body(m, 50, 22, 40, -10, cross=True)
    elif kind == "death":
        t = i / (n - 1.0)
        # 0: estica; 1: achata; 2-5: desaba e vira poça.
        shapes = [(34, 40, 32), (50, 22, 40), (58, 13, 46), (62, 8, 50), (64, 5.5, 52), (64, 4.5, 52)]
        rx, ry, rz = shapes[i]
        if i < 3:
            slime_body(m, rx, ry, rz, 0.0, cross=True)
        else:
            slime_puddle(m, rx, rz, ry)
            sink = (i - 2) / 3.0
            slime_eyes(m, 18, lerp(8, 3, sink), 13, lerp(7, 6, sink), look=(0.2, 3.0))
        rng = random.Random(30 + i)
        if 1 <= i <= 3:	# respingos
            for k in range(8):
                ang = k * 0.785 + rng.uniform(-0.3, 0.3)
                dist = lerp(30, 72, (i - 1) / 2.0)
                height = 6 + 14 * math.sin(math.pi * (i - 1) / 2.0 * 0.9) + rng.uniform(-3, 3)
                m.ball(ROOT, (math.cos(ang) * dist, height, math.sin(ang) * dist * 0.7), 3.2, SLIME, wet=True)
    else:
        # Corpo: poça borbulhando, com os olhos boiando.
        t = i / float(n)
        slime_puddle(m, 64, 52, 4.5)
        rng = random.Random(5)
        for k in range(6):
            x, z = rng.uniform(-44, 44), rng.uniform(-34, 34)
            q = (t + k / 6.0) % 1.0
            if q < 0.8:	# a bolha cresce
                r = lerp(1.5, 8.5, q / 0.8)
                m.ball(ROOT, (x, 4 + r * 0.45, z), r, SLIME_LIGHT, wet=True)
            else:	# estoura: gotinhas em volta
                p = (q - 0.8) / 0.2
                for a in range(5):
                    ang = a * 1.257
                    m.ball(ROOT, (x + math.cos(ang) * lerp(4, 11, p), 5 + 7 * math.sin(math.pi * p), z + math.sin(ang) * lerp(4, 11, p)),
                           1.6, SLIME_LIGHT, wet=True, line=False)
        bob = math.sin(2 * math.pi * t)
        slime_eyes(m, 18, 4 + 1.5 * bob, 15, 8, look=(0.2 + 0.2 * bob, 3.0))
    return m


POSES = {"soldado": soldier, "robo": robot, "criatura": creature}
SIZES = {"soldado": (1.0, 1.0), "robo": (1.25, 1.0), "criatura": (1.2, 0.7)}	# (largura, altura) no catálogo


_LIFTS = {}


def frame_lift(name, kind, i, n, row):
    """Subida do desenho (ver sprites3d.ground_lift). Fixa no corpo inteiro (o laço não pula) e na morte cresce
    junto com a queda, até a do corpo. Em pé não sobe: os pés ficam na base."""
    if kind not in ("death", "corpse"):
        return 0.0
    key = (name, row)
    if key not in _LIFTS:
        _LIFTS[key] = max(ground_lift(POSES[name]("corpse", k, CORPSE), row * 45.0, elevation("corpse", k, CORPSE))
                          for k in range(CORPSE)) + 1.0
    if kind == "corpse":
        return _LIFTS[key]
    return _LIFTS[key] * smooth(i / (n - 1.0))


def sheet_pixels(name):
    """Renderiza a folha inteira: devolve (largura, altura, linhas de pixels RGBA)."""
    pose = POSES[name]
    width, height = SIZES[name]
    cols = len(COLUMNS)
    W, H = FRAME * cols, FRAME * DIRECTIONS
    out = [[(0, 0, 0, 0)] * W for _ in range(H)]
    for c, (kind, i, n) in enumerate(COLUMNS):
        model = pose(kind, i, n)
        for row in range(DIRECTIONS):
            frame = render(model, row * 45.0, FRAME, width * 128.0, height * 128.0, elevation(kind, i, n),
                           frame_lift(name, kind, i, n, row))
            for y in range(FRAME):
                out[row * FRAME + y][c * FRAME:(c + 1) * FRAME] = frame[y]
    return W, H, out
