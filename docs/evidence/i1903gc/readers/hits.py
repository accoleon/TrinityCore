"""Damage and heal rows of one staged bot from the slice's event log."""
import json
import sqlite3
import time

DB = '/home/accoleon/wowmidnight/stacks/active/i1903gc/logs/worldserver/bots-events.sqlite'


def rows(bot, since, feature=None):
    """[(ms, feature, payload)] of the bot's `done` rows after event id `since`."""
    db = sqlite3.connect(f'file:{DB}?mode=ro', uri=True)
    got = db.execute("SELECT e.t, e.feature, e.payload FROM event e JOIN bot b ON b.guid = e.guid WHERE b.name = ? AND e.id > ?"
                     " AND e.subsystem = 'Combat' AND e.type = 'done' ORDER BY e.id", (bot, since)).fetchall()
    return [(t, f, json.loads(p)) for t, f, p in got if feature in (None, f)]


def last_id():
    return sqlite3.connect(f'file:{DB}?mode=ro', uri=True).execute('SELECT max(id) FROM event').fetchone()[0]


def settle(seconds=2):
    time.sleep(seconds)
