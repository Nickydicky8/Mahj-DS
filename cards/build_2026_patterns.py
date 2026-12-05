#!/usr/bin/env python3
"""Build scan-transcribed 2026 card pattern specs and the compact DS matcher table.

This is the single authoring source for all 55 printed rows.  It intentionally
preserves source alternatives whose tile counts do not describe a 14-tile hand;
those remain visible in the card reference but are never compiled as wins.
"""
from __future__ import annotations
import itertools, json, re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CARD_PATH = ROOT / 'cards' / '2026.json'
OUT_H = ROOT / 'source' / 'card_patterns.h'
SUITS = [0, 1, 2]  # dots, bams, craks
WINDS = {'E': 1, 'S': 2, 'W': 3, 'N': 4}
DRAGONS = {'red': 1, 'green': 2, 'white': 3}


def _joker_slots(count, requested=None):
    # A same-face group of three or more is a Pung/Kong/Quint/Sextet and can
    # contain Jokers under the supplied reverse-side rules. Pairs/singles
    # are never Joker-eligible.
    return min(int(count), int(count) if requested is None and int(count) >= 3 else int(requested or 0))
def N(value, suit='A', count=1, jokers=None):
    return {'kind':'number', 'value':value, 'suit_group':suit, 'count':count, 'joker_slots':_joker_slots(count,jokers)}
def F(count, jokers=None):
    return {'kind':'flower', 'value':1, 'count':count, 'joker_slots':_joker_slots(count,jokers)}
def W(value, count=1, jokers=None):
    return {'kind':'wind', 'value':'any' if value=='any' else WINDS[value], 'count':count, 'joker_slots':_joker_slots(count,jokers)}
def D(value, count=1, jokers=None):
    # value is a concrete dragon integer or a rule object
    return {'kind':'dragon', 'value':value, 'count':count, 'joker_slots':_joker_slots(count,jokers)}
def Z(count=1, jokers=0):
    # White Dragon used as zero is a numbered/zero tile, not a meld target
    # unless its face is explicitly repeated as a 3+ group (not used here).
    return {'kind':'zero', 'value':'white', 'count':count, 'joker_slots':_joker_slots(count,jokers)}
def O(groups, suits=(), alt=0, notation=None, variables=None, distinct=(), suit_mode=None, note='', ordered=()):
    return {
        'alternative':alt,
        'source_notation':notation or '',
        'groups':groups,
        'suit_groups':list(suits),
        'suit_mode':suit_mode or {'min_distinct':len(suits),'max_distinct':len(suits)},
        'variables':variables or {},
        'distinct_variables':[list(x) for x in distinct],
        'ordered_variables':[list(x) for x in ordered],
        'note':note,
    }
def dragon_rule(mode, suit=None, set_name=None, slot=None):
    d={'mode':mode}
    if suit is not None: d['suit_group']=suit
    if set_name is not None: d['set']=set_name
    if slot is not None: d['slot']=slot
    return d

# Options are written from the printed card, with each meld kept distinct so
# Jokers can only occupy positions explicitly allowed by the printed grouping.
R = {}

# 2026
R[1] = [O([N(2,'A',3,3),Z(3,3),N(2,'B',4,4),N(6,'B',4,4)],['A','B'])]
R[2] = [
 O([N(2,'A',2),N(6,'A'),Z(),D(dragon_rule('matching','A'),3,3),N(2,'B',4,4),D(dragon_rule('matching','B'),3,3)],['A','B'],0,'2026 DDD 2222 DDD'),
 O([N(2,'A',2),N(6,'A'),Z(),D(dragon_rule('matching','A'),3,3),N(6,'B',4,4),D(dragon_rule('matching','B'),3,3)],['A','B'],1,'2026 DDD 6666 DDD'),
]
R[3] = [O([F(3,3),N(2,'A',2),N(6,'A'),Z(),N(2,'B',3,3),N(6,'C',4,4)],['A','B','C'])]
R[4] = [O([N(2,'A',2),Z(2),N(2,'B',3,3),N(6,'B',3,3),W('N'),W('E'),W('W'),W('S')],['A','B'])]

