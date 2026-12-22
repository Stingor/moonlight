// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

/**
 * Custom Script Commands
 * Place the definition of custom script commands in this file.
 * Format:
 *	BUILDIN_DEF(command_name,"parameters"),
 **/

//BUILDIN_DEF(example,""),
	// [Stingor]
	BUILDIN_DEF(mobismvp,"i"),
	BUILDIN_DEF(mobisboss,"i"),
	BUILDIN_DEF(getmonsterexprate,"ii?"),
	BUILDIN_DEF(getmapspawns,"s"),
	BUILDIN_DEF(viewequip,"vv"),
	BUILDIN_DEF(getpartnername,""),
	BUILDIN_DEF(getskillname,"i"),
	BUILDIN_DEF(getalliance,"i"),
	BUILDIN_DEF(setwaitingroomtitle,"s?"),
	BUILDIN_DEF(sethomskinn,"i"),
	BUILDIN_DEF(npcsit,""),
	BUILDIN_DEF(npcstand,""),
	BUILDIN_DEF(npcwalktothensit,"ii"),
	BUILDIN_DEF(logchat,"s"),
	//BUILDIN_DEF(addcloneskill,"ii"),
	BUILDIN_DEF(starteventexp,"?"),
	BUILDIN_DEF(stopeventexp,""),
	BUILDIN_DEF(eventexp,""),
	BUILDIN_DEF(starteventdrop,"?"),
	BUILDIN_DEF(stopeventdrop,""),
	BUILDIN_DEF(eventdrop,""),
	BUILDIN_DEF(moonlighteventon,"i???"),
	BUILDIN_DEF(moonlighteventoff,"i"),
	BUILDIN_DEF(getcartlist, "?"),
	BUILDIN_DEF(getstoragelist, "i"),
	BUILDIN_DEF(getguildstoragelist, ""),
	BUILDIN_DEF(loadstorage, "i"),
	// [Kamitsu]
	BUILDIN_DEF(getusersnbr,""),
	BUILDIN_DEF(storagecountitem,"v??"),
	BUILDIN_DEF2(storagecountitem,"storagecountitem2","viiiiiii?"),
	BUILDIN_DEF(instance_create,"s????"),
	BUILDIN_DEF(getmapdisplayname,"s"),
	BUILDIN_DEF(isinitemgroup,"ii"),
	BUILDIN_DEF(itemlinkuid,"s?"),
	BUILDIN_DEF(arraypush,"rv*"),
	BUILDIN_DEF(arraypop,"r"),
	BUILDIN_DEF(getuidlist,"?"),
	BUILDIN_DEF(alteritem,"sii?"),
	BUILDIN_DEF(equipuid,"s?"),
	BUILDIN_DEF(delitembyuid,"s?"),
	BUILDIN_DEF(getiteminfobyuid,"si?"),
	BUILDIN_DEF(getallrefine,"?"),
	BUILDIN_DEF(getmvprespawn,"i????????"), // mob_id + optional "map" + 7 optional output vars (spawnx,spawny,map$,killer$,killtime,tombx,tomby)
	BUILDIN_DEF(getallmvprespawn,"rrrrrrr"), // 7 required output array vars
	BUILDIN_DEF(addtempnpc,"siiis?"),        // mapname, x, y, sprite, dispname -> gid, dir
	BUILDIN_DEF(removetempnpc,"i"),         // gid -> 1/0
	BUILDIN_DEF(getmobxy,"is??"),           // mob_id, mapname{, &x, &y} -> 1/0 (live mob real coords)
	BUILDIN_DEF(getitemtype,"v"),           // item_id|"name" -> IT_* type, -1 si inconnu
	BUILDIN_DEF(refineitem,"si?"),          // "uid", goal(1..MAX_REFINE){, char_id} -> 1 goal atteint / -1 detruit / 0 echec/erreur
	BUILDIN_DEF(getrefineuid,"s?"),         // "uid"{, char_id} -> refine level, -1 si introuvable
	BUILDIN_DEF(restartnpc,""),             // relance le NPC depuis le debut (comme goto vers un label en tete)
	BUILDIN_DEF2(restartnpc,"gotomain",""), // alias de restartnpc
	BUILDIN_DEF(moonclient_discord_relay_all,"s??????"), // "msg"{, rich_state, "user_id", "name", "avatar", "text", flags} -> 0x0F08 / 0x0F3C aux joueurs de gonryun
	// [Stingor] Balises maison dans les dialogues NPC (cf. script.inc, en tête du bloc).
	BUILDIN_DEF(mobtag,"i?"),               // mob_id{,"nom"} -> lien vers la fiche du monstre
	BUILDIN_DEF(itemtag,"i?"),              // item_id{,"nom"} -> lien vers la description (objet non possédé)
	BUILDIN_DEF(crafttag,"i?"),             // item_id{,"nom"} -> lien vers la recette (Atlas)
	BUILDIN_DEF(mobsprite,"i?"),            // mob_id{,portrait} -> sprite inline, ou portrait de page
	BUILDIN_DEF(imgtag,"s??"),              // "source"{,largeur,hauteur} -> image (ressource client ou http)
	BUILDIN_DEF(settingtag,"ss"),           // "clé","libellé" -> lien vers un réglage du client
	BUILDIN_DEF(moonclient_style_atelier,"?"), // {secondes} 0=fermer -> atelier du styliste (teintures d'objets)
	BUILDIN_DEF(moonclient_style_open,"??"), // {mode{,onglet}} 0=fermer 1=ouvrir 2=basculer ; onglet moonclient 1..7 -> fenetre de style
	// [Stingor] Tablettes de runes (cf. script.inc, à la fin).
	BUILDIN_DEF(runesets,""),
	BUILDIN_DEF(runelist,"?"),
	BUILDIN_DEF(runesetbonus,"ii"),
	BUILDIN_DEF(runecost,"i"),
	BUILDIN_DEF(runesetcost,"i?"),
	BUILDIN_DEF(runeactivate,"i"),
	BUILDIN_DEF(runesetactivate,"i"),
	BUILDIN_DEF(runesetrefine,"i"),
	BUILDIN_DEF(runesetclaim,"i"),
	BUILDIN_DEF(runesetequip,"i"),
	BUILDIN_DEF(runesetequipped,""),
	BUILDIN_DEF(runecards,"i"),
	BUILDIN_DEF(runeyield,"i"),
	BUILDIN_DEF(runedecompose,"iii"),
