# Relais TLS devant les serveurs de jeu

HAProxy tient les ports publics, déchiffre, et annonce l'adresse réelle du joueur
aux serveurs par l'en-tête PROXY protocol v2. Les bannissements par IP, l'anti-DDoS
et les journaux continuent donc de voir les joueurs, et non le relais.

L'audio de la voix (UDP 7000) ne passe pas par le relais et reste en clair.

## Mise en service

L'ordre compte : le serveur d'abord, le client en dernier. Les étapes 1 et 2
ne changent rien pour les joueurs.

1. **Serveurs bâtis avec la lecture de l'en-tête**, réglages encore éteints.
2. **Installer HAProxy** (`apt install haproxy`), poser `haproxy.cfg` dans
   `/etc/haproxy/`, puis le certificat (voir plus bas). Vérifier sans démarrer :
   `haproxy -c -f /etc/haproxy/haproxy.cfg`. Le laisser arrêté : il ne peut pas
   prendre les ports tant que les serveurs les tiennent.
3. **Pendant un redémarrage des serveurs**, régler puis relancer, serveurs
   d'abord, HAProxy ensuite :
   - `conf/import/packet_conf.txt` : `proxy_protocol: yes`
   - `conf/import/login_conf.txt`, `char_conf.txt`, `map_conf.txt` :
     `bind_ip: 127.0.0.1`
   - `conf/import/char_conf.txt` : `login_ip: 127.0.0.1` ;
     `conf/import/map_conf.txt` : `char_ip: 127.0.0.1`
   - `conf/import/voice_conf.txt` : `voice_tcp_ip: 127.0.0.1` et
     `voice_proxy_protocol: 1`
   - ne PAS toucher au `char_ip` de `char_conf.txt` ni au `map_ip` de
     `map_conf.txt` : ce sont les adresses annoncées aux joueurs.
4. **Contrôler** : un client actuel, en clair, entre en jeu ; l'IP vue par le
   serveur est celle du joueur et non 127.0.0.1.
5. **Publier le client** avec `tls: true` sous le serveur, dans `moonclient.yml`.
6. **Plus tard**, quand tous les clients ont suivi, fermer le clair (voir
   `haproxy.cfg`).

Retour en arrière : arrêter HAProxy, retirer les réglages de l'étape 3, relancer
les serveurs. Si le client `tls: true` est déjà publié, le retirer d'abord : il ne
se rabat pas sur le clair.

## Certificat

HAProxy veut la chaîne et la clé dans un seul fichier. À poser comme crochet de
certbot, `/etc/letsencrypt/renewal-hooks/deploy/haproxy.sh` (exécutable) :

```sh
#!/bin/sh
set -e
d=/etc/letsencrypt/live/moonlight-destiny.fr
install -d -m 700 /etc/haproxy/certs
umask 077
cat "$d/fullchain.pem" "$d/privkey.pem" > /etc/haproxy/certs/moonlight-destiny.pem
if systemctl is-active --quiet haproxy; then systemctl reload haproxy; fi
```

Le lancer une fois à la main pour la première pose. Le rechargement ne coupe pas
les parties : l'ancien processus garde les siennes jusqu'à leur fin.

⚠ Un certificat expiré empêche TOUS les joueurs d'entrer.

## À savoir

- **L'adresse LAN doit être fixe** (bail réservé sur la box) : HAProxy s'y attache
  nommément, parce que les serveurs tiennent les mêmes ports sur 127.0.0.1.
- **La page d'état du site** ouvre ces ports : HAProxy répond même quand le
  serveur derrière est arrêté. Elle doit viser 127.0.0.1.
- Depuis cette machine, une liaison sans en-tête reste admise : les liaisons
  entre serveurs et les outils d'administration n'ont rien à changer.
