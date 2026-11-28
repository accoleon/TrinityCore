# Item 1235: nine finder parties at once. The first 15 are item 1219's (parties.sh); NEW_* are the 30 added here.
. "$(dirname "${BASH_SOURCE[0]}")/parties.sh"
NEW_TANKS="Cotankd Cotanke Cotankf Cotankg Cotankh Cotanki"
NEW_HEALS="Coheald Coheale Cohealf Cohealg Cohealh Coheali"
NEW_MAGES="Codpsa Codpsb Codpsc Codpsd Codpse Codpsf Codpsg Codpsh Codpsi Codpsj Codpsk Codpsl Codpsm Codpsn Codpso Codpsp Codpsq Codpsr"
NEW="$NEW_TANKS $NEW_HEALS $NEW_MAGES"
ALL9="$ALL $NEW"
