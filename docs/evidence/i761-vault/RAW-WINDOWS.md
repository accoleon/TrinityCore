# i761-vault raw windows

Archived under `stacks/evidence-archive-2026-11-10/docs/evidence/i761-vault/` (not in the tree):

| file | md5 | what |
|---|---|---|
| `bots-vault-lines.log` | d309cc399411600ba51225406c64f9cd | every `Bot 'Vault*'` line of every slice-i761 `Bots.log` (counterfactual Vaultcf, iterations Vaultone/Vaulttwo/Vaultthree, counter-proof Vaultblank, acceptance Vaultfour) |
| `DBErrors-final-boot.log` | 513e13826ba701574f5ab1c1d03e7e5e | `DBErrors.log` of the acceptance boot |
| `import-routes.log` | 3dfd260b8b58bbd9c27cefe5f1009a4d | the patched `import-routes.sh --compile` run into `wow-slice-i761-db` |

Rerun at 95a9b6f3c5 (review fixes), same archive directory:

| file | md5 | what |
|---|---|---|
| `bots-rerun-95a9b6f3c5.log` | 0d8e1b882fe89fd42199851ed862950b | every `Bot 'Vaultfive'` (acceptance) and `Bot 'Vaultsurf'` (surface counterfactual) line of the rerun's `Bots.log` |
| `DBErrors-rerun-95a9b6f3c5.log` | 513e13826ba701574f5ab1c1d03e7e5e | `DBErrors.log` of the rerun's acceptance boot |
| `import-routes-rerun-95a9b6f3c5.log` | 01defdf6ab4d1b656cdd7e6601c4d621 | `tooling/i761` @ 33fdead `import-routes.sh --compile` into `wow-slice-i761-db` |
