# crypt_blowfish (Openwall) — bcrypt pour la build Windows

Source : https://www.openwall.com/crypt/ — `crypt_blowfish-1.3.tar.gz`
(SHA-256 `83fa01fca6996fe8d882b7f8e9ba0305a5664936100b01481ea3c6a8ce8d72fd`),
fichiers `crypt_blowfish.c` et `crypt_blowfish.h` repris tels quels.
Domaine public (voir l'en-tête des fichiers et `README.openwall`).

Le login-server stocke les mots de passe en bcrypt(md5). Sous Linux il passe par
libxcrypt (`crypt_r`), qui embarque ce même code. Windows n'a pas de `crypt_r` :
`src/login/login.cpp` y appelle directement `_crypt_blowfish_rn` et
`_crypt_gensalt_blowfish_rn`, le sel venant de `BCryptGenRandom`.

Sans ça, un login-server Windows refuse tout compte en `$2y$` — dont le compte
serveur `rathena` d'une base copiée depuis la prod.

Ne pas modifier ces fichiers : en cas de mise à jour, reprendre ceux d'Openwall.
