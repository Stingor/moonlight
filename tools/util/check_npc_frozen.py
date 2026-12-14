"""Crochet pre-commit : refuse un commit qui touche npc/.

npc/ est la reference rAthena d'origine. Le serveur charge ses scripts par
moon/scripts_moon.conf : un PNJ corrige dans npc/ n'a aucun effet en jeu, et la
correction se perd. La copie a modifier est sous moon/ (grep -rn "<PNJ>" moon/).

Levee, pour le joueur seul (reprise d'un correctif de rAthena) :
  PowerShell : $env:MOONLIGHT_NPC_DEGEL = '1'; git commit ...; Remove-Item env:MOONLIGHT_NPC_DEGEL
  Bash       : MOONLIGHT_NPC_DEGEL=1 git commit ...

Usage : python tools/util/check_npc_frozen.py   (fichiers indexes)
Sortie 1 si un fichier indexe est sous npc/ et que la levee n'est pas posee.
"""
import os
import subprocess
import sys

FROZEN_ROOT = 'npc/'
BYPASS_VARIABLE = 'MOONLIGHT_NPC_DEGEL'


def staged_frozen():
    # --no-renames : un deplacement hors de npc/ compte aussi, comme suppression.
    names = subprocess.run(
        ['git', 'diff', '--cached', '--name-only', '--no-renames', '-z'],
        capture_output=True, check=True).stdout.split(b'\0')
    return [n.decode('utf-8', 'replace') for n in names
            if n.decode('utf-8', 'replace').startswith(FROZEN_ROOT)]


def main():
    sys.stderr.reconfigure(errors='replace')
    touched = staged_frozen()
    if not touched:
        return 0
    if os.environ.get(BYPASS_VARIABLE) == '1':
        print(f'pre-commit : {len(touched)} fichier(s) de npc/ engage(s) sous levee '
              f'{BYPASS_VARIABLE}.', file=sys.stderr)
        return 0
    print('pre-commit : npc/ est gele, ce commit y touche :', file=sys.stderr)
    for name in touched:
        print(f'  {name}', file=sys.stderr)
    print('\nLe serveur charge la copie sous moon/ : c\'est elle qu\'on modifie\n'
          '(grep -rn "<nom du PNJ>" moon/). Retirer ces fichiers de l\'index :\n'
          '  git restore --staged -- npc/\n'
          f'Reprise voulue d\'un correctif rAthena : poser {BYPASS_VARIABLE}=1 (voir ce script).',
          file=sys.stderr)
    return 1


if __name__ == '__main__':
    sys.exit(main())
