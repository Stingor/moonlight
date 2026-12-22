// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

/**
 * Custom Script Commands
 * Place the body of custom script commands in this file.
 * Format:
 *	BUILDIN_FUNC(command_name)
 *	{
 *		<code>;
 *	}
 **/

//BUILDIN_FUNC(example)
//{
//	ShowInfo("buildin_example: It works!\n");
//	script_pushint(st,1);
//	return 0;
//}


/**
 * Returns the percentage of EXP (base or job) a player would receive from killing a monster.
 * getmonsterexprate(<mob_id>, <type>{, "<player_name>"})
 * <type>: 0 = base exp %, 1 = job exp %
 *
 * [Stingor] Rend une CHAÎNE déjà formatée (« 12.34% »), bornée à 100 %, et vide
 * quand le gain est nul ou le niveau maximum atteint — l'ancien en-tête annonçait
 * un entier en centièmes de pour cent, ce qu'elle n'a jamais renvoyé.
 * Le calcul lui-même vit dans mob_estimate_exp_gain (src/map/mob.cpp), partagé
 * avec la fiche de monstre du client (ZC 0x0F20).
 */
BUILDIN_FUNC(getmonsterexprate)
{
	map_session_data *sd = nullptr;

	if (script_hasdata(st, 4)) {
		if (!script_nick2sd(4, sd)) {
			script_pushint(st, -1);
			return SCRIPT_CMD_SUCCESS;
		}
	} else {
		script_rid2sd(sd);
	}

	if (sd == nullptr) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	uint16 mob_id = script_getnum(st, 2);
	int32 type	 = script_getnum(st, 3);

	if (type != 0 && type != 1) {
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_SUCCESS;
	}

	std::shared_ptr<s_mob_db> mob = mob_db.find(mob_id);
	if (mob == nullptr) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	// [Stingor] Même estimation que la fiche de monstre du client (ZC 0x0F20) :
	// mob_estimate_exp_gain porte le calcul, les deux ne peuvent plus diverger.
	// Elle passe le MONSTRE comme source à pc_calcexp, là où ce code passait `sd` —
	// ce qui appliquait les bonus d'EXP de la race et de la classe du JOUEUR et
	// perdait le bonus VIP, réservé aux sources de type BL_MOB.
	t_exp base_exp = 0, job_exp = 0;
	mob_estimate_exp_gain(*sd, *mob, base_exp, job_exp);

	double base_pct = 0, job_pct = 0;
	t_exp base_exp2 = base_exp;
	t_exp nextbase = pc_nextbaseexp(sd);
	t_exp nextjob = pc_nextjobexp(sd);

	if (nextbase)
		base_pct = (double)base_exp2 * 100.0 / nextbase;
	if (nextjob)
		job_pct = (double)job_exp * 100.0 / nextjob;

		double chosen_pct  = (type == 1) ? job_pct  : base_pct;
		t_exp next_exp     = (type == 1) ? nextjob : nextbase;

		if ((type == 1 && next_exp == MAX_LEVEL_JOB_EXP) ||
				(type == 0 && next_exp == MAX_LEVEL_BASE_EXP)) {
				script_pushstrcopy(st, "");
				return SCRIPT_CMD_SUCCESS;
		}
		if (chosen_pct > 100.0)
				chosen_pct = 100.0;
		char expstr[10];
		snprintf(expstr, sizeof(expstr), "%.2f%%", chosen_pct);
		if( strcmp(expstr, "0.00%") == 0 )
				script_pushstrcopy(st, "");
		else
				script_pushstrcopy(st, expstr);
		return SCRIPT_CMD_SUCCESS;
}

/* getskillname (skill_id)
 * Pushes the name of the given skill id as a string, or empty string if unknown.
 */
