#!/usr/bin/env python3
"""Gera os sons básicos do jogo em sounds/ (WAV 22050 Hz, mono, 16 bits).

Python puro (só a biblioteca padrão), sintetizados por código e originais do projeto.
O catálogo data/sounds.txt liga cada evento do jogo a um destes arquivos.
Rode da raiz do projeto: python3 scripts/gerar-sons.py
"""
import math
import os
import random
import struct
import wave

RATE = 22050
OUT = "sounds"


# --- Blocos básicos -----------------------------------------------------------

def silence(seconds):
    return [0.0] * int(seconds * RATE)


def noise(seconds, rng):
    return [rng.uniform(-1.0, 1.0) for _ in range(int(seconds * RATE))]


def lowpass(samples, cutoff):
    """Passa-baixas de um polo (cutoff em Hz, pode ser uma função de t)."""
    out = []
    y = 0.0
    for i, x in enumerate(samples):
        c = cutoff(i / RATE) if callable(cutoff) else cutoff
        a = 1.0 - math.exp(-2.0 * math.pi * c / RATE)
        y += a * (x - y)
        out.append(y)
    return out


def highpass(samples, cutoff):
    low = lowpass(samples, cutoff)
    return [x - l for x, l in zip(samples, low)]


def tone(seconds, freq, shape="sine", phase=0.0):
    """Oscilador com frequência fixa ou função de t."""
    out = []
    for i in range(int(seconds * RATE)):
        t = i / RATE
        f = freq(t) if callable(freq) else freq
        phase += f / RATE
        p = phase % 1.0
        if shape == "sine":
            v = math.sin(2.0 * math.pi * p)
        elif shape == "square":
            v = 1.0 if p < 0.5 else -1.0
        elif shape == "saw":
            v = 2.0 * p - 1.0
        else:  # triângulo
            v = 4.0 * abs(p - 0.5) - 1.0
        out.append(v)
    return out


def env(samples, attack, decay, sustain=0.0, curve=4.0):
    """Ataque linear e queda exponencial até 'sustain' (fração do pico)."""
    out = []
    n = len(samples)
    for i, x in enumerate(samples):
        t = i / RATE
        if t < attack:
            g = t / attack if attack > 0 else 1.0
        else:
            k = (t - attack) / decay if decay > 0 else 1.0
            g = sustain + (1.0 - sustain) * math.exp(-curve * k)
        # Rampa curta no fim para não estalar.
        tail = min(1.0, (n - i) / (0.004 * RATE))
        out.append(x * g * tail)
    return out


def mix(*tracks):
    """Soma faixas (lista de (amostras, ganho, início em s))."""
    length = max(int(start * RATE) + len(s) for s, _, start in tracks)
    out = [0.0] * length
    for s, gain, start in tracks:
        o = int(start * RATE)
        for i, x in enumerate(s):
            out[o + i] += x * gain
    return out


def normalize(samples, peak=0.85):
    top = max(1e-9, max(abs(x) for x in samples))
    return [x * peak / top for x in samples]


def save(name, samples, peak=0.85):
    os.makedirs(OUT, exist_ok=True)
    data = normalize(samples, peak)
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, x)) * 32767)) for x in data))
    print("ok", path, "%.2fs" % (len(data) / RATE))


# --- Sons ---------------------------------------------------------------------

def click(rng, seconds=0.03, cutoff=4000.0, gain=1.0):
    return [x * gain for x in env(highpass(noise(seconds, rng), cutoff), 0.0005, 0.008)]


def gunshot(rng, length, body_freq, crack_cut, body_gain):
    crack = env(lowpass(noise(length, rng), lambda t: crack_cut * math.exp(-t * 18.0) + 400.0), 0.001, length * 0.18)
    body = env(tone(length, lambda t: body_freq * math.exp(-t * 9.0) + 40.0, "sine"), 0.001, length * 0.25)
    tail = env(lowpass(noise(length, rng), 900.0), 0.002, length * 0.45)
    return mix((crack, 1.0, 0.0), (body, body_gain, 0.0), (tail, 0.5, 0.0))


def grunt(seconds, start_freq, end_freq, rng, rough=0.35):
    voice = tone(seconds, lambda t: start_freq + (end_freq - start_freq) * (t / seconds), "saw")
    voice = lowpass(voice, 1100.0)
    breath = lowpass(noise(seconds, rng), 1500.0)
    return env(mix((voice, 1.0, 0.0), (breath, rough, 0.0)), 0.01, seconds * 0.5, 0.0, 3.0)


def chime(notes, step, length, shape="triangle"):
    tracks = []
    for i, f in enumerate(notes):
        tracks.append((env(tone(length, f, shape), 0.002, length * 0.4), 1.0, i * step))
    return mix(*tracks)


