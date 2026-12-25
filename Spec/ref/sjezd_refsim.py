#!/usr/bin/env python3
"""
Sjezd - referencni simulace fyziky (Python 3, bez zavislosti).

Neni soucast buildu hry. Slouzi jako presna specifikace vypoctu a zdroj
"zlatych" hodnot (golden), proti kterym se overuje TypeScript implementace.

Pouziti:
    python3 sjezd_refsim.py            # vypise souhrn vsech disciplin
    python3 sjezd_refsim.py --json     # zlate hodnoty jako JSON
    python3 sjezd_refsim.py --segments # tabulka useku obou trati

Konvence (plati pro hru i pro tento soubor):
  - jednotky SI, uhly v datech ve stupnich, ve vypoctu v radianech
  - s  = draha po ose trati [m], roste smerem dolu
  - u  = bocni souradnice [m], kladna VPRAVO ve smeru jizdy
  - kappa > 0 = osa trati zataci VLEVO
  - theta > 0 = trat klesa (uhel sklonu osy)
  - pevny krok DT = 1/240 s, semi-implicitni Euler
  - vstup hrace = teziste: cx (vlevo -1 .. vpravo +1), cy (vzad -1 .. vpred +1)
"""
import json
import math
import sys

G = 9.81
RHO = 1.20
DT = 1.0 / 240.0
DS = 0.5
D2R = math.pi / 180.0


def clamp(x, a, b):
    return a if x < a else (b if x > b else x)


def lerp(a, b, t):
    return a + (b - a) * t


