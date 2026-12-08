import csv, collections
lw = collections.Counter(int(r["id"]) for r in csv.DictReader(open("lw.tsv"), delimiter="\t"))
rm = set(map(int, open("del.txt").read().split()))
before = collections.Counter(); after = collections.Counter()
for r in csv.DictReader(open("spawns.raw"), delimiter="\t"):
    before[int(r["id"])] += 1
    if int(r["guid"]) not in rm: after[int(r["id"])] += 1
ids = sorted({int(l.split("\t")[0]) for l in open("entries.tsv").read().splitlines()[1:] if l.split("\t")[-1] != "0"})
name = {int(l.split("\t")[0]): l.split("\t")[1] for l in open("entries.tsv").read().splitlines()[1:]}
B = A = L = 0
print("id\tname\tbefore\tafter\tlorewalker")
for i in ids:
    print(f"{i}\t{name[i]}\t{before[i]}\t{after[i]}\t{lw[i]}"); B += before[i]; A += after[i]; L += lw[i]
print("total", B, A, L)