# 2468
R[5] = [
 O([N(2,'A',3,3),N(4,'A',3,3),N(6,'A',4,4),N(8,'A',4,4)],['A'],0,'222 444 6666 8888'),
 O([N(2,'A',3,3),N(4,'A',3,3),N(6,'B',4,4),N(8,'B',4,4)],['A','B'],1,'222 444 6666 8888'),
]
R[6] = [O([F(2),N(2,'A',4,4),N(4,'B',2),N(6,'B',2),N(8,'A',4,4)],['A','B'])]
R[7] = [O([W('E',2),N(2,'A',2),N(4,'A',3,3),N(6,'A',3,3),N(8,'A',2),W('W',2)],['A'])]
R[8] = [O([N(2,'A',4,4),D(dragon_rule('matching','A'),3,3),N(8,'B',4,4),D(dragon_rule('matching','B'),3,3)],['A','B'])]
R[9] = [O([F(3,3),N(2,'A',2),N(4,'A',2),N(6,'A',3,3),N(8,'A',4,4)],['A'])]
R[10] = [O([N(2,'A'),N(4,'A'),N(6,'A'),N(8,'A'),N('n','B',4,4),D(dragon_rule('matching','B')),N('n','C',4,4),D(dragon_rule('matching','C'))],['A','B','C'],variables={'n':[2,4,6,8]})]
R[11] = [O([F(3,3),N(2,'A'),N(4,'A'),N(6,'A'),N(8,'A'),F(3,3),N('n','B',4,4)],['A','B'],variables={'n':[2,4,6,8]})]
R[12] = [O([F(2),N(2,'A'),N(4,'A'),N(6,'A'),N(8,'A',3,3),N(2,'B'),N(4,'B'),N(6,'B'),N(8,'B',3,3)],['A','B'])]

# Any Like Numbers
R[13] = [O([N('n','A',4,4),F(6,6),N('n','B',4,4)],['A','B'],variables={'n':list(range(1,10))})]
R[14] = [O([N('n','A',4,4),D(dragon_rule('matching','A')),N('n','B',3,3),D(dragon_rule('matching','B')),N('n','C',4,4),D(dragon_rule('matching','C'))],['A','B','C'],variables={'n':list(range(1,10))})]
R[15] = [O([F(2),N('n','A',4,4),N('n','B',2),N('n','C',4,4),D(dragon_rule('any'),2)],['A','B','C'],variables={'n':list(range(1,10))})]

# Quints
R[16] = [O([N('n','A',5,5),N('n','B',4,4),N('n','C',5,5)],['A','B','C'],variables={'n':list(range(1,10))})]
R[17] = [O([F(2),N('start','A',5,5),N('start+1','A',2),N('start+2','A',5,5)],['A'],variables={'start':list(range(1,8))})]
R[18] = [O([N('n','A',5,5),N('m','A',5,5),D(dragon_rule('opposite','A'),4,4)],['A'],variables={'n':list(range(1,10)),'m':list(range(1,10))},distinct=[('n','m')])]

# Consecutive Run
R[19] = [
 O([N(1,'A',2),N(2,'A',3,3),N(3,'A',2),N(4,'A',3,3),N(5,'A',4,4)],['A'],0,'11 222 33 444 5555'),
 O([N(5,'A',2),N(6,'A',3,3),N(7,'A',2),N(8,'A',3,3),N(9,'A',4,4)],['A'],1,'55 666 77 888 9999'),
]
R[20] = [
 O([F(3,3),N('start','A',4,4),N('start+1','A'),N('start+2','A'),N('start+3','A'),N('start+4','A',4,4)],['A'],0,'FFF 1111 234 5555',{'start':list(range(1,6))}),
 O([F(3,3),N('start','A',4,4),N('start+1','B'),N('start+2','B'),N('start+3','B'),N('start+4','A',4,4)],['A','B'],1,'FFF 1111 234 5555',{'start':list(range(1,6))}),
]
R[21] = [O([N('start','A',2),N('start+1','A',2),N('start','B',3,3),N('start+1','B',3,3),N('start+2','C',4,4)],['A','B','C'],variables={'start':list(range(1,8))})]
R[22] = [
 O([N('start','A',3,3),N('start+1','A',3,3),N('start+2','A',4,4),N('start+3','A',4,4)],['A'],0,'111 222 3333 4444',{'start':list(range(1,7))}),
 O([N('start','A',3,3),N('start+1','A',3,3),N('start+2','B',4,4),N('start+3','B',4,4)],['A','B'],1,'111 222 3333 4444',{'start':list(range(1,7))}),
]
R[23] = [
 O([F(3,3),N('start','A',2),N('start+1','A',2),N('start+2','A',3,3),D(dragon_rule('matching','A'),4,4)],['A'],0,'FFF 11 22 333 DDDD',{'start':list(range(1,8))}),
 O([F(3,3),N('start','A',2),N('start+1','B',2),N('start+2','A',3,3),D(dragon_rule('matching','B'),4,4)],['A','B'],1,'FFF 11 22 333 DDDD',{'start':list(range(1,8))}),
]
R[24] = [O([N('start','A',4,4),F(6,6),N('start+1','A',4,4)],['A'],variables={'start':list(range(1,9))})]
R[25] = [
 O([F(2),N('start','A',4,4),N('start+1','A',4,4),N('start+2','A',4,4)],['A'],0,'FF 1111 2222 3333',{'start':list(range(1,8))}),
 O([F(2),N('start','A',4,4),N('start+1','B',4,4),N('start+2','C',4,4)],['A','B','C'],1,'FF 1111 2222 3333',{'start':list(range(1,8))}),
]
R[26] = [O([N('start','A'),N('start+1','A',2),N('start+2','A',3,3),N('start','B'),N('start+1','B',2),N('start+2','B',3,3),N('start+3','C',2)],['A','B','C'],variables={'start':list(range(1,7))})]

