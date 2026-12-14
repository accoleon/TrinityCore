-- Target orders of the instance controller (Group.controller.order kind=target), one row per order (party, order_id),
-- since the time given as :since (ms) - run: sqlite3 bots-events.sqlite -cmd ".param set :since <ms>" < orders.sql
WITH o AS (
  SELECT json_extract(payload,'$.party') party, json_extract(payload,'$.order_id') id, json_extract(payload,'$.state') state,
         json_extract(payload,'$.reason') reason, json_extract(payload,'$.role') role, json_extract(payload,'$.replaces') replaces, t
  FROM event WHERE subsystem='Group' AND feature='controller' AND type='order' AND json_extract(payload,'$.kind')='target' AND t >= :since
), per AS (
  SELECT party, id, MAX(role) role,
    MAX(state IN ('accepted') OR (state='refused' AND reason<>'unknown')) acked,
    MAX(state='refused' AND reason='unknown') ack_timeout,
    MAX(state IN ('landed','missed','refused','expired','cancelled')) closed,
    MAX(CASE WHEN state IN ('landed','missed','refused','expired','cancelled') THEN state END) outcome,
    MAX(replaces) replaces
  FROM o GROUP BY party, id
)
SELECT 'orders', COUNT(*) FROM per
UNION ALL SELECT 'acknowledged', SUM(acked) FROM per
UNION ALL SELECT 'not acknowledged (timeout)', SUM(ack_timeout) FROM per
UNION ALL SELECT 'with an outcome', SUM(closed) FROM per
UNION ALL SELECT 'still open', SUM(1-closed) FROM per
UNION ALL SELECT 'outcome ' || outcome || ' ' || role, COUNT(*) FROM per WHERE closed GROUP BY outcome, role
UNION ALL SELECT 'refused, reassigned (a later order replaces it)', COUNT(*) FROM per p WHERE outcome='refused'
  AND EXISTS (SELECT 1 FROM per q WHERE q.party=p.party AND q.replaces=p.id)
UNION ALL SELECT 'refusal reasons: ' || reason, COUNT(DISTINCT party || ':' || id) FROM o WHERE state='refused' GROUP BY reason;
