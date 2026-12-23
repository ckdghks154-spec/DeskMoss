"""Desk Moss 경제 시뮬레이션 — 성장 곡선 확인용 (게임 코드와 같은 숫자를 쓴다).

평범한 사용자: 하루 PC 6시간, 그중 입력 시간당 INPUTS_PER_H 번. 가장 싼 것부터 산다(꾸미기는 효과 품목보다 뒤).
출력: 이정표(처음 산 때, 모스링 n마리, 정원 최대, 업그레이드 최대 …)가 며칠·몇 분째인지.
실행: python tools/econ_sim.py [시간당입력=3000] [하루시간=6]
"""
import math, sys

INPUTS_PER_H = float(sys.argv[1]) if len(sys.argv) > 1 else 3000
HOURS = float(sys.argv[2]) if len(sys.argv) > 2 else 6

# ── econ.h 와 같은 값
START_DEW = 20
IPD = 40                 # 입력 n번 = 이슬 1
PASSIVE = 60.0           # 쓰는 중 n초마다 1
MAX_PER_MIN = 8
SOFTCAP = 800; SOFT_IPD = 80
BONUS_MOSS = 0.08
def p_expand(n): return math.floor(12 * 1.38 ** n)
def p_adopt(n): return math.floor(30 * 1.52 ** n)
MAX_EXPAND, MAX_ADOPT = 16, 11
DECOR = [30, 80, 180, 350, 600, 900, 1300, 1800]
# 업그레이드: (기본가, 배율, 최대)
UPG = [(40, 1.55, 10), (80, 1.75, 5), (120, 1.7, 5), (200, 1.85, 5), (150, 1.7, 5)]
THEMES = [600, 1500, 3000, 4500, 6500, 9000, 12000]
ACCS = [100, 250, 500, 900, 1500, 2400, 3500, 5000, 7000, 9500]
SEED = 250

def upg_price(i, lv):
    b, m, mx = UPG[i]
    return None if lv >= mx else math.floor(b * m ** lv)

st = dict(dew=START_DEW, exp=0, adopt=0, decor=set(), upg=[0]*5, themes=0, accs=0, seeds=0, total=0)
mile = {}
def mark(k, t):
    if k not in mile: mile[k] = t

def perks():
    mult_input = 1 + 0.10 * st['upg'][0]
    passive = PASSIVE - 6 * st['upg'][1]
    if 6 in st['decor']: passive *= 0.85            # 풍차
    softcap = SOFTCAP + 100 * st['upg'][3] + (100 if 4 in st['decor'] else 0)
    bonus = BONUS_MOSS + 0.01 * st['upg'][4] + (0.01 if 5 in st['decor'] else 0)
    return mult_input, passive, softcap, bonus

def options():
    o = []
    cells = (64 + 16 * st['exp']) // 16
    if st['exp'] < MAX_EXPAND: o.append((p_expand(st['exp']), 'exp', None))
    if st['adopt'] < MAX_ADOPT: o.append((p_adopt(st['adopt']), 'adopt', None))
    if len(st['decor']) < cells:
        for k, p in enumerate(DECOR):
            if k not in st['decor']: o.append((p, 'decor', k)); break
    for i in range(5):
        p = upg_price(i, st['upg'][i])
        if p is not None: o.append((p, 'upg', i))
    if st['themes'] < len(THEMES): o.append((THEMES[st['themes']] * 1.5, 'theme', None))  # 꾸미기는 조금 미룬다
    if st['accs'] < len(ACCS): o.append((ACCS[st['accs']] * 1.5, 'acc', None))
    if not o: o.append((SEED, 'seed', None))
    return min(o, key=lambda x: x[0])

t = 0.0  # 초
day_inputs_dew = 0
day = 0
frac = 0.0
while day < 120:
    # 하루 = HOURS 시간 활동, 1분 단위
    day_inputs_dew = 0
    for minute in range(int(HOURS * 60)):
        mult, passive, softcap, bonus = perks()
        n = len([1]) + st['adopt']
        b = (1 + bonus * n)
        inputs = INPUTS_PER_H / 60
        ipd = IPD if day_inputs_dew < softcap else SOFT_IPD
        base_in = min(inputs / ipd, MAX_PER_MIN)
        day_inputs_dew += base_in
        base_pass = 60 / passive
        gain = base_in * b * mult + base_pass * b
        st['dew'] += gain; st['total'] += gain
        t = day * 86400 + minute * 60 + 60
        while True:
            p, kind, arg = options()
            if st['dew'] < p / (1.5 if kind in ('theme', 'acc') else 1): break
            real = p / (1.5 if kind in ('theme', 'acc') else 1)
            st['dew'] -= real
            if kind == 'exp': st['exp'] += 1; mark('첫 구매', t)
            elif kind == 'adopt': st['adopt'] += 1; mark(f'모스링 {st["adopt"]+1}', t)
            elif kind == 'decor': st['decor'].add(arg); mark(f'장식 {len(st["decor"])}', t)
            elif kind == 'upg': st['upg'][arg] += 1; mark('첫 업그레이드', t)
            elif kind == 'theme': st['themes'] += 1; mark(f'테마 {st["themes"]}', t)
            elif kind == 'acc': st['accs'] += 1; mark(f'액세서리 {st["accs"]}', t)
            elif kind == 'seed': st['seeds'] += 1; mark('씨앗 주머니 시작', t)
            if st['exp'] == MAX_EXPAND: mark('정원 최대', t)
            if all(st['upg'][i] >= UPG[i][2] for i in range(5)): mark('성장 최대', t)
            if st['themes'] == len(THEMES) and st['accs'] == len(ACCS): mark('꾸미기 전부', t)
    day += 1

def fmt(s):
    d = int(s // 86400); r = s % 86400
    return f'{d+1}일째 {r/60:.0f}분' if r else f'{d}일째 끝'
keys = ['첫 구매', '모스링 2', '모스링 3', '첫 업그레이드', '장식 1', '모스링 6', '장식 4', '모스링 12', '정원 최대',
        '장식 8', '테마 1', '액세서리 1', '성장 최대', '꾸미기 전부', '씨앗 주머니 시작']
print(f'시간당 입력 {INPUTS_PER_H:.0f}, 하루 {HOURS}시간')
for k in keys:
    print(f'  {k:10s} {fmt(mile[k]) if k in mile else "-"}')
