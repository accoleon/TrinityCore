R=/home/accoleon/wowmidnight; T=$R/stacks/active/i1903fw/tree; cd $R
echo "== compile_dsl --verify-migrations"; (cd $T; python3 contrib/bots/rotation-dsl/compile_dsl.py --verify-migrations 2>&1 | tail -2)
echo "== compile_dsl --check-spells"; (cd $T; python3 contrib/bots/rotation-dsl/compile_dsl.py --check-spells 2>&1 | tail -5)
echo "== dslcheck --check-engine"; (cd $T; python3 contrib/bots/rotation-dsl/dslcheck.py --check-engine 2>&1 | tail -5)
export SRC=$T
for t in rotation-dsl-tree dslcheck-pool dslcheck-siblings dslview-kits; do echo "== $t"; python3 tools/tests/$t.py 2>&1 | tail -4; echo "exit ${PIPESTATUS[0]}"; done
echo "== bot-state-teardown"; env -u SRC python3 tools/tests/bot-state-teardown.py --ref slice/i1903fw 2>&1 | tail -3
echo "== wow-sql-migration check"; tools/sql-migration/wow-sql-migration check --tree stacks/active/i1903fw/tree --stack i1903fw 2>&1 | tail -4
echo "== bot-event-log-schema"; env -u SRC python3 tools/tests/bot-event-log-schema.py --ref slice/i1903fw 2>&1 | tail -3