def smooth(t):
    t = clamp(t, 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def sign(x):
    return 1.0 if x >= 0 else -1.0


# --------------------------------------------------------------------------
# Recept trati -> ram trati (TrackFrame)
# --------------------------------------------------------------------------

def S(name, L, g, **kw):
    """Rovny usek: delka L [m], sklon g=(g0,g1) [deg] linearne po delce."""
    return dict(kind="S", name=name, L=float(L), g=g, **kw)


def T(name, R, deg, g, ramp, **kw):
    """Oblouk: polomer osy R [m], uhel deg [deg] (+ vlevo), prechodnice ramp [m]
    na obou koncich (krivost linearne 0 -> 1/R -> 0). Delka = R*|deg| + ramp."""
    return dict(kind="T", name=name, R=float(R), deg=float(deg), g=g, ramp=float(ramp), **kw)


class Frame:
    def __init__(self, recipe, defaults):
        self.defaults = defaults
        self.segs = []
        s = 0.0
        prev_g1 = None
        for seg in recipe:
            seg = dict(seg)
            if seg["kind"] == "T":
                dpsi = abs(seg["deg"]) * D2R
                arc = seg["R"] * dpsi
                assert arc > seg["ramp"], "oblouk %s je kratsi nez prechodnice" % seg["name"]
                seg["L"] = arc + seg["ramp"]
                seg["kmax"] = math.copysign(1.0 / seg["R"], seg["deg"])
            if prev_g1 is not None:
                assert abs(prev_g1 - seg["g"][0]) < 1e-9, "sklon nenavazuje u %s" % seg["name"]
            prev_g1 = seg["g"][1]
            seg["s0"] = s
            s += seg["L"]
            seg["s1"] = s
            self.segs.append(seg)
        self.length = s
        self._i = 0
        # integrace osy (pro vysku, pudorys a mesh)
        n = int(math.ceil(s / DS)) + 1
        self.xs, self.ys, self.zs, self.psis = [0.0] * n, [0.0] * n, [0.0] * n, [0.0] * n
        x = y = z = psi = 0.0
        for i in range(n):
            self.xs[i], self.ys[i], self.zs[i], self.psis[i] = x, y, z, psi
            sm = min(i * DS + DS / 2, self.length - 1e-6)
            th = self.theta(sm)
            psi_mid = psi + self.kappa(sm) * DS / 2
            x += math.cos(th) * math.cos(psi_mid) * DS
            z += math.cos(th) * math.sin(psi_mid) * DS  # +z = vlevo od startovniho smeru
            y -= math.sin(th) * DS
            psi += self.kappa(sm) * DS

    def seg_at(self, s):
        s = clamp(s, 0.0, self.length - 1e-6)
        i = self._i
        segs = self.segs
        while segs[i]["s1"] <= s:
            i += 1
        while segs[i]["s0"] > s:
            i -= 1
        self._i = i
        return segs[i]

    def kappa(self, s):
        seg = self.seg_at(s)
        if seg["kind"] != "T":
            return 0.0
        d = s - seg["s0"]
        Lr = seg["ramp"]
        L = seg["L"]
        if d < Lr:
            f = d / Lr
        elif d > L - Lr:
            f = (L - d) / Lr
        else:
            f = 1.0
        return seg["kmax"] * f

    def bank(self, s):
        """b = |kappa| * R aktualniho oblouku, 0..1 (jen koryto)."""
        seg = self.seg_at(s)
        if seg["kind"] != "T":
            return 0.0
        return clamp(abs(self.kappa(s)) * seg["R"], 0.0, 1.0)

    def theta(self, s):
        seg = self.seg_at(s)
        f = (clamp(s, seg["s0"], seg["s1"]) - seg["s0"]) / seg["L"]
        return lerp(seg["g"][0], seg["g"][1], f) * D2R

    def dtheta(self, s):
        seg = self.seg_at(s)
        return (seg["g"][1] - seg["g"][0]) * D2R / seg["L"]

    def prop(self, key, s, blend=20.0):
        """Vlastnost useku (sirka, klopeni, grip...) s linearnim prolnutim
        +-blend/2 kolem hranice useku."""
        seg = self.seg_at(s)
        i = self._i
        v = seg.get(key, self.defaults[key])
        h = blend / 2.0
        if s - seg["s0"] < h and i > 0:
            pv = self.segs[i - 1].get(key, self.defaults[key])
            return lerp(pv, v, 0.5 + (s - seg["s0"]) / blend)
        if seg["s1"] - s < h and i < len(self.segs) - 1:
            nv = self.segs[i + 1].get(key, self.defaults[key])
            return lerp(v, nv, 0.5 - (seg["s1"] - s) / blend)
        return v

    def yc(self, s):
        f = clamp(s, 0.0, self.length - 1e-6) / DS
        i = int(f)
        if i >= len(self.ys) - 1:
            return self.ys[-1]
        return lerp(self.ys[i], self.ys[i + 1], f - i)

    def s_of(self, name, where="s0"):
        for seg in self.segs:
            if seg["name"] == name:
                return seg[where]
        raise KeyError(name)


# --------------------------------------------------------------------------
# Trat 1: sjezdovka "Cerna stena" (fiktivni)
# --------------------------------------------------------------------------
# W = sirka upravene trati [m], cf = klopeni [deg] (+ = svah pada VPRAVO),
# grip = nasobek drzeni hrany (1 = tvrdy snih, <1 = led), lip = hrana skoku

SKI_DEFAULTS = dict(W=30.0, cf=0.0, grip=1.0)

SKI_RECIPE = [
    S("Start", 15, (10, 27), W=12),
    S("Startovni hang", 110, (27, 22), W=26),
    S("Plosina", 45, (22, 9), W=30),
    S("Hrana", 12, (9, 28), W=30, lip=True),
    S("Dopad", 80, (28, 25), W=34),
    T("Kotel", 95, -40, (25, 9), 30, W=34),
    T("Karusel", 115, 65, (9, 14), 30, W=30),
    S("Traverz", 150, (14, 12), W=26, cf=10, grip=0.72),
    T("Esicko L", 90, 50, (12, 18), 30, W=30),
    T("Esicko P", 90, -50, (18, 15), 30, W=30),
    S("Lesni roura", 190, (15, 7), W=18),
    S("Cilova hrana", 14, (7, 24), W=24, lip=True),
    S("Cilovy dopad", 60, (24, 22), W=30),
    T("Cilovy hang", 150, 20, (22, 16), 30, W=34),
    S("Cilova rovina", 60, (16, 11), W=40),
    S("Dojezd", 140, (11, -4), W=50),
]
SKI_FINISH = "Dojezd"  # cil = zacatek useku Dojezd

# brany: (usek, pozice v useku 0..1, stred u [m], polosirka [m])
SKI_GATES = [
    ("Startovni hang", 0.55, 0.0, 6.0),
    ("Plosina", 0.60, 0.0, 6.0),
    ("Dopad", 0.75, -3.0, 6.0),
    ("Kotel", 0.50, 10.0, 5.5),
    ("Karusel", 0.30, -9.0, 5.5),
    ("Karusel", 0.72, -9.0, 5.5),
    ("Traverz", 0.30, -5.0, 5.0),
    ("Traverz", 0.80, -6.0, 5.0),
    ("Esicko L", 0.50, -9.5, 5.5),
    ("Esicko P", 0.50, 9.5, 5.5),
    ("Lesni roura", 0.25, 0.0, 4.5),
    ("Lesni roura", 0.80, 0.0, 4.5),
    ("Cilovy hang", 0.50, -6.0, 6.0),
    ("Cilova rovina", 0.60, 0.0, 7.0),
]

SKI = dict(
    name="sjezd",
    m=95.0,            # lyzar s vybavenim [kg]
    mu=0.045,          # treni skluznice
    CdA_up=0.48,       # vzprimeny postoj [m2]
    CdA_tuck=0.17,     # vajicko
    CdA_air=0.36,      # ve vzduchu (nezavisle na postoji)
    A_up=2.6 * G,      # pozadovane bocni zrychleni pri plnem nakloneni, vzprimene
    A_tuck=1.05 * G,    # ve vajicku
    H_up=2.2 * G,      # mez drzeni hrany, vzprimene
    H_tuck=0.9 * G,    # ve vajicku
    R_sc=45.0,         # polomer vykrojeni lyze [m]
    phi_up=65.0,       # max. uhel zahraneni, vzprimene [deg]
    phi_tuck=30.0,     # ve vajicku
    k_carve=0.04,      # ztrata pri rezanem oblouku (podil bocniho zrychleni)
    k_skid=0.30,       # ztrata pri smyku
    over=1.15,         # o kolik smyk jeste utahne oblouk nad mez
    rate_up=3.0,       # rychlost presunu teziste [1/s], vzprimene
    rate_tuck=1.8,     # ve vajicku
    t_post=0.35,       # cas zmeny postoje [s]
    a_brake=4.0,       # brzdny smyk [m/s2]
    mu_off=0.20,       # hluboky snih mimo trat
    off_margin=4.0,    # [m] za okrajem trati je sit = pad
    prejump_deg=6.0,   # o kolik stupnu predskok sklopi odraz
    v_imp_crash=9.0,   # dopadova rychlost kolmo na svah = pad [m/s]
    c_land=0.06,       # ztrata rychlosti pri tvrdem dopadu
    v0=2.0,            # rychlost po vyjeti ze startu [m/s]
    push=0.9,          # prirustek za jeden odpich [m/s], max 4 odpichy
)


# --------------------------------------------------------------------------
# Trat 2: ledove koryto "Kotlina" (fiktivni) - boby, skeleton, sane
# --------------------------------------------------------------------------
# rho = polomer pricneho profilu klopene steny [m]

ICE_DEFAULTS = dict(rho=3.5)


def pct(p):
    return math.degrees(math.atan(p / 100.0))


def P(a, b):
    return (pct(a), pct(b))


ICE_RECIPE = [
    S("Start", 50, P(2, 13)),
    S("R1", 30, P(13, 13)),
    T("K1", 18, -60, P(13, 13), 12, rho=3.0),
    S("R2", 20, P(13, 13)),
    T("K2", 22, 140, P(13, 12), 12, rho=3.0),
    S("R3", 30, P(12, 8)),
    T("K3 Kruh", 24, 270, P(8, 6), 18, rho=3.5),
    S("R4", 35, P(6, 12)),
    T("K4", 42, -50, P(12, 13), 20, rho=3.5),
    T("K5", 42, 50, P(13, 13), 20, rho=3.5),
    T("K6", 40, -45, P(13, 13), 20, rho=3.5),
    S("R5", 60, P(13, 14)),
    T("K7 Omega", 34, 150, P(14, 12), 24, rho=3.8),
    S("R6", 30, P(12, 12)),
    T("K8", 46, -100, P(12, 11), 26, rho=3.8),
    S("R7", 50, P(11, 9)),
    T("K9 Cilova", 42, -80, P(9, 5), 28, rho=3.8),
    S("Cilova rovina", 40, P(5, 3)),
    S("Dojezd", 130, P(3, -9)),
]
ICE_FINISH = "Dojezd"
ICE_CLOCK = 15.0     # casomira se spousti 15 m za startovnim prahem

ICE = dict(
    u_f=0.20,                 # polosirka rovneho dna pro stred sani [m]
    beta_top=95.0 * D2R,      # uhel steny u hrany (mirny previs)
    W=1.40,                   # svetla sirka dna koryta [m]
    e_wall=0.35,              # odrazivost od steny
    c_hit=0.015,              # ztrata podelne rychlosti na 1 m/s narazu
    c_hit_min=0.01,
)

SLEDS = dict(
    bob=dict(
        name="bob", m=390.0, half=0.43,
        mu=0.0070, CdA=0.130, CdA_aero=0.112,
        A_steer=6.0, eta=0.05, c_lat=0.60, tau=0.12,
        v_flip=3.5, v_crash=4.0,
        push_a=2.8, push_cap=11.5, load_s=(38.0, 50.0),
        bot=dict(kp=0.6, kd=0.9, low=1.0, look=0.45),
    ),
    skeleton=dict(
        name="skeleton", m=118.0, half=0.25,
        mu=0.0090, CdA=0.045, CdA_aero=0.040,
        A_steer=2.6, eta=0.05, c_lat=0.80, tau=0.25,
        v_flip=3.0, v_crash=3.2,
        push_a=3.6, push_cap=10.8, load_s=(25.0, 35.0),
        bot=dict(kp=0.6, kd=1.8, low=1.0, look=0.80),
    ),
    sane=dict(
        name="sane", m=112.0, half=0.24,
        mu=0.0065, CdA=0.036, CdA_aero=0.030,
        A_steer=5.0, eta=0.04, c_lat=0.30, tau=0.08,
        v_flip=3.0, v_crash=3.2,
        pull_v=6.0, paddle_dv=0.5, paddles=3,
        bot=dict(kp=1.1, kd=1.3, low=1.0, look=0.45),
    ),
)


# --------------------------------------------------------------------------
# Lyzar
# --------------------------------------------------------------------------

def ski_gates(frame):
    out = []
    for name, f, uc, hw in SKI_GATES:
        seg = [x for x in frame.segs if x["name"] == name][0]
        out.append((seg["s0"] + f * seg["L"], uc, hw))
    return out


def ski_line(frame, gates):
    """Idealni stopa bota: hladke prolozeni stredu bran."""
    s_fin = frame.s_of(SKI_FINISH)
    pts = [(0.0, 0.0)] + [(s, uc) for s, uc, _ in gates] + [(s_fin, 0.0), (frame.length, 0.0)]

    def line(s):
        for i in range(len(pts) - 1):
            if s <= pts[i + 1][0]:
                a, b = pts[i], pts[i + 1]
                return lerp(a[1], b[1], smooth((s - a[0]) / (b[0] - a[0])))
        return 0.0
    return line


def ski_hold(p_, post, a_n, grip):
    return lerp(p_["H_up"], p_["H_tuck"], post) * grip * clamp(a_n / G, 0.3, 1.6)


def ski_bot(frame, p_, line):
    lips = [seg["s0"] for seg in frame.segs if seg.get("lip")]
    fired = set()

    def ctrl(st):
        s, u, v, psi = st["s"], st["u"], st["v"], st["psi"]
        La = clamp(v * 0.8, 12.0, 35.0)
        ut = line(s + La)
        psi_des = math.atan2(ut - u, La)
        kap = frame.kappa(min(s + La * 0.3, frame.length - 1))
        s_dot = v * math.cos(psi) / (1.0 + kap * u)
        omega = (psi_des - psi) / 0.45 - kap * s_dot
        th = frame.theta(s)
        cf = frame.prop("cf", s) * D2R
        a_des = omega * v - G * math.cos(th) * math.sin(cf)
        grip = frame.prop("grip", s)
        a_n = max(0.0, G * math.cos(th) * math.cos(cf) - (v * math.cos(psi)) ** 2 * frame.dtheta(s))
        # vajicko, kdyz staci jeho mez
        lim_t = 0.85 * min(ski_hold(p_, 1.0, a_n, grip), v * v / (p_["R_sc"] * math.cos(p_["phi_tuck"] * D2R)))
        tuck = abs(a_des) < lim_t
        post = 1.0 if tuck else 0.0
        lim = 0.92 * min(ski_hold(p_, post, a_n, grip), v * v / (p_["R_sc"] * math.cos(lerp(p_["phi_up"], p_["phi_tuck"], post) * D2R)))
        a_des = clamp(a_des, -lim, lim)
        A = lerp(p_["A_up"], p_["A_tuck"], post)
        cx = sign(a_des) * (abs(a_des) / A) ** (1.0 / 1.3)
        # predskok: jednou, 0.30 s pred hranou
        pre = False
        for ls in lips:
            if ls not in fired and 0.0 < (ls - s) / max(v, 1.0) <= 0.30:
                fired.add(ls)
                pre = True
        return dict(cx=clamp(cx, -1, 1), cy=1.0 if tuck else 0.0, brake=0.0, prejump=pre)
    return ctrl


def simulate_ski(frame, p_, ctrl, pushes=3.2, assisted=False, guide=None, trace=None):
    gates = ski_gates(frame)
    s_fin = frame.s_of(SKI_FINISH)
    st = dict(s=0.0, u=0.0, v=p_["v0"] + p_["push"] * pushes, psi=0.0, cx=0.0, post=0.0, t=0.0)
    air = False
    vh = vy = y_air = 0.0
    pre_q = 0.0
    pre_t = -9.0
    res = dict(vmax=0.0, gmax=0.0, jumps=[], missed=0, skid_time=0.0, tuck_time=0.0, crash=None)
    gi = 0
    splits = [s_fin * f for f in (0.25, 0.5, 0.75)]
    res["splits"] = []
    jump_s0 = 0.0
    jump_t0 = 0.0
    land_t = -9.0
    absorb_th = None
    while st["s"] < s_fin and st["t"] < 180.0:
        s, u, v, psi = st["s"], st["u"], st["v"], st["psi"]
        inp = ctrl(st)
        if assisted and guide is not None:
            # vodici ruka: k hraci se pricte 60 % rizeni referencniho jezdce
            inp = dict(inp)
            inp["cx"] = clamp(inp["cx"] + 0.6 * guide(st)["cx"], -1.0, 1.0)
        th = frame.theta(s)
        kap = frame.kappa(s)
        cf = frame.prop("cf", s) * D2R
        W = frame.prop("W", s)
        grip = frame.prop("grip", s)
        # postoj a teziste
        tgt = clamp(inp["cy"], 0.0, 1.0)
        st["post"] += clamp(tgt - st["post"], -DT / p_["t_post"], DT / p_["t_post"])
        post = st["post"]
        rate = lerp(p_["rate_up"], p_["rate_tuck"], post)
        st["cx"] += clamp(inp["cx"] - st["cx"], -rate * DT, rate * DT)
        cx = st["cx"]
        if inp.get("prejump"):
            pre_t = st["t"]
        if not air:
            vs = v * math.cos(psi)
            a_n = G * math.cos(th) * math.cos(cf) - vs * vs * frame.dtheta(s)
            if a_n <= 0.0 and v > 8.0 and st["t"] - land_t > 0.25 and absorb_th is None:
                # hrana: bez predskoku odraz hned, s predskokem lyzar hranu pohlti
                dtp = st["t"] - pre_t
                pre_q = 1.0 if 0.15 <= dtp <= 0.45 else (0.5 if 0.05 <= dtp <= 0.60 else 0.0)
                if assisted:
                    pre_q = max(pre_q, 0.8)
                absorb_th = th + pre_q * p_["prejump_deg"] * D2R
            if absorb_th is not None and (th >= absorb_th or frame.dtheta(s) <= 0.0):
                if a_n <= 0.0:
                    air = True
                    vh = v * math.cos(th)
                    vy = -v * math.sin(th)
                    y_air = frame.yc(s) - u * math.tan(cf) + 0.02
                    jump_s0, jump_t0 = s, st["t"]
                absorb_th = None
            if not air:
                a_n = max(a_n, 0.0)
                hold = ski_hold(p_, post, a_n, grip)
                r_min = p_["R_sc"] * math.cos(lerp(p_["phi_up"], p_["phi_tuck"], post) * D2R)
                carve = min(hold, v * v / r_min)
                a_cmd = sign(cx) * abs(cx) ** 1.3 * lerp(p_["A_up"], p_["A_tuck"], post)
                if assisted:
                    a_cmd = clamp(a_cmd, -0.97 * carve, 0.97 * carve)
                if abs(a_cmd) > carve:
                    skid = clamp((abs(a_cmd) - carve) / max(carve, 0.1), 0.0, 1.0)
                    a_lat = sign(a_cmd) * min(abs(a_cmd), carve * p_["over"])
                    res["skid_time"] += DT
                else:
                    skid = 0.0
                    a_lat = a_cmd
                a_gam = G * math.cos(th) * math.sin(cf)
                omega = (a_lat + a_gam) / max(v, 3.0)
                s_dot = v * math.cos(psi) / (1.0 + kap * u)
                off = abs(u) > W / 2.0
                mu = p_["mu_off"] if off else p_["mu"]
                CdA = lerp(p_["CdA_up"], p_["CdA_tuck"], post)
                drag = RHO * CdA / (2.0 * p_["m"]) * v * v
                a_long = (G * math.sin(th) * math.cos(psi) + a_gam * math.sin(psi)
                          - mu * a_n - drag - p_["k_carve"] * abs(a_lat)
                          - p_["k_skid"] * skid * carve - inp.get("brake", 0.0) * p_["a_brake"])
                v = max(v + a_long * DT, 0.5)
                psi += (omega + kap * s_dot) * DT
                u += v * math.sin(psi) * DT
                s += s_dot * DT
                g_load = math.hypot(a_n, a_lat) / G
                res["gmax"] = max(res["gmax"], g_load)
                if post > 0.9:
                    res["tuck_time"] += DT
                if abs(u) > W / 2.0 + p_["off_margin"]:
                    res["crash"] = "sit u=%.1f s=%.0f" % (u, s)
                    break
        if air:
            sp = math.hypot(vh, vy)
            ad = RHO * p_["CdA_air"] / (2.0 * p_["m"]) * sp
            vh -= ad * vh * DT
            vy -= (G + ad * vy) * DT
            y_air += vy * DT
            s_dot = vh * math.cos(psi) / (math.cos(th) * (1.0 + kap * u))
            psi += kap * s_dot * DT
            u += vh * math.sin(psi) * DT
            s += s_dot * DT
            y_g = frame.yc(s) - u * math.tan(frame.prop("cf", s) * D2R)
            if y_air <= y_g:
                ths = frame.theta(s)
                v_t = vh * math.cos(ths) - vy * math.sin(ths)
                v_imp = max(0.0, -(vh * math.sin(ths) + vy * math.cos(ths)))
                v = v_t * (1.0 - p_["c_land"] * clamp(v_imp / 8.0, 0.0, 1.0))
                air = False
                land_t = st["t"]
                res["jumps"].append(dict(s=round(jump_s0, 1), length=round(s - jump_s0, 1),
                                         air=round(st["t"] - jump_t0, 2), v_imp=round(v_imp, 2), pre=pre_q))
                if v_imp > p_["v_imp_crash"] and not assisted:
                    res["crash"] = "dopad v_imp=%.1f" % v_imp
                    break
        st["t"] += DT
        while gi < len(gates) and s >= gates[gi][0]:
            if abs(u - gates[gi][1]) > gates[gi][2]:
                res["missed"] += 1
            gi += 1
        while len(res["splits"]) < len(splits) and s >= splits[len(res["splits"])]:
            res["splits"].append(round(st["t"], 2))
        res["vmax"] = max(res["vmax"], v)
        st.update(s=s, u=u, v=v, psi=psi)
        if trace is not None and int(st["t"] / DT) % 24 == 0:
            trace.append((round(st["t"], 2), round(s, 1), round(u, 2), round(v * 3.6, 1), round(post, 2), int(air)))
    res["time"] = round(st["t"], 3)
    res["v_fin"] = round(st["v"] * 3.6, 1)
    res["vmax"] = round(res["vmax"] * 3.6, 1)
    res["gmax"] = round(res["gmax"], 2)
    res["finished"] = st["s"] >= s_fin and res["crash"] is None
    return res


# --------------------------------------------------------------------------
# Sane v koryte (bob, skeleton, sane)
# --------------------------------------------------------------------------

def trough_profile(w, b, rho, u_w):
    """Pricny profil na VNEJSI strane oblouku pro stred sani.
    w = bocni souradnice smerem k vnejsi stene (w<0 = vnitrni strana, rovne dno).
    Vraci (beta, d, h, on_arc, w_lip): uhel povrchu, vodorovny odstup od osy,
    vyska nad dnem, zda jsme na kruhovem oblouku, poloha hrany."""
    u_f = ICE["u_f"]
    q = min(1.0, 2.0 * b)            # stena je plne vysoka uz v polovine prechodnice
    beta_m = q * ICE["beta_top"]
    w_lip = u_f + (u_w - u_f) * (1.0 - q) + rho * ICE["beta_top"] * q
    if w <= u_f or beta_m <= 0.0:
        return 0.0, w, 0.0, False, w_lip
    a = (w - u_f) / rho
    if a <= beta_m:
        return a, u_f + rho * math.sin(a), rho * (1.0 - math.cos(a)), True, w_lip
    e = w - u_f - rho * beta_m
    d = u_f + rho * math.sin(beta_m) + e * math.cos(beta_m)
    h = rho * (1.0 - math.cos(beta_m)) + e * math.sin(beta_m)
    return beta_m, d, h, False, w_lip


def sled_bot(frame, p_, kp=None, kd=None, low=None, look=None, aero=True):
    """Referencni jezdec: miri na rovnovaznou vysku na stene (low = jeji nasobek)
    s predstihem look [s], PD regulator na bocni polohu."""
    bot = p_["bot"]
    kp = bot["kp"] if kp is None else kp
    kd = bot["kd"] if kd is None else kd
    low = bot["low"] if low is None else low
    look = bot["look"] if look is None else look
    u_w = ICE["W"] / 2.0 - p_["half"]

    def ctrl(st):
        s, v = st["s"], st["vs"]
        sa = min(s + v * look, frame.length - 1.0)
        kap = frame.kappa(sa)
        b = frame.bank(sa)
        rho = frame.prop("rho", sa, blend=0.0)
        out = sign(kap)
        a_c = v * v * abs(kap)
        beta_eq = min(math.atan2(a_c, G * math.cos(frame.theta(sa))), 0.97 * min(1.0, 2.0 * b) * ICE["beta_top"])
        w_t = 0.0 if b <= 0.0 else ICE["u_f"] * min(1.0, beta_eq * 8) + rho * beta_eq * low
        u_t = out * w_t
        cx = clamp(kp * (u_t - st["u"]) - kd * st["vu"], -1.0, 1.0)
        return dict(cx=cx, cy=1.0 if aero else 0.0)
    return ctrl


def simulate_sled(frame, p_, ctrl, start_q=0.85, assisted=False, trace=None):
    s_fin = frame.s_of(ICE_FINISH)
    u_w = ICE["W"] / 2.0 - p_["half"]
    st = dict(s=0.0, u=0.0, vs=0.5, vu=0.0, t=0.0, cx=0.0)
    res = dict(vmax=0.0, gmax=0.0, hits=0, lip_hits=0, crash=None, beta_max=0.0, steer_use=0.0)
    E = dict(fric=0.0, drag=0.0, scrub=0.0, damp=0.0, wall=0.0)
    t_clock = None
    splits = [ICE_CLOCK + (s_fin - ICE_CLOCK) * f for f in (0.25, 0.5, 0.75)]
    res["splits"] = []
    # start
    if "pull_v" in p_:
        st["vs"] = p_["pull_v"] * (0.7 + 0.3 * start_q) + p_["paddles"] * p_["paddle_dv"] * start_q
        load_s = 0.0
    else:
        load_s = lerp(p_["load_s"][0], p_["load_s"][1], 0.6)
    k_d = RHO * p_["CdA"] / (2.0 * p_["m"])
    k_a = RHO * p_["CdA_aero"] / (2.0 * p_["m"])
    while st["s"] < s_fin and st["t"] < 180.0:
        s, u, vs, vu = st["s"], st["u"], st["vs"], st["vu"]
        th = frame.theta(s)
        kap = frame.kappa(s)
        b = frame.bank(s)
        rho = frame.prop("rho", s, blend=0.0)
        out = sign(kap)
        pushing = s < load_s
        inp = dict(cx=0.0, cy=0.0) if pushing else ctrl(st)
        st["cx"] += (clamp(inp["cx"], -1.0, 1.0) - st["cx"]) * min(1.0, DT / p_["tau"])
        w = u * out
        vw = vu * out
        beta, d, h, on_arc, w_lip = trough_profile(w, b, rho, u_w)
        ak = abs(kap)
        k_eff = ak / (1.0 + ak * d)
        a_c = vs * vs * k_eff
        gp = G * math.cos(th)
        a_n = a_c * math.sin(beta) + gp * math.cos(beta) + (vw * vw / rho if on_arc else 0.0)
        sp = math.hypot(vs, vu)
        steer = st["cx"] * out * p_["A_steer"] * min(1.0, a_n / G)
        if assisted:
            steer += clamp(-1.2 * vw, -1.0, 1.0) * p_["A_steer"] * 0.5
        aero = clamp(inp.get("cy", 0.0), 0.0, 1.0)
        kdrag = lerp(k_d, k_a, aero)
        a_w = a_c * math.cos(beta) - gp * math.sin(beta) + steer - p_["c_lat"] * vw - p_["mu"] * a_n * vw / max(sp, 1.0)
        a_s = (G * math.sin(th) - k_eff * vs * vw * math.cos(beta) - p_["mu"] * a_n * vs / max(sp, 1.0)
               - kdrag * sp * vs - p_["eta"] * abs(steer))
        if pushing:
            a_s += p_["push_a"] * start_q * max(0.0, 1.0 - vs / p_["push_cap"])
        E["fric"] += p_["mu"] * a_n * sp * DT
        E["drag"] += kdrag * sp * sp * sp * DT
        E["scrub"] += p_["eta"] * abs(steer) * vs * DT
        E["damp"] += p_["c_lat"] * vw * vw * DT
        vs = max(vs + a_s * DT, 0.3)
        vw += a_w * DT
        w += vw * DT
        s += vs / (1.0 + ak * d) * DT
        # steny
        if w > w_lip:
            w = w_lip
            if vw > 0.0:
                if b > 0.5 and vw > p_["v_flip"]:
                    res["crash"] = "prevraceni na hrane s=%.0f vw=%.1f" % (s, vw)
                elif b <= 0.5 and vw > p_["v_crash"]:
                    res["crash"] = "naraz s=%.0f vw=%.1f" % (s, vw)
                vs *= 1.0 - max(ICE["c_hit_min"], ICE["c_hit"] * abs(vw))
                vw = -ICE["e_wall"] * vw
                res["hits"] += 1
                if b > 0.5:
                    res["lip_hits"] += 1
        if w < -u_w:
            w = -u_w
            if vw < 0.0:
                if -vw > p_["v_crash"]:
                    res["crash"] = "naraz vnitrni s=%.0f vw=%.1f" % (s, -vw)
                vs *= 1.0 - max(ICE["c_hit_min"], ICE["c_hit"] * abs(vw))
                vw = -ICE["e_wall"] * vw
                res["hits"] += 1
        if beta > 60 * D2R and a_n < 0.2 * G:
            res["crash"] = "pad ze steny s=%.0f" % s
        st["t"] += DT
        if t_clock is None and s >= ICE_CLOCK:
            t_clock = st["t"]
            res["v_clock"] = round(vs * 3.6, 1)
        while t_clock is not None and len(res["splits"]) < len(splits) and s >= splits[len(res["splits"])]:
            res["splits"].append(round(st["t"] - t_clock, 2))
        res["vmax"] = max(res["vmax"], sp)
        res["gmax"] = max(res["gmax"], a_n / G)
        res["beta_max"] = max(res["beta_max"], beta)
        res["steer_use"] += abs(st["cx"]) * DT
        st.update(s=s, u=w * out, vs=vs, vu=vw * out)
        if trace is not None and int(st["t"] / DT) % 24 == 0:
            trace.append((round(st["t"], 2), round(s, 1), round(w, 2), round(math.degrees(beta), 1),
                          round(sp * 3.6, 1), round(a_n / G, 2), round(st["cx"], 2)))
        if res["crash"]:
            break
    res["time"] = round(st["t"] - (t_clock or 0.0), 3)
    res["v_fin"] = round(st["vs"] * 3.6, 1)
    res["vmax"] = round(res["vmax"] * 3.6, 1)
    res["gmax"] = round(res["gmax"], 2)
    res["beta_max"] = round(math.degrees(res["beta_max"]), 1)
    res["E"] = {k: round(v_) for k, v_ in E.items()}
    res["steer_use"] = round(res["steer_use"], 2)
    res["finished"] = st["s"] >= s_fin and res["crash"] is None
    return res


# --------------------------------------------------------------------------

def describe(frame, title):
    print("== %s: delka %.0f m, prevyseni %.1f m" % (title, frame.length, -frame.ys[-1]))
    for seg in frame.segs:
        extra = ""
        if seg["kind"] == "T":
            extra = "R=%g uhel=%+g ramp=%g" % (seg["R"], seg["deg"], seg["ramp"])
        print("  %-16s s=%7.1f..%7.1f L=%6.1f sklon %5.1f->%5.1f deg  y=%7.1f  %s" % (
            seg["name"], seg["s0"], seg["s1"], seg["L"], seg["g"][0], seg["g"][1], frame.yc(seg["s0"]), extra))


def run_all():
    """Zlate behy: referencni jezdec (bot) ve vsech disciplinach + kontrolni scenare."""
    out = {}
    ski = Frame(SKI_RECIPE, SKI_DEFAULTS)
    line = ski_line(ski, ski_gates(ski))

    def variant(**force):
        base = ski_bot(ski, SKI, line)

        def f(st):
            o = base(st)
            o.update(force)
            return o
        return f

    out["sjezd"] = simulate_ski(ski, SKI, ski_bot(ski, SKI, line))
    out["sjezd_bez_predskoku"] = simulate_ski(ski, SKI, variant(prejump=False))
    out["sjezd_bez_vajicka"] = simulate_ski(ski, SKI, variant(cy=0.0))
    out["sjezd_asistovany"] = simulate_ski(ski, SKI, variant(prejump=False), assisted=True)
    out["sjezd_bez_rizeni"] = simulate_ski(ski, SKI, lambda st: dict(cx=0.0, cy=1.0))
    out["sjezd_bez_rizeni_asist"] = simulate_ski(ski, SKI, lambda st: dict(cx=0.0, cy=0.0), assisted=True,
                                                 guide=ski_bot(ski, SKI, line))
    ice = Frame(ICE_RECIPE, ICE_DEFAULTS)
    for key in ("bob", "skeleton", "sane"):
        p_ = SLEDS[key]
        out[key] = simulate_sled(ice, p_, sled_bot(ice, p_))
        out[key + "_bez_aero"] = simulate_sled(ice, p_, sled_bot(ice, p_, aero=False))
        out[key + "_bez_rizeni"] = simulate_sled(ice, p_, lambda st: dict(cx=0.0, cy=0.0))
        out[key + "_bez_rizeni_asist"] = simulate_sled(ice, p_, lambda st: dict(cx=0.0, cy=0.0), assisted=True)
    return ski, ice, out


GOLDEN_KEYS = ("finished", "crash", "time", "splits", "vmax", "v_fin", "gmax", "missed", "hits", "lip_hits",
               "beta_max", "v_clock", "jumps")


def golden(out):
    return {k: {f: r[f] for f in GOLDEN_KEYS if f in r} for k, r in out.items()}


if __name__ == "__main__":
    ski, ice, out = run_all()
    if "--json" in sys.argv:
        print(json.dumps(golden(out), indent=1, ensure_ascii=False))
    else:
        if "--segments" in sys.argv:
            describe(ski, "Cerna stena")
            describe(ice, "Kotlina")
        s_fin = ski.s_of(SKI_FINISH)
        print("sjezd: cil s=%.1f m, prevyseni do cile %.1f m" % (s_fin, -ski.yc(s_fin)))
        i_fin = ice.s_of(ICE_FINISH)
        print("koryto: cil s=%.1f m, merena delka %.1f m, prevyseni do cile %.1f m" % (
            i_fin, i_fin - ICE_CLOCK, -ice.yc(i_fin)))
        for k, r in golden(out).items():
            print("%-26s %s" % (k, json.dumps(r, ensure_ascii=False)))
