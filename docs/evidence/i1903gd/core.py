"""core.py: the size of the Lava Burst amount alone (GD_LVB=1 against 1.40) in the replay, on the merged rows and on the new rows; damage k/s"""
import sys, os, subprocess, json
if len(sys.argv) > 1:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dev
    if __name__ == '__main__':
        F = [dev.TMP + '/264_base.dsl', dev.TMP + '/264_new.dsl']; K = ['trash', 'trash300', 'boss']; D = dev.table(F, K, 6, show=False)
        print(json.dumps({f'{os.path.basename(f)[4:-4]} {k}': round(sum(x['dmg'] for x in D[f, k, '']) / sum(x['t'] for x in D[f, k, '']) / 1e3, 1) for f in F for k in K}))
else:
    for v in ('1.0', '1.40'): print('Lava Burst x', v, subprocess.run([sys.executable, __file__, 'x'], env=dict(os.environ, GD_LVB=v), capture_output=True, text=True).stdout.strip())
