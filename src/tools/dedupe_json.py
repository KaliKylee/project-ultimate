"""Rewrite template JSON files that contain duplicate keys (Featureful prints
them as red SERVER/CLIENT ERRORS on screen). Last value wins."""
import json, re, sys, os
for root, _, files in os.walk(sys.argv[1]):
    for f in files:
        if not f.endswith('.json'): continue
        p = os.path.join(root, f)
        s = open(p, encoding='utf-8', errors='replace').read()
        dup = []
        def hook(pairs):
            d = {}
            for k, v in pairs:
                if k in d: dup.append(k)
                d[k] = v
            return d
        try:
            d = json.loads(re.sub(r',\s*([}\]])', r'\1', s), object_pairs_hook=hook)
        except Exception as e:
            continue
        if dup:
            open(p, 'w').write(json.dumps(d, indent=4))
            print('fixed', p, dup)