# 13579
R[27] = [
 O([N(1,'A',2),N(3,'A',3,3),N(5,'A',2),N(7,'A',3,3),N(9,'A',4,4)],['A'],0,'11 333 55 777 9999'),
 O([N(1,'A',2),N(3,'A',3,3),N(5,'B',2),N(7,'B',3,3),N(9,'C',4,4)],['A','B','C'],1,'11 333 55 777 9999'),
]
R[28] = [
 O([N(1,'A',3,3),N(3,'A',3,3),N(3,'B',4,4),N(5,'B',4,4)],['A','B'],0,'111 333 3333 5555'),
 O([N(5,'A',3,3),N(7,'A',3,3),N(7,'B',4,4),N(9,'B',4,4)],['A','B'],1,'555 777 7777 9999'),
]
R[29] = [
 O([W('N',2),N(1,'A',4,4),N(3,'A',2),N(5,'A',4,4),W('S',2)],['A'],0,'NN 1111 33 5555 SS'),
 O([W('N',2),N(5,'A',4,4),N(7,'A',2),N(9,'A',4,4),W('S',2)],['A'],1,'NN 5555 77 9999 SS'),
]
ODDS=[1,3,5,7,9]
# User-confirmed 2026-12-04: pair of any odd number + the other four odd numbers as singles
# (all in the first suit), kongs of the pair number in the second and third suits.
# e.g. 11 3579 1111 1111, 33 1579 3333 3333, 55 1379 5555 5555 ...
R[30] = [O([N('n','A',2),N('o1','A'),N('o2','A'),N('o3','A'),N('o4','A'),N('n','B',4,4),N('n','C',4,4)],['A','B','C'],
  variables={'n':ODDS,'o1':ODDS,'o2':ODDS,'o3':ODDS,'o4':ODDS},
  distinct=[('n','o1'),('n','o2'),('n','o3'),('n','o4')],ordered=[('o1','o2'),('o2','o3'),('o3','o4')],
  note='Pair any odd number; the other four odd numbers are singles in the same suit; both kongs match the pair.')]
R[31] = [
 O([F(3,3),N(1,'A',2),N(3,'A',2),N(5,'A',3,3),D(dragon_rule('matching','A'),4,4)],['A'],0,'FFF 11 33 555 DDDD'),
 O([F(3,3),N(5,'A',2),N(7,'A',2),N(9,'A',3,3),D(dragon_rule('matching','A'),4,4)],['A'],1,'FFF 55 77 999 DDDD'),
]
R[32] = [
 O([N(1,'A',2),N(3,'A',2),N(1,'B',3,3),N(3,'B',3,3),N(5,'C',4,4)],['A','B','C'],0,'11 33 111 333 5555'),
 O([N(5,'A',2),N(7,'A',2),N(5,'B',3,3),N(7,'B',3,3),N(9,'C',4,4)],['A','B','C'],1,'55 77 555 777 9999'),
]
R[33] = [
 O([N(1,'A',4,4),N(3,'A',2),N(5,'A',2),N(7,'A',2),N(9,'A',4,4)],['A'],0,'1111 33 55 77 9999'),
 O([N(1,'A',4,4),N(3,'B',2),N(5,'B',2),N(7,'B',2),N(9,'A',4,4)],['A','B'],1,'1111 33 55 77 9999'),
]
R[34] = [
 O([F(2),N(1,'A',2),N(3,'A',2),N(5,'A',2),N(1,'B',3,3),N(1,'C',3,3)],['A','B','C'],0,'FF 11 33 55 111 111'),
 O([F(2),N(5,'A',2),N(7,'A',2),N(9,'A',2),N(5,'B',3,3),N(5,'C',3,3)],['A','B','C'],1,'FF 55 77 99 555 555'),
]
R[35] = [O([F(2),N(1,'A'),N(3,'A'),N(5,'A'),N(7,'A',3,3),N(9,'A',3,3),D(dragon_rule('opposite','A'),3,3)],['A'])]