BUILDIN_FUNC(getmapspawns)
{
	if (script_isstring(st, 2)) {
		const char *mapname = script_getstr(st, 2);
		int32 m = mapindex_name2idx(mapname, nullptr);
		int32 i = 0, total = 0;
		if( m < 0 ) {
			script_pushint(st,0);
			return SCRIPT_CMD_SUCCESS;
		}
		std::vector<map_spawn_info> spawns = map_get_spawns(m);
		// [Stingor] Une map sans spawn permanent peut être peuplée entièrement par
		// script (`monster`, ex. com_d02_i et son cycle Tao Gunka / Wootan) : on
		// rend alors les monstres vivants présents dessus, sans les esclaves.
		int16 mapid = (spawns.empty() ? map_mapname2mapid(mapname) : -1);
		if (mapid >= 0) {
			map_foreachinmap([](block_list* bl, va_list ap) -> int32 {
				std::vector<map_spawn_info>* live = va_arg(ap, std::vector<map_spawn_info>*);
				mob_data* md = reinterpret_cast<mob_data*>(bl);
				if (md->master_id != 0 || status_isdead(*bl))
					return 0;
				auto it = std::find_if(live->begin(), live->end(),
					[md](const map_spawn_info& s) { return s.mob_id == md->mob_id; });
				if (it == live->end())
					live->push_back({ static_cast<uint16>(md->mob_id), 1 });
				else
					it->qty++;
				return 1;
			}, mapid, BL_MOB, &spawns);
			std::sort(spawns.begin(), spawns.end(),
				[](const map_spawn_info& a, const map_spawn_info& b) { return a.qty > b.qty; });
		}
		for (const auto& spawn : spawns) {
			setd_sub_num( st, nullptr, ".@mobids", i, spawn.mob_id, nullptr );
			setd_sub_num( st, nullptr, ".@mobnums", i, spawn.qty, nullptr );
			total += spawn.qty;
			i++;
		}
		setd_sub_num( st, nullptr, ".@mobtotal", 0, total, nullptr );
	}
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(getskillname)
{
	int32 skill_id = script_getnum(st, 2);
	const char* name = skill_get_desc((uint16)skill_id);
	if (name && *name)
		script_pushstrcopy(st, name);
	else
		script_pushconststr(st, "");
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(viewequip)
{
	TBL_PC *sd, *tsd;

	if (script_isstring(st, 2)) {
		const char *name = script_getstr(st, 2);

		sd = map_nick2sd(name,false);
		if (sd == nullptr) {
			ShowError("buildin_viewequip: Non-existant character %s requested.\n", name);
			return SCRIPT_CMD_FAILURE;
		}
	}
	else {
		uint32 char_id = script_getnum(st, 2);

		sd = map_charid2sd(char_id);
		if (sd == nullptr) {
			ShowError("buildin_viewequip: Non-existant character %d requested.\n", char_id);
			return SCRIPT_CMD_FAILURE;
		}
	}

	if (script_isstring(st, 3)) {
		const char *name = script_getstr(st, 3);

		tsd = map_nick2sd(name,false);
		if (tsd == nullptr) {
			ShowError("buildin_viewequip: Non-existant character %s requested.\n", name);
			return SCRIPT_CMD_FAILURE;
		}
	}
	else {
		uint32 char_id = script_getnum(st, 3);

		tsd = map_charid2sd(char_id);
		if (tsd == nullptr) {
			ShowError("buildin_viewequip: Non-existant character %d requested.\n", char_id);
			return SCRIPT_CMD_FAILURE;
		}
	}

	clif_viewequip_ack( *sd, *tsd );
	script_pushint(st,1);
	
	return SCRIPT_CMD_SUCCESS;
}

/// setwaitingroomtitle "<title>","<npc_name>"; // [Stingor]
BUILDIN_FUNC(setwaitingroomtitle)
{
	struct npc_data* nd;
	const char* title = script_getstr(st, 2);
	 
	if( script_hasdata(st,3) )
		nd = npc_name2id(script_getstr(st, 3));
	else
		nd = (struct npc_data *)map_id2bl(st->oid);
	 
	if( nd != nullptr )
		chat_changetitlenpcchat(nd, title);

	return 0;
}

/**
 * sethomskinn(<class_id>) — change le skin visuel de l'homonculus sans affecter les stats.
 * class_id == 0 → remet le sprite d'origine.
 * Retourne 1 si succès, 0 si class_id invalide.
 * Modifie aussi le nom du hom : ajoute " (NomSkin)" ou retire le suffixe.
 */
BUILDIN_FUNC(sethomskinn)
{
	map_session_data* sd;
	if( !script_rid2sd(sd) ) return SCRIPT_CMD_FAILURE;

	int32 class_id = script_getnum(st, 2);

	// Correspondance class_id → nom affiché
	auto get_skin_name = [](int32 id) -> const char* {
		switch(id) {
			case MER_LIF:          return "Lif";
			case MER_AMISTR:       return "Amistr";
			case MER_FILIR:        return "Filir";
			case MER_VANILMIRTH:   return "Vanilmirth";
			case MER_LIF2:         return "Lif 2";
			case MER_AMISTR2:      return "Amistr 2";
			case MER_FILIR2:       return "Filir 2";
			case MER_VANILMIRTH2:  return "Vanilmirth 2";
			case MER_LIF_H:        return "Lif E";
			case MER_AMISTR_H:     return "Amistr E";
			case MER_FILIR_H:      return "Filir E";
			case MER_VANILMIRTH_H: return "Vanilmirth E";
			case MER_LIF_H2:       return "Lif 2 E";
			case MER_AMISTR_H2:    return "Amistr 2 E";
			case MER_FILIR_H2:     return "Filir 2 E";
			case MER_VANILMIRTH_H2:return "Vanilm. 2 E";
			case MER_EIRA:         return "Eira";
			case MER_BAYERI:       return "Bayeri";
			case MER_SERA:         return "Sera";
			case MER_DIETER:       return "Dieter";
			case MER_ELEANOR:      return "Eleanor";
			default:               return nullptr;
		}
	};
	const char* skin_name = get_skin_name(class_id);

	// Retire le suffixe " (xxx)" existant du nom, retourne le nom de base
	auto strip_skin_suffix = [](char* name) {
		char* p = strrchr(name, '(');
		if( p && p > name && *(p - 1) == ' ' )
			*(p - 1) = '\0';
	};

	if( class_id == 0 ) {
		pc_setglobalreg(sd, add_str("homskin"), 0);
		if( sd->hd ) {
			status_set_viewdata(sd->hd, sd->hd->homunculus.class_);
			strip_skin_suffix(sd->hd->homunculus.name);
			unit_refresh(sd->hd);
		}
		script_pushint(st, 1);
		return SCRIPT_CMD_SUCCESS;
	}

	// Valider via hom_get_viewdata : accepte toutes les formes (base, évoluées, Hom S)
	// même si elles n'ont pas d'entrée complète dans homunculus_db.
	if( !hom_get_viewdata(class_id) ) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	pc_setglobalreg(sd, add_str("homskin"), class_id);
	if( sd->hd ) {
		status_set_viewdata(sd->hd, class_id);
		if( skin_name ) {
			// Retire l'ancien suffixe puis ajoute le nouveau
			strip_skin_suffix(sd->hd->homunculus.name);
			char base[NAME_LENGTH];
			safestrncpy(base, sd->hd->homunculus.name, NAME_LENGTH);
			snprintf(sd->hd->homunculus.name, NAME_LENGTH, "%s (%s)", base, skin_name);
		}
		unit_refresh(sd->hd);
	}
	script_pushint(st, 1);
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(npcsit)
{
	struct npc_data *nd=(struct npc_data *)map_id2bl(st->oid);

	if( nd && nd->vd.dead_sit == 0 ) {
		nd->vd.dead_sit = 2;
		// Le client RO ignore ZC_NOTIFY_ACT(DMG_SIT_DOWN) pour les NPCs.
		// unit_refresh envoie clear + clif_set_unit_idle (inclut state=2 depuis
		// le fix clif_spawn), ce qui est le seul moyen fiable de mettre à jour
		// l'apparence assise pour tous les joueurs en vue.
		unit_refresh(nd);
	}
	return 0;
}

BUILDIN_FUNC(npcstand)
{
	struct npc_data *nd=(struct npc_data *)map_id2bl(st->oid);

	if( nd && nd->vd.dead_sit == 2 ) {
		nd->vd.dead_sit = 0;
		unit_refresh(nd);
	}
	return 0;
}

/* npcwalktothensit <x>,<y>
 * Marche vers (x,y) et s'assoit automatiquement a l'arrivee. [Stingor]
 */
BUILDIN_FUNC(npcwalktothensit)
{
	struct npc_data *nd = (struct npc_data *)map_id2bl(st->oid);
	int x = script_getnum(st, 2);
	int y = script_getnum(st, 3);

	if (!nd) return SCRIPT_CMD_FAILURE;
	if (nd->m < 0) return SCRIPT_CMD_FAILURE;

	if (!nd->status.hp)
		status_calc_npc(nd, SCO_FIRST);
	else
		status_calc_npc(nd, SCO_NONE);

	// Se lever d'abord si assis
	if (nd->vd.dead_sit == 2) {
		nd->vd.dead_sit = 0;
		unit_refresh(nd);
	}

	nd->ud.state.sit_on_arrive = 1;
	unit_walktoxy(nd, (short)x, (short)y, 0);

	return SCRIPT_CMD_SUCCESS;
}

/* logchat "<message>";
 * Insère un message dans la chatlog avec src_charid = nom du NPC appelant.
 * Identique à logmes mais cible la table chatlog (LOG_CHAT_GLOBAL). [Stingor]
 */
BUILDIN_FUNC(logchat)
{
	const char* msg = script_getstr(st, 2);
	npc_data* nd = (npc_data*)map_id2bl(st->oid);

	if (!nd) {
		ShowError("buildin_logchat: pas de NPC source.\n");
		return SCRIPT_CMD_FAILURE;
	}

	const char* mapname = map_getmapdata(nd->m) ? map_getmapdata(nd->m)->name : "?";
	log_chat(LOG_CHAT_GLOBAL, 0, nd->name, 0, mapname, nd->x, nd->y, "", msg);

	return SCRIPT_CMD_SUCCESS;
}

/*BUILDIN_FUNC(addcloneskill)
{
	 int skill_id,skill_lv, lv;
	 map_session_data* sd;
	uint16 idx;
	 
	if (!script_rid2sd(sd))
		return SCRIPT_CMD_FAILURE;
	
	 skill_id = script_getnum(st, 2);
	 skill_lv = script_getnum(st, 3);
	
	if (!(idx = skill_get_index(skill_id)))
		return SCRIPT_CMD_FAILURE;
	
	if (pc_checkskill(sd,RG_PLAGIARISM)) {
	
		map_freeblock_lock();
		
		if (sd->cloneskill_idx > 0 && sd->status.skill[sd->cloneskill_idx].flag == SKILL_FLAG_PLAGIARIZED) {
			clif_deleteskill(sd,sd->status.skill[sd->cloneskill_idx].id);
			sd->status.skill[sd->cloneskill_idx].id = 0;
			sd->status.skill[sd->cloneskill_idx].lv = 0;
			sd->status.skill[sd->cloneskill_idx].flag = SKILL_FLAG_PERMANENT;
		}
		
		lv = min(skill_lv,pc_checkskill(sd,RG_PLAGIARISM)); //Copied level never be > player's RG_PLAGIARISM level
		sd->cloneskill_idx = idx;
		pc_setglobalreg(sd, add_str(SKILL_VAR_PLAGIARISM), skill_id);
		pc_setglobalreg(sd, add_str(SKILL_VAR_PLAGIARISM_LV), lv);
		
		sd->status.skill[idx].id = skill_id;
		sd->status.skill[idx].lv = lv;
		sd->status.skill[idx].flag = SKILL_FLAG_PLAGIARIZED;
		clif_addskill(sd, skill_id);
		clif_skillinfoblock(sd);
		
		map_freeblock_unlock();
	}
	
	return SCRIPT_CMD_SUCCESS;
}*/

BUILDIN_FUNC(getalliance)
{
	int32 j = 0;
	auto g = guild_search(script_getnum(st, 2));

	if( !g || g && guild_get_alliance_count(g->guild, 0) == 0 )
		return 0;
		
	for(int i = 0; i < MAX_GUILDALLIANCE; i++) {
		if(	g->guild.alliance[i].guild_id > 0 && g->guild.alliance[i].opposition == 0 )
			mapreg_setreg(add_str("$@alliance_id")+(j << 24), g->guild.alliance[i].guild_id);
		j++;
	}
	mapreg_setreg(add_str("$@alliance_count"), j);
	return 0;
}

BUILDIN_FUNC(getpartnername)
{
	 TBL_PC *sd = nullptr;
	
	if (!script_rid2sd(sd))
		return SCRIPT_CMD_SUCCESS;

	TBL_PC *p_sd = map_charid2sd(sd->status.partner_id);

	if (p_sd == nullptr) {
		script_pushconststr(st, "null");
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushstrcopy(st, p_sd->status.name);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * Works like /WHO - displays all online users
 *------------------------------------------*/
BUILDIN_FUNC(getusersnbr)
{
	TBL_PC *sd;
	int32 count = 0;
	struct s_mapiterator* iter;

	iter = mapit_getallusers();
	for( sd = (TBL_PC*)mapit_first(iter); mapit_exists(iter); sd = (TBL_PC*)mapit_next(iter) )
		count++;
	
	mapit_free(iter);
	
	script_pushint( st, count );
	
	return SCRIPT_CMD_SUCCESS;
}

// [Stingor] La pastille des événements en cours : le multiplicateur, en
// pourcent, borné à ce que le paquet porte.
static uint16 moonlight_event_rate(int32 percent) {
	return static_cast<uint16>(cap_value(percent, 0, UINT16_MAX));
}

// [Stingor] Une durée facultative, en secondes : la pastille de moonclient en
// fait un compte à rebours (moonlight_events.hpp).
static uint32 moonlight_event_seconds(script_state* st, int32 arg) {
	if (!script_hasdata(st, arg))
		return 0;
	return static_cast<uint32>(cap_value(script_getnum(st, arg), 0, INT32_MAX));
}

/*==========================================
 * starteventexp {<secondes>};
 *------------------------------------------*/
BUILDIN_FUNC(starteventexp)
{
	event_exp = true;
	moonlight_event_on(MOONLIGHT_EVENT_EXP, moonlight_event_seconds(st, 2),
		moonlight_event_rate(battle_config.mult_eventexp), nullptr);

	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(stopeventexp)
{
	event_exp = false;
	moonlight_event_off(MOONLIGHT_EVENT_EXP);

	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(eventexp)
{
	script_pushint(st, event_exp);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * starteventdrop {<secondes>};
 *------------------------------------------*/
BUILDIN_FUNC(starteventdrop)
{
	event_drop = true;
	moonlight_event_on(MOONLIGHT_EVENT_DROP, moonlight_event_seconds(st, 2),
		moonlight_event_rate(battle_config.mult_eventdrop), nullptr);

	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(stopeventdrop)
{
	event_drop = false;
	moonlight_event_off(MOONLIGHT_EVENT_DROP);

	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(eventdrop)
{
	script_pushint(st, event_drop);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * [Stingor] moonlighteventon <genre> {, <secondes> {, <pourcent> {, "<détail>"}}};
 * Un événement est en cours, ou se précise : moonclient le montre en pastille
 * sous sa minimap. <genre> : une constante MOONLIGHT_EVENT_*. <secondes> 0 ou
 * absent : fin inconnue. <pourcent> : son ampleur (x2 = 200). <détail> : le
 * château en jeu, la carte envahie... Voir moonlight_events.hpp.
 *------------------------------------------*/
BUILDIN_FUNC(moonlighteventon)
{
	const int64 kind = script_getnum64(st, 2);
	if (!moonlight_event_valid(kind)) {
		ShowError("buildin_moonlighteventon: genre d'événement inconnu %" PRId64 ".\n", kind);
		return SCRIPT_CMD_FAILURE;
	}
	const uint16 percent = script_hasdata(st, 4) ? moonlight_event_rate(script_getnum(st, 4)) : 0;
	const char* detail = script_hasdata(st, 5) ? script_getstr(st, 5) : nullptr;
	moonlight_event_on(static_cast<e_moonlight_event>(kind), moonlight_event_seconds(st, 3), percent, detail);

	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * [Stingor] moonlighteventoff <genre>;
 * L'événement est fini : sa pastille disparaît.
 *------------------------------------------*/
BUILDIN_FUNC(moonlighteventoff)
{
	const int64 kind = script_getnum64(st, 2);
	if (!moonlight_event_valid(kind)) {
		ShowError("buildin_moonlighteventoff: genre d'événement inconnu %" PRId64 ".\n", kind);
		return SCRIPT_CMD_FAILURE;
	}
	moonlight_event_off(static_cast<e_moonlight_event>(kind));

	return SCRIPT_CMD_SUCCESS;
}
/*==========================================
 * getcartlist ({<char_id>});
 * @cartlist_id, @cartlist_amount, @cartlist_equip,
 * @cartlist_refine, @cartlist_identify, @cartlist_attribute,
 * @cartlist_card(0..3), @cartlist_expire
 * @cartlist_count = scalar
 *------------------------------------------*/
BUILDIN_FUNC(getcartlist)
{
	TBL_PC* sd;
	char card_var[NAME_LENGTH], randopt_var[50];
	int32 i, j = 0, k;

	if (!script_charid2sd(2, sd))
		return SCRIPT_CMD_FAILURE;
	for (i = 0; i < MAX_CART; i++) {
		if (sd->cart.u.items_cart[i].nameid > 0 && sd->cart.u.items_cart[i].amount > 0) {
			pc_setreg(sd, reference_uid(add_str("@cartlist_id"), j), sd->cart.u.items_cart[i].nameid);
			pc_setreg(sd, reference_uid(add_str("@cartlist_idx"), j), i);
			pc_setreg(sd, reference_uid(add_str("@cartlist_amount"), j), sd->cart.u.items_cart[i].amount);
			pc_setreg(sd, reference_uid(add_str("@cartlist_equip"), j), sd->cart.u.items_cart[i].equip);
			pc_setreg(sd, reference_uid(add_str("@cartlist_refine"), j), sd->cart.u.items_cart[i].refine);
			pc_setreg(sd, reference_uid(add_str("@cartlist_identify"), j), sd->cart.u.items_cart[i].identify);
			pc_setreg(sd, reference_uid(add_str("@cartlist_attribute"), j), sd->cart.u.items_cart[i].attribute);
			for (k = 0; k < MAX_SLOTS; k++)
			{
				sprintf(card_var, "@cartlist_card%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(card_var), j), sd->cart.u.items_cart[i].card[k]);
			}
			for (k = 0; k < MAX_ITEM_RDM_OPT; k++)
			{
				sprintf(randopt_var, "@cartlist_option_id%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), sd->cart.u.items_cart[i].option[k].id);
				sprintf(randopt_var, "@cartlist_option_value%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), sd->cart.u.items_cart[i].option[k].value);
				sprintf(randopt_var, "@cartlist_option_parameter%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), sd->cart.u.items_cart[i].option[k].param);
			}
			j++;
		}
	}
	pc_setreg(sd, add_str("@cartlist_count"), j);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * getstoragelist(storageid)
 * @storagelist_id, @storagelist_amount, @storagelist_equip,
 * @storagelist_refine, @storagelist_identify, @storagelist_attribute,
 * @storagelist_card(0..3), @storagelist_expire
 * @storagelist_count = scalar
 *------------------------------------------*/
BUILDIN_FUNC(getstoragelist)
{
	TBL_PC* sd;
	char card_var[NAME_LENGTH], randopt_var[50];
	int32 i, j = 0, k, stor_id = 0;
	struct item* items;

	if (!script_rid2sd(sd)) {
		ShowError("buildin_getstoragelist: Player not attached. \n");
		return SCRIPT_CMD_FAILURE;
	}

	if (!script_hasdata(st, 2) || !script_isint(st, 2))
		return SCRIPT_CMD_FAILURE;

	stor_id = cap_value(script_getnum(st, 2), 0, 6);

	if (!storage_exists(stor_id)) {
		ShowError("buildin_getstoragelist: Invalid storage_id '%d'!\n", stor_id);
		return SCRIPT_CMD_FAILURE;
	}

	// [Stingor] sd->premiumStorage holds one storage at a time. Listing it without checking which
	// one is loaded silently returns another storage's contents under the requested ID. Callers
	// must loadstorage() first, and the answer from the char-server is asynchronous: bail out with
	// an empty list rather than reporting the wrong storage.
	if (stor_id != 0 && sd->premiumStorage.stor_id != stor_id) {
		ShowWarning("buildin_getstoragelist: Storage '%d' is not loaded (currently '%d') for char %d, call loadstorage() first.\n",
			stor_id, (int32)sd->premiumStorage.stor_id, sd->status.char_id);
		pc_setreg(sd, add_str("@storagelist_count"), 0);
		return SCRIPT_CMD_FAILURE;
	}

	if (stor_id == 0)
		items = sd->storage.items;
	else
		items = sd->premiumStorage.items;

	for (i = 0; i < MAX_STORAGE; i++) {
		if (items[i].nameid > 0 && items[i].amount > 0) {
			pc_setreg(sd, reference_uid(add_str("@storagelist_id"), j), items[i].nameid);
			pc_setreg(sd, reference_uid(add_str("@storagelist_idx"), j), i);
			pc_setreg(sd, reference_uid(add_str("@storagelist_amount"), j), items[i].amount);
			pc_setreg(sd, reference_uid(add_str("@storagelist_equip"), j), items[i].equip);
			pc_setreg(sd, reference_uid(add_str("@storagelist_refine"), j), items[i].refine);
			pc_setreg(sd, reference_uid(add_str("@storagelist_attribute"), j), items[i].attribute);
			for (k = 0; k < MAX_SLOTS; k++)
			{
				sprintf(card_var, "@storagelist_card%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(card_var), j), items[i].card[k]);
			}
			for (k = 0; k < MAX_ITEM_RDM_OPT; k++)
			{
				sprintf(randopt_var, "@storagelist_option_id%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), items[i].option[k].id);
				sprintf(randopt_var, "@storagelist_option_value%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), items[i].option[k].value);
				sprintf(randopt_var, "@storagelist_option_parameter%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), items[i].option[k].param);
			}
			j++;
		}
	}
	pc_setreg(sd, add_str("@storagelist_count"), j);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * getguildstoragelist()
 * @guildstoragelist_id, @guildstoragelist_amount, @guildstoragelist_equip,
 * @guildstoragelist_refine, @guildstoragelist_identify, @guildstoragelist_attribute,
 * @guildstoragelist_card(0..3), @guildstoragelist_expire
 * @guildstoragelist_count = scalar
 *------------------------------------------*/
BUILDIN_FUNC(getguildstoragelist)
{
	TBL_PC* sd;
	char card_var[NAME_LENGTH], randopt_var[50];
	int32 i, j = 0, k;
	struct s_storage* gstor;
	if (!script_rid2sd(sd)) {
		ShowError("buildin_getguildstoragelist: Player not attached. \n");
		return SCRIPT_CMD_FAILURE;
	}

	if (!(gstor = guild2storage(sd->status.guild_id))) {
		ShowError("buildin_getguildstoragelist: No Guild !\n");
		return SCRIPT_CMD_FAILURE;
	}

	// [Stingor] Le coffre de guilde a sa propre taille, qui ne suit pas MAX_STORAGE.
	for (i = 0; i < MAX_GUILD_STORAGE; i++) {
		if (gstor->u.items_guild[i].nameid > 0 && gstor->u.items_guild[i].amount > 0) {
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_id"), j), gstor->u.items_guild[i].nameid);
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_idx"), j), i);
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_amount"), j), gstor->u.items_guild[i].amount);
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_equip"), j), gstor->u.items_guild[i].equip);
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_refine"), j), gstor->u.items_guild[i].refine);
			pc_setreg(sd, reference_uid(add_str("@guildstoragelist_attribute"), j), gstor->u.items_guild[i].attribute);
			for (k = 0; k < MAX_SLOTS; k++)
			{
				sprintf(card_var, "@guildstoragelist_card%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(card_var), j), gstor->u.items_guild[i].card[k]);
			}
			for (k = 0; k < MAX_ITEM_RDM_OPT; k++)
			{
				sprintf(randopt_var, "@guildstoragelist_option_id%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), gstor->u.items_guild[i].option[k].id);
				sprintf(randopt_var, "@guildstoragelist_option_value%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), gstor->u.items_guild[i].option[k].value);
				sprintf(randopt_var, "@guildstoragelist_option_parameter%d", k + 1);
				pc_setreg(sd, reference_uid(add_str(randopt_var), j), gstor->u.items_guild[i].option[k].param);
			}
			j++;
		}
	}
	pc_setreg(sd, add_str("@guildstoragelist_count"), j);
	return SCRIPT_CMD_SUCCESS;
}

/**
* Load specified storage, use it before using storagecountitem with storage id > 0
 * loadstorage(<storage_id>)
 * [Stingor] <storage_id> is the ID declared in conf/inter_server.yml and is used as-is,
 * exactly like openstorage2 and @storeall N. It used to be decremented by one here, which
 * silently loaded storage N-1 into sd->premiumStorage while getstoragelist/storagecountitem
 * read it back under the name N: storage 1 was never loaded and the last one was unreachable.
 */
BUILDIN_FUNC(loadstorage)
{
	TBL_PC* sd;
	int32 stor_id;

	if (!script_rid2sd(sd)) {
		ShowError("buildin_loadstorage: Player not attached. \n");
		return SCRIPT_CMD_FAILURE;
	}

	if (!script_hasdata(st, 2) || !script_isint(st, 2))
		return SCRIPT_CMD_FAILURE;

	stor_id = script_getnum(st, 2);

	// [Stingor] Storage 0 lives in sd->storage, never in sd->premiumStorage: requesting it here
	// would make intif_parse_StorageReceived() route the answer onto the main storage and
	// overwrite it. It needs no loading anyway, it is already in memory since login.
	if (stor_id <= 0 || stor_id > UINT8_MAX || !storage_exists((uint8)stor_id)) {
		ShowError("buildin_loadstorage: Invalid storage_id '%d'!\n", stor_id);
		return SCRIPT_CMD_FAILURE;
	}

	if (sd->premiumStorage.stor_id == stor_id) // Storage already loaded
		return SCRIPT_CMD_SUCCESS;

	// [Stingor] We bypass storage_premiumStorage_load(), so its safety checks have to be repeated
	// here: overwriting sd->premiumStorage while it is open, or modified and not saved yet, loses
	// items. pc_istrading2() is deliberately NOT tested, it includes sd->npc_id which is always
	// set while a script runs (script_attach_state).
	if (sd->state.storage_flag != 0 || sd->premiumStorage.dirty || storage_premiumStorage_loading(sd)) {
		ShowWarning("buildin_loadstorage: Storage busy (flag %d, dirty %d) for char %d, storage_id '%d' not loaded.\n",
			(int32)sd->state.storage_flag, (int32)sd->premiumStorage.dirty, sd->status.char_id, stor_id);
		return SCRIPT_CMD_FAILURE;
	}

	if (!intif_storage_request(sd, TABLE_STORAGE, (uint8)stor_id, STOR_MODE_NONE))
		return SCRIPT_CMD_FAILURE;
	// [Stingor] Même verrou que storage_premiumStorage_load() : aucun storage
	// alternatif ne s'ouvre avant cette réponse.
	sd->premium_storage_pending_id = (uint8)stor_id;
	sd->premium_storage_request_tick = gettick();

	return SCRIPT_CMD_SUCCESS;
}

/**
 * Returns number of items in storage
 * storagecountitem(<nameID>{,<accountID>{,<storageID>}})
 * storagecountitem2(<nameID>,<Identified>,<Refine>,<Attribute>,<Card0>,<Card1>,<Card2>,<Card3>{,<accountID>{,<storageID>}})
 */
BUILDIN_FUNC(storagecountitem)
{
	TBL_PC *sd;
	char *command = (char *)script_getfuncname(st);
	int32 aid = 3, stor_id = 4;
	int32 expanded = 0, count = 0;

	if (command[strlen(command) - 1] == '2') {
		expanded = 1;
		aid = 10;
		stor_id = 11;
	}

	if (!script_accid2sd(aid, sd))
		return SCRIPT_CMD_FAILURE;

	std::shared_ptr<item_data> id;

	if (script_isstring(st, 2)) // item name
		id = item_db.searchname( script_getstr( st, 2 ) );
	else // item id
		id = item_db.find( script_getnum( st, 2 ) );

	if (script_hasdata(st, stor_id) && script_isint(st, stor_id))
		stor_id = script_getnum(st, stor_id);
	else
		stor_id = 0;

	if (!storage_exists(stor_id)) {
		ShowError("buildin_storagecountitem: Invalid storage_id '%d'!\n", stor_id);
		return SCRIPT_CMD_FAILURE;
	}

	if (!id) {
		ShowError("buildin_%s: Invalid item '%s'.\n", command, script_getstr(st, 2)); // returns string, regardless of what it was
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	if (sd->state.storage_flag != 0) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	// [Stingor] Same reason as in buildin_getstoragelist: counting sd->premiumStorage without
	// checking which storage is actually loaded returns another storage's count under the
	// requested ID. -1 is the existing convention for "cannot count right now".
	if (stor_id != 0 && sd->premiumStorage.stor_id != stor_id) {
		ShowWarning("buildin_%s: Storage '%d' is not loaded (currently '%d') for char %d, call loadstorage() first.\n",
			command, stor_id, (int32)sd->premiumStorage.stor_id, sd->status.char_id);
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	if (stor_id == 0)
		count = script_countitem_sub(sd->storage.items, id, MAX_STORAGE, expanded, st);
	else
		count = script_countitem_sub(sd->premiumStorage.items, id, MAX_STORAGE, expanded, st);

	if (count < 0) {
		st->state = END;
		return SCRIPT_CMD_FAILURE;
	}
	script_pushint(st, count);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * Creates the instance
 * Returns Instance ID if created successfully
 *------------------------------------------*/
BUILDIN_FUNC(instance_create)
{
	e_instance_mode mode = IM_PARTY;
	int32 owner_id = 0;
	int32 hardmode = 1;
	int32 turbo = 0;

	if (script_hasdata(st, 3)) {
		mode = static_cast<e_instance_mode>(script_getnum(st, 3));

		if (mode < IM_NONE || mode >= IM_MAX) {
			ShowError("buildin_instance_create: Unknown instance mode %d for '%s'\n", mode, script_getstr(st, 2));
			return SCRIPT_CMD_FAILURE;
		}
	}
	if (script_hasdata(st, 4))
		owner_id = script_getnum(st, 4);
	else {
		// If sd is NULL, instance_create will return -2.
		map_session_data *sd = nullptr;

		switch(mode) {
			case IM_NONE:
				owner_id = st->oid;
				break;
			case IM_CHAR:
				if (script_rid2sd(sd))
					owner_id = sd->status.char_id;
				break;
			case IM_PARTY:
				if (script_rid2sd(sd))
					owner_id = sd->status.party_id;
				break;
			case IM_GUILD:
				if (script_rid2sd(sd))
					owner_id = sd->status.guild_id;
				break;
			case IM_CLAN:
				if (script_rid2sd(sd))
					owner_id = sd->status.clan_id;
				break;
			default:
				ShowError("buildin_instance_create: Invalid instance mode (instance name: %s)\n", script_getstr(st, 2));
				return SCRIPT_CMD_FAILURE;
		}
	}
	if (script_hasdata(st, 5)) {
		hardmode = script_getnum(st, 5);
		if (script_hasdata(st, 6))
			turbo = script_getnum(st, 6);
	}

	script_pushint(st, instance_create(owner_id, script_getstr(st, 2), mode, hardmode, turbo));
	return SCRIPT_CMD_SUCCESS;
}

/* getmapdisplayname("<map_name>")
 * Returns the display name of a map as defined in the Map Index database.
 * Falls back to the internal map name if no display name is set.
 * Returns an empty string if the map is not found.
 */
BUILDIN_FUNC(getmapdisplayname)
{
	const char* map_name = script_getstr(st, 2);
	uint16 idx = mapindex_name2idx(map_name, nullptr);
	if (!idx) {
		script_pushconststr(st, "");
		return SCRIPT_CMD_SUCCESS;
	}
	const char* display = mapindex_idx2displayname(idx);
	script_pushconststr(st, display ? display : "");
	return SCRIPT_CMD_SUCCESS;
}

/* isinitemgroup(<item_id>, <group_id>)
 * Returns 1 if the given item ID is present in any sub-group of the item group,
 * 0 if not found, -1 if the group does not exist.
 */
BUILDIN_FUNC(isinitemgroup)
{
	t_itemid nameid  = (t_itemid)script_getnum(st, 2);
	uint16   group_id = (uint16)script_getnum(st, 3);

	std::shared_ptr<s_item_group_db> group = itemdb_group.find(group_id);
	if (!group) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	for (const auto& random_pair : group->random) {
		for (const auto& entry_pair : random_pair.second->data) {
			if (entry_pair.second->nameid == nameid) {
				script_pushint(st, entry_pair.second->rate);
				return SCRIPT_CMD_SUCCESS;
			}
		}
	}

	script_pushint(st, 0);
	return SCRIPT_CMD_SUCCESS;
}

/* itemlinkuid("<unique_id>"{, <char_id>})
 * Returns an itemlink string for the inventory item matching the given unique_id.
 * Encodes all instance data (refine, cards, enchantgrade, options) like itemlink().
 * Returns "" if not found.
 */
BUILDIN_FUNC(itemlinkuid)
{
	TBL_PC *sd;
	if (!script_accid2sd(3, sd)) {
		script_pushconststr(st, "");
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_itemlinkuid: invalid unique_id \"%s\"\n", uid_str);
		script_pushconststr(st, "");
		return SCRIPT_CMD_FAILURE;
	}

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		std::string link = item_db.create_item_link(*it);
		script_pushstrcopy(st, link.c_str());
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushconststr(st, "");
	return SCRIPT_CMD_SUCCESS;
}

/* getuidlist("<unique_id>"{, <char_id>})
 * Finds an item in the player's inventory by its unique_id (as string).
 * Populates @itembyuid_* scalar variables with all fields of the item.
 * Returns 1 if found, 0 if not found.
 */
BUILDIN_FUNC(getuidlist)
{
	TBL_PC *sd;
	if (!script_accid2sd(3, sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_getuidlist: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		setd_sub_num(st, nullptr, ".@itembyuid_nameid", 0, it->nameid, nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_idx",    0, i,           nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_amount", 0, it->amount,  nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_equip",  0, it->equip,   nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_refine", 0, it->refine,  nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_identify",    0, it->identify,    nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_attribute",   0, it->attribute,   nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_expire",      0, it->expire_time, nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_bound",       0, it->bound,       nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_enchantgrade",0, it->enchantgrade,nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_tradable",    0, pc_can_trade_item(sd, i), nullptr);
		setd_sub_num(st, nullptr, ".@itembyuid_favorite",    0, it->favorite,    nullptr);
		for (int32 k = 0; k < MAX_SLOTS; k++) {
			char var[NAME_LENGTH];
			sprintf(var, ".@itembyuid_card%d", k + 1);
			setd_sub_num(st, nullptr, var, 0, it->card[k], nullptr);
		}
		for (int32 k = 0; k < MAX_ITEM_RDM_OPT; k++) {
			char var[50];
			sprintf(var, ".@itembyuid_option_id%d", k + 1);
			setd_sub_num(st, nullptr, var, 0, it->option[k].id, nullptr);
			sprintf(var, ".@itembyuid_option_value%d", k + 1);
			setd_sub_num(st, nullptr, var, 0, it->option[k].value, nullptr);
			sprintf(var, ".@itembyuid_option_parameter%d", k + 1);
			setd_sub_num(st, nullptr, var, 0, it->option[k].param, nullptr);
		}

		// Static DB fields
		std::shared_ptr<item_data> id = item_db.find(it->nameid);
		if (id) {
			setd_sub_num(st, nullptr, ".@itembyuid_type",        0, id->type,         nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_subtype",     0, id->subtype,       nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_position",    0, id->equip,         nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_slot",        0, id->slots,         nullptr);
			if (id->type == IT_WEAPON)
				setd_sub_num(st, nullptr, ".@itembyuid_weaponlevel", 0, id->weapon_level, nullptr);
			if (id->type == IT_ARMOR)
				setd_sub_num(st, nullptr, ".@itembyuid_armorlevel",  0, id->armor_level,  nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_equiplvlmin", 0, id->elv,           nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_equiplvlmax", 0, id->elvmax,        nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_weight",      0, id->weight,        nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_atk",         0, id->atk,           nullptr);
			setd_sub_num(st, nullptr, ".@itembyuid_def",         0, id->def,           nullptr);
#ifdef RENEWAL
			setd_sub_num(st, nullptr, ".@itembyuid_matk",        0, id->matk,          nullptr);
#endif
		}

		script_pushint(st, 1);
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushint(st, 0);
	return SCRIPT_CMD_SUCCESS;
}

/* arraypush <array>, <value1>{, <value2>...}
 * Appends one or more values at the end of an array.
 */
BUILDIN_FUNC(arraypush)
{
	struct script_data *data = script_getdata(st, 2);
	if (!data_isreference(data)) {
		ShowError("script:arraypush: not a variable\n");
		script_reportdata(data);
		st->state = END;
		return SCRIPT_CMD_FAILURE;
	}

	const char* name = reference_getname(data);
	struct reg_db *ref = reference_getref(data);
	int32 id = reference_getid(data);
	map_session_data* sd = nullptr;

	if (not_server_variable(*name) && !script_rid2sd(sd))
		return SCRIPT_CMD_FAILURE;

	uint32 idx = script_array_highest_key(st, sd, name, ref);

	if (is_string_variable(name)) {
		for (int32 i = 3; i <= script_lastdata(st) && idx < SCRIPT_MAX_ARRAYSIZE; i++, idx++)
			set_reg_str(st, sd, reference_uid(id, idx), name, script_getstr(st, i), ref);
	} else {
		for (int32 i = 3; i <= script_lastdata(st) && idx < SCRIPT_MAX_ARRAYSIZE; i++, idx++)
			set_reg_num(st, sd, reference_uid(id, idx), name, script_getnum64(st, i), ref);
	}
	return SCRIPT_CMD_SUCCESS;
}

/* arraypop <array>
 * Removes the last element of an array and returns its value.
 * Returns 0 or "" if the array is empty.
 */
BUILDIN_FUNC(arraypop)
{
	struct script_data *data = script_getdata(st, 2);
	if (!data_isreference(data)) {
		ShowError("script:arraypop: not a variable\n");
		script_reportdata(data);
		st->state = END;
		return SCRIPT_CMD_FAILURE;
	}

	const char* name = reference_getname(data);
	struct reg_db *ref = reference_getref(data);
	int32 id = reference_getid(data);
	map_session_data* sd = nullptr;

	if (not_server_variable(*name) && !script_rid2sd(sd))
		return SCRIPT_CMD_FAILURE;

	uint32 size = script_array_highest_key(st, sd, name, ref);
	if (size == 0) {
		if (is_string_variable(name))
			script_pushconststr(st, "");
		else
			script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	uint32 last = size - 1;
	int64 uid = reference_uid(id, last);

	if (is_string_variable(name)) {
		const char* val = get_val2_str(st, uid, ref);
		script_pushstrcopy(st, val);
		script_removetop(st, -2, -1);
		set_reg_str(st, sd, uid, name, "", ref);
	} else {
		int64 val = get_val2_num(st, uid, ref);
		script_removetop(st, -1, 0);
		script_pushint(st, val);
		set_reg_num(st, sd, uid, name, 0, ref);
	}
	return SCRIPT_CMD_SUCCESS;
}

/* getiteminfobyuid("<unique_id>", <type>{, <char_id>})
 * Returns a single field from the inventory item matching the given unique_id.
 * Use INVITEMINFO_* constants for <type>.
 * Returns -1 if the item is not found or the type is invalid.
 */
BUILDIN_FUNC(getiteminfobyuid)
{
	TBL_PC *sd;
	if (!script_accid2sd(4, sd)) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_getiteminfobyuid: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, -1);
		return SCRIPT_CMD_FAILURE;
	}

	int32 type = script_getnum(st, 3);

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		switch ((e_inviteminfo)type) {
			case INVITEMINFO_NAMEID:       script_pushint(st, it->nameid); break;
			case INVITEMINFO_IDX:          script_pushint(st, i); break;
			case INVITEMINFO_AMOUNT:       script_pushint(st, it->amount); break;
			case INVITEMINFO_EQUIP:        script_pushint(st, it->equip); break;
			case INVITEMINFO_REFINE:       script_pushint(st, it->refine); break;
			case INVITEMINFO_IDENTIFY:     script_pushint(st, it->identify); break;
			case INVITEMINFO_ATTRIBUTE:    script_pushint(st, it->attribute); break;
			case INVITEMINFO_EXPIRE:       script_pushint(st, it->expire_time); break;
			case INVITEMINFO_BOUND:        script_pushint(st, it->bound); break;
			case INVITEMINFO_ENCHANTGRADE: script_pushint(st, it->enchantgrade); break;
			case INVITEMINFO_TRADABLE:     script_pushint(st, pc_can_trade_item(sd, i)); break;
			case INVITEMINFO_FAVORITE:     script_pushint(st, it->favorite); break;
			case INVITEMINFO_CARD1:        script_pushint(st, it->card[0]); break;
			case INVITEMINFO_CARD2:        script_pushint(st, it->card[1]); break;
			case INVITEMINFO_CARD3:        script_pushint(st, it->card[2]); break;
			case INVITEMINFO_CARD4:        script_pushint(st, it->card[3]); break;
			case INVITEMINFO_OPTION_ID1:    script_pushint(st, it->option[0].id); break;
			case INVITEMINFO_OPTION_VALUE1: script_pushint(st, it->option[0].value); break;
			case INVITEMINFO_OPTION_PARAM1: script_pushint(st, it->option[0].param); break;
			case INVITEMINFO_OPTION_ID2:    script_pushint(st, it->option[1].id); break;
			case INVITEMINFO_OPTION_VALUE2: script_pushint(st, it->option[1].value); break;
			case INVITEMINFO_OPTION_PARAM2: script_pushint(st, it->option[1].param); break;
			case INVITEMINFO_OPTION_ID3:    script_pushint(st, it->option[2].id); break;
			case INVITEMINFO_OPTION_VALUE3: script_pushint(st, it->option[2].value); break;
			case INVITEMINFO_OPTION_PARAM3: script_pushint(st, it->option[2].param); break;
			case INVITEMINFO_OPTION_ID4:    script_pushint(st, it->option[3].id); break;
			case INVITEMINFO_OPTION_VALUE4: script_pushint(st, it->option[3].value); break;
			case INVITEMINFO_OPTION_PARAM4: script_pushint(st, it->option[3].param); break;
			case INVITEMINFO_OPTION_ID5:    script_pushint(st, it->option[4].id); break;
			case INVITEMINFO_OPTION_VALUE5: script_pushint(st, it->option[4].value); break;
			case INVITEMINFO_OPTION_PARAM5: script_pushint(st, it->option[4].param); break;
			default:
				ShowError("buildin_getiteminfobyuid: unknown type %d\n", type);
				script_pushint(st, -1);
				return SCRIPT_CMD_FAILURE;
		}
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushint(st, -1);
	return SCRIPT_CMD_SUCCESS;
}

/* alteritem("<unique_id>", <INVITEMINFO_*>, <value>{, <char_id>})
 * Modifies a single field of an inventory item identified by its unique_id.
 * Uses INVITEMINFO_* constants to select the field.
 * Returns 1 on success, 0 if uid not found, -1 if field is not modifiable.
 */
BUILDIN_FUNC(alteritem)
{
	TBL_PC *sd;
	if (!script_accid2sd(5, sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_alteritem: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	e_inviteminfo type = (e_inviteminfo)script_getnum(st, 3);
	int64 value = script_getnum(st, 4);

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		uint32 ep = it->equip;

		switch (type) {
			case INVITEMINFO_REFINE:       it->refine       = (char)cap_value(value, 0, MAX_REFINE); break;
			case INVITEMINFO_IDENTIFY:     it->identify     = (char)cap_value(value, 0, 1);          break;
			case INVITEMINFO_ATTRIBUTE:    it->attribute    = (char)cap_value(value, 0, 1);          break;
			case INVITEMINFO_BOUND:        it->bound        = (char)cap_value(value, 0, 4);          break;
			case INVITEMINFO_ENCHANTGRADE: it->enchantgrade = (uint8)cap_value(value, 0, 4);         break;
			case INVITEMINFO_FAVORITE:     it->favorite     = (char)cap_value(value, 0, 1);          break;
			case INVITEMINFO_CARD1:        it->card[0]      = (t_itemid)value; break;
			case INVITEMINFO_CARD2:        it->card[1]      = (t_itemid)value; break;
			case INVITEMINFO_CARD3:        it->card[2]      = (t_itemid)value; break;
			case INVITEMINFO_CARD4:        it->card[3]      = (t_itemid)value; break;
			case INVITEMINFO_OPTION_ID1:    it->option[0].id    = (int16)value; break;
			case INVITEMINFO_OPTION_VALUE1: it->option[0].value = (int16)value; break;
			case INVITEMINFO_OPTION_PARAM1: it->option[0].param = (char)value;  break;
			case INVITEMINFO_OPTION_ID2:    it->option[1].id    = (int16)value; break;
			case INVITEMINFO_OPTION_VALUE2: it->option[1].value = (int16)value; break;
			case INVITEMINFO_OPTION_PARAM2: it->option[1].param = (char)value;  break;
			case INVITEMINFO_OPTION_ID3:    it->option[2].id    = (int16)value; break;
			case INVITEMINFO_OPTION_VALUE3: it->option[2].value = (int16)value; break;
			case INVITEMINFO_OPTION_PARAM3: it->option[2].param = (char)value;  break;
			case INVITEMINFO_OPTION_ID4:    it->option[3].id    = (int16)value; break;
			case INVITEMINFO_OPTION_VALUE4: it->option[3].value = (int16)value; break;
			case INVITEMINFO_OPTION_PARAM4: it->option[3].param = (char)value;  break;
			case INVITEMINFO_OPTION_ID5:    it->option[4].id    = (int16)value; break;
			case INVITEMINFO_OPTION_VALUE5: it->option[4].value = (int16)value; break;
			case INVITEMINFO_OPTION_PARAM5: it->option[4].param = (char)value;  break;
			default:
				script_pushint(st, -1);
				return SCRIPT_CMD_SUCCESS;
		}

		log_pick_pc(sd, LOG_TYPE_SCRIPT, 1, it);
		clif_equiplist(sd);
		if (ep) {
			// Une carte ou une option remplacee laisserait son autobonus en place
			pc_deleteautobonus_at(*sd, ep);
			status_calc_pc(sd, SCO_FORCE);
		}

		script_pushint(st, 1);
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushint(st, 0);
	return SCRIPT_CMD_SUCCESS;
}

/* equipuid("<unique_id>"{, <char_id>})
 * Equips an item from the player's inventory identified by its unique_id (as string).
 * Returns 1 on success, 0 if not found, -1 if equip failed.
 */
BUILDIN_FUNC(equipuid)
{
	TBL_PC *sd;
	if (!script_accid2sd(3, sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_equipuid: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		std::shared_ptr<item_data> id = item_db.find(it->nameid);
		if (!id) {
			script_pushint(st, -1);
			return SCRIPT_CMD_SUCCESS;
		}

		script_pushint(st, pc_equipitem(sd, i, id->equip) ? 1 : -1);
		return SCRIPT_CMD_SUCCESS;
	}

	script_pushint(st, 0);
	return SCRIPT_CMD_SUCCESS;
}

/*==========================================
 * Sum of the refine levels of every equipped item. [Stingor]
 * Each inventory index is counted at most once, so two-handed weapons
 * (taking both HAND_L and HAND_R) and multi-slot headgears are not
 * double-counted.
 * getallrefine({<char_id>})
 * return: total refine across all equipped items (0 if nothing equipped)
 *------------------------------------------*/
BUILDIN_FUNC(getallrefine)
{
	TBL_PC *sd;

	if (!script_charid2sd(2, sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	int32 total = 0;
	int16 seen[EQI_MAX];
	int32 seen_count = 0;

	for (int32 slot = 0; slot < EQI_MAX; slot++) {
		int32 idx = pc_checkequip(sd, equip_bitmask[slot]);
		if (idx < 0)
			continue;

		bool already = false;
		for (int32 k = 0; k < seen_count; k++) {
			if (seen[k] == idx) { already = true; break; }
		}
		if (already)
			continue;

		seen[seen_count++] = (int16)idx;
		total += sd->inventory.u.items_inventory[idx].refine;
	}

	script_pushint(st, total);
	return SCRIPT_CMD_SUCCESS;
}

/* delitembyuid("<unique_id>"{, <char_id>})
 * Deletes an item from the player's inventory identified by its unique_id (as string).
 * Returns nothing. Logs an error if the item is not found.
 */
BUILDIN_FUNC(delitembyuid)
{
	TBL_PC *sd;
	if (!script_accid2sd(3, sd)) {
		st->state = END;
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_delitembyuid: invalid unique_id \"%s\"\n", uid_str);
		return SCRIPT_CMD_FAILURE;
	}

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0)
			continue;
		if (it->unique_id == uid) {
			pc_delitem(sd, i, it->amount, 0, 0, LOG_TYPE_SCRIPT);
			return SCRIPT_CMD_SUCCESS;
		}
	}

	ShowError("buildin_delitembyuid: item with unique_id \"%s\" not found in inventory of player '%s'\n",
		uid_str, sd->status.name);
	return SCRIPT_CMD_FAILURE;
}

/**
 * mobismvp(<mob_id>) -> 1 if BOSSTYPE_MVP, 0 otherwise
 * mobisboss(<mob_id>) -> 1 if BOSSTYPE_MINIBOSS, 0 otherwise
 */
BUILDIN_FUNC(mobismvp)
{
	uint16 mob_id = script_getnum(st, 2);
	std::shared_ptr<s_mob_db> mob = mob_db.find(mob_id);
	script_pushint(st, mob != nullptr && mob->get_bosstype() == BOSSTYPE_MVP ? 1 : 0);
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(mobisboss)
{
	uint16 mob_id = script_getnum(st, 2);
	std::shared_ptr<s_mob_db> mob = mob_db.find(mob_id);
	script_pushint(st, mob != nullptr && mob->get_bosstype() == BOSSTYPE_MINIBOSS ? 1 : 0);
	return SCRIPT_CMD_SUCCESS;
}

/**
 * getmvprespawn(<mob_id>{,"<map>"}{, <spawnx_var>, <spawny_var>, <map_var$>, <killer_var$>, <killtime_var>{, <tombx_var>, <tomby_var>}})
 *   Returns seconds remaining before the MVP respawns, or -1 if not tracked.
 *   Negative values (other than -1) mean the tick is past but mob not yet appeared.
 *   Optional output variables: spawn X, spawn Y, map name, killer name, Unix kill time,
 *   tomb X (where MVP died), tomb Y (where MVP died).
 *
 *   The cache is keyed on (mob_id, map): several MVPs live on more than one map.
 *   The optional map name selects one of them; it is told apart from an output
 *   variable because output variables are references and a map name is a plain
 *   string. WITHOUT it, the MOST RECENT kill of that mob_id is returned, which is
 *   exactly the pre-existing behaviour, so no caller has to change.
 *
 * Example:
 *   .@secs = getmvprespawn(1511, .@x, .@y, .@map$, .@killer$, .@when, .@tx, .@ty);
 *   .@secs = getmvprespawn(1785, "ra_san05");   // Atroce, that map only
 *   if (.@secs < 0) mes "Baphomet est en vie.";
 *   else mes "Respawn dans " + .@secs + "s, tombe en (" + .@tx + "," + .@ty + ") sur " + .@map$;
 */
BUILDIN_FUNC(getmvprespawn)
{
	int32 mob_id = script_getnum(st, 2);

	// An optional map name may sit right after the mob id. Output variables are
	// always references, so a non-reference argument here can only be the map.
	int32 out_base = 3;
	const s_mvp_respawn_info* found = nullptr;

	if (script_hasdata(st, 3) && !data_isreference(script_getdata(st, 3))) {
		const char* mapname = script_getstr(st, 3);
		out_base = 4;
		int16 mapid = (int16)map_mapname2mapid(mapname);
		if (mapid >= 0) {
			auto it = mvp_respawn_cache.find(s_mvp_respawn_key((uint16)mob_id, mapid));
			if (it != mvp_respawn_cache.end())
				found = &it->second;
		}
	} else {
		// No map given: the most recent kill of that mob_id wins.
		for (const auto& pair : mvp_respawn_cache) {
			if (pair.first.first != (uint16)mob_id)
				continue;
			if (found == nullptr || pair.second.kill_time > found->kill_time)
				found = &pair.second;
		}
	}

	if (found == nullptr) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	const s_mvp_respawn_info& info = *found;
	int64 remsecs = (int64)(DIFF_TICK(info.respawn_tick, gettick())) / 1000;
	script_pushint(st, (int32)remsecs);

	// Fill optional output variables (same pattern as query_sql)
	if (script_hasdata(st, out_base)) {
		map_session_data* sd = nullptr;
		struct script_data* data;
		const char* varname;

		auto fill_int = [&](int arg, int64 val) {
			if (!script_hasdata(st, arg)) return;
			data = script_getdata(st, arg);
			if (!data_isreference(data)) return;
			varname = reference_getname(data);
			if (not_server_variable(*varname) && sd == nullptr) script_rid2sd(sd);
			setd_sub_num(st, sd, varname, 0, val, reference_getref(data));
		};
		auto fill_str = [&](int arg, const char* val) {
			if (!script_hasdata(st, arg)) return;
			data = script_getdata(st, arg);
			if (!data_isreference(data)) return;
			varname = reference_getname(data);
			if (not_server_variable(*varname) && sd == nullptr) script_rid2sd(sd);
			setd_sub_str(st, sd, varname, 0, val, reference_getref(data));
		};

		fill_int(out_base + 0, info.spawn_x);
		fill_int(out_base + 1, info.spawn_y);
		fill_str(out_base + 2, info.mapid >= 0 ? map[info.mapid].name : "");
		fill_str(out_base + 3, info.killer_name);
		fill_int(out_base + 4, info.kill_time);
		fill_int(out_base + 5, info.tomb_x);
		fill_int(out_base + 6, info.tomb_y);
	}
	return SCRIPT_CMD_SUCCESS;
}

/**
 * getallmvprespawn(<mobid_var>, <remsecs_var>, <spawnx_var>, <spawny_var>,
 *                  <map_var$>, <killer_var$>, <killtime_var>)
 *   Returns number of tracked dead MVPs and fills arrays with respawn info.
 *   ONE ROW PER (mob_id, map): an MVP that lives on several maps yields several
 *   rows, distinguished by <map_var$>.
 *   Variable scope follows the query_sql convention (.@ local, @ account-temp, etc.).
 *
 * Example:
 *   .@n = getallmvprespawn(.@id, .@secs, .@x, .@y, .@map$, .@killer$, .@when);
 *   for (.@i = 0; .@i < .@n; .@i++) {
 *       mes getmonsterinfo(.@id[.@i], MOB_NAME) + " : dans " + .@secs[.@i] + "s";
 *       mes "  " + .@map$[.@i] + " (" + .@x[.@i] + "," + .@y[.@i] + ") tue par " + .@killer$[.@i];
 *   }
 */
BUILDIN_FUNC(getallmvprespawn)
{
	// Validate all 7 output variable arguments
	map_session_data* sd = nullptr;
	for (int arg = 2; arg <= 8; arg++) {
		struct script_data* data = script_getdata(st, arg);
		if (!data_isreference(data)) {
			ShowError("buildin_getallmvprespawn: argument %d is not a variable\n", arg - 1);
			script_reportdata(data);
			st->state = END;
			return SCRIPT_CMD_FAILURE;
		}
		const char* name = reference_getname(data);
		if (not_server_variable(*name) && sd == nullptr) {
			if (!script_rid2sd(sd)) {
				ShowError("buildin_getallmvprespawn: player variable '%s' requires attached player\n", name);
				st->state = END;
				return SCRIPT_CMD_FAILURE;
			}
		}
	}

	t_tick now = gettick();
	int32 count = 0;

	for (const auto& pair : mvp_respawn_cache) {
		const s_mvp_respawn_info& info = pair.second;
		int64 remsecs = (int64)(DIFF_TICK(info.respawn_tick, now)) / 1000;
		const char* mapname = (info.mapid >= 0) ? map[info.mapid].name : "";

		auto set_i = [&](int arg, int64 val) {
			struct script_data* data = script_getdata(st, arg);
			setd_sub_num(st, sd, reference_getname(data), count, val, reference_getref(data));
		};
		auto set_s = [&](int arg, const char* val) {
			struct script_data* data = script_getdata(st, arg);
			setd_sub_str(st, sd, reference_getname(data), count, val, reference_getref(data));
		};

		set_i(2, info.mob_id);
		set_i(3, remsecs);
		set_i(4, info.spawn_x);
		set_i(5, info.spawn_y);
		set_s(6, mapname);
		set_s(7, info.killer_name);
		set_i(8, info.kill_time);
		count++;
	}

	script_pushint(st, count);
	return SCRIPT_CMD_SUCCESS;
}

/* getitemtype(<item_id|"item_name">) -> item type (IT_*), or -1 if unknown.
 * Raccourci direct pour getiteminfo(<id>, ITEMINFO_TYPE).
 * Accepte un ID numérique ou un nom (AegisName).
 */
BUILDIN_FUNC(getitemtype)
{
	std::shared_ptr<item_data> i_data;

	if (script_isstring(st, 2))
		i_data = item_db.searchname(script_getstr(st, 2));
	else
		i_data = item_db.find(script_getnum(st, 2));

	script_pushint(st, i_data != nullptr ? (int32)i_data->type : -1);
	return SCRIPT_CMD_SUCCESS;
}

/* addtempnpc "map", x, y, sprite, "name"{, dir} -> gid (0 = failure)
 * Spawns at a random walkable cell 3-4 cells away from (x,y), not on the exact spot.
 * dir: 0=N 1=NW 2=W 3=SW 4=S(default) 5=SE 6=E 7=NE */
BUILDIN_FUNC(addtempnpc)
{
	const char* mapname   = script_getstr(st, 2);
	int16 x               = (int16)script_getnum(st, 3);
	int16 y               = (int16)script_getnum(st, 4);
	short sprite          = (short)script_getnum(st, 5);
	const char* disp_name = script_getstr(st, 6);
	uint8 dir             = script_hasdata(st, 7) ? (uint8)script_getnum(st, 7) : (uint8)DIR_SOUTH;

	int16 m = map_mapname2mapid(mapname);
	if (m < 0) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	// Find a walkable cell offset 3-4 cells away (avoid spawning on tomb/mob position)
	struct map_data* mapdata = map_getmapdata(m);
	int16 fx = x, fy = y;
	for (int attempt = 0; attempt < 30; attempt++) {
		int dx = (rand() % 9) - 4;  // -4 to +4
		int dy = (rand() % 9) - 4;
		if (std::abs(dx) + std::abs(dy) < 3)  // minimum Manhattan distance of 3
			continue;
		int16 nx = x + (int16)dx;
		int16 ny = y + (int16)dy;
		if (nx < 0 || ny < 0 || nx >= mapdata->xs || ny >= mapdata->ys)
			continue;
		if (map_getcell(m, nx, ny, CELL_CHKPASS)) {
			fx = nx;
			fy = ny;
			break;
		}
	}

	int gid = npc_create_temp_npc(m, fx, fy, sprite, disp_name, dir);
	script_pushint(st, gid);
	return SCRIPT_CMD_SUCCESS;
}

/* removetempnpc gid -> 1 on success, 0 if not found */
BUILDIN_FUNC(removetempnpc)
{
	int gid = script_getnum(st, 2);
	block_list* bl = map_id2bl(gid);
	if (!bl || bl->type != BL_NPC) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}
	npc_unload((npc_data*)bl, true);
	script_pushint(st, 1);
	return SCRIPT_CMD_SUCCESS;
}

/* getmobxy(mob_id, "map", .@x, .@y) -> 1 if a live mob of that id is on the map (x,y set), else 0
 * Matches on the real md->mob_id (not the view sprite), reads the actual current coordinates. */
BUILDIN_FUNC(getmobxy)
{
	int32 mob_id        = script_getnum(st, 2);
	const char* mapname = script_getstr(st, 3);
	int16 m = map_mapname2mapid(mapname);
	if (m < 0) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	int16 fx = 0, fy = 0;
	bool found = false;
	struct s_mapiterator* iter = mapit_geteachmob();
	for (block_list* bl = (block_list*)mapit_first(iter); mapit_exists(iter); bl = (block_list*)mapit_next(iter)) {
		if (bl->m != m)
			continue;
		mob_data* md = (mob_data*)bl;
		if (md->mob_id != mob_id)
			continue;
		fx = md->x;
		fy = md->y;
		found = true;
		break;
	}
	mapit_free(iter);

	// Fill output vars .@x (arg 4) and .@y (arg 5)
	map_session_data* sd = nullptr;
	struct script_data* data;
	const char* varname;
	auto fill_int = [&](int arg, int64 val) {
		if (!script_hasdata(st, arg)) return;
		data = script_getdata(st, arg);
		if (!data_isreference(data)) return;
		varname = reference_getname(data);
		if (not_server_variable(*varname) && sd == nullptr) script_rid2sd(sd);
		setd_sub_num(st, sd, varname, 0, val, reference_getref(data));
	};
	fill_int(4, fx);
	fill_int(5, fy);

	script_pushint(st, found ? 1 : 0);
	return SCRIPT_CMD_SUCCESS;
}

/* refineitem("<unique_id>", <goal>{, <char_id>})
 * Refine the inventory item identified by its unique_id until it reaches the
 * <goal> refine level. <goal> is capped between 1 and MAX_REFINE.
 * Refine chances and breaking rate come from the refine database (refine_db) —
 * so "safe" levels (100% chance) always succeed, and only the levels above the
 * safe limit can fail / destroy the item. The progression stops as soon as the
 * goal is reached, the item breaks, or a non-breaking failure occurs.
 * Returns:
 *    1 : the item reached the goal refine level (already at it counts too)
 *   -1 : the item was destroyed while refining
 *    0 : the goal was not reached (a failure stopped it before the goal), or
 *        the item could not be refined (not found, no_refine, broken).
 */
BUILDIN_FUNC(refineitem)
{
	TBL_PC *sd;
	if (!script_accid2sd(4, sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_refineitem: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, 0);
		return SCRIPT_CMD_FAILURE;
	}

	int32 goal = cap_value(script_getnum(st, 3), 1, MAX_REFINE);

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *item = &sd->inventory.u.items_inventory[i];
		if (item->nameid == 0 || item->unique_id != uid)
			continue;

		struct item_data *id = sd->inventory_data[i];

		// Item must exist, be refinable and not broken
		if (id == nullptr || id->flag.no_refine || item->attribute) {
			script_pushint(st, 0);
			return SCRIPT_CMD_SUCCESS;
		}

		// Already at or above the requested refine level -> nothing to do
		if (item->refine >= goal) {
			script_pushint(st, 1);
			return SCRIPT_CMD_SUCCESS;
		}

		// Refine one level at a time until the goal is reached, the item
		// breaks, or a non-breaking failure stops the progression.
		while (item->refine < goal) {
			std::shared_ptr<s_refine_level_info> info = refine_db.findLevelInfo(*id, *item);
			if (info == nullptr || info->costs.empty())
				break;

			std::shared_ptr<s_refine_cost> cost = util::umap_find(info->costs, (uint16)REFINE_COST_NORMAL);
			if (cost == nullptr)
				break;

			log_pick_pc(sd, LOG_TYPE_SCRIPT, -1, item);

			// chance is out of 10000 — safe levels are 10000 (always succeed)
			if (cost->chance >= (rnd() % 10000)) {
				// Success
				item->refine = cap_value(item->refine + 1, 0, MAX_REFINE);
				log_pick_pc(sd, LOG_TYPE_SCRIPT, 1, item);
				if (id->type == IT_WEAPON)
					achievement_update_objective(sd, AG_ENCHANT_SUCCESS, 2, id->weapon_level, item->refine);
			} else {
				// Failure beyond the safe level
				achievement_update_objective(sd, AG_ENCHANT_FAIL, 1, 1);

				// The item breaks and is destroyed — pc_delitem unequips,
				// recalculates the status and refreshes the client by itself.
				if (cost->breaking_rate > 0 && (rnd() % 10000) < cost->breaking_rate) {
					clif_refine(*sd, i, ITEMREFINING_FAILURE);
					clif_delitem(*sd, i, 1, 3);
					pc_delitem(sd, i, 1, 0, 2, LOG_TYPE_SCRIPT);
					clif_misceffect(*sd, NOTIFYEFFECT_REFINE_FAILURE);
					script_pushint(st, -1);
					return SCRIPT_CMD_SUCCESS;
				}

				// Stop on the first failure that did not destroy the item
				break;
			}
		}

		bool reached = (item->refine >= goal);

		// Show the result and refresh the client / equip bonuses
		clif_misceffect(*sd, reached ? NOTIFYEFFECT_REFINE_SUCCESS : NOTIFYEFFECT_REFINE_FAILURE);
		clif_refine(*sd, i, reached ? ITEMREFINING_SUCCESS : ITEMREFINING_FAILURE2);
		clif_delitem(*sd, i, 1, 3);
		clif_additem(sd, i, 1, 0);
		clif_equiplist(sd);
		if (item->equip)
			status_calc_pc(sd, SCO_FORCE);

		script_pushint(st, reached ? 1 : 0);
		return SCRIPT_CMD_SUCCESS;
	}

	// unique_id not found in the inventory
	script_pushint(st, 0);
	return SCRIPT_CMD_SUCCESS;
}

/* getrefineuid("<unique_id>"{, <char_id>})
 * Returns the refine level of the inventory item identified by its unique_id
 * (passed as a string, since unique IDs are 64-bit values).
 * Returns -1 if the unique_id is not found in the player's inventory.
 */
BUILDIN_FUNC(getrefineuid)
{
	TBL_PC *sd;
	if (!script_accid2sd(3, sd)) {
		script_pushint(st, -1);
		return SCRIPT_CMD_SUCCESS;
	}

	const char* uid_str = script_getstr(st, 2);
	uint64 uid = (uint64)strtoull(uid_str, nullptr, 10);
	if (uid == 0) {
		ShowError("buildin_getrefineuid: invalid unique_id \"%s\"\n", uid_str);
		script_pushint(st, -1);
		return SCRIPT_CMD_FAILURE;
	}

	for (int32 i = 0; i < MAX_INVENTORY; i++) {
		struct item *it = &sd->inventory.u.items_inventory[i];
		if (it->nameid == 0 || it->unique_id != uid)
			continue;

		script_pushint(st, it->refine);
		return SCRIPT_CMD_SUCCESS;
	}

	// unique_id not found in the inventory
	script_pushint(st, -1);
	return SCRIPT_CMD_SUCCESS;
}

/* restartnpc;
 * Restarts the current NPC script from the very beginning, exactly as a "goto"
 * to a label placed at the top of the NPC would. Position 0 is the entry point
 * where execution starts when the NPC is clicked.
 * Scope (.@) variables are NOT cleared - this is a jump, not a fresh click.
 * Beware of infinite loops: guard the call behind a condition, like any goto.
 */
BUILDIN_FUNC(restartnpc)
{
	st->pos = 0;      // position 0 = the NPC's entry point
	st->state = GOTO; // resume execution there
	return SCRIPT_CMD_SUCCESS;
}

/* moonclient_discord_relay_all("<msg>"{, <rich_state>, "<user_id>", "<name>", "<avatar>", "<text>", <flags>});
 * Sends a pre-formatted Discord relay message (ZC_MOONLIGHT_DISCORD_MSG, 0x0F08)
 * to all players currently on the gonryun map.  The client shows it
 * if the player's Discord checkbox is ON, silently drops it otherwise.
 * Called from moonbot.npc's OnTimer3000 after draining the discord_relay SQL table.
 *
 * [Stingor] Les arguments facultatifs sont les colonnes rich_* de discord_relay :
 * rich_state (0 aucun riche, 1 ce morceau porte le riche, 2 morceau déjà
 * couvert), l'identifiant Discord de l'auteur EN CHAÎNE (il dépasse un entier de
 * script), son nom, le chemin de son avatar, le message entier, et les drapeaux
 * (1 : l'auteur est un bot). Un message qui a une forme riche part en
 * ZC_MOONLIGHT_DISCORD_RICH (0x0F3C) à la place de 0x0F08. Appelée
 * avec le seul message, elle fait exactement ce qu'elle faisait avant.
 */
BUILDIN_FUNC(moonclient_discord_relay_all)
{
	const char* msg = script_getstr(st, 2);
	if (msg && *msg) {
		e_discord_rich_state rich_state = DISCORD_RICH_NONE;
		if (script_hasdata(st, 3)) {
			const int32 state = script_getnum(st, 3);
			if (state == DISCORD_RICH_CARRIER || state == DISCORD_RICH_COVERED)
				rich_state = static_cast<e_discord_rich_state>(state);
		}

		s_discord_rich rich;
		if (script_hasdata(st, 4))
			rich.user_id = strtoull(script_getstr(st, 4), nullptr, 10);
		if (script_hasdata(st, 5))
			rich.name = script_getstr(st, 5);
		if (script_hasdata(st, 6))
			rich.avatar = script_getstr(st, 6);
		if (script_hasdata(st, 7))
			rich.text = script_getstr(st, 7);
		if (script_hasdata(st, 8))
			rich.flags = static_cast<uint8>(script_getnum(st, 8));

		// Un porteur sans texte riche ne couvrirait rien : ses morceaux suivants
		// (état 2) seraient sautés pour rien. Une base incohérente relaie alors
		// en 0x0F08 à tous.
		if (rich_state == DISCORD_RICH_CARRIER && (rich.text == nullptr || rich.text[0] == '\0'))
			rich_state = DISCORD_RICH_NONE;

		clif_moonclient_discord_msg_all(msg, rich_state, &rich);
	}
	script_pushint(st, 1);
	return SCRIPT_CMD_SUCCESS;
}

/* ════════════════════════════════════════════════════════════════════════════
 * BALISES MOONCLIENT — des LIENS et des IMAGES dans un dialogue NPC
 * ════════════════════════════════════════════════════════════════════════════
 *
 * Le client rend, dans son dialogue NPC, des balises maison : liens vers un
 * monstre / un objet / une recette, sprites de monstres, images. Les fonctions
 * ci-dessous les COMPOSENT — un script n'a donc ni à connaître leur syntaxe, ni à
 * aller chercher le nom d'un monstre.
 *
 *   mes "Méfie-toi de " + mobtag(1002) + " en chemin.";
 *   mes mobsprite(1039) + " Baphomet garde l'entrée.";
 *   mes "Il te faut " + itemtag(501) + " et la " + crafttag(970) + ".";
 *   mes imgtag("https://moonlight-ro.com/img/event.png");
 *
 * Seul moonclient parle au serveur, et il les rend toutes : un script n'a pas de
 * version de repli à écrire.
 */

/* mobtag(<mob_id>{,"<nom>"}) -> "<MOBL>id:rang:nom</MOBL>"
 * Un lien vers la FICHE d'un monstre. Clic gauche = sa fiche, clic droit = le
 * menu, Maj+clic = le lien dans le chat.
 *
 * 🔴 Le nom voyage DANS la balise, et c'est structurel : le client ne sait pas
 * nommer un monstre (il n'a pas mob_db, et le paquet de la fiche ne porte pas le
 * nom). Sans lui, un joueur verrait un numéro — et un client sans le dialogue moderne, qui
 * reçoit le texte dégradé, ne verrait rien du tout.
 * Le nom explicite l'emporte, pour les monstres renommés par un script.
 */
BUILDIN_FUNC(mobtag)
{
	const int32 mob_id = script_getnum(st, 2);
	std::shared_ptr<s_mob_db> mob = mob_db.find(mob_id);
	if (mob == nullptr) {
		ShowError("buildin_mobtag: monstre inconnu %d\n", mob_id);
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	const char* name = script_hasdata(st, 3) ? script_getstr(st, 3) : mob->jname.c_str();
	// Le RANG décide de la pastille affichée ([Mob] / [Boss] / [MVP]).
	const e_mob_bosstype boss = mob->get_bosstype();
	const int32 rank = (boss == BOSSTYPE_MVP) ? 2 : (boss == BOSSTYPE_MINIBOSS ? 1 : 0);

	char buf[CHAT_SIZE_MAX];
	safesnprintf(buf, sizeof(buf), "<MOBL>%d:%d:%s</MOBL>", mob_id, rank, name);
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* itemtag(<item_id>{,"<nom>"}) -> "<ITMR>id:nom</ITMR>"
 * Un lien vers la DESCRIPTION d'un objet — l'objet de BASE, sans refine ni cartes.
 *
 * ⚠ Ce n'est pas `itemlink` (rAthena), qui produit le `<ITEML>` du client : celui-ci
 * est rendu par TOUS les clients, mais le client REFUSE de renvoyer un `<ITEML>`
 * portant un objet absent du sac. Pour parler d'un objet que le joueur n'a pas —
 * le cas d'un NPC qui explique une quête — c'est `itemtag` qu'il faut.
 */
BUILDIN_FUNC(itemtag)
{
	const t_itemid item_id = (t_itemid)script_getnum(st, 2);
	std::shared_ptr<item_data> id = item_db.find(item_id);
	if (id == nullptr) {
		ShowError("buildin_itemtag: objet inconnu %u\n", item_id);
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	const char* name = script_hasdata(st, 3) ? script_getstr(st, 3) : id->ename.c_str();

	char buf[CHAT_SIZE_MAX];
	safesnprintf(buf, sizeof(buf), "<ITMR>%u:%s</ITMR>", item_id, name);
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* crafttag(<item_id>{,"<nom>"}) -> "<CRAF>id:nom</CRAF>"
 * Un lien vers la RECETTE d'un objet : « [Recette: Acid Bottle] », qui ouvre
 * l'Atlas des recettes plutôt que la description.
 *
 * ⚠ Le serveur ne SAIT PAS si l'objet a une recette : la table des recettes est un
 * fichier du client (craft_recipes.yml). C'est donc le client qui tranche — pas
 * de recette, le lien redevient du texte ordinaire.
 */
BUILDIN_FUNC(crafttag)
{
	const t_itemid item_id = (t_itemid)script_getnum(st, 2);
	std::shared_ptr<item_data> id = item_db.find(item_id);
	if (id == nullptr) {
		ShowError("buildin_crafttag: objet inconnu %u\n", item_id);
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	const char* name = script_hasdata(st, 3) ? script_getstr(st, 3) : id->ename.c_str();

	char buf[CHAT_SIZE_MAX];
	safesnprintf(buf, sizeof(buf), "<CRAF>%u:%s</CRAF>", item_id, name);
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* mobsprite(<mob_id>{,<portrait>}) -> "<MOBS>id</MOBS>" ou "<MOBP>id</MOBP>"
 * Le SPRITE animé d'un monstre. Deux formes, deux usages :
 *   portrait = 0 (défaut) : inline, dans le fil du texte, taille d'une vignette —
 *              pour une liste (« <sprite> Poring, inoffensif »).
 *   portrait = 1          : le portrait de la PAGE, grand, dans une colonne à
 *              gauche du texte — pour l'interlocuteur mis en scène.
 * Un seul portrait par page : le dernier posé gagne.
 *
 * ⚠ Le client dessine le sprite qu'il a dans son GRF, par id de CLASSE. Un monstre
 * dont le sprite manque n'affiche rien (et ne réserve pas de place).
 */
BUILDIN_FUNC(mobsprite)
{
	const int32 mob_id = script_getnum(st, 2);
	if (mob_db.find(mob_id) == nullptr) {
		ShowError("buildin_mobsprite: monstre inconnu %d\n", mob_id);
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	const bool portrait = script_hasdata(st, 3) && script_getnum(st, 3) != 0;

	char buf[64];
	safesnprintf(buf, sizeof(buf), portrait ? "<MOBP>%d</MOBP>" : "<MOBS>%d</MOBS>", mob_id);
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* imgtag("<source>"{,<largeur>,<hauteur>}) -> "<IMG>…</IMG>"
 * Une IMAGE dans le dialogue. Deux sources possibles, distinguées par l'écriture :
 *   · un CHEMIN de ressource du client (« data\texture\moon\affiche.bmp ») : rien
 *     ne transite par le réseau, mais l'image doit être livrée par le patcher ;
 *   · une ADRESSE http(s) : publiable sans repatcher personne.
 *
 * 🔴 Les adresses ne se chargent toutes seules que si l'HÔTE est dans la liste
 * autorisée du client (le site Moonlight en fait partie). Ailleurs, le joueur voit
 * un cartouche qui nomme le site et charge d'un clic : aller chercher une image,
 * c'est contacter un serveur, et ce n'est pas au script d'en décider pour lui.
 *
 * Donner largeur et hauteur est recommandé pour une image web : c'est la seule
 * forme dont la mise en page ne bouge pas au moment où l'image arrive.
 */
BUILDIN_FUNC(imgtag)
{
	const char* src = script_getstr(st, 2);
	if (src == nullptr || *src == '\0') {
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	char buf[CHAT_SIZE_MAX];
	if (script_hasdata(st, 4)) {
		const int32 w = script_getnum(st, 3);
		const int32 h = script_getnum(st, 4);
		safesnprintf(buf, sizeof(buf), "<IMG>%d:%d:%s</IMG>", w, h, src);
	} else {
		safesnprintf(buf, sizeof(buf), "<IMG>%s</IMG>", src);
	}
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* settingtag("<clé>","<libellé>") -> "<SETL>clé:libellé</SETL>"
 * Un lien vers une destination du panneau de réglages du client : le clic l'ouvre
 * déjà déplié au bon endroit. Pour les NPC d'aide (« active l'option Objet obtenu »).
 *
 * ⚠ La CLÉ désigne la destination, jamais un numéro de section — un numéro décrit
 * l'ordre d'une version du client. Une clé que le client ne connaît pas laisse le
 * libellé en texte simple, ce qui est le bon échec.
 */
BUILDIN_FUNC(settingtag)
{
	const char* key = script_getstr(st, 2);
	const char* label = script_getstr(st, 3);
	if (key == nullptr || *key == '\0') {
		script_pushstrcopy(st, "");
		return SCRIPT_CMD_FAILURE;
	}
	char buf[CHAT_SIZE_MAX];
	safesnprintf(buf, sizeof(buf), "<SETL>%s:%s</SETL>", key, label ? label : "");
	script_pushstrcopy(st, buf);
	return SCRIPT_CMD_SUCCESS;
}

/* moonclient_style_open {<mode>{,<onglet>}}
 * Ouvre, ferme ou bascule la fenêtre de style du client.
 *   mode : 0 = fermer, 1 = ouvrir (défaut), 2 = basculer.
 *   onglet (moonclient) : l'onglet sur lequel ouvrir — 1 corps, 2 peau,
 *   3 cheveux, 4 coiffe haute, 5 du milieu, 6 basse, 7 cape ; 0 garde celui
 *   du joueur. Il voyage dans le quartet haut du mode : le client lit tout mode
 *   au-delà de 2 comme « basculer ».
 *
 * 🔴 Un styliste dit OUVRIR, pas BASCULER : basculer refermerait la fenêtre que
 * le joueur venait d'ouvrir lui-même par son raccourci. Les deux existent quand
 * même — un PNJ interrupteur a un usage légitime de la bascule.
 *
 * Sans effet sur un client vanilla, qui n'a pas cette fenêtre : le script n'a
 * donc rien à tester avant d'appeler.
 */
// [Stingor] L'ATELIER DU STYLISTE (moonclient) : le PNJ qui exécute ce script
// ouvre pour le joueur attaché, pendant `secondes` (MOONCLIENT_STYLE_ATELIER_DEFAULT_S
// sans valeur, 0 ferme), la validation des teintures d'objets. Le serveur la
// lie à ce PNJ : même carte, à quelques cases, dans le délai. Voir style_layers.hpp.
BUILDIN_FUNC(moonclient_style_atelier)
{
	map_session_data *sd;

	if( !script_rid2sd(sd) )
		return SCRIPT_CMD_SUCCESS;

	const npc_data* nd = map_id2nd(st->oid);
	if( nd == nullptr ){
		ShowError("buildin_moonclient_style_atelier: le script n'est pas porte par un PNJ.\n");
		return SCRIPT_CMD_FAILURE;
	}
	int32 seconds = script_hasdata(st,2) ? script_getnum(st,2) : MOONCLIENT_STYLE_ATELIER_DEFAULT_S;
	if( seconds < 0 )
		seconds = 0;

	style_layers_atelier(*sd, *nd, static_cast<uint32>(seconds));
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(moonclient_style_open)
{
	map_session_data *sd;

	if( !script_rid2sd(sd) )
		return SCRIPT_CMD_SUCCESS;

	int32 mode = script_hasdata(st,2) ? script_getnum(st,2) : 1;
	if( mode < 0 || mode > 2 )
		mode = 1;
	constexpr int32 tab_most = 7;
	constexpr int32 tab_shift = 4;
	const int32 tab = script_hasdata(st,3) ? script_getnum(st,3) : 0;
	if( tab > 0 && tab <= tab_most )
		mode |= tab << tab_shift;

	clif_moonclient_style_open(sd, (uint8)mode);

	return SCRIPT_CMD_SUCCESS;
}

/* ------------------------------------------------------------------------- *
 * Les tablettes de runes [Stingor] (src/map/rune_tablet.hpp)
 *
 * Les opérations rendent un e_rune_result (constantes RUNE_*). Les lectures
 * remplissent des tableaux de portée .@ ; leur taille est la valeur rendue.
 * ------------------------------------------------------------------------- */

static void rune_script_costs(struct script_state* st, const std::vector<s_rune_cost>& cost)
{
	int32 i = 0;
	for (const s_rune_cost& line : cost) {
		setd_sub_num(st, nullptr, ".@rune_item", i, line.nameid, nullptr);
		setd_sub_num(st, nullptr, ".@rune_amount", i, line.amount, nullptr);
		i++;
	}
	script_pushint(st, i);
}

/* runesets() -> nombre d'ensembles, par identifiant croissant.
 *   .@set_id, .@set_name$, .@set_episode, .@set_runes, .@set_active_runes,
 *   .@set_level (-1 si l'ensemble n'est pas activé), .@set_reward (1 si une
 *   récompense attend), .@set_chance (du prochain essai, sur 100000) */
BUILDIN_FUNC(runesets)
{
	map_session_data* sd;
	if (!script_rid2sd(sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	std::map<uint32, std::shared_ptr<s_rune_set_db>> sorted;
	for (const auto& pair : rune_set_db)
		sorted[pair.first] = pair.second;

	int32 i = 0;
	for (const auto& pair : sorted) {
		const s_rune_set_db& set = *pair.second;
		const auto progress = sd->rune_tablet.sets.find(set.id);
		const bool on = progress != sd->rune_tablet.sets.end();
		setd_sub_num(st, nullptr, ".@set_id", i, set.id, nullptr);
		setd_sub_str(st, nullptr, ".@set_name$", i, set.name.c_str(), nullptr);
		setd_sub_num(st, nullptr, ".@set_episode", i, set.episode, nullptr);
		setd_sub_num(st, nullptr, ".@set_runes", i, set.runes.size(), nullptr);
		setd_sub_num(st, nullptr, ".@set_active_runes", i, rune_set_active_runes(*sd, set), nullptr);
		setd_sub_num(st, nullptr, ".@set_level", i, on ? progress->second.level : -1, nullptr);
		setd_sub_num(st, nullptr, ".@set_reward", i, rune_set_has_reward(*sd, set), nullptr);
		setd_sub_num(st, nullptr, ".@set_chance", i, rune_set_chance(*sd, set), nullptr);
		i++;
	}
	script_pushint(st, i);
	return SCRIPT_CMD_SUCCESS;
}

/* runelist({<ensemble>}) -> nombre de runes, toutes ou celles de l'ensemble.
 *   .@rune_id, .@rune_name$, .@rune_on */
BUILDIN_FUNC(runelist)
{
	map_session_data* sd;
	if (!script_rid2sd(sd)) {
		script_pushint(st, 0);
		return SCRIPT_CMD_SUCCESS;
	}

	std::vector<uint32> ids;
	if (script_hasdata(st, 2)) {
		if (const auto set = rune_set_db.find(script_getnum(st, 2)); set != nullptr)
			ids = set->runes;
	} else {
		for (const auto& pair : rune_db)
			ids.push_back(pair.first);
		std::sort(ids.begin(), ids.end());
	}

	int32 i = 0;
	for (uint32 id : ids) {
		setd_sub_num(st, nullptr, ".@rune_id", i, id, nullptr);
		setd_sub_str(st, nullptr, ".@rune_name$", i, rune_db.find(id)->name.c_str(), nullptr);
		setd_sub_num(st, nullptr, ".@rune_on", i, sd->rune_tablet.runes.count(id), nullptr);
		i++;
	}
	script_pushint(st, i);
	return SCRIPT_CMD_SUCCESS;
}

/* runesetbonus(<ensemble>, <niveau>) -> nombre de bonus.
 *   .@bonus_runes (runes demandées), .@bonus_text$ (au niveau donné) */
BUILDIN_FUNC(runesetbonus)
{
	const auto set = rune_set_db.find(script_getnum(st, 2));
	const int32 level = cap_value(script_getnum(st, 3), 0, RUNE_SET_MAX_LEVEL);
	int32 i = 0;
	if (set != nullptr) {
		for (const auto& bonus : set->bonuses) {
			setd_sub_num(st, nullptr, ".@bonus_runes", i, bonus->runes, nullptr);
			setd_sub_str(st, nullptr, ".@bonus_text$", i, bonus->describe(static_cast<uint8>(level)).c_str(), nullptr);
			i++;
		}
	}
	script_pushint(st, i);
	return SCRIPT_CMD_SUCCESS;
}

/* runecost(<rune>), runesetcost(<ensemble>{,<niveau visé>}) -> nombre de matériaux.
 * Sans niveau, le coût d'activation de l'ensemble.   .@rune_item, .@rune_amount */
BUILDIN_FUNC(runecost)
{
	const auto rune = rune_db.find(script_getnum(st, 2));
	rune_script_costs(st, rune != nullptr ? rune->cost : std::vector<s_rune_cost>());
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(runesetcost)
{
	const auto set = rune_set_db.find(script_getnum(st, 2));
	std::vector<s_rune_cost> cost;
	if (set != nullptr) {
		if (!script_hasdata(st, 3)) {
			cost = set->cost;
		} else if (const auto level = set->levels.find(static_cast<uint8>(script_getnum(st, 3))); level != set->levels.end()) {
			cost = level->second.cost;
		}
	}
	rune_script_costs(st, cost);
	return SCRIPT_CMD_SUCCESS;
}

/* runeactivate(<rune>), runesetactivate, runesetrefine, runesetclaim(<ensemble>),
 * runesetequip(<ensemble>, 0 pour aucun) -> e_rune_result */
static int32 rune_script_operation(struct script_state* st, e_rune_result (*operation)(map_session_data&, uint32))
{
	map_session_data* sd;
	if (!script_rid2sd(sd)) {
		script_pushint(st, RUNE_FAIL);
		return SCRIPT_CMD_SUCCESS;
	}
	script_pushint(st, operation(*sd, static_cast<uint32>(script_getnum(st, 2))));
	return SCRIPT_CMD_SUCCESS;
}

BUILDIN_FUNC(runeactivate) { return rune_script_operation(st, rune_activate); }
BUILDIN_FUNC(runesetactivate) { return rune_script_operation(st, rune_set_activate); }
BUILDIN_FUNC(runesetrefine) { return rune_script_operation(st, rune_set_refine); }
BUILDIN_FUNC(runesetclaim) { return rune_script_operation(st, [](map_session_data& sd, uint32 set_id) { return rune_set_claim(sd, set_id); }); }
BUILDIN_FUNC(runesetequip) { return rune_script_operation(st, rune_set_equip); }

/* runesetequipped() -> la tablette active du personnage, 0 sans */
BUILDIN_FUNC(runesetequipped)
{
	map_session_data* sd;
	script_pushint(st, script_rid2sd(sd) ? sd->rune_tablet.active : 0);
	return SCRIPT_CMD_SUCCESS;
}

/* runecards(<album>) -> nombre de cartes décomposables, du sac (0) ou de la
 * réserve de l'album (1).   .@card_id, .@card_amount */
BUILDIN_FUNC(runecards)
{
	map_session_data* sd;
	int32 i = 0;
	if (script_rid2sd(sd)) {
		for (const s_rune_card& card : rune_decompose_list(*sd, script_getnum(st, 2) != 0)) {
			setd_sub_num(st, nullptr, ".@card_id", i, card.nameid, nullptr);
			setd_sub_num(st, nullptr, ".@card_amount", i, card.amount, nullptr);
			i++;
		}
	}
	script_pushint(st, i);
	return SCRIPT_CMD_SUCCESS;
}

/* runeyield(<carte>) -> nombre d'objets rendus, 0 si elle ne se décompose pas.
 *   .@yield_item, .@yield_min, .@yield_max, .@yield_rate (sur 100000), .@yield_bulk
 *   (1 pour un lot de 30) */
BUILDIN_FUNC(runeyield)
{
	const auto recipe = rune_decompose_db.of_item(script_getnum(st, 2));
	int32 i = 0;
	if (recipe != nullptr) {
		for (int32 bulk = 0; bulk < 2; bulk++) {
			for (const s_rune_yield& yield : bulk ? recipe->bulk : recipe->single) {
				setd_sub_num(st, nullptr, ".@yield_item", i, yield.nameid, nullptr);
				setd_sub_num(st, nullptr, ".@yield_min", i, yield.min, nullptr);
				setd_sub_num(st, nullptr, ".@yield_max", i, yield.max, nullptr);
				setd_sub_num(st, nullptr, ".@yield_rate", i, yield.rate, nullptr);
				setd_sub_num(st, nullptr, ".@yield_bulk", i, bulk, nullptr);
				i++;
			}
		}
	}
	script_pushint(st, i);
	return SCRIPT_CMD_SUCCESS;
}

/* runedecompose(<carte>, <quantité>, <album>) -> e_rune_result */
BUILDIN_FUNC(runedecompose)
{
	map_session_data* sd;
	const int32 amount = script_getnum(st, 3);
	if (!script_rid2sd(sd) || amount <= 0) {
		script_pushint(st, RUNE_FAIL);
		return SCRIPT_CMD_SUCCESS;
	}
	script_pushint(st, rune_decompose(*sd, static_cast<t_itemid>(script_getnum(st, 2)), static_cast<uint32>(amount), script_getnum(st, 4) != 0));
	return SCRIPT_CMD_SUCCESS;
}
