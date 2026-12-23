# Arms Warrior off the pack, Warding Incense, shelters during a gather

Eight Den of Nalorakk keys (four at +20 `rgaa`-`rgad`, four at +24 `rgba`-`rgbd`) against Warcraft Logs reports. Code only: no server run.

- `tables/arms-loss.txt` (`readers/off.py`): Arms' lost seconds, 1 - creatures within 10 yd of Arms / the best cluster, in waves of 8 or more.
- `tables/arms-loss-causes.txt` (`causes3.py`): the lost seconds by cause; `rest` is what no cause owns.
- `tables/arms-loss-while-gathering.txt` (`gath.py`, `left.py`): the seconds while the tank gathers, by what Arms does and where the pack stands.
- `tables/shelter-in-gather.txt` (`shgather.py`): seeks for shelter that find the puller in a gather, recorded and under `BotShelterPlan::SeekInGather`.
- `tables/second-incense-logs.txt`, `tables/incense-receivers-logs.txt` (`secinc.py`, `recv.py`): the use after The Hoardmonger in the logs; who receives Warding Incense and who fights then.
- `tables/offline-tests.txt`, `tidy.txt`, `verify-migrations.txt`: the checks.

`shgather.py` takes the order's own walk time as the arrival under the rule; the creatures left undrawn and their later pull are not in it.