# Winds & Dragons
# Row 36 re-measured 2026-12-04 from the user's photo (letter widths) and confirmed by the
# League card listing: both alternatives total 14 tiles.
R[36] = [
 O([W('N',4,4),W('E',3,3),W('W',3,3),W('S',4,4)],[],0,'NNNN EEE WWW SSSS'),
 O([W('N',3,3),W('E',4,4),W('W',4,4),W('S',3,3)],[],1,'NNN EEEE WWWW SSS'),
]
# User-confirmed 2026-12-04: 1234 run in the first suit; pungs of the dragons that go with the
# second and third suits; kong of the dragon that goes with the first suit.
R[37] = [O([N('start','A'),N('start+1','A'),N('start+2','A'),N('start+3','A'),D(dragon_rule('matching','B'),3,3),D(dragon_rule('matching','C'),3,3),D(dragon_rule('matching','A'),4,4)],['A','B','C'],variables={'start':list(range(1,7))},
  note='Kong of the dragon matching the run suit; pungs of the other two dragons.')]
R[38] = [O([W('N',3,3),N('n','A',4,4),N('n','B',4,4),W('S',3,3)],['A','B'],variables={'n':[1,3,5,7,9]})]
# Row 39 re-measured 2026-12-04: EEE 2222 2222 WWW (14 tiles).
R[39] = [O([W('E',3,3),N('n','A',4,4),N('n','B',4,4),W('W',3,3)],['A','B'],variables={'n':[2,4,6,8]})]
R[40] = [O([F(3,3),W('any',4,4),F(3,3),D(dragon_rule('any'),4,4)],[]) ]
# Row 41 is confirmed by the clear scan and totals 14 tiles.
R[41] = [O([N(1,'A'),W('N'),N(2,'A'),W('E',2),N(3,'A'),W('W',3),N(4,'A'),W('S',4)],['A'],note='Scan-resolved row: one 1, North, one 2, East pair, one 3, West pung, one 4, South kong; totals 14 tiles.')]
R[42] = [
 O([F(2),W('N',4,4),W('S',4,4),D(dragon_rule('distinct',set_name='T',slot=0),2),D(dragon_rule('distinct',set_name='T',slot=1),2)],[],0,'FF NNNN SSSS DD DD'),
 O([F(2),W('E',4,4),W('W',4,4),D(dragon_rule('distinct',set_name='T',slot=0),2),D(dragon_rule('distinct',set_name='T',slot=1),2)],[],1,'FF EEEE WWWW DD DD')
]
# Row 43 re-measured 2026-12-04: NN EEE 2026 WWW SS (14 tiles).
R[43] = [O([W('N',2),W('E',3,3),N(2,'A',2),Z(),N(6,'A'),W('W',3,3),W('S',2)],['A'])]

# 369
R[44] = [O([N(3,'A',3),N(6,'A',3),N(6,'B',4),N(9,'B',4)],['A','B'],alt=0,notation='333 666 6666 9999',note='Two-suit color grouping: 333+666 share suit A; 6666+9999 share suit B.'),
        O([N(3,'A',3),N(6,'A',3),N(6,'B',4),N(9,'C',4)],['A','B','C'],alt=1,notation='333 666 6666 9999',note='Three-suit color grouping: 333+666 share suit A; 6666 suit B; 9999 suit C.')]
