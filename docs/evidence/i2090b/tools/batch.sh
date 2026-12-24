#!/bin/bash
# batch.sh: the acceptance logins, one after the other
D=/home/accoleon/wowmidnight/stacks/active/i2090b/tree/docs/evidence/i2090b
bash $D/tools/accept.sh Stba 2 pets-Stba.test bank.test
for n in 1 2 3; do bash $D/tools/accept.sh Stbb $n pets-Stbb.test; done
bash $D/tools/accept.sh Stba 3 pets-Stba.test
bash $D/tools/accept.sh Stbm 1 mage.test
