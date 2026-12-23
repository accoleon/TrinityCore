"""calibrate.py: i1903nv's calibration table with the head's projection and this tree's, each with the facts its code reads."""
import facts as X, importlib.util as iu
R = X.R; s = iu.spec_from_file_location('nvcalib', X.B.TREE / 'docs/evidence/i1903nv/readers/calib.py'); K = iu.module_from_spec(s); s.loader.exec_module(K)
class P:
    def __getattr__(self, n): return X.project if n == 'project' else getattr(R, n)
K.R = P()
if __name__ == '__main__':
    R.health(R.load('no', 'nb', 'mj'))
    for n, L in (('head', X.lib('head', X.HEAD)), ('tree', X.lib('tree'))):
        for s in (('nb', 'mj'), ('no',)): K.table(L, s, title=n)