R[45] = [O([N(3,'A',2),N(6,'A',2),N(3,'B',3,3),N(6,'B',3,3),N(9,'C',4,4)],['A','B','C'])]
# The sharper 2026-12-03 front photo resolves both 369 alternatives as DDDD.
# The first color form uses the matching Dragon; the second uses an opposite Dragon.
R[46] = [
 O([F(3,3),N(3,'A',2),N(6,'A',3,3),N(9,'A',2),D(dragon_rule('matching','A'),4,4)],['A'],0,'FFF 33 666 99 DDDD',note='Clear front photograph: one numbered suit with its matching Dragon; 14 tiles.'),
 O([F(3,3),N(3,'A',2),N(6,'A',3,3),N(9,'A',2),D(dragon_rule('opposite','A'),4,4)],['A'],1,'FFF 33 666 99 DDDD',note='Clear front photograph: one numbered suit with an opposite Dragon; 14 tiles.'),
]
R[47] = [O([N(3,'A',2),N(6,'A',2),N(6,'B',3,3),N(9,'B',3,3),W('N'),W('E'),W('W'),W('S')],['A','B'])]
R[48] = [O([F(2),N('n','A',2),N('other1','A'),N('other2','A'),N('n','B',4,4),N('n','C',4,4)],['A','B','C'],variables={'n':[3,6,9]},note='The two remaining values from 3/6/9 are singletons in the first suit; the chosen pair value is repeated by both Kongs.')]
R[49] = [O([F(2),N(3,'A',3,3),N(6,'A',3,3),N(9,'A',3,3),N(3,'B'),N(6,'B'),N(9,'B')],['A','B'])]

# Singles and Pairs
R[50] = [O([W('N',2),W('E',2),W('W',2),W('S',2),N('n','A'),D(dragon_rule('matching','A')),N('n','B'),D(dragon_rule('matching','B')),N('n','C'),D(dragon_rule('matching','C'))],['A','B','C'],variables={'n':list(range(1,10))})]
# The three color groups are read directly from the print: black, green, red.
R[51] = [O([N(2,'A'),N(4,'A'),N(6,'A',2),N(8,'A',2),N(2,'B'),N(4,'B'),N(6,'B',2),N(8,'B',2),N(8,'C',2)],['A','B','C'],note='Three printed color groups: first suit has 2,4,66,88; second suit has 2,4,66,88; third suit has 88.')]
R[52] = [O([F(2),N(3,'A',2),N(6,'A'),N(9,'A'),N(3,'B'),N(6,'B',2),N(9,'B'),N(3,'C'),N(6,'C'),N(9,'C',2)],['A','B','C'])]
R[53] = [O([N('start','A',2),N('start+1','A',2),N('start+2','A',2),N('start+3','A',2),N('start+4','A',2),N('start+5','A',2),N('start+6','A',2)],['A'],variables={'start':[1,2,3]})]
R[54] = [O([N(1,'A',2),N(3,'A'),N(5,'A'),N(7,'A'),N(9,'A',2),N(1,'B',2),N(3,'B'),N(5,'B'),N(7,'B'),N(9,'B',2)],['A','B'])]
R[55] = [O([F(2),N(2,'A',2),Z(),N(6,'A'),N(2,'B',2),Z(),N(6,'B'),N(2,'C',2),Z(),N(6,'C')],['A','B','C'])]

# Correct the row-48 variable pair: it must be two distinct remaining ranks from {3,6,9}.
R[48][0]['variables']['n']=[3,6,9]
R[48][0]['variables']['other1']=[3,6,9]
R[48][0]['variables']['other2']=[3,6,9]
R[48][0]['distinct_variables']=[['n','other1'],['n','other2'],['other1','other2']]
R[48][0]['ordered_variables']=[['other1','other2']]

# Compile DSL value references and all actual suit/dragon assignments.
def resolve_expr(value, env):
    if isinstance(value, int): return value
    m=re.fullmatch(r'([A-Za-z_]\w*)(?:([+-])(\d+))?',str(value))
    if not m: raise ValueError(f'bad expression {value!r}')
    base=env[m.group(1)]
    if m.group(2): base += int(m.group(3))*(1 if m.group(2)=='+' else -1)
    return base

def dragon_match(suit):
    # Rule printed on card: Craks=Red, Bams=Green, Dots=White.
    return {0:3,1:2,2:1}[suit]

