import sys
from multiprocessing import Pool
from bot import play
from simlib import level_name, KINDS

def job(a):
    lv, k, shaky, slow, seed = a
    r = play(lv, k, seed=seed, shaky=shaky, slow=slow)
    return (lv, k, shaky, slow, seed, r)

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'perfect'
    lvs = [int(x) for x in sys.argv[2].split(',')] if len(sys.argv) > 2 and sys.argv[2] != 'all' else range(20)
    kinds = list(range(14)) if mode == 'perfect' else [0, 1, 2, 8, 9]
    jobs = []
    for lv in lvs:
        for k in kinds:
            if mode == 'perfect':
                jobs.append((lv, k, 0.0, 0.0, 1))
            else:
                for seed in (1, 2, 3):
                    jobs.append((lv, k, float(sys.argv[3]) if len(sys.argv) > 3 else 2.5, float(sys.argv[4]) if len(sys.argv) > 4 else .25, seed))
    with Pool(4) as p:
        res = p.map(job, jobs)
    cur = None
    for lv, k, sh, sl, seed, r in res:
        if lv != cur:
            print(f'--- {lv + 1}. {level_name(lv)[0]}')
            cur = lv
        print(f'   {KINDS[k]:11s} seed {seed}  ' + (f"won in {r['time']:5.1f}s, {r['falls']} lost" if r['won'] else f"FAILED {r}"))
