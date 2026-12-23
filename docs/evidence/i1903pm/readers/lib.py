"""The two Holy Paladin logs (mplus-compare's reference reader) and the eight recorded keys (read only)."""
import importlib.machinery, importlib.util, json, sqlite3, sys, collections, statistics as st
ROOT = "/home/accoleon/wowmidnight"
DB = "/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite"
sys.dont_write_bytecode = True
_l = importlib.machinery.SourceFileLoader("mplus_compare", ROOT + "/tools/mplus-compare/mplus-compare")
_s = importlib.util.spec_from_loader("mplus_compare", _l)
mc = importlib.util.module_from_spec(_s); _l.exec_module(mc)
RUNS = ("26968381", "22980036")
_cache = None
def ref(run):
    global _cache
    _cache = _cache or mc.WclCache(ROOT + "/../wowmidnight-runtime/cache/warcraftlogs")
    return mc.resolve_ref(run, _cache)
def healer(r): return next(a for a, p in r.players().items() if p["role"] == "healer")
def ours(): return mc.Ours(DB + ":3")
def parties(): return ours().parties()
def kinds(P, guid, feature, types, lo, hi): return P.db.rows([guid], feature, types, lo, hi, 3)
def our_healer(P): return P.by_role("healer")[0]
def bosses(P): return P.db.q("select name,opened_ms,ended_ms,result from encounter where run_id=3 and instance_id=? order by opened_ms", P.instance)