def expand_option(hand, opt, rowno):
    groups=opt['groups']
    total=sum(g['count'] for g in groups)
    if total != 14: return [], total
    var_names=list(opt.get('variables',{}))
    domains=[opt['variables'][k] for k in var_names]
    envs=[]
    for vals in itertools.product(*domains) if domains else [()]:
        env=dict(zip(var_names,vals))
        if any(env[a]==env[b] for a,b in opt.get('distinct_variables',[])): continue
        # ordered pairs (a,b) require a<b; used so interchangeable singles are generated once.
        if any(env[a]>=env[b] for a,b in opt.get('ordered_variables',[])): continue
        envs.append(env)
    labels=opt.get('suit_groups',[])
    sm=opt.get('suit_mode',{'min_distinct':len(labels),'max_distinct':len(labels)})
    suit_maps=[]
    if labels:
        min_d=sm.get('min_distinct',len(labels)); max_d=sm.get('max_distinct',len(labels))
        for vals in itertools.product(SUITS, repeat=len(labels)):
            if not (min_d <= len(set(vals)) <= max_d): continue
            if sm.get('exact_labels',True) and min_d==max_d==len(labels) and len(set(vals))!=len(labels): continue
            suit_maps.append(dict(zip(labels,vals)))
    else: suit_maps=[{}]
    sets={}
    for g in groups:
        raw=g['value']
        if g['kind']=='dragon' and isinstance(raw,dict) and raw.get('mode')=='distinct':
            sets.setdefault(raw['set'],set()).add(int(raw['slot']))
    if sets:
        names=sorted(sets); set_assignments=[]
        for combo in itertools.product(*[list(itertools.permutations([1,2,3],len(sets[name]))) for name in names]):
            mapping={}
            for name,vals in zip(names,combo):
                for slot,val in zip(sorted(sets[name]),vals): mapping[(name,slot)]=val
            set_assignments.append(mapping)
    else: set_assignments=[{}]
    any_dragon_count=sum(1 for g in groups if g['kind']=='dragon' and isinstance(g['value'],dict) and g['value'].get('mode')=='any')
    any_wind_count=sum(1 for g in groups if g['kind']=='wind' and g['value']=='any')
    candidates=[]
    for env in envs:
      for suit_map in suit_maps:
       for dragon_map in set_assignments:
        for any_values in itertools.product([1,2,3], repeat=any_dragon_count):
         for wind_values in itertools.product([1,2,3,4], repeat=any_wind_count):
          any_iter=iter(any_values); wind_iter=iter(wind_values); built=[]
          for g in groups:
            kind=g['kind']; raw=g['value']; count=int(g['count']); slots=int(g.get('joker_slots',0))
            if kind=='number': face=(suit_map[g['suit_group']],resolve_expr(raw,env))
            elif kind=='flower': face=(5,1)
            elif kind=='wind': face=(3,next(wind_iter) if raw=='any' else int(raw))
            elif kind=='zero': face=(4,3)
            elif kind=='dragon':
                if isinstance(raw,int): dv=raw
                elif raw=='white': dv=3
                else:
                    mode=raw['mode']
                    if mode=='matching': dv=dragon_match(suit_map[raw['suit_group']])
                    elif mode=='opposite': dv=-1
                    elif mode=='any': dv=next(any_iter)
                    elif mode=='distinct': dv=dragon_map[(raw['set'],int(raw['slot']))]
                    else: raise ValueError(f'unknown dragon mode: {mode}')
                face=(4,int(dv))
            else: raise ValueError(f'unknown group kind {kind}')
            built.append({'suit':face[0],'value':face[1],'count':count,'joker_slots':slots})
          opp_specs=[(i,g) for i,g in enumerate(groups) if g['kind']=='dragon' and isinstance(g['value'],dict) and g['value']['mode']=='opposite']
          opp_choices=[]
          for _,g in opp_specs:
            allowed=[x for x in (1,2,3) if x!=dragon_match(suit_map[g['value']['suit_group']])]
            opp_choices.append(allowed)
          for opp_vals in itertools.product(*opp_choices) if opp_specs else [()]:
            final=[dict(x) for x in built]
            for (idx,_),dv in zip(opp_specs,opp_vals): final[idx]['value']=dv
            face_totals={}; face_joker_slots={}
            for x in final:
                k=(x['suit'],x['value'])
                face_totals[k]=face_totals.get(k,0)+x['count']
                face_joker_slots[k]=face_joker_slots.get(k,0)+x['joker_slots']
            if any(c-face_joker_slots[(s,v)]>(8 if s==5 else 4) for (s,v),c in face_totals.items()): continue
            candidates.append(final)
    return candidates, total

def c_group(g):
    return f"{{{{{g['suit']},{g['value']}}},{g['count']},{g['joker_slots']}}}"

