#!/usr/bin/env python3
"""Shotgun secondary attack = rapid fire of ONE shell (not a double-barrel blast)."""
import json, sys
p = sys.argv[1]
d = json.load(open(p))
a = d['alt_fire']
a['ammo_per_fire'] = 1
a['bullet_count'] = d['fire'].get('bullet_count', 6)
a['spread'] = '8degrees'
a['sound']['waves'] = ['weapons/sbarrel1.wav']
a['shake'] = d['fire']['shake']
json.dump(d, open(p, 'w'), indent=4)
print('shotgun alt fire: 1 shell,', a['bullet_count'], 'pellets')
