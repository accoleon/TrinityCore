"""mkdel.py LETTERS: the stage file that deletes the parties of den-key24.stage with suffixes LETTERa..LETTERf."""
import sys
print("# the staged parties of one wave, deleted")
for l in sys.argv[1]:
    for n in ("Kukokarn","Saedragliax","Tretrarreis","Tuflashor","Viadok"):
        for s in "abcdef": print(f".bots delete {n[:10]}{l}{s}")