# Update the card JSON from the source specs.
card=json.loads(CARD_PATH.read_text(encoding='utf-8'))
assert len(card['hands'])==55
# Source recheck from the user's clearer 2026-12-03 front photographs.
card['source'] = 'User-provided 2026 card photographs (2026-12-03); Winds-Dragons counts re-measured 2026-12-04 and confirmed against the League 2026 card listing. Scans are no longer bundled.'
# Row 5 is printed as two lines joined by -or-: one suit, or two suits.
card['hands'][4]['alternatives']=['222 444 6666 8888']
card['hands'][22]['alternatives']=['FFF 11 22 333 DDDD']   # printed without spaces
card['hands'][35]['notation']='NNNN EEE WWW SSSS'
card['hands'][35]['alternatives']=['NNN EEEE WWWW SSS']
card['hands'][35]['printed_rule']='Winds only'
card['hands'][38]['notation']='EEE 2222 2222 WWW'
card['hands'][41]['alternatives']=['FF EEEE WWWW DD DD']
card['hands'][42]['notation']='NN EEE 2026 WWW SS'
card['hands'][29]['printed_rule']='Any 3 suits; pair any odd number; kongs match pair'
card['hands'][36]['printed_rule']='Any 4 consecutive numbers in any 1 suit; any 3 dragons (kong matches the run suit)'
card['hands'][45]['notation']='FFF 33 666 99 DDDD'
card['hands'][45]['alternatives']=['FFF 33 666 99 DDDD']
card['hands'][45].pop('scan_note',None)
card['hands'][45]['printed_rule']='One suit with matching or opposite Dragon'
# The enlarged scan crop resolves row 41 as three West winds and four South winds.
card['hands'][40]['notation']='1 N 2 EE 3 WWW 4 SSSS'
all_candidates=[]; option_samples=[]; enabled_rows=[]; enabled_opts=[]; invalid_notes=[]
for rowno, hand in enumerate(card['hands'],1):
    opts=R[rowno]
    hand['pattern_options']=[]
    hand.pop('matcher_notes',None)
    for opt in opts:
        total=sum(g['count'] for g in opt['groups'])
        opt_out={k:v for k,v in opt.items()}
        opt_out['tile_count_as_transcribed']=total
        opt_out['strict_matchable']=(total==14)
        if total!=14:
            raise SystemExit(f'Row {rowno} alternative {opt["alternative"]} totals {total} tiles; every hand must be 14. Fix the transcription.')
            opt_out['source_issue']=opt.get('note') or f'Printed groups total {total} tiles, not 14.'
            invalid_notes.append((rowno,opt['alternative'],total,opt_out['source_issue']))
        else:
            opt_out['source_issue']=''
        hand['pattern_options'].append(opt_out)
        cands,_=expand_option(hand,opt,rowno)
        # Keep the metadata template whether enabled or not; generate concrete DS candidates only for 14-tile options.
        if total==14 and cands:
            enabled_opts.append((rowno,opt['alternative']))
            if rowno not in enabled_rows: enabled_rows.append(rowno)
            for cand in cands:
                all_candidates.append((rowno,opt['alternative'],cand))
            if not any(s[0]==rowno and s[1]==opt['alternative'] for s in option_samples):
                sample=[dict(g) for g in cands[0]]
                totals={}; capacities={}
                for g in sample:
                    k=(g['suit'],g['value']); totals[k]=totals.get(k,0)+g['count']; capacities[k]=capacities.get(k,0)+g['joker_slots']
                for face,total_count in totals.items():
                    max_natural=8 if face[0]==5 else 4
                    to_replace=max(0,total_count-max_natural)
                    for g in reversed(sample):
                        if (g['suit'],g['value'])!=face or to_replace<=0: continue
                        take=min(to_replace,g['joker_slots'])
                        g['sample_jokers']=take; to_replace-=take
                    if to_replace: raise ValueError(f'cannot build physical sample for row {rowno} face {face}')
                option_samples.append((rowno,opt['alternative'],sample))
    hand['matcher_enabled']=any(o['strict_matchable'] and any(x[0]==rowno and x[1]==o['alternative'] for x in all_candidates) for o in hand['pattern_options'])
    hand['matcher_status']='encoded_and_compiled' if hand['matcher_enabled'] else 'source_count_conflict_reference_only'
    if hand['matcher_enabled']:
        hand['transcription_status']='user_verified' if rowno in (1,2,3,5,13,14,30,36,37,39,42,43,46) else 'scan_encoded_2026'
    else:
        hand['transcription_status']='source_scan_count_conflict'
    # Normalize printed C/X marker to the user's source flag already present in exposure.
    hand['matcher_notes'] = 'All listed pattern alternatives are encoded from the supplied color-preserving scan. Strict matching uses only complete 14-tile alternatives.'