def main():
    rng = random.Random(7)

    # Armas do jogador (sobrescritas por nome no catálogo)
    save("tiro_pistola", gunshot(rng, 0.32, 160.0, 7000.0, 0.9))
    save("tiro_metralhadora", gunshot(rng, 0.18, 120.0, 9000.0, 0.6))
    reload = mix(
        (click(rng, 0.04, 2500.0), 1.0, 0.05),			# solta o pente
        (env(lowpass(noise(0.12, rng), 1800.0), 0.01, 0.05), 0.4, 0.18),	# pente sai
        (click(rng, 0.05, 1800.0), 1.0, 0.55),			# pente novo encaixa
        (click(rng, 0.03, 3500.0), 0.8, 0.85),			# ferrolho vai
        (click(rng, 0.04, 2500.0), 1.0, 0.95),			# ferrolho volta
    )
    save("recarga", reload)
    save("sem_municao", click(rng, 0.05, 3000.0), 0.6)
    save("troca", mix((click(rng, 0.04, 2000.0), 1.0, 0.0), (click(rng, 0.03, 3500.0), 0.7, 0.12)), 0.7)

    # Portas
    slide = lambda secs: env(lowpass(noise(secs, rng), lambda t: 500.0 + 300.0 * math.sin(t * 9.0)), 0.06, secs, 0.6, 1.5)
    rumble = lambda secs: env(tone(secs, 55.0, "saw"), 0.05, secs, 0.5, 1.5)
    thud = env(lowpass(noise(0.2, rng), 300.0), 0.002, 0.05)
    save("porta_abre", mix((slide(0.55), 1.0, 0.0), (rumble(0.55), 0.25, 0.0), (click(rng, 0.03, 1500.0), 0.6, 0.0)))
    save("porta_fecha", mix((slide(0.5), 1.0, 0.0), (rumble(0.5), 0.25, 0.0), (thud, 1.6, 0.48)))
    rattle = mix(*[(click(rng, 0.03, 1200.0), 1.0 - 0.15 * i, 0.06 * i) for i in range(5)])
    save("porta_trancada", rattle, 0.7)
    save("porta_destranca", mix((click(rng, 0.04, 2500.0), 1.0, 0.0), (chime([660.0, 990.0], 0.08, 0.25), 0.5, 0.1)), 0.7)

    # Itens
    save("item", env(tone(0.16, lambda t: 500.0 + 2500.0 * t, "square"), 0.003, 0.08), 0.45)
    save("chave", chime([784.0, 988.0, 1175.0, 1568.0], 0.07, 0.3), 0.6)
    save("vida", chime([523.0, 659.0, 784.0], 0.06, 0.25, "sine"), 0.6)

    # Inimigos (padrão = humano; o robô e a criatura têm os seus)
    save("inimigo_alerta", mix((grunt(0.12, 260.0, 300.0, rng), 1.0, 0.0), (grunt(0.18, 330.0, 220.0, rng), 1.0, 0.13)))
    save("inimigo_tiro", gunshot(rng, 0.28, 130.0, 4500.0, 0.8))
    save("inimigo_dor", grunt(0.2, 240.0, 150.0, rng))
    save("inimigo_morte", grunt(0.7, 220.0, 70.0, rng, 0.5))
    beep = lambda f, secs: env(tone(secs, f, "square"), 0.002, secs, 0.8, 1.0)
    save("robo_alerta", mix((beep(880.0, 0.08), 1.0, 0.0), (beep(880.0, 0.08), 1.0, 0.13), (beep(1320.0, 0.12), 1.0, 0.26)), 0.45)
    save("robo_dor", env(mix((tone(0.15, lambda t: 300.0 + 900.0 * ((t * 40.0) % 1.0), "square"), 0.6, 0.0),
        (click(rng, 0.05, 2500.0), 1.0, 0.0)), 0.002, 0.12), 0.5)
    save("robo_morte", mix((env(tone(0.8, lambda t: 900.0 * math.exp(-t * 3.0) + 60.0, "square"), 0.005, 0.8, 0.0, 2.0), 0.5, 0.0),
        (env(lowpass(noise(0.6, rng), 2000.0), 0.002, 0.25), 1.0, 0.05)), 0.6)
    save("criatura_alerta", env(mix((tone(0.35, lambda t: 500.0 + 300.0 * math.sin(t * 40.0), "saw"), 0.6, 0.0),
        (highpass(noise(0.35, rng), 2500.0), 0.5, 0.0)), 0.02, 0.25, 0.0, 2.0), 0.6)
    save("criatura_dor", env(tone(0.18, lambda t: 900.0 - 1500.0 * t, "saw"), 0.005, 0.12), 0.5)
    save("criatura_morte", env(mix((tone(0.6, lambda t: 700.0 * math.exp(-t * 2.5) + 80.0 + 60.0 * math.sin(t * 60.0), "saw"), 0.7, 0.0),
        (lowpass(noise(0.6, rng), 1200.0), 0.4, 0.0)), 0.01, 0.5, 0.0, 2.0), 0.6)

    # Jogador e saída
    save("jogador_dor", grunt(0.22, 180.0, 120.0, rng, 0.5))
    save("jogador_morte", grunt(1.0, 170.0, 55.0, rng, 0.6))
    save("saida", chime([523.0, 659.0, 784.0, 1047.0, 784.0, 1047.0], 0.11, 0.35, "square"), 0.5)


if __name__ == "__main__":
    main()
