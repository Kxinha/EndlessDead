#!/usr/bin/env python3
"""Corta as gravações de scripts/sons.txt e grava assets/snd_*.ogg, assets/sounds.txt e assets/LICENSE-sounds.

Uso: python3 scripts/sons.py PASTA_DAS_GRAVACOES [nome...]
Baixa o que faltar na pasta (fora do repositório). Com nomes, só mostra os cortes desses sons, sem gravar.
Precisa de ffmpeg e numpy. Nenhum som é criado aqui: só corte, volume, filtro, redução de chiado e emenda.
"""
import json, os, re, subprocess, sys, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor
import numpy as np

RATE = 44100
HERE = os.path.dirname(os.path.abspath(__file__))
MUSIC_LICENCE = "https://creativecommons.org/licenses/by/4.0/"
ASSETS = os.path.join(HERE, "..", "assets")


def fetch(url):
    request = urllib.request.Request(url, headers={"User-Agent": "game-audio-tools/1.0"})
    with urllib.request.urlopen(request, timeout=90) as answer:
        return answer.read()


def source_file(cache, kind, key):
    """Caminho local de uma gravação e quem a fez, baixando na primeira vez."""
    name = os.path.join(cache, kind + "_" + re.sub(r"[^\w-]+", "_", key))
    if not os.path.exists(name + ".json"):
        if kind == "fs":  # FSD50K: a parte aberta do Freesound, publicada pela equipe dele.
            base = "https://huggingface.co/datasets/Fhrozen/FSD50k/resolve/main/"
            info = data = None
            for part in ("dev", "eval"):
                table = os.path.join(cache, part + ".json")
                if not os.path.exists(table):
                    open(table, "wb").write(fetch(base + f"metadata/{part}_clips_info_FSD50K.json"))
                found = json.load(open(table)).get(key)
                if found:
                    info = {"title": found["title"], "by": found["uploader"], "licence": found["license"],
                            "link": f"https://freesound.org/s/{key}/"}
                    data = fetch(base + f"clips/{part}/{key}.wav")
        elif kind == "mac":  # A música do menu: Kevin MacLeod, com a licença dita no catálogo dele.
            music = "https://incompetech.com/music/royalty-free/"
            piece = next(p for p in json.loads(fetch(music + "pieces.json")) if p["title"] == key)
            info = {"title": key, "by": "Kevin MacLeod (incompetech.com)", "licence": MUSIC_LICENCE,
                    "link": music + "index.html?isrc=" + piece["isrc"]}
            data = fetch(music + "mp3-royaltyfree/" + urllib.parse.quote(piece["filename"]))
        else:
            item, _, want = key.partition("/")
            item = "aporee_" + item if kind == "aporee" else item
            page = json.loads(fetch("https://archive.org/metadata/" + item))
            kinds = (".flac", ".wav", ".mp3", ".ogg")
            files = [f["name"] for f in page["files"] if f["name"].lower().endswith(kinds) and want.lower() in f["name"].lower()]
            files.sort(key=lambda f: kinds.index(os.path.splitext(f)[1].lower()))
            about = page["metadata"]
            info = {"title": os.path.splitext(files[0].split("/")[-1])[0] if want else about["title"],
                    "by": about.get("creator") or "USC Optical Sound Effects Library", "licence": about["licenseurl"],
                    "link": "https://archive.org/details/" + item}
            data = fetch(f"https://archive.org/download/{item}/" + urllib.parse.quote(files[0]))
        if "publicdomain" not in info["licence"] and kind != "mac":
            raise SystemExit(f"{kind} {key}: licença {info['licence']}")
        open(name + ".bin", "wb").write(data)
        json.dump(info, open(name + ".json", "w"))
    return name + ".bin", json.load(open(name + ".json"))


def decode(path, channels, filters, start=0, length=0):
    command = ["nice", "ffmpeg", "-v", "error"]
    command += ["-ss", str(start)] if start else []
    command += ["-t", str(length)] if length else []
    command += ["-i", path] + (["-af", ",".join(filters)] if filters else [])
    command += ["-f", "f32le", "-ac", str(channels), "-ar", str(RATE), "-"]
    raw = subprocess.run(command, capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, channels).copy()