# Create header metadata strings.
row_info=[]
for h in card['hands']:
    row_info.append((h['id'],h['category'],h['notation'],h['value'],1 if h['exposure']=='concealed' else 0))

def cstr(s): return json.dumps(str(s),ensure_ascii=True)
lines=[]
lines += ['/* Generated by cards/build_2026_patterns.py; do not hand edit. */',
          'typedef struct { Tile face; u8 count; u8 joker_slots; } PatternGroup;',
          'typedef struct { u8 row_index; u8 alternative; u8 group_count; PatternGroup groups[14]; } CardPattern;',
          'typedef struct { u8 row_index; u8 alternative; Tile tiles[14]; } CardPatternSample;',
          'typedef struct { const char *id; const char *category; const char *notation; u8 points; u8 concealed; } CardRowInfo;',
          'static const CardRowInfo card_rows[55] = {']
for r in row_info:
    lines.append('  {'+','.join([cstr(r[0]),cstr(r[1]),cstr(r[2]),str(r[3]),str(r[4])])+'},')
lines.append('};')
lines.append(f'static const CardPattern card_patterns[{len(all_candidates)}] = {{')
for row,alt,groups in all_candidates:
    gs=', '.join(c_group(g) for g in groups)
    lines.append(f'  {{{row-1},{alt},{len(groups)},{{{gs}}}}},')
lines.append('};')
lines.append(f'#define CARD_PATTERN_CANDIDATE_COUNT {len(all_candidates)}')
lines.append(f'static const CardPatternSample card_pattern_samples[{len(option_samples)}] = {{')
for row,alt,groups in option_samples:
    tiles=[]
    for g in groups:
        joker_n=int(g.get('sample_jokers',0))
        tiles.extend([(g['suit'],g['value'])]*(g['count']-joker_n))
        tiles.extend([(6,1)]*joker_n)
    assert len(tiles)==14
    tile_c=', '.join('{{{},{}}}'.format(s,v) for s,v in tiles)
    lines.append(f'  {{{row-1},{alt},{{{tile_c}}}}},')
lines.append('};')
lines.append(f'#define CARD_PATTERN_OPTION_SAMPLE_COUNT {len(option_samples)}')
lines.append(f'#define CARD_PATTERN_ENABLED_ROW_COUNT {len(enabled_rows)}')
lines.append(f'#define CARD_PATTERN_ENABLED_OPTION_COUNT {len(set(enabled_opts))}')
OUT_H.write_text('\n'.join(lines)+'\n',encoding='utf-8')

card['strict_matcher_coverage']={
  'enabled_rows':[card['hands'][i-1]['id'] for i in enabled_rows],
  'enabled_row_count':len(enabled_rows),
  'enabled_alternatives':len(set(enabled_opts)),
  'reference_only_rows':[h['id'] for h in card['hands'] if not h['matcher_enabled']],
  'source_count_conflicts':[{'row':r,'alternative':a,'tile_count':n,'reason':reason} for r,a,n,reason in invalid_notes],
  'candidate_pattern_count':len(all_candidates),
}
card['matcher_readiness_note']=('All 55 rows and 73 alternatives are 14-tile hands and are compiled for strict winning-hand validation. Any alternative that does not total 14 tiles is a transcription error and fails the generator.')
card['rules_summary']=card.get('rules_summary',{})
card['rules_summary']['flowers']='Flowers are ordinary hand tiles. Keep them in the rack; do not automatically expose or replace them.'
card['rules_summary']['jokers']='Jokers may substitute only in same-face Pung, Kong, Quint or Sextet groups; never singles or pairs.'
card['rules_summary']['charleston_jokers']='Jokers may not be passed during any Charleston.'
card['rules_summary']['joker_exchange']='On a player turn, Jokers may be exchanged from any and all exposures made before the hand is declared dead.'
CARD_PATH.write_text(json.dumps(card,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')

print(f'Generated {len(all_candidates)} concrete patterns from {len(set(enabled_opts))} complete alternative definitions across {len(enabled_rows)} rows.')
print(f'Pattern option samples: {len(option_samples)}')
for r,a,n,why in invalid_notes:
    print(f'UNMATCHABLE source row {r:02d} alternative {a}: {n} tiles — {why}')
print('Reference-only rows:', ', '.join(card['strict_matcher_coverage']['reference_only_rows']))
