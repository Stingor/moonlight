# Claude Code — Instructions projet

## Git
- Travailler directement sur la branche `main`.
- Ne jamais créer de branche séparée, de pull request, ni de worktree.
- Ne jamais utiliser `isolation: "worktree"` dans les appels à l'Agent tool.
- Ne pas committer ou pusher, proposer éventuellement de le faire mais toujours attendre une validation

## `npc/` est gelé : les scripts chargés sont sous `moon/`
- Le serveur charge ses scripts par `moon/scripts_moon.conf`. Un PNJ de `npc/re/…/x.txt`
  a presque toujours sa copie chargée sous `moon/rathena/…/x.npc` : c'est **elle** qu'on
  modifie. Une correction faite dans `npc/` n'a aucun effet en jeu.
- `npc/` est la référence rAthena d'origine. Claude n'y écrit **jamais** : ni édition, ni
  copie, ni restauration, ni script qui y écrit.
- Pour trouver la bonne copie : `grep -rn "<nom du PNJ>" moon/`. S'il n'y en a aucune, le
  dire au joueur au lieu de toucher à `npc/`.
- Deux verrous le font respecter : le hook `~/.claude/hooks/npc_guard.py` refuse l'écriture
  avant qu'elle ait lieu, et le crochet git `pre-commit` (`tools/util/check_npc_frozen.py`)
  refuse un commit qui touche `npc/`. Seul le joueur les lève, pour une reprise de rAthena.

## Encodage des fichiers NPC / scripts rAthena
- Tous les fichiers `.npc`, `.txt` et scripts rAthena doivent être écrits en **ANSI (latin-1 / Windows-1252)**.
- Les outils d'édition écrivent en UTF-8 par défaut : toujours forcer l'encodage `latin-1` lors de l'écriture via Python (`open(..., encoding='latin-1')`).
- Ne jamais laisser des séquences UTF-8 ou des U+FFFD (`0xEF 0xBF 0xBD`) dans ces fichiers — les accents s'afficheraient incorrectement en jeu.
- Après toute modification d'un fichier NPC, vérifier l'absence de bytes `0xEF 0xBF 0xBD` avant de committer.