def loudness(x, ms=5):
    n = int(RATE * ms / 1000)
    m = max(1, len(x) // n)
    x = x[: m * n] if len(x) >= n else np.pad(x, (0, n - len(x)))
    return 20 * np.log10(np.sqrt((x.reshape(m, -1) ** 2).mean(1)) + 1e-7)


def events(x, gap=0.09, drop=26.0):
    """Trechos com som: (começo, fim, pico em dB)."""
    level = loudness(x)
    limit = max(np.percentile(level, 99.7) - drop, np.percentile(level, 20) + 8)
    on, out, i, g = level > limit, [], 0, int(gap / 0.005)
    while i < len(on):
        if not on[i]:
            i += 1
            continue
        j = last = i
        while j < len(on) and j - last <= g:
            last = j if on[j] else last
            j += 1
        if last - i >= 5:
            out.append((max(0, i * 0.005 - 0.012), (last + 1) * 0.005, float(level[i:last + 1].max())))
        i = j
    return out


def options(text):
    return dict(p.split("=", 1) for p in text.split())


def cuts(cache, kind, key, o):
    """As variações tiradas de uma gravação."""
    path, info = source_file(cache, kind, key)
    filters = [f"highpass=f={o.get('hp', 45)}"]
    if "dn" in o:  # Chiado de fita.
        filters.append(f"afftdn=nr={o['dn']}:nf={o.get('nf', -38)}:tn=1")
    if "lp" in o:
        filters.append(f"lowpass=f={o['lp']}")
    if "air" in o:  # Fita ou microfone abafado: devolve o agudo.
        filters.append(f"treble=g={o['air']}:f=2400")
    x = decode(path, 1, filters)[:, 0]
    longest = float(o.get("max", 9))
    if "cut" in o:
        spans = [tuple(map(float, p.split("-"))) for p in o["cut"].split(",")]
    elif "all" in o:
        spans = [(0, len(x) / RATE)]
    else:
        found = events(x, float(o.get("gap", 0.09)), float(o.get("drop", 26)))
        picked = found
        if "ev" in o:
            wanted = [int(n) for n in o["ev"].split(",")]
            picked = [found[n] for n in wanted if n < len(found)]
            if len(picked) < len(wanted):
                print(f"aviso: {kind} {key} só tem {len(found)} batidas")
        else:
            low, skip = float(o.get("min", 0.05)), float(o.get("skip", 0))
            good = [e for e in found if e[1] - e[0] >= low and e[1] - e[0] <= longest + 0.4 and e[0] >= skip]
            if not good:
                print(f"aviso: {kind} {key} sem batida, uso inteiro")
                good = [(0, min(longest, len(x) / RATE), float(loudness(x).max()))]
            clean = [e for e in good if (abs(x[int(e[0] * RATE):int(e[1] * RATE)]) > 0.985).sum() < 4] or good
            middle = np.percentile([e[2] for e in clean], 65)
            picked = sorted(sorted(clean, key=lambda e: abs(e[2] - middle))[: int(o["hits"])])
            if len(picked) < int(o["hits"]):
                print(f"aviso: {kind} {key} só tem {len(picked)} de {o['hits']}")
        refused = [int(n) for n in o.get("no", "").split(",") if n]
        picked = [e for n, e in enumerate(picked) if n not in refused]
        spans = []
        for a, b, _ in picked:  # Com a cauda, até o começo do próximo.
            after = min([e[0] for e in found if e[0] > a + 0.01] + [len(x) / RATE])
            spans.append((a, min(a + longest, max(b, min(after - 0.01, b + float(o.get("tail", 0.12)))))))
    out = []
    for a, b in spans:
        if "snap" in o:  # Sem folga antes da batida.
            level = loudness(x[int(a * RATE):int(b * RATE)])
            a += max(0, int(np.argmax(level > level.max() - 13)) * 0.005 - float(o["snap"]))
            b = max(b, min(a + 0.08, len(x) / RATE))
        y = x[int(a * RATE):int(min(b, a + longest) * RATE)].copy()
        fade_in, fade_out = int(RATE * float(o.get("in", 0.003))), int(RATE * min(float(o.get("out", 0.06)), (b - a) / 2))
        y[:fade_in] *= np.linspace(0, 1, fade_in)
        fade_out = min(fade_out, len(y) // 2)
        y[-fade_out:] *= np.cos(np.linspace(0, np.pi / 2, fade_out)) ** 2
        # Todas as variações com a mesma força: os 50 ms mais altos. O pico é segurado de leve, sem estourar.
        y *= 10 ** ((-17 + float(o.get("db", 0)) - loudness(y, 50).max()) / 20)
        peak = abs(y).max()
        if peak > 0.8:
            y = np.where(abs(y) > 0.55, np.sign(y) * (0.55 + 0.3 * np.tanh((abs(y) - 0.55) / 0.3)), y)
        out.append(y.astype(np.float32))
    return out, info


def loop(cache, kind, key, o, channels):
    """Um trecho sem emenda: o fim entra por baixo do começo."""
    path, info = source_file(cache, kind, key)
    a, b = map(float, o["loop"].split("-"))
    join = float(o.get("join", 3))
    filters = [f"highpass=f={o.get('hp', 35)}"]
    if "lp" in o:
        filters.append(f"lowpass=f={o['lp']}")
    if "eq" in o:
        filters += ["equalizer=f={}:t=q:w={}:g={}".format(*p.split("/")) for p in o["eq"].split(",")]
    x = decode(path, channels, filters, a, b - a)
    if "even" in o:  # Segura quem sobe demais, devagar: um ambiente fica no fundo.
        n = RATE // 2
        level = loudness(x.mean(1), 500)
        gain = 10 ** ((np.median(level) - level) * float(o["even"]) / 20)
        x = x[: len(gain) * n] * np.interp(np.arange(len(gain) * n), np.arange(len(gain)) * n + n // 2, gain)[:, None]
    n = int(join * RATE)
    ramp = np.linspace(0, np.pi / 2, n)[:, None]
    y = x[n:].copy()
    y[-n:] = x[-n:] * np.cos(ramp) + x[:n] * np.sin(ramp)
    y *= 10 ** ((-24 + float(o.get("db", 0))) / 20) / np.sqrt((y ** 2).mean())
    peak = abs(y).max()
    if peak > 0.8:
        y = np.where(abs(y) > 0.5, np.sign(y) * (0.5 + 0.35 * np.tanh((abs(y) - 0.5) / 0.35)), y)
    return y.astype(np.float32), info


def encode(name, data, quality):
    path = os.path.join(ASSETS, f"snd_{name}.ogg")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", str(data.shape[1]), "-i", "-",
                    "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", "-c:a", "libvorbis", "-q:a", str(quality), path],
                   input=data.astype(np.float32).tobytes(), check=True)
    return os.path.getsize(path)


def read_recipe():
    """[(arquivo, tipo, [(nome, [(fonte, chave, opções)])])]"""
    files = []
    for number, line in enumerate(open(os.path.join(HERE, "sons.txt"), encoding="utf-8"), 1):
        line = line.split("#")[0].rstrip()
        if not line:
            continue
        if line.startswith("@"):
            kind, name, *shared = line[1:].split()
            files.append((name, kind, []))
        elif not line[0].isspace():
            files[-1][2].append((line.strip(), []))
        else:
            kind, key, rest = (line.split(None, 2) + [""])[:3]
            try:
                files[-1][2][-1][1].append((kind, key, {**options(" ".join(shared)), **options(rest)}))
            except ValueError:
                raise SystemExit(f"sons.txt linha {number}")
    return files


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    cache, only = sys.argv[1], set(sys.argv[2:])
    os.makedirs(cache, exist_ok=True)
    index = ["# Made by scripts/sons.py from scripts/sons.txt. Do not edit.",
             "# clip NAME FILE FIRST LENGTH (in samples), loop NAME FILE FIRST LENGTH, stream NAME FILE"]
    credits, total = {}, 0
    jobs = [(name, kind, sound, part) for name, kind, sounds in read_recipe() for sound, parts in sounds for part in parts]
    jobs = [j for j in jobs if not only or j[2] in only]

    def work(job):
        name, kind, sound, (source, key, o) = job
        try:
            if "loop" in o:
                return loop(cache, source, key.replace("|", " "), o, 2 if kind == "stream" else 1)
            return cuts(cache, source, key.replace("|", " "), o)
        except Exception as e:
            raise SystemExit(f"{sound}, {source} {key}: {e!r}")

    with ThreadPoolExecutor(4) as pool:
        done = list(pool.map(work, jobs))
    banks = {}
    for (name, kind, sound, (source, key, o)), (data, info) in zip(jobs, done):
        credits.setdefault((info["link"], info["title"]), (info, set()))[1].add(sound)
        for y in data if isinstance(data, list) else [data]:
            banks.setdefault(name, []).append((sound, "loop" if "loop" in o else "clip", y.reshape(len(y), -1), kind))
    if only:
        for name, parts in banks.items():
            for sound, _, y, _ in parts:
                print(f"{sound:16} {len(y) / RATE:5.2f} s  pico {20 * np.log10(abs(y).max()):5.1f} dB")
        return
    for old in os.listdir(ASSETS):
        if old.startswith("snd_"):
            os.remove(os.path.join(ASSETS, old))
    for name, parts in banks.items():
        if parts[0][3] == "stream":
            size = encode(name, parts[0][2], 1)
            index.append(f"stream {parts[0][0]} {name}")
        else:
            rows, at = [], 0
            for sound, how, y, _ in parts:
                index.append(f"{how} {sound} {name} {at} {len(y)}")
                rows += [y, np.zeros((1024, 1), np.float32)]  # Um respiro, para o OGG não misturar vizinhos.
                at += len(y) + 1024
            size = encode(name, np.concatenate(rows), 3)
        total += size
        print(f"{name:12} {sum(len(p[2]) for p in parts) / RATE:6.1f} s  {size / 1024:6.0f} KB  {len(parts)} cortes")
    open(os.path.join(ASSETS, "sounds.txt"), "w").write("\n".join(index) + "\n")
    with open(os.path.join(ASSETS, "LICENSE-sounds"), "w", encoding="utf-8") as out:
        out.write("Every sound of Endless Dead is a real recording, free of copyright (CC0 1.0 or public domain).\n"
                  "Only the music of the menu is under another licence, told below: it asks for credit.\n"
                  "Nothing here was made by code: the recordings were only cut, levelled, filtered and joined, by\n"
                  "scripts/sons.py. Thank you to everyone who recorded them and gave them away.\n\n"
                  "CC0 1.0: https://creativecommons.org/publicdomain/zero/1.0/\n"
                  "Public domain: https://creativecommons.org/publicdomain/mark/1.0/\n")
        for (link, title), (info, used) in credits.items():
            if info["licence"] == MUSIC_LICENCE:
                out.write(f'\nMusic of the menu: "{title}" by {info["by"]}\n  {link}\n'
                          "  Licensed under Creative Commons: By Attribution 4.0 License\n"
                          f"  {MUSIC_LICENCE}\n  Changes: cut to a part that repeats, joined, levelled and compressed.\n")
        for (link, title), (info, used) in sorted(credits.items(), key=lambda c: (c[1][0]["by"].lower(), c[0])):
            if info["licence"] == MUSIC_LICENCE:
                continue
            title = re.sub(r"\s+", " ", title).strip()
            out.write(f"\n{title}\n  by {info['by']}, {link}\n  used in: {', '.join(sorted(used))}\n")
    print(f"total {total / 1048576:.1f} MB, {sum(l[:4] in ('clip', 'loop') for l in index)} cortes, {len(credits)} gravações")


main()
