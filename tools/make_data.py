import sys, re, os
out = sys.argv[1]
p = os.path.join(out, 'skill.cfg'); s = open(p, encoding='latin1').read()
# Delta Particles light gun damage (DP skill.cfg)
s = re.sub(r'sk_plr_gauss1\s+"[^"]*"', 'sk_plr_gauss1  "200"', s)
s = re.sub(r'sk_plr_gauss2\s+"[^"]*"', 'sk_plr_gauss2  "250"', s)
s = re.sub(r'sk_plr_gauss3\s+"[^"]*"', 'sk_plr_gauss3  "250"', s)
if 'gore_enable' not in s:
    s += '''
// ---- Half-Life: Ultimate ----
// Delta Particles gore
gore_enable "1"
gore_gib_damage "30"        // single killing hit this strong bursts the body
gore_gib_count "10"
gore_gib_life "60"
gore_gib_stick "0.35"       // chance a flying gib sticks to a wall
gore_headshot_damage "8"    // killing headshot this strong takes the head off (Delta Particles: 8)
// Big Boned snacks
vending_snack_chance "0"    // soda machines only give soda; snack machines give candy
food_drop_chance "0.25"     // dead staff / soldiers sometimes drop food
food_crate_chance "0.2"     // wooden crates sometimes hide food
'''
open(p, 'w', encoding='latin1').write(s)

# brighter, bigger flashlight spot (Featureful custom flashlight) - the
# engine's default one is a small dim circle
p = os.path.join(out, 'features', 'featureful_client.cfg'); s = open(p, encoding='latin1').read()
s = re.sub(r'flashlight\.custom\.enabled_by_default\s+\w+', 'flashlight.custom.enabled_by_default true', s)
s = re.sub(r'flashlight\.radius\.default\s+\d+', 'flashlight.radius.default 180', s)
s = re.sub(r'flashlight\.radius\.max\s+\d+', 'flashlight.radius.max 260', s)
s = re.sub(r'flashlight\.fade_distance\.default\s+\d+', 'flashlight.fade_distance.default 1100', s)
s = re.sub(r'flashlight\.fade_distance\.max\s+\d+', 'flashlight.fade_distance.max 2048', s)
open(p, 'w', encoding='latin1').write(s)
