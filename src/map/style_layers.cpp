// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Les teintures de calques de moonclient. Voir style_layers.hpp.

#include "style_layers.hpp"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <common/grfio.hpp> // encode_zip
#include <common/nullpo.hpp>
#include <common/showmsg.hpp>
#include <common/socket.hpp>
#include <common/sql.hpp>
#include <common/strlib.hpp>
#include <common/timer.hpp>

#include "battle.hpp"
#include "clif.hpp"
#include "homunculus.hpp" // homun_data, hom_is_active, homdb_checkid
#include "itemdb.hpp"
#include "map.hpp" // mmysql_handle, map_id2nd, map_foreachinallrange
#include "npc.hpp"
#include "packets.hpp"
#include "path.hpp" // distance_xy
#include "pc.hpp"
#include "pet.hpp" // pet_data
#include "script.hpp" // e_hat_effects, script_get_constant
#include "status.hpp" // status_get_viewdata
#include "style_absent.hpp" // style_shown_save

namespace {

using bytes = std::vector<uint8>;

// La version du BLOB rangé en base : une suite d'entrées, telles qu'elles
// partent dans un ZC.
constexpr uint8 STORED_VERSION = 1;
// La fenêtre du plafond d'octets, en millisecondes.
constexpr t_tick BYTES_WINDOW_MS = 60000;
// Les profils de détection, et les rangs qu'ils emploient.
constexpr uint8 PROFILE_RAMPS = 1;
constexpr uint8 PROFILE_HUE_CLASSES = 2;
constexpr uint8 PROFILE_BODY_MORE = 3;
// Un effet de chapeau : un seul réglage, au rang 0.
constexpr uint8 PROFILE_EFFECT = 4;
// Les bornes d'un réglage d'effet de chapeau : la teinte en degrés relatifs, la
// saturation et la clarté en pour-cent relatifs.
constexpr int32 EFFECT_HUE_MOST = 180;
constexpr int32 EFFECT_PERCENT_MOST = 100;
constexpr int32 RAMP_RANKS = 8;
// La suite du corps : les rampes 9 à 12.
constexpr int32 BODY_MORE_RANKS = 4;
// Le magenta pur, interdit à une retouche : certains lecteurs le prennent pour
// un transparent.
constexpr uint8 CHANNEL_FULL = 0xFF;
// Une coupe dans le mot haut d'une clé de tête, une couleur dans le mot bas.
constexpr uint32 HEAD_KEY_SHIFT = 16;
constexpr uint32 HEAD_KEY_LOW = 0xFFFF;
// Les compagnons qu'un joueur peut teindre d'un coup : son homoncule et son
// familier.
constexpr int32 COMPANION_KINDS = 2;
// L'oiseau et le chariot, qu'un CZ teint d'un coup.
constexpr int32 ACCESSORY_KINDS = 2;
// Les clés de l'oiseau et du chariot (voir packets_struct.hpp).
constexpr uint32 FALCON_KEY_HAWK = 1;
constexpr uint32 FALCON_KEY_SNIPER = 2;
constexpr uint32 FALCON_KEY_OWL = 3;
constexpr uint32 FALCON_KEY_WINDHAWK = 4;
constexpr uint32 FALCON_KEY_GANGSI = 5;
constexpr uint32 FALCON_KEY_DEATH_KNIGHT = 6;
constexpr uint32 FALCON_KEY_DARK_COLLECTOR = 7;
constexpr uint32 CART_KEY_TYPE_LAST = 13;
constexpr uint32 CART_KEY_SUPER_NOVICE = 14;
// La tenue alternative du ranger, qu'un style de corps peut porter.
constexpr int32 RANGER_ALTERNATE_OUTFIT = 4337;
// Un CZ ne décrit pas plus que ce qu'un personnage range, plus ses huit
// emplacements, ses deux compagnons, son oiseau, son chariot et ses effets de
// chapeau.
constexpr int32 REQUEST_ENTRIES_MAX = MOONCLIENT_STYLE_LAYERS_MAX + (MOONCLIENT_STYLE_SLOT_LAST - MOONCLIENT_STYLE_SLOT_FIRST + 1) + COMPANION_KINDS
	+ ACCESSORY_KINDS + MOONCLIENT_STYLE_HAT_EFFECTS_MAX;
// Le plus d'exemplaires qu'un joueur affiche : trois coiffes et une cape.
constexpr int32 SHOWN_ITEMS_MAX = 4;
// Les octets d'en-tête d'un bloc : gid, nombre.
constexpr size_t BLOCK_HEAD = 5;
// L'en-tête d'un ZC.
constexpr size_t ZC_HEAD = sizeof(PACKET_ZC_MOONCLIENT_STYLE_LAYERS);
// Une entrée tient sa taille sur un octet, queue du profil mixte comprise.
static_assert(MOONCLIENT_STYLE_LAYER_ENTRY_MAX <= UINT8_MAX, "une entrée doit tenir sa taille sur un octet");

// Ce qu'une session tient en mémoire.
struct s_style_layer_state {
	bool loaded = false;
	bool load_failed = false;
	// La tête (une teinture par coupe et couleur) et la peau, la plus récemment
	// écrite au bout.
	std::vector<bytes> character;
	// Le dernier bloc diffusé à la zone, pour ne pas le redire.
	bytes last_block;
	bool broadcast = false;
	// La cadence et le plafond d'octets.
	t_tick next_allowed = 0;
	t_tick window_start = 0;
	uint32 window_bytes = 0;
	// L'atelier du styliste.
	bool atelier_open = false;
	int32 atelier_npc = 0;
	int16 atelier_m = -1;
	int16 atelier_x = 0;
	int16 atelier_y = 0;
	t_tick atelier_until = 0;
};

// La teinture d'un exemplaire : l'objet qu'elle teint, et son entrée.
struct s_item_dye {
	t_itemid nameid = 0;
	bytes entry;
};

std::unordered_map<uint32, s_style_layer_state> s_states; // par char_id
// Le cache des teintures d'exemplaires, par `unique_id`. Une absence se garde
// aussi : elle épargne une requête à chaque apparition.
std::unordered_map<uint64, std::optional<s_item_dye>> s_item_dyes;

// La teinture d'un effet de chapeau, par exemplaire et numéro d'effet : l'objet
// qu'elle teint, et son entrée. Une absence se garde aussi.
using item_effect_key = std::pair<uint64, uint16>;
std::map<item_effect_key, std::optional<s_item_dye>> s_item_effect_dyes;

// ── Les compagnons ──────────────────────────────────────────────────────────
//
// Une teinture de compagnon appartient au compagnon, par son identifiant DURABLE
// (`hom_id`, `pet_id`), et à la classe pour laquelle elle a été faite : sous une
// autre classe (une évolution), elle dort et ne sort pas.

// Le genre, tel que la table le range.
enum class e_companion_kind : uint8 { homunculus = 1, pet = 2 };

struct s_companion_dye {
	uint32 class_ = 0;
	bytes entry;
};

// Le compagnon d'une unité sur la carte : qui il est, et à qui.
struct s_companion {
	e_companion_kind kind;
	uint32 companion_id;
	uint32 class_;
	map_session_data* master;
};

uint64 companion_key(e_companion_kind kind, uint32 companion_id) {
	return (static_cast<uint64>(kind) << 32) | companion_id;
}

// Le cache des teintures de compagnons, par genre et identifiant ; une absence
// se garde aussi.
std::unordered_map<uint64, std::optional<s_companion_dye>> s_companion_dyes;

// Un emplacement du CZ : où le chercher, et ce qu'il peint.
struct s_slot {
	equip_index eqi;
	uint32 eqp;
	uint8 layer;
};

std::optional<s_slot> slot_of(uint8 slot) {
	switch (slot) {
		case 10: return s_slot{ EQI_HEAD_TOP, EQP_HEAD_TOP, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 11: return s_slot{ EQI_HEAD_MID, EQP_HEAD_MID, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 12: return s_slot{ EQI_HEAD_LOW, EQP_HEAD_LOW, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 13: return s_slot{ EQI_GARMENT, EQP_GARMENT, MOONCLIENT_STYLE_LAYER_GARMENT };
		case 14: return s_slot{ EQI_COSTUME_HEAD_TOP, EQP_COSTUME_HEAD_TOP, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 15: return s_slot{ EQI_COSTUME_HEAD_MID, EQP_COSTUME_HEAD_MID, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 16: return s_slot{ EQI_COSTUME_HEAD_LOW, EQP_COSTUME_HEAD_LOW, MOONCLIENT_STYLE_LAYER_HEADGEAR };
		case 17: return s_slot{ EQI_COSTUME_GARMENT, EQP_COSTUME_GARMENT, MOONCLIENT_STYLE_LAYER_GARMENT };
		default: return std::nullopt;
	}
}

// ── Les entrées ─────────────────────────────────────────────────────────────

uint32 read_u32(const uint8* p) {
	return static_cast<uint32>(p[0]) | (static_cast<uint32>(p[1]) << 8) | (static_cast<uint32>(p[2]) << 16) | (static_cast<uint32>(p[3]) << 24);
}

void write_u32(uint8* p, uint32 value) {
	p[0] = static_cast<uint8>(value & 0xFF);
	p[1] = static_cast<uint8>((value >> 8) & 0xFF);
	p[2] = static_cast<uint8>((value >> 16) & 0xFF);
	p[3] = static_cast<uint8>((value >> 24) & 0xFF);
}

int32 popcount16(uint16 bits) {
	int32 n = 0;
	for (; bits != 0; bits >>= 1)
		n += bits & 1;
	return n;
}

// Les champs d'en-tête d'une entrée.
struct s_entry_view {
	uint8 size;
	uint8 layer;
	uint32 key;
	uint8 profile;
	uint8 flags;
	uint16 mask;
};

s_entry_view view_of(const uint8* p) {
	return s_entry_view{ p[0], p[1], read_u32(p + 2), p[6], p[7], static_cast<uint16>(p[8] | (p[9] << 8)) };
}

// Une peau, du visage ou d'un corps : un seul réglage, ni reste ni retouche.
bool skin_layer(uint8 layer) {
	return layer == MOONCLIENT_STYLE_LAYER_SKIN || layer == MOONCLIENT_STYLE_LAYER_BODY_SKIN;
}

// Une teinture rangée par corps, sous la clé du corps : la suite et la peau.
bool body_layer(uint8 layer) {
	return layer == MOONCLIENT_STYLE_LAYER_BODY_MORE || layer == MOONCLIENT_STYLE_LAYER_BODY_SKIN;
}

// Les rangs qu'un calque admet sous un profil ; zéro s'il n'en admet aucun.
int32 ranks_for(uint8 layer, uint8 profile) {
	if (layer == MOONCLIENT_STYLE_LAYER_HEAD)
		return profile == PROFILE_RAMPS ? RAMP_RANKS : 0;
	if (skin_layer(layer))
		return profile == PROFILE_RAMPS ? 1 : 0;
	if (layer == MOONCLIENT_STYLE_LAYER_BODY_MORE)
		return profile == PROFILE_BODY_MORE ? BODY_MORE_RANKS : 0;
	if (layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT)
		return profile == PROFILE_EFFECT ? 1 : 0;
	if (profile == PROFILE_RAMPS)
		return RAMP_RANKS;
	if (profile == PROFILE_HUE_CLASSES)
		return MOONCLIENT_STYLE_LAYER_ADJUSTS_MAX;
	return 0;
}

// L'oiseau et le chariot : rangés avec le personnage, sous le numéro de leur image.
bool accessory_layer(uint8 layer) {
	return layer == MOONCLIENT_STYLE_LAYER_FALCON || layer == MOONCLIENT_STYLE_LAYER_CART;
}

// Un calque qui appartient au PERSONNAGE, et se range avec lui : la tête, les
// deux peaux, la suite du corps, l'oiseau et le chariot.
bool character_layer(uint8 layer) {
	return layer == MOONCLIENT_STYLE_LAYER_HEAD || skin_layer(layer) || layer == MOONCLIENT_STYLE_LAYER_BODY_MORE
		|| accessory_layer(layer);
}

// Le reste du profil mixte se règle sur les pièces palettisées : tête, coiffe et
// cape aux rampes, suite du corps au profil 3.
bool takes_rest(uint8 layer, uint8 profile) {
	if (layer == MOONCLIENT_STYLE_LAYER_BODY_MORE)
		return profile == PROFILE_BODY_MORE;
	return !skin_layer(layer) && layer != MOONCLIENT_STYLE_LAYER_HAT_EFFECT && profile == PROFILE_RAMPS;
}

// Une entrée porte-t-elle quelque chose à ranger : un réglage, ou une queue ?
bool has_content(const s_entry_view& e) {
	return (e.flags & MOONCLIENT_STYLE_LAYER_FLAG_CLEAR) == 0 && (e.mask != 0 || (e.flags & MOONCLIENT_STYLE_LAYER_FLAG_TAIL) != 0);
}

// Les octets `absolu` de `count` réglages à partir de `p` : 0 ou 1.
bool absolutes_valid(const uint8* p, int32 count) {
	for (int32 i = 0; i < count; ++i)
		if (p[i * MOONCLIENT_STYLE_LAYER_ADJUST_BYTES + 4] > 1)
			return false;
	return true;
}

// 🔴 LA QUEUE DU PROFIL MIXTE, de `at` à `size` exclu : le masque du reste dans
// les treize classes et permis à ce calque, des retouches au plus
// MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX, d'index strictement croissants, ni à 0 ni
// en magenta pur, et une longueur exacte. Une queue vide est refusée : elle ne
// part pas sans contenu.
e_moonclient_style_result check_tail(const uint8* p, size_t at, size_t size, uint8 layer, uint8 profile) {
	// Une peau et un effet de chapeau n'ont qu'un réglage : jamais de queue.
	if (skin_layer(layer) || layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT || at + MOONCLIENT_STYLE_LAYER_TAIL_HEAD > size)
		return MOONCLIENT_STYLE_MALFORMED;
	const uint16 rest_mask = static_cast<uint16>(p[at] | (p[at + 1] << 8));
	at += 2;
	if ((rest_mask >> MOONCLIENT_STYLE_LAYER_ADJUSTS_MAX) != 0 || (rest_mask != 0 && !takes_rest(layer, profile)))
		return MOONCLIENT_STYLE_MALFORMED;
	const int32 rest = popcount16(rest_mask);
	if (at + static_cast<size_t>(rest) * MOONCLIENT_STYLE_LAYER_ADJUST_BYTES + 1 > size || !absolutes_valid(p + at, rest))
		return MOONCLIENT_STYLE_MALFORMED;
	at += static_cast<size_t>(rest) * MOONCLIENT_STYLE_LAYER_ADJUST_BYTES;
	const uint8 count = p[at++];
	if (count > MOONCLIENT_STYLE_LAYER_RETOUCHES_MAX)
		return MOONCLIENT_STYLE_CAP;
	if (at + static_cast<size_t>(count) * MOONCLIENT_STYLE_LAYER_RETOUCH_BYTES != size || (rest_mask == 0 && count == 0))
		return MOONCLIENT_STYLE_MALFORMED;
	for (uint8 i = 0; i < count; ++i, at += MOONCLIENT_STYLE_LAYER_RETOUCH_BYTES) {
		const uint8 index = p[at];
		const bool magenta = p[at + 1] == CHANNEL_FULL && p[at + 2] == 0 && p[at + 3] == CHANNEL_FULL;
		if (index == 0 || magenta || (i > 0 && p[at - MOONCLIENT_STYLE_LAYER_RETOUCH_BYTES] >= index))
			return MOONCLIENT_STYLE_MALFORMED;
	}
	return MOONCLIENT_STYLE_ACCEPTED;
}

// Le calque que peint une entrée du CZ (1 à 7), ou zéro.
uint8 painted_layer(uint8 wire_layer) {
	if (character_layer(wire_layer) || wire_layer == MOONCLIENT_STYLE_LAYER_COMPANION || wire_layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT)
		return wire_layer;
	const std::optional<s_slot> slot = slot_of(wire_layer);
	return slot ? slot->layer : 0;
}

// La forme d'une entrée qu'on juge : celle d'un CZ, celle du personnage rangée en
// base (calques du personnage, aucun drapeau d'effacement), celle d'un objet
// rangée en base ou dans une tenue (coiffe ou cape sous son numéro de calque),
// celle d'un compagnon rangée en base (calque 7 sous sa classe), celle d'un
// effet de chapeau rangée en base (calque 8 sous son numéro).
enum class e_entry_form : uint8 { request, character, item, companion, hat_effect };

// 🔴 LA STRUCTURE D'UNE ENTRÉE, et rien d'autre : la longueur exacte, le profil
// connu, le masque dans les rangs du profil, `absolu` à 0 ou 1, les drapeaux
// connus, et la queue du profil mixte si elle s'annonce.
e_moonclient_style_result check_entry(const uint8* p, size_t available, e_entry_form form) {
	if (available < MOONCLIENT_STYLE_LAYER_ENTRY_HEAD)
		return MOONCLIENT_STYLE_MALFORMED;
	const s_entry_view e = view_of(p);
	const int32 adjusts = popcount16(e.mask);
	const size_t pieces_end = MOONCLIENT_STYLE_LAYER_ENTRY_HEAD + static_cast<size_t>(adjusts) * MOONCLIENT_STYLE_LAYER_ADJUST_BYTES;
	if (e.size < pieces_end || e.size > available)
		return MOONCLIENT_STYLE_MALFORMED;
	const uint8 known_flags = MOONCLIENT_STYLE_LAYER_FLAG_CLEAR | MOONCLIENT_STYLE_LAYER_FLAG_TAIL;
	const bool clear = (e.flags & MOONCLIENT_STYLE_LAYER_FLAG_CLEAR) != 0;
	const bool tail = (e.flags & MOONCLIENT_STYLE_LAYER_FLAG_TAIL) != 0;
	if ((e.flags & ~known_flags) != 0 || (form != e_entry_form::request && clear))
		return MOONCLIENT_STYLE_MALFORMED;
	if (clear && (e.mask != 0 || tail))
		return MOONCLIENT_STYLE_MALFORMED;
	uint8 layer = 0;
	switch (form) {
		case e_entry_form::request:
			layer = painted_layer(e.layer);
			break;
		case e_entry_form::character:
			layer = character_layer(e.layer) ? e.layer : 0;
			break;
		case e_entry_form::item:
			layer = (e.layer == MOONCLIENT_STYLE_LAYER_HEADGEAR || e.layer == MOONCLIENT_STYLE_LAYER_GARMENT) ? e.layer : 0;
			break;
		case e_entry_form::companion:
			layer = e.layer == MOONCLIENT_STYLE_LAYER_COMPANION ? e.layer : 0;
			break;
		case e_entry_form::hat_effect:
			layer = e.layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT ? e.layer : 0;
			break;
	}
	if (layer == 0)
		return MOONCLIENT_STYLE_KEY;
	const int32 ranks = ranks_for(layer, e.profile);
	if (ranks == 0 || (e.mask >> ranks) != 0)
		return MOONCLIENT_STYLE_MALFORMED;
	if (!absolutes_valid(p + MOONCLIENT_STYLE_LAYER_ENTRY_HEAD, adjusts))
		return MOONCLIENT_STYLE_MALFORMED;
	if (tail) {
		const e_moonclient_style_result checked = check_tail(p, pieces_end, e.size, layer, e.profile);
		if (checked != MOONCLIENT_STYLE_ACCEPTED)
			return checked;
	} else if (e.size != pieces_end) {
		return MOONCLIENT_STYLE_MALFORMED;
	}
	// La clé, dans ses bornes. La peau du visage sous zéro ; la peau d'un corps,
	// comme sa suite, sous une clé non nulle.
	if (e.layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT) {
		// 🔴 UN NUMÉRO D'EFFET QUI EXISTE, et jamais le micro de la voix : il n'est
		// pas une parure, et aucun objet ne le pose.
		if (e.key <= static_cast<uint32>(HAT_EF_MIN) || e.key >= static_cast<uint32>(HAT_EF_MAX) || e.key == static_cast<uint32>(HAT_EF_MIC))
			return MOONCLIENT_STYLE_KEY;
		// Le réglage, dans ses bornes : teinte, saturation, clarté.
		if (e.mask != 0) {
			const uint8* adjust = p + MOONCLIENT_STYLE_LAYER_ENTRY_HEAD;
			const int32 hue = static_cast<int16>(adjust[0] | (adjust[1] << 8));
			const int32 saturation = static_cast<int8>(adjust[2]);
			const int32 value = static_cast<int8>(adjust[3]);
			if (hue < -EFFECT_HUE_MOST || hue > EFFECT_HUE_MOST || saturation < -EFFECT_PERCENT_MOST || saturation > EFFECT_PERCENT_MOST
				|| value < -EFFECT_PERCENT_MOST || value > EFFECT_PERCENT_MOST)
				return MOONCLIENT_STYLE_MALFORMED;
		}
	} else if (e.layer == MOONCLIENT_STYLE_LAYER_FALCON) {
		if (e.key < FALCON_KEY_HAWK || e.key > FALCON_KEY_DARK_COLLECTOR)
			return MOONCLIENT_STYLE_KEY;
	} else if (e.layer == MOONCLIENT_STYLE_LAYER_CART) {
		if (e.key == 0 || e.key > CART_KEY_SUPER_NOVICE)
			return MOONCLIENT_STYLE_KEY;
	} else if (e.layer == MOONCLIENT_STYLE_LAYER_SKIN) {
		if (e.key != 0)
			return MOONCLIENT_STYLE_KEY;
	} else if (e.layer == MOONCLIENT_STYLE_LAYER_HEAD) {
		const int32 style = static_cast<int32>(e.key >> HEAD_KEY_SHIFT);
		const int32 color = static_cast<int32>(e.key & HEAD_KEY_LOW);
		if (style < MIN_HAIR_STYLE || style > MAX_HAIR_STYLE || color < MIN_HAIR_COLOR || color > MAX_HAIR_COLOR)
			return MOONCLIENT_STYLE_KEY;
	} else if (e.key == 0) {
		return MOONCLIENT_STYLE_KEY;
	}
	return MOONCLIENT_STYLE_ACCEPTED;
}

// Une suite d'entrées relue en base, ou rien si elle est illisible.
std::optional<std::vector<bytes>> parse_stored(const uint8* p, size_t length) {
	std::vector<bytes> entries;
	size_t at = 0;
	while (at < length) {
		if (check_entry(p + at, length - at, e_entry_form::character) != MOONCLIENT_STYLE_ACCEPTED)
			return std::nullopt;
		const size_t size = p[at];
		entries.emplace_back(p + at, p + at + size);
		at += size;
	}
	return entries;
}

bytes join(const std::vector<bytes>& entries) {
	bytes out;
	for (const bytes& e : entries)
		out.insert(out.end(), e.begin(), e.end());
	return out;
}

// ── La base ─────────────────────────────────────────────────────────────────

s_style_layer_state& state_of(const map_session_data& sd) {
	return s_states[sd.status.char_id];
}

// Les teintures du personnage (têtes, peaux, suites), lues une fois par session.
s_style_layer_state& loaded_state(const map_session_data& sd) {
	s_style_layer_state& state = state_of(sd);
	if (state.loaded)
		return state;
	state.loaded = true;
	state.load_failed = false;
	state.character.clear();
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `version`, `data` FROM `moonclient_style_layers` WHERE `char_id` = '%u'", sd.status.char_id)) {
		Sql_ShowDebug(mmysql_handle);
		// ⚠ ON RETENTERA : une base injoignable ne vaut pas « aucune teinture », et
		// une écriture sur cet état effacerait ce qui est rangé.
		state.loaded = false;
		state.load_failed = true;
		return state;
	}
	if (Sql_NextRow(mmysql_handle) == SQL_SUCCESS) {
		char* data = nullptr;
		size_t length = 0;
		Sql_GetData(mmysql_handle, 0, &data, nullptr);
		const uint32 version = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
		Sql_GetData(mmysql_handle, 1, &data, &length);
		std::optional<std::vector<bytes>> entries;
		if (version == STORED_VERSION && data != nullptr)
			entries = parse_stored(reinterpret_cast<const uint8*>(data), length);
		if (entries)
			state.character = std::move(*entries);
		else
			ShowWarning("style_layers: les teintures du personnage %u sont illisibles (version %u) : ignorees.\n", sd.status.char_id, version);
	}
	Sql_FreeResult(mmysql_handle);
	return state;
}

// La teinture d'un exemplaire, du cache ou de la base.
const std::optional<s_item_dye>& item_dye(uint64 unique_id) {
	auto found = s_item_dyes.find(unique_id);
	if (found != s_item_dyes.end())
		return found->second;
	std::optional<s_item_dye> dye;
	bool readable = true;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `nameid`, `version`, `data` FROM `moonclient_item_dyes` WHERE `unique_id` = '%" PRIu64 "'", unique_id)) {
		Sql_ShowDebug(mmysql_handle);
		readable = false;
	} else {
		if (Sql_NextRow(mmysql_handle) == SQL_SUCCESS) {
			char* data = nullptr;
			size_t length = 0;
			Sql_GetData(mmysql_handle, 0, &data, nullptr);
			const t_itemid nameid = data != nullptr ? static_cast<t_itemid>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 1, &data, nullptr);
			const uint32 version = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 2, &data, &length);
			if (version == STORED_VERSION && data != nullptr && length >= MOONCLIENT_STYLE_LAYER_ENTRY_HEAD && length <= MOONCLIENT_STYLE_LAYER_ENTRY_MAX) {
				const uint8* p = reinterpret_cast<const uint8*>(data);
				// 🔴 CE QUI SORT DE LA BASE SE REJUGE : une entrée d'objet, coiffe ou
				// cape, sans effacement, de la longueur exacte.
				if (view_of(p).size == length && check_entry(p, length, e_entry_form::item) == MOONCLIENT_STYLE_ACCEPTED)
					dye = s_item_dye{ nameid, bytes(p, p + length) };
			}
			if (!dye)
				ShowWarning("style_layers: la teinture de l'exemplaire %" PRIu64 " est illisible : ignoree.\n", unique_id);
		}
		Sql_FreeResult(mmysql_handle);
	}
	// ⚠ UNE BASE INJOIGNABLE NE SE GARDE PAS : on redemandera.
	if (!readable) {
		static const std::optional<s_item_dye> none;
		return none;
	}
	return s_item_dyes[unique_id] = std::move(dye);
}

bool store_character(const map_session_data& sd, const std::vector<bytes>& entries) {
	if (entries.empty()) {
		if (SQL_SUCCESS != Sql_Query(mmysql_handle, "DELETE FROM `moonclient_style_layers` WHERE `char_id` = '%u'", sd.status.char_id)) {
			Sql_ShowDebug(mmysql_handle);
			return false;
		}
		return true;
	}
	bytes data = join(entries);
	SqlStmt stmt{ *mmysql_handle };
	uint32 char_id = sd.status.char_id;
	uint8 version = STORED_VERSION;
	if (SQL_SUCCESS != stmt.Prepare("REPLACE INTO `moonclient_style_layers` (`char_id`, `version`, `data`, `updated_at`) VALUES (?, ?, ?, NOW())")
	||  SQL_SUCCESS != stmt.BindParam(0, SQLDT_UINT32, &char_id, sizeof(char_id))
	||  SQL_SUCCESS != stmt.BindParam(1, SQLDT_UINT8, &version, sizeof(version))
	||  SQL_SUCCESS != stmt.BindParam(2, SQLDT_BLOB, data.data(), data.size())
	||  SQL_SUCCESS != stmt.Execute()) {
		SqlStmt_ShowDebug(stmt);
		return false;
	}
	return true;
}

// Une teinture d'exemplaire écrite ou retirée, et son journal. `author_char_id`
// et `source` disent qui.
bool store_item(uint64 unique_id, t_itemid nameid, const bytes* entry, const bytes* before, uint32 account_id, uint32 author_char_id, const char* source) {
	{
		SqlStmt stmt{ *mmysql_handle };
		uint64 uid = unique_id;
		uint32 item = nameid;
		uint8 version = STORED_VERSION;
		uint32 author = author_char_id;
		bool ok;
		if (entry != nullptr) {
			ok = SQL_SUCCESS == stmt.Prepare("REPLACE INTO `moonclient_item_dyes` (`unique_id`, `nameid`, `version`, `data`, `char_id`, `updated_at`) VALUES (?, ?, ?, ?, ?, NOW())")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT64, &uid, sizeof(uid))
			  && SQL_SUCCESS == stmt.BindParam(1, SQLDT_UINT32, &item, sizeof(item))
			  && SQL_SUCCESS == stmt.BindParam(2, SQLDT_UINT8, &version, sizeof(version))
			  && SQL_SUCCESS == stmt.BindParam(3, SQLDT_BLOB, const_cast<uint8*>(entry->data()), entry->size())
			  && SQL_SUCCESS == stmt.BindParam(4, SQLDT_UINT32, &author, sizeof(author))
			  && SQL_SUCCESS == stmt.Execute();
		} else {
			ok = SQL_SUCCESS == stmt.Prepare("DELETE FROM `moonclient_item_dyes` WHERE `unique_id` = ?")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT64, &uid, sizeof(uid))
			  && SQL_SUCCESS == stmt.Execute();
		}
		if (!ok) {
			SqlStmt_ShowDebug(stmt);
			return false;
		}
	}
	// 🔴 LE JOURNAL : qui a teint quel exemplaire, avant et après.
	SqlStmt log{ *mmysql_handle };
	uint64 uid = unique_id;
	uint32 item = nameid;
	uint32 account = account_id;
	uint32 author = author_char_id;
	bytes empty;
	const bytes& was = before != nullptr ? *before : empty;
	const bytes& now = entry != nullptr ? *entry : empty;
	// 🔴 UN BLOB VIDE A BESOIN D'UNE ADRESSE : MySQL lit un tampon nul comme NULL,
	// que les colonnes refusent. La première teinture n'a pas d'« avant », un
	// retrait n'a pas d'« après » : ils s'écrivent vides, pas NULL.
	static uint8 no_byte = 0;
	uint8* was_at = was.empty() ? &no_byte : const_cast<uint8*>(was.data());
	uint8* now_at = now.empty() ? &no_byte : const_cast<uint8*>(now.data());
	if (SQL_SUCCESS != log.Prepare("INSERT INTO `moonclient_item_dye_log` (`logged_at`, `account_id`, `char_id`, `unique_id`, `nameid`, `source`, `before_data`, `after_data`) VALUES (NOW(), ?, ?, ?, ?, ?, ?, ?)")
	||  SQL_SUCCESS != log.BindParam(0, SQLDT_UINT32, &account, sizeof(account))
	||  SQL_SUCCESS != log.BindParam(1, SQLDT_UINT32, &author, sizeof(author))
	||  SQL_SUCCESS != log.BindParam(2, SQLDT_UINT64, &uid, sizeof(uid))
	||  SQL_SUCCESS != log.BindParam(3, SQLDT_UINT32, &item, sizeof(item))
	||  SQL_SUCCESS != log.BindParam(4, SQLDT_STRING, const_cast<char*>(source), strlen(source))
	||  SQL_SUCCESS != log.BindParam(5, SQLDT_BLOB, was_at, was.size())
	||  SQL_SUCCESS != log.BindParam(6, SQLDT_BLOB, now_at, now.size())
	||  SQL_SUCCESS != log.Execute())
		SqlStmt_ShowDebug(log);
	ShowInfo("style_layers: exemplaire %" PRIu64 " (objet %u) %s par le personnage %u (%s).\n", unique_id, nameid, entry != nullptr ? "teint" : "deteint", author_char_id, source);
	return true;
}

// La teinture d'un compagnon, du cache ou de la base.
const std::optional<s_companion_dye>& companion_dye(e_companion_kind kind, uint32 companion_id) {
	const uint64 key = companion_key(kind, companion_id);
	auto found = s_companion_dyes.find(key);
	if (found != s_companion_dyes.end())
		return found->second;
	std::optional<s_companion_dye> dye;
	bool readable = true;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `class`, `version`, `data` FROM `moonclient_companion_dyes` WHERE `kind` = '%u' AND `companion_id` = '%u'",
		static_cast<uint32>(kind), companion_id)) {
		Sql_ShowDebug(mmysql_handle);
		readable = false;
	} else {
		if (Sql_NextRow(mmysql_handle) == SQL_SUCCESS) {
			char* data = nullptr;
			size_t length = 0;
			Sql_GetData(mmysql_handle, 0, &data, nullptr);
			const uint32 class_ = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 1, &data, nullptr);
			const uint32 version = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 2, &data, &length);
			if (version == STORED_VERSION && data != nullptr && length >= MOONCLIENT_STYLE_LAYER_ENTRY_HEAD && length <= MOONCLIENT_STYLE_LAYER_ENTRY_MAX) {
				const uint8* p = reinterpret_cast<const uint8*>(data);
				// 🔴 CE QUI SORT DE LA BASE SE REJUGE, et sa clé doit être sa classe.
				if (view_of(p).size == length && view_of(p).key == class_ && check_entry(p, length, e_entry_form::companion) == MOONCLIENT_STYLE_ACCEPTED)
					dye = s_companion_dye{ class_, bytes(p, p + length) };
			}
			if (!dye)
				ShowWarning("style_layers: la teinture du compagnon %u/%u est illisible : ignoree.\n", static_cast<uint32>(kind), companion_id);
		}
		Sql_FreeResult(mmysql_handle);
	}
	if (!readable) {
		static const std::optional<s_companion_dye> none;
		return none;
	}
	return s_companion_dyes[key] = std::move(dye);
}

// Une teinture de compagnon écrite ou retirée, et son journal.
bool store_companion(e_companion_kind kind, uint32 companion_id, uint32 class_, const bytes* entry, const bytes* before,
	uint32 account_id, uint32 author_char_id, const char* source) {
	uint8 kind_number = static_cast<uint8>(kind);
	uint32 id = companion_id;
	uint32 cls = class_;
	{
		SqlStmt stmt{ *mmysql_handle };
		uint8 version = STORED_VERSION;
		uint32 author = author_char_id;
		bool ok;
		if (entry != nullptr) {
			ok = SQL_SUCCESS == stmt.Prepare("REPLACE INTO `moonclient_companion_dyes` (`kind`, `companion_id`, `class`, `version`, `data`, `char_id`, `updated_at`) VALUES (?, ?, ?, ?, ?, ?, NOW())")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT8, &kind_number, sizeof(kind_number))
			  && SQL_SUCCESS == stmt.BindParam(1, SQLDT_UINT32, &id, sizeof(id))
			  && SQL_SUCCESS == stmt.BindParam(2, SQLDT_UINT32, &cls, sizeof(cls))
			  && SQL_SUCCESS == stmt.BindParam(3, SQLDT_UINT8, &version, sizeof(version))
			  && SQL_SUCCESS == stmt.BindParam(4, SQLDT_BLOB, const_cast<uint8*>(entry->data()), entry->size())
			  && SQL_SUCCESS == stmt.BindParam(5, SQLDT_UINT32, &author, sizeof(author))
			  && SQL_SUCCESS == stmt.Execute();
		} else {
			ok = SQL_SUCCESS == stmt.Prepare("DELETE FROM `moonclient_companion_dyes` WHERE `kind` = ? AND `companion_id` = ?")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT8, &kind_number, sizeof(kind_number))
			  && SQL_SUCCESS == stmt.BindParam(1, SQLDT_UINT32, &id, sizeof(id))
			  && SQL_SUCCESS == stmt.Execute();
		}
		if (!ok) {
			SqlStmt_ShowDebug(stmt);
			return false;
		}
	}
	// 🔴 LE JOURNAL : qui a teint quel compagnon, avant et après.
	SqlStmt log{ *mmysql_handle };
	uint32 account = account_id;
	uint32 author = author_char_id;
	static uint8 no_byte = 0;
	bytes empty;
	const bytes& was = before != nullptr ? *before : empty;
	const bytes& now = entry != nullptr ? *entry : empty;
	uint8* was_at = was.empty() ? &no_byte : const_cast<uint8*>(was.data());
	uint8* now_at = now.empty() ? &no_byte : const_cast<uint8*>(now.data());
	if (SQL_SUCCESS != log.Prepare("INSERT INTO `moonclient_companion_dye_log` (`logged_at`, `account_id`, `char_id`, `kind`, `companion_id`, `class`, `source`, `before_data`, `after_data`) VALUES (NOW(), ?, ?, ?, ?, ?, ?, ?, ?)")
	||  SQL_SUCCESS != log.BindParam(0, SQLDT_UINT32, &account, sizeof(account))
	||  SQL_SUCCESS != log.BindParam(1, SQLDT_UINT32, &author, sizeof(author))
	||  SQL_SUCCESS != log.BindParam(2, SQLDT_UINT8, &kind_number, sizeof(kind_number))
	||  SQL_SUCCESS != log.BindParam(3, SQLDT_UINT32, &id, sizeof(id))
	||  SQL_SUCCESS != log.BindParam(4, SQLDT_UINT32, &cls, sizeof(cls))
	||  SQL_SUCCESS != log.BindParam(5, SQLDT_STRING, const_cast<char*>(source), strlen(source))
	||  SQL_SUCCESS != log.BindParam(6, SQLDT_BLOB, was_at, was.size())
	||  SQL_SUCCESS != log.BindParam(7, SQLDT_BLOB, now_at, now.size())
	||  SQL_SUCCESS != log.Execute())
		SqlStmt_ShowDebug(log);
	ShowInfo("style_layers: compagnon %u/%u (classe %u) %s par le personnage %u (%s).\n", static_cast<uint32>(kind), companion_id, class_,
		entry != nullptr ? "teint" : "deteint", author_char_id, source);
	return true;
}

// Le compagnon qu'est une unité, ou rien : un homoncule ou un familier SUR LA
// CARTE, qui a un maître joueur. Un homoncule au repos ou mort, un familier
// rentré dans son œuf, ne sont pas des compagnons qu'on montre.
std::optional<s_companion> companion_of(block_list& bl) {
	if (bl.prev == nullptr)
		return std::nullopt;
	if (bl.type == BL_HOM) {
		homun_data& hd = static_cast<homun_data&>(bl);
		if (!hom_is_active(&hd) || hd.master == nullptr || hd.homunculus.hom_id <= 0)
			return std::nullopt;
		return s_companion{ e_companion_kind::homunculus, static_cast<uint32>(hd.homunculus.hom_id), static_cast<uint32>(hd.homunculus.class_), hd.master };
	}
	if (bl.type == BL_PET) {
		pet_data& pd = static_cast<pet_data&>(bl);
		if (pd.pet.incubate != 0 || pd.master == nullptr || pd.pet.pet_id <= 0)
			return std::nullopt;
		return s_companion{ e_companion_kind::pet, static_cast<uint32>(pd.pet.pet_id), static_cast<uint32>(pd.pet.class_), pd.master };
	}
	return std::nullopt;
}

// 🔴 LE COMPAGNON ACTIF DE LA SESSION, de la classe attendue : le seul que le CZ
// puisse viser. Il est lu dans `sd`, jamais désigné par le client : homoncule
// pour une classe d'homoncule, familier sinon. Il doit être sur la carte du
// maître, et le maître doit être `sd`.
block_list* active_companion(map_session_data& sd, uint32 expected_class) {
	block_list* bl = homdb_checkid(static_cast<int32>(expected_class)) ? static_cast<block_list*>(sd.hd) : static_cast<block_list*>(sd.pd);
	if (bl == nullptr || bl->m != sd.m)
		return nullptr;
	const std::optional<s_companion> c = companion_of(*bl);
	if (!c || c->master != &sd || c->class_ != expected_class)
		return nullptr;
	return bl;
}

// ── Les effets de chapeau ───────────────────────────────────────────────────
//
// Une teinture d'effet de chapeau appartient à l'EXEMPLAIRE de l'objet qui pose
// l'effet, par son `unique_id`, et au numéro de l'effet : un objet dont le script
// en pose deux en a deux. Le serveur sait quel objet pose quel effet : les
// scripts de `item_db` le nomment.

} // namespace

// Les effets de chapeau que le script de chaque objet nomme, par identifiant
// d'objet, lus une fois.
static std::unordered_map<t_itemid, std::vector<int16>> hat_effects_map;
static bool hat_effects_built = false;

void hat_effects_of_items_reset() {
	hat_effects_map.clear();
	hat_effects_built = false;
}

const std::unordered_map<t_itemid, std::vector<int16>>& hat_effects_of_items() {
	std::unordered_map<t_itemid, std::vector<int16>>& s_map = hat_effects_map;
	if (hat_effects_built)
		return s_map;
	hat_effects_built = true;
	const auto is_ident = [](char c) {
		return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
	};
	for (const auto& entry : item_db) {
		const std::shared_ptr<item_data>& idata = entry.second;
		if (idata == nullptr)
			continue;
		for (const std::string* src : { &idata->script_src, &idata->equip_script_src }) {
			for (size_t at = src->find("HAT_EF_"); at != std::string::npos; at = src->find("HAT_EF_", at + 1)) {
				size_t end = at;
				while (end < src->size() && is_ident((*src)[end]))
					++end;
				int64 value = 0;
				if (!script_get_constant(src->substr(at, end - at).c_str(), &value) || value <= HAT_EF_MIN || value >= HAT_EF_MAX)
					continue;
				std::vector<int16>& effects = s_map[idata->nameid];
				if (std::find(effects.begin(), effects.end(), static_cast<int16>(value)) == effects.end())
					effects.push_back(static_cast<int16>(value));
			}
		}
	}
	return s_map;
}

namespace {

// L'effet se montre-t-il chez ce joueur : posé sur lui, hors d'une carte sans
// costume (où aucun effet de chapeau ne se diffuse), et jamais le micro.
bool hat_effect_shown(const map_session_data& sd, uint16 number) {
	if (number == HAT_EF_MIC || map_getmapflag(sd.m, MF_NOCOSTUME))
		return false;
	const std::vector<int16>& worn = sd.ud.hatEffects;
	return std::find(worn.begin(), worn.end(), static_cast<int16>(number)) != worn.end();
}

// 🔴 L'EXEMPLAIRE QUI POSE CET EFFET, parmi ce que `sd` PORTE, et nulle part
// ailleurs : le premier, dans l'ordre des emplacements, qui a un `unique_id` et
// dont le script nomme l'effet. -1 sinon : un effet posé par un script de PNJ
// ou par une commande n'appartient à aucun objet.
int16 hat_effect_item(const map_session_data& sd, uint16 number) {
	const std::unordered_map<t_itemid, std::vector<int16>>& of_items = hat_effects_of_items();
	for (int32 eqi = 0; eqi < EQI_MAX; ++eqi) {
		const int16 idx = sd.equip_index[eqi];
		if (idx < 0 || idx >= MAX_INVENTORY || sd.inventory_data[idx] == nullptr)
			continue;
		const item& it = sd.inventory.u.items_inventory[idx];
		if (it.unique_id == 0)
			continue;
		const auto found = of_items.find(it.nameid);
		if (found != of_items.end() && std::find(found->second.begin(), found->second.end(), static_cast<int16>(number)) != found->second.end())
			return idx;
	}
	return -1;
}

// La teinture d'un effet de chapeau d'un exemplaire, du cache ou de la base.
const std::optional<s_item_dye>& item_effect_dye(uint64 unique_id, uint16 number) {
	const item_effect_key key{ unique_id, number };
	auto found = s_item_effect_dyes.find(key);
	if (found != s_item_effect_dyes.end())
		return found->second;
	std::optional<s_item_dye> dye;
	bool readable = true;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `nameid`, `version`, `data` FROM `moonclient_item_effect_dyes` WHERE `unique_id` = '%" PRIu64 "' AND `hat_effect` = '%u'",
		unique_id, static_cast<uint32>(number))) {
		Sql_ShowDebug(mmysql_handle);
		readable = false;
	} else {
		if (Sql_NextRow(mmysql_handle) == SQL_SUCCESS) {
			char* data = nullptr;
			size_t length = 0;
			Sql_GetData(mmysql_handle, 0, &data, nullptr);
			const t_itemid nameid = data != nullptr ? static_cast<t_itemid>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 1, &data, nullptr);
			const uint32 version = data != nullptr ? static_cast<uint32>(strtoul(data, nullptr, 10)) : 0;
			Sql_GetData(mmysql_handle, 2, &data, &length);
			if (version == STORED_VERSION && data != nullptr && length >= MOONCLIENT_STYLE_LAYER_ENTRY_HEAD && length <= MOONCLIENT_STYLE_LAYER_ENTRY_MAX) {
				const uint8* p = reinterpret_cast<const uint8*>(data);
				// 🔴 CE QUI SORT DE LA BASE SE REJUGE, et sa clé doit être son numéro.
				if (view_of(p).size == length && view_of(p).key == number && check_entry(p, length, e_entry_form::hat_effect) == MOONCLIENT_STYLE_ACCEPTED)
					dye = s_item_dye{ nameid, bytes(p, p + length) };
			}
			if (!dye)
				ShowWarning("style_layers: la teinture de l'effet %u de l'exemplaire %" PRIu64 " est illisible : ignoree.\n", static_cast<uint32>(number), unique_id);
		}
		Sql_FreeResult(mmysql_handle);
	}
	if (!readable) {
		static const std::optional<s_item_dye> none;
		return none;
	}
	return s_item_effect_dyes[key] = std::move(dye);
}

// Une teinture d'effet de chapeau écrite ou retirée, et son journal.
bool store_item_effect(uint64 unique_id, uint16 number, t_itemid nameid, const bytes* entry, const bytes* before,
	uint32 account_id, uint32 author_char_id, const char* source) {
	uint64 uid = unique_id;
	uint16 effect = number;
	uint32 item = nameid;
	{
		SqlStmt stmt{ *mmysql_handle };
		uint8 version = STORED_VERSION;
		uint32 author = author_char_id;
		bool ok;
		if (entry != nullptr) {
			ok = SQL_SUCCESS == stmt.Prepare("REPLACE INTO `moonclient_item_effect_dyes` (`unique_id`, `hat_effect`, `nameid`, `version`, `data`, `char_id`, `updated_at`) VALUES (?, ?, ?, ?, ?, ?, NOW())")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT64, &uid, sizeof(uid))
			  && SQL_SUCCESS == stmt.BindParam(1, SQLDT_UINT16, &effect, sizeof(effect))
			  && SQL_SUCCESS == stmt.BindParam(2, SQLDT_UINT32, &item, sizeof(item))
			  && SQL_SUCCESS == stmt.BindParam(3, SQLDT_UINT8, &version, sizeof(version))
			  && SQL_SUCCESS == stmt.BindParam(4, SQLDT_BLOB, const_cast<uint8*>(entry->data()), entry->size())
			  && SQL_SUCCESS == stmt.BindParam(5, SQLDT_UINT32, &author, sizeof(author))
			  && SQL_SUCCESS == stmt.Execute();
		} else {
			ok = SQL_SUCCESS == stmt.Prepare("DELETE FROM `moonclient_item_effect_dyes` WHERE `unique_id` = ? AND `hat_effect` = ?")
			  && SQL_SUCCESS == stmt.BindParam(0, SQLDT_UINT64, &uid, sizeof(uid))
			  && SQL_SUCCESS == stmt.BindParam(1, SQLDT_UINT16, &effect, sizeof(effect))
			  && SQL_SUCCESS == stmt.Execute();
		}
		if (!ok) {
			SqlStmt_ShowDebug(stmt);
			return false;
		}
	}
	// 🔴 LE JOURNAL : qui a teint quel effet de quel exemplaire, avant et après.
	SqlStmt log{ *mmysql_handle };
	uint32 account = account_id;
	uint32 author = author_char_id;
	static uint8 no_byte = 0;
	bytes empty;
	const bytes& was = before != nullptr ? *before : empty;
	const bytes& now = entry != nullptr ? *entry : empty;
	uint8* was_at = was.empty() ? &no_byte : const_cast<uint8*>(was.data());
	uint8* now_at = now.empty() ? &no_byte : const_cast<uint8*>(now.data());
	if (SQL_SUCCESS != log.Prepare("INSERT INTO `moonclient_item_effect_dye_log` (`logged_at`, `account_id`, `char_id`, `unique_id`, `hat_effect`, `nameid`, `source`, `before_data`, `after_data`) VALUES (NOW(), ?, ?, ?, ?, ?, ?, ?, ?)")
	||  SQL_SUCCESS != log.BindParam(0, SQLDT_UINT32, &account, sizeof(account))
	||  SQL_SUCCESS != log.BindParam(1, SQLDT_UINT32, &author, sizeof(author))
	||  SQL_SUCCESS != log.BindParam(2, SQLDT_UINT64, &uid, sizeof(uid))
	||  SQL_SUCCESS != log.BindParam(3, SQLDT_UINT16, &effect, sizeof(effect))
	||  SQL_SUCCESS != log.BindParam(4, SQLDT_UINT32, &item, sizeof(item))
	||  SQL_SUCCESS != log.BindParam(5, SQLDT_STRING, const_cast<char*>(source), strlen(source))
	||  SQL_SUCCESS != log.BindParam(6, SQLDT_BLOB, was_at, was.size())
	||  SQL_SUCCESS != log.BindParam(7, SQLDT_BLOB, now_at, now.size())
	||  SQL_SUCCESS != log.Execute())
		SqlStmt_ShowDebug(log);
	ShowInfo("style_layers: effet %u de l'exemplaire %" PRIu64 " (objet %u) %s par le personnage %u (%s).\n", static_cast<uint32>(number), unique_id, nameid,
		entry != nullptr ? "teint" : "deteint", author_char_id, source);
	return true;
}

// Les numéros d'effet teints d'un exemplaire, lus en base.
std::vector<uint16> item_effect_numbers(uint64 unique_id) {
	std::vector<uint16> numbers;
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "SELECT `hat_effect` FROM `moonclient_item_effect_dyes` WHERE `unique_id` = '%" PRIu64 "'", unique_id)) {
		Sql_ShowDebug(mmysql_handle);
		return numbers;
	}
	while (Sql_NextRow(mmysql_handle) == SQL_SUCCESS) {
		char* data = nullptr;
		Sql_GetData(mmysql_handle, 0, &data, nullptr);
		if (data != nullptr)
			numbers.push_back(static_cast<uint16>(strtoul(data, nullptr, 10)));
	}
	Sql_FreeResult(mmysql_handle);
	return numbers;
}

// ── Ce qui s'affiche ────────────────────────────────────────────────────────

// LA CLÉ DE L'OISEAU que `sd` montre, d'après le style de corps qu'il annonce,
// ou zéro sans faucon sorti. Les mêmes oiseaux que chez le client : le tireur
// d'élite a son faucon, le ranger sa chouette, le Wind Hawk son épervier, et
// trois métiers portent un monstre.
uint32 shown_falcon_key(const map_session_data& sd) {
	if (!pc_isfalcon(&sd))
		return 0;
	switch (sd.vd.look[LOOK_BODY2]) {
		case JOB_SNIPER: return FALCON_KEY_SNIPER;
		case JOB_GANGSI: return FALCON_KEY_GANGSI;
		case JOB_DEATH_KNIGHT: return FALCON_KEY_DEATH_KNIGHT;
		case JOB_DARK_COLLECTOR: return FALCON_KEY_DARK_COLLECTOR;
		case JOB_RANGER: case JOB_RANGER_T: case JOB_BABY_RANGER: case RANGER_ALTERNATE_OUTFIT:
			return FALCON_KEY_OWL;
		case JOB_WINDHAWK: case JOB_WINDHAWK2: return FALCON_KEY_WINDHAWK;
		default: return FALCON_KEY_HAWK;
	}
}

// Le type de chariot que `sd` pousse, ou zéro.
uint32 pushed_cart_type(map_session_data& sd) {
#ifdef NEW_CARTS
	const status_change_entry* sce = sd.sc.getSCE(SC_PUSH_CART);
	return sce != nullptr && sce->val1 > 0 ? static_cast<uint32>(sce->val1) : 0;
#else
	return 0;
#endif
}

// LE CHARIOT DE CETTE CLÉ EST-IL CELUI QUE `sd` POUSSE ? Son type ; et, pour un
// super novice, aussi son chariot à lui. ⚠ LES DEUX POUR LE SUPER NOVICE : sous
// un costume, le client lui montre le chariot ordinaire du type, et c'est lui qui
// choisit l'image.
bool cart_key_shown(map_session_data& sd, uint32 key) {
	const uint32 type = pushed_cart_type(sd);
	if (type == 0)
		return false;
	return key == type || (key == CART_KEY_SUPER_NOVICE && (sd.class_ & MAPID_SECONDMASK) == MAPID_SUPER_NOVICE);
}

// L'oiseau ou le chariot de cette entrée est-il celui que `sd` montre ?
bool accessory_shown(map_session_data& sd, uint8 layer, uint32 key) {
	if (layer == MOONCLIENT_STYLE_LAYER_FALCON)
		return key != 0 && key == shown_falcon_key(sd);
	return layer == MOONCLIENT_STYLE_LAYER_CART && cart_key_shown(sd, key);
}

// Un emplacement MONTRÉ : ses deux équipements, l'apparence affichée, et celle
// qu'un `setlook` y a posée (le transmog du styliste), zéro sans.
struct s_shown {
	equip_index normal;
	equip_index costume;
	int32 view;
	int32 transmog;
};

std::array<s_shown, SHOWN_ITEMS_MAX> shown_slots(const map_session_data& sd) {
	return { {
		{ EQI_HEAD_TOP, EQI_COSTUME_HEAD_TOP, sd.status.head_top, sd.setlook_head_top },
		{ EQI_HEAD_MID, EQI_COSTUME_HEAD_MID, sd.status.head_mid, sd.setlook_head_mid },
		{ EQI_HEAD_LOW, EQI_COSTUME_HEAD_LOW, sd.status.head_bottom, sd.setlook_head_bottom },
		{ EQI_GARMENT, EQI_COSTUME_GARMENT, sd.status.robe, sd.setlook_robe },
	} };
}

// L'exemplaire qu'un joueur AFFICHE à un emplacement, ou -1. Le costume l'emporte,
// sauf sur une carte sans costume ou s'il masque les siens. L'objet porte
// l'apparence montrée ; sous un transmog, c'est celui que l'apparence posée
// recouvre, qui la porte alors à sa place.
int32 shown_index(const map_session_data& sd, const s_shown& s) {
	if (s.view == 0)
		return -1;
	const bool costumes = !map_getmapflag(sd.m, MF_NOCOSTUME) && !sd.status.disable_showcostumes;
	int32 covered = -1;
	for (const equip_index eqi : { s.costume, s.normal }) {
		if (eqi == s.costume && !costumes)
			continue;
		const int16 idx = sd.equip_index[eqi];
		if (idx < 0 || sd.inventory_data[idx] == nullptr)
			continue;
		if (static_cast<int32>(sd.inventory_data[idx]->look) == s.view)
			return idx;
		if (covered < 0)
			covered = idx;
	}
	return s.transmog != 0 && s.transmog == s.view ? covered : -1;
}

// 🔴 UNE TEINTURE D'EXEMPLAIRE EST FAITE POUR UN SPRITE : sa clé rangée dit lequel.
// Le numéro de l'objet désigne son apparence propre ; une autre valeur, l'apparence
// d'un transmog. Sous une autre apparence, elle DORT : elle peindrait les rampes
// d'un autre sprite.
uint32 dye_key_for(t_itemid nameid, uint32 own_look, int32 shown_view) {
	return static_cast<uint32>(shown_view) == own_look ? static_cast<uint32>(nameid) : static_cast<uint32>(shown_view);
}

bool dye_fits(const s_item_dye& dye, t_itemid nameid, uint32 own_look, int32 shown_view) {
	const uint32 key = view_of(dye.entry.data()).key;
	return key == static_cast<uint32>(nameid) ? static_cast<uint32>(shown_view) == own_look : key == static_cast<uint32>(shown_view);
}

// Le bloc d'un joueur : sa tête, sa peau, et ses exemplaires affichés.
bytes compose_block(map_session_data& owner) {
	bytes block(BLOCK_HEAD, 0);
	write_u32(block.data(), static_cast<uint32>(owner.id));
	uint8 count = 0;
	const s_style_layer_state& state = loaded_state(owner);
	const uint32 head_key = (static_cast<uint32>(owner.status.hair) << HEAD_KEY_SHIFT) | (static_cast<uint32>(owner.status.hair_color) & HEAD_KEY_LOW);
	for (const bytes& e : state.character) {
		const s_entry_view v = view_of(e.data());
		// ⚠ TOUTES LES SUITES ET TOUTES LES PEAUX DES CORPS : leur clé est un
		// condensé que seul le client sait rattacher au corps qu'il charge.
		// 🔴 L'OISEAU ET LE CHARIOT PORTÉS SEULEMENT : une teinture qui dort ne sort pas.
		const bool shown = (v.layer == MOONCLIENT_STYLE_LAYER_HEAD && v.key == head_key) || v.layer == MOONCLIENT_STYLE_LAYER_SKIN
			|| body_layer(v.layer) || (accessory_layer(v.layer) && accessory_shown(owner, v.layer, v.key));
		if (!shown)
			continue;
		block.insert(block.end(), e.begin(), e.end());
		++count;
	}
	std::unordered_set<int32> seen;
	for (const s_shown& s : shown_slots(owner)) {
		const int32 idx = shown_index(owner, s);
		// Un objet qui couvre deux emplacements ne s'affiche qu'une fois.
		if (idx < 0 || !seen.insert(idx).second)
			continue;
		const item& it = owner.inventory.u.items_inventory[idx];
		if (it.unique_id == 0)
			continue;
		const std::optional<s_item_dye>& dye = item_dye(it.unique_id);
		// 🔴 L'IDENTITÉ SE RECOUPE : un `unique_id` réemployé ne repeint pas un autre objet.
		if (!dye || dye->nameid != it.nameid || !dye_fits(*dye, it.nameid, owner.inventory_data[idx]->look, s.view))
			continue;
		bytes e = dye->entry;
		// La teinture voyage sous l'apparence AFFICHÉE.
		write_u32(e.data() + 2, static_cast<uint32>(s.view));
		block.insert(block.end(), e.begin(), e.end());
		++count;
	}
	// LES EFFETS DE CHAPEAU AFFICHÉS : la teinture de l'exemplaire qui pose chacun.
	// 🔴 L'IDENTITÉ SE RECOUPE comme pour une coiffe, et rien d'un objet rangé ne sort.
	for (const int16 effect : owner.ud.hatEffects) {
		const uint16 number = static_cast<uint16>(effect);
		if (!hat_effect_shown(owner, number))
			continue;
		const int16 idx = hat_effect_item(owner, number);
		if (idx < 0)
			continue;
		const item& it = owner.inventory.u.items_inventory[idx];
		const std::optional<s_item_dye>& dye = item_effect_dye(it.unique_id, number);
		if (!dye || dye->nameid != it.nameid)
			continue;
		block.insert(block.end(), dye->entry.begin(), dye->entry.end());
		++count;
	}
	block[4] = count;
	return block;
}

// Le bloc d'un compagnon : sa teinture sous son gid, si elle a été faite pour sa
// classe d'aujourd'hui ; un bloc vide sinon. Rien si l'unité n'est pas un
// compagnon qu'on montre.
std::optional<bytes> compose_companion_block(block_list& bl) {
	const std::optional<s_companion> c = companion_of(bl);
	if (!c)
		return std::nullopt;
	bytes block(BLOCK_HEAD, 0);
	write_u32(block.data(), static_cast<uint32>(bl.id));
	const std::optional<s_companion_dye>& dye = companion_dye(c->kind, c->companion_id);
	// 🔴 UNE TEINTURE QUI DORT NE SORT PAS : faite pour une autre classe, elle
	// peindrait les rampes d'un autre sprite.
	if (dye && dye->class_ == c->class_) {
		block.insert(block.end(), dye->entry.begin(), dye->entry.end());
		block[4] = 1;
	}
	return block;
}

// Le compagnon se montre-t-il à `viewer` ? Ni lui ni son maître ne doivent lui
// être cachés, et il ne porte pas l'apparence invisible.
bool companion_seen_by(block_list& bl, const map_session_data& master, const map_session_data& viewer) {
	const view_data* vd = status_get_viewdata(&bl);
	if (vd == nullptr || vd->look[LOOK_BASE] == JT_INVISIBLE)
		return false;
	if (clif_hidden_unit_withheld(bl, viewer))
		return false;
	return &viewer == &master || !clif_hidden_unit_withheld(master, viewer);
}

// Une trame de ZC autour d'une charge, compressée au-delà du seuil.
bytes frame_of(const bytes& raw) {
	bytes body = raw;
	uint8 flags = 0;
	if (raw.size() > MOONCLIENT_STYLE_LAYERS_ZIP_ABOVE) {
		unsigned long zipped_size = static_cast<unsigned long>(raw.size() + raw.size() / 100 + 64);
		bytes zipped(zipped_size);
		if (encode_zip(zipped.data(), &zipped_size, raw.data(), static_cast<unsigned long>(raw.size())) == 0 && zipped_size < raw.size()) {
			zipped.resize(zipped_size);
			body = std::move(zipped);
			flags = MOONCLIENT_STYLE_LAYERS_ZIPPED;
		}
	}
	bytes frame(ZC_HEAD + body.size());
	PACKET_ZC_MOONCLIENT_STYLE_LAYERS* p = reinterpret_cast<PACKET_ZC_MOONCLIENT_STYLE_LAYERS*>(frame.data());
	p->packetType = HEADER_ZC_MOONCLIENT_STYLE_LAYERS;
	p->packetLength = static_cast<int16>(frame.size());
	p->flags = flags;
	p->raw_size = static_cast<uint16>(raw.size());
	memcpy(frame.data() + ZC_HEAD, body.data(), body.size());
	return frame;
}

// Qui reçoit la diffusion : voir sa définition.
bool layers_viewer(const map_session_data& sd);

void send_frame(const map_session_data& sd, const bytes& frame) {
	const int32 fd = sd.fd;
	if (!session_isActive(fd))
		return;
	WFIFOHEAD(fd, frame.size());
	memcpy(WFIFOP(fd, 0), frame.data(), frame.size());
	WFIFOSET(fd, frame.size());
}

// Le bloc de `owner`, à un joueur en vue (callback de map_foreachinallrange et
// map_foreachinviewring). va_arg : le propriétaire, la trame, 1 si le
// propriétaire la reçoit aussi.
int32 send_area_sub(block_list* bl, va_list ap) {
	map_session_data* tsd = BL_CAST(BL_PC, bl);
	const map_session_data* owner = va_arg(ap, const map_session_data*);
	const bytes* frame = va_arg(ap, const bytes*);
	const int32 with_self = va_arg(ap, int32);
	if (tsd == nullptr || owner == nullptr)
		return 0;
	if (tsd == owner && with_self == 0)
		return 0;
	// 🔴 DESTINATAIRE PAR DESTINATAIRE, jamais clif_send(AREA) : un client qui
	// n'a pas le bit ne connaît pas l'opcode.
	if (!layers_viewer(*tsd))
		return 0;
	if (tsd != owner && clif_hidden_unit_withheld(*owner, *tsd))
		return 0;
	send_frame(*tsd, *frame);
	return 1;
}

void send_area(map_session_data& owner, const bytes& block, bool with_self) {
	const bytes frame = frame_of(block);
	map_foreachinallrange(send_area_sub, &owner, AREA_SIZE, BL_PC, static_cast<const map_session_data*>(&owner), &frame, static_cast<int32>(with_self));
	map_foreachinviewring(send_area_sub, &owner, 0, static_cast<const map_session_data*>(&owner), &frame, static_cast<int32>(with_self));
	s_style_layer_state& state = state_of(owner);
	state.last_block = block;
	state.broadcast = true;
}

// Le bloc d'un compagnon, à un joueur en vue (callback BL_PC). va_arg : le
// compagnon, son maître, la trame.
int32 send_companion_sub(block_list* bl, va_list ap) {
	map_session_data* tsd = BL_CAST(BL_PC, bl);
	block_list* companion = va_arg(ap, block_list*);
	const map_session_data* master = va_arg(ap, const map_session_data*);
	const bytes* frame = va_arg(ap, const bytes*);
	if (tsd == nullptr || companion == nullptr || master == nullptr)
		return 0;
	// 🔴 DESTINATAIRE PAR DESTINATAIRE, et rien de ce qu'il ne voit pas.
	if (!layers_viewer(*tsd) || !companion_seen_by(*companion, *master, *tsd))
		return 0;
	send_frame(*tsd, *frame);
	return 1;
}

// Le bloc d'un compagnon, à la zone, son maître compris. `even_empty` : un bloc
// vide part aussi, pour effacer une teinture retirée.
void send_companion_area(block_list& bl, bool even_empty) {
	const std::optional<s_companion> c = companion_of(bl);
	const std::optional<bytes> block = compose_companion_block(bl);
	if (!c || !block || (!even_empty && (*block)[4] == 0))
		return;
	const bytes frame = frame_of(*block);
	map_foreachinallrange(send_companion_sub, &bl, AREA_SIZE, BL_PC, &bl, static_cast<const map_session_data*>(c->master), &frame);
	map_foreachinviewring(send_companion_sub, &bl, 0, &bl, static_cast<const map_session_data*>(c->master), &frame);
}

// Les compagnons en vue de `self` (callback BL_HOM|BL_PET) : va_arg = la liste à
// remplir, `self`.
int32 collect_companion_sub(block_list* bl, va_list ap) {
	std::vector<block_list*>* out = va_arg(ap, std::vector<block_list*>*);
	const map_session_data* self = va_arg(ap, const map_session_data*);
	const std::optional<s_companion> c = companion_of(*bl);
	if (!c || !companion_seen_by(*bl, *c->master, *self))
		return 0;
	out->push_back(bl);
	return 1;
}

// Le joueur en vue de `self` a-t-il un bloc à lui envoyer ? Rassemble ceux qui
// ne lui sont pas cachés, en trames de MOONCLIENT_STYLE_LAYERS_RAW_MAX au plus.
void send_seen(map_session_data& sd);

// Rassemble les joueurs en vue de `self` qui ne lui sont pas cachés.
int32 collect_sub(block_list* bl, va_list ap) {
	map_session_data* owner = BL_CAST(BL_PC, bl);
	std::vector<map_session_data*>* out = va_arg(ap, std::vector<map_session_data*>*);
	const map_session_data* self = va_arg(ap, const map_session_data*);
	if (owner == nullptr || owner == self || owner->state.spectator)
		return 0;
	if (clif_hidden_unit_withheld(*owner, *self))
		return 0;
	out->push_back(owner);
	return 1;
}

// ── L'atelier ───────────────────────────────────────────────────────────────

bool atelier_open(const map_session_data& sd, const s_style_layer_state& state) {
	if (!state.atelier_open || DIFF_TICK(state.atelier_until, gettick()) <= 0)
		return false;
	const npc_data* nd = map_id2nd(state.atelier_npc);
	if (nd == nullptr || nd->m != state.atelier_m || sd.m != state.atelier_m)
		return false;
	return distance_xy(sd.x, sd.y, state.atelier_x, state.atelier_y) <= MOONCLIENT_STYLE_ATELIER_CELLS;
}

void close_atelier(map_session_data& sd, s_style_layer_state& state) {
	if (!state.atelier_open)
		return;
	state.atelier_open = false;
	style_layers_verdict(sd, MOONCLIENT_STYLE_SUBJECT_ATELIER, MOONCLIENT_STYLE_ATELIER_CLOSED, 0, 0);
}

// Un état où rien ne se teint : la mort, un échange, une boutique ou un storage
// ouverts, un dialogue avec un autre PNJ que le styliste.
bool busy(const map_session_data& sd, const s_style_layer_state& state) {
	if (pc_isdead(&sd) || sd.trade_partner.id != 0)
		return true;
	if (pc_cant_act2(const_cast<map_session_data*>(&sd)))
		return true;
	return sd.npc_id != 0 && !(state.atelier_open && sd.npc_id == state.atelier_npc);
}

// Une entrée du CZ, lue et jugée.
struct s_request_entry {
	const uint8* p;
	s_entry_view view;
};

} // namespace

namespace {

// 🔴 QUI REÇOIT LA DIFFUSION : un joueur vérifié, ou le spectateur qui a le droit
// de VOIR. Plus large que la garde des CZ (`client_verified`) : un spectateur
// n'émet rien.
bool layers_viewer(const map_session_data& sd) {
	return sd.state.client_verified || (sd.state.spectator && sd.state.moonclient_cosmetic);
}

} // namespace

void style_layers_verdict(map_session_data& sd, uint8 subject, uint8 result, uint16 wait_ms, uint32 detail) {
	if (!sd.state.client_verified)
		return;
	PACKET_ZC_MOONCLIENT_STYLE_VERDICT p{};
	p.packetType = HEADER_ZC_MOONCLIENT_STYLE_VERDICT;
	p.packetLength = sizeof(p);
	p.subject = subject;
	p.result = result;
	p.wait_ms = wait_ms;
	p.detail = detail;
	const int32 fd = sd.fd;
	if (!session_isActive(fd))
		return;
	WFIFOHEAD(fd, sizeof(p));
	memcpy(WFIFOP(fd, 0), &p, sizeof(p));
	WFIFOSET(fd, sizeof(p));
}

void style_layers_handshake(map_session_data& sd) {
	if (!sd.state.client_verified)
		return;
	s_style_layer_state& state = state_of(sd);
	// L'atelier ne survit pas à un changement de carte.
	if (state.atelier_open && sd.m != state.atelier_m)
		close_atelier(sd, state);
	else if (state.atelier_open)
		style_layers_verdict(sd, MOONCLIENT_STYLE_SUBJECT_ATELIER, MOONCLIENT_STYLE_ATELIER_OPEN, 0,
			static_cast<uint32>(std::max<t_tick>(0, DIFF_TICK(state.atelier_until, gettick()))));

	// Le sien, à lui et aux autres : ils ne l'ont peut-être pas encore.
	const bytes own = compose_block(sd);
	send_area(sd, own, true);

	send_seen(sd);
}

void style_layers_spectator_join(map_session_data& sd) {
	if (!sd.state.spectator || !layers_viewer(sd))
		return;
	send_seen(sd);
}

namespace {

void send_seen(map_session_data& sd) {
	// Ceux des autres, à lui, par trames de MOONCLIENT_STYLE_LAYERS_RAW_MAX au plus.
	std::vector<map_session_data*> seen;
	map_foreachinallrange(collect_sub, &sd, pc_view_range(sd), BL_PC, &seen, static_cast<const map_session_data*>(&sd));
	bytes raw;
	for (map_session_data* owner : seen) {
		const bytes block = compose_block(*owner);
		if (block[4] == 0)
			continue; // rien à dire de celui-là
		// ⚠ UN JOUEUR N'EST JAMAIS COUPÉ ENTRE DEUX TRAMES.
		if (raw.size() + block.size() > MOONCLIENT_STYLE_LAYERS_RAW_MAX) {
			send_frame(sd, frame_of(raw));
			raw.clear();
		}
		raw.insert(raw.end(), block.begin(), block.end());
	}
	// Puis les compagnons en vue, chacun sous son gid.
	std::vector<block_list*> companions;
	map_foreachinallrange(collect_companion_sub, &sd, pc_view_range(sd), BL_HOM | BL_PET, &companions, static_cast<const map_session_data*>(&sd));
	for (block_list* companion : companions) {
		const std::optional<bytes> block = compose_companion_block(*companion);
		if (!block || (*block)[4] == 0)
			continue;
		if (raw.size() + block->size() > MOONCLIENT_STYLE_LAYERS_RAW_MAX) {
			send_frame(sd, frame_of(raw));
			raw.clear();
		}
		raw.insert(raw.end(), block->begin(), block->end());
	}
	if (!raw.empty())
		send_frame(sd, frame_of(raw));
}

} // namespace

void style_layers_spawn(map_session_data& owner) {
	// Un spectateur ne se montre pas : rien de lui ne se compose ni ne se lit.
	if (owner.state.spectator)
		return;
	const bytes block = compose_block(owner);
	// Rien à dire, et rien n'a été dit : personne n'a de teinture à oublier.
	if (block[4] == 0 && !state_of(owner).broadcast)
		return;
	send_area(owner, block, false);
}

void style_layers_single(map_session_data& sd, map_session_data& owner) {
	if (!layers_viewer(sd) || &sd == &owner || owner.state.spectator)
		return;
	const bytes block = compose_block(owner);
	if (block[4] == 0)
		return;
	send_frame(sd, frame_of(block));
}

void style_layers_companion_spawn(const block_list& bl) {
	if (bl.type != BL_HOM && bl.type != BL_PET)
		return;
	// L'apparition se dit sur une unité constante ; la lecture de sa vue et de son
	// état ne la modifie pas.
	send_companion_area(const_cast<block_list&>(bl), false);
}

void style_layers_companion_single(map_session_data& sd, block_list& bl) {
	if ((bl.type != BL_HOM && bl.type != BL_PET) || !layers_viewer(sd))
		return;
	const std::optional<s_companion> c = companion_of(bl);
	if (!c || !companion_seen_by(bl, *c->master, sd))
		return;
	const std::optional<bytes> block = compose_companion_block(bl);
	if (!block || (*block)[4] == 0)
		return;
	send_frame(sd, frame_of(*block));
}

void style_layers_forget_companion(uint8 kind, int32 companion_id) {
	if (companion_id <= 0)
		return;
	const uint64 key = companion_key(static_cast<e_companion_kind>(kind), static_cast<uint32>(companion_id));
	if (SQL_SUCCESS != Sql_Query(mmysql_handle, "DELETE FROM `moonclient_companion_dyes` WHERE `kind` = '%u' AND `companion_id` = '%d'", static_cast<uint32>(kind), companion_id))
		Sql_ShowDebug(mmysql_handle);
	s_companion_dyes.erase(key);
}

void style_layers_look_changed(map_session_data& owner) {
	if (owner.prev == nullptr || owner.state.spectator)
		return; // pas encore sur la carte : son apparition le dira
	const bytes block = compose_block(owner);
	const s_style_layer_state& state = state_of(owner);
	if (state.broadcast ? state.last_block == block : block[4] == 0)
		return;
	send_area(owner, block, true);
}

void style_layers_atelier(map_session_data& sd, const npc_data& nd, uint32 duration_s) {
	s_style_layer_state& state = state_of(sd);
	if (duration_s == 0) {
		close_atelier(sd, state);
		return;
	}
	const uint32 seconds = std::min<uint32>(duration_s, MOONCLIENT_STYLE_ATELIER_MAX_S);
	state.atelier_open = true;
	state.atelier_npc = nd.id;
	state.atelier_m = nd.m;
	state.atelier_x = nd.x;
	state.atelier_y = nd.y;
	state.atelier_until = gettick() + static_cast<t_tick>(seconds) * 1000;
	style_layers_verdict(sd, MOONCLIENT_STYLE_SUBJECT_ATELIER, MOONCLIENT_STYLE_ATELIER_OPEN, 0, seconds * 1000);
}

void style_layers_on_logout(const map_session_data& sd) {
	s_states.erase(sd.status.char_id);
}

void style_layers_final() {
	s_states.clear();
	s_item_dyes.clear();
	s_companion_dyes.clear();
}

// ── Le CZ ───────────────────────────────────────────────────────────────────

namespace {

// Une teinture de compagnon à écrire : qui, pour quelle classe, et l'unité à
// rediffuser.
struct s_companion_change {
	e_companion_kind kind;
	uint32 companion_id;
	uint32 class_;
	int32 unit_id;
	std::optional<bytes> entry; // rien : retirer
};

// Le jugement complet d'une trame. Rend le résultat ; n'écrit rien qu'accepté.
// `changed_units` reçoit les compagnons dont la teinture a changé.
e_moonclient_style_result apply_request(map_session_data& sd, const uint8* frame, size_t length, uint16& wait_ms, std::vector<int32>& changed_units) {
	s_style_layer_state& state = state_of(sd);
	const t_tick now = gettick();

	// ── Le plafond d'octets : chaque trame compte, refusée ou non ──────────
	if (state.window_start == 0 || DIFF_TICK(now, state.window_start) >= BYTES_WINDOW_MS) {
		state.window_start = now;
		state.window_bytes = 0;
	}
	state.window_bytes += static_cast<uint32>(length);
	if (state.window_bytes > MOONCLIENT_STYLE_LAYERS_BYTES_PER_MINUTE) {
		wait_ms = static_cast<uint16>(std::min<t_tick>(UINT16_MAX, std::max<t_tick>(0, BYTES_WINDOW_MS - DIFF_TICK(now, state.window_start))));
		return MOONCLIENT_STYLE_CAP;
	}

	// ── La structure ───────────────────────────────────────────────────────
	if (length < sizeof(PACKET_CZ_MOONCLIENT_STYLE_LAYERS) || length > MOONCLIENT_STYLE_LAYERS_CZ_MAX)
		return MOONCLIENT_STYLE_MALFORMED;
	const PACKET_CZ_MOONCLIENT_STYLE_LAYERS* head = reinterpret_cast<const PACKET_CZ_MOONCLIENT_STYLE_LAYERS*>(frame);
	if ((head->flags & ~MOONCLIENT_STYLE_LAYERS_CLEAR_CHARACTER) != 0)
		return MOONCLIENT_STYLE_MALFORMED;
	const bool clear_character = (head->flags & MOONCLIENT_STYLE_LAYERS_CLEAR_CHARACTER) != 0;
	if (head->count > REQUEST_ENTRIES_MAX)
		return MOONCLIENT_STYLE_CAP;
	if (head->count == 0 && !clear_character)
		return MOONCLIENT_STYLE_MALFORMED;
	std::vector<s_request_entry> entries;
	size_t at = sizeof(PACKET_CZ_MOONCLIENT_STYLE_LAYERS);
	for (int32 i = 0; i < head->count; ++i) {
		const e_moonclient_style_result checked = check_entry(frame + at, length - at, e_entry_form::request);
		if (checked != MOONCLIENT_STYLE_ACCEPTED)
			return checked;
		const s_entry_view view = view_of(frame + at);
		// Un calque, une entrée : la même tête, la peau du visage, le même corps ou
		// le même emplacement deux fois.
		for (const s_request_entry& other : entries) {
			const bool keyed = view.layer == MOONCLIENT_STYLE_LAYER_HEAD || body_layer(view.layer) || view.layer == MOONCLIENT_STYLE_LAYER_COMPANION
				|| view.layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT || accessory_layer(view.layer);
			const bool same_target = other.view.layer == view.layer && (!keyed || other.view.key == view.key);
			if (same_target)
				return MOONCLIENT_STYLE_KEY;
		}
		entries.push_back(s_request_entry{ frame + at, view });
		at += view.size;
	}
	if (at != length)
		return MOONCLIENT_STYLE_MALFORMED;

	// ── L'état du joueur ───────────────────────────────────────────────────
	if (busy(sd, state))
		return MOONCLIENT_STYLE_BUSY;
	const s_style_layer_state& loaded = loaded_state(sd);
	if (loaded.load_failed)
		return MOONCLIENT_STYLE_UNAVAILABLE;

	// ── Les objets : portés ici, maintenant, et à l'atelier ────────────────
	struct s_item_change {
		int16 idx;
		uint64 unique_id;
		t_itemid nameid;
		std::optional<bytes> entry; // rien : retirer
	};
	std::vector<s_item_change> items;
	std::vector<s_companion_change> companions;
	for (const s_request_entry& e : entries) {
		const std::optional<s_slot> slot = slot_of(e.view.layer);
		if (!slot)
			continue;
		// Auprès du styliste seulement, si l'option l'exige. Sans elle, les gardes
		// qui suivent suffisent : l'objet est celui que l'émetteur porte.
		if (battle_config.moonclient_style_atelier && !atelier_open(sd, state))
			return MOONCLIENT_STYLE_NO_ATELIER;
		// 🔴 L'OBJET SE TROUVE DANS L'ÉQUIPEMENT DE LA SESSION ÉMETTRICE, et nulle
		// part ailleurs : jamais d'identifiant global lu du client.
		const int16 idx = sd.equip_index[slot->eqi];
		if (idx < 0 || idx >= MAX_INVENTORY || sd.inventory_data[idx] == nullptr)
			return MOONCLIENT_STYLE_NOT_WORN;
		const item& it = sd.inventory.u.items_inventory[idx];
		if (it.nameid != e.view.key || (it.equip & slot->eqp) == 0 || it.unique_id == 0 || sd.inventory_data[idx]->type != IT_ARMOR)
			return MOONCLIENT_STYLE_NOT_WORN;
		// Un objet qui couvre deux emplacements ne se teint qu'une fois par trame.
		for (const s_item_change& other : items)
			if (other.idx == idx)
				return MOONCLIENT_STYLE_KEY;
		// L'apparence sur laquelle le joueur a réglé : celle que l'exemplaire
		// affiche, transmog compris ; la sienne s'il ne se montre pas.
		const uint32 own_look = sd.inventory_data[idx]->look;
		int32 shown_view = static_cast<int32>(own_look);
		for (const s_shown& s : shown_slots(sd))
			if (shown_index(sd, s) == idx) {
				shown_view = s.view;
				break;
			}
		// Un transmog dont l'apparence porte le numéro même de l'objet se lirait
		// comme son apparence propre : il ne se teint pas.
		if (static_cast<uint32>(shown_view) != own_look && static_cast<uint32>(shown_view) == static_cast<uint32>(it.nameid))
			return MOONCLIENT_STYLE_KEY;
		s_item_change change{ idx, it.unique_id, it.nameid, std::nullopt };
		if (has_content(e.view)) {
			bytes entry(e.p, e.p + e.view.size);
			entry[1] = slot->layer;
			write_u32(entry.data() + 2, dye_key_for(it.nameid, own_look, shown_view));
			// Seul le drapeau de queue se range : il dit comment relire l'entrée.
			entry[7] = e.view.flags & MOONCLIENT_STYLE_LAYER_FLAG_TAIL;
			change.entry = std::move(entry);
		}
		items.push_back(std::move(change));
	}

	// ── Les compagnons : celui de la session, là, de la classe attendue ────
	for (const s_request_entry& e : entries) {
		if (e.view.layer != MOONCLIENT_STYLE_LAYER_COMPANION)
			continue;
		// Auprès du styliste seulement, si l'option l'exige : comme un item (D23).
		if (battle_config.moonclient_style_atelier && !atelier_open(sd, state))
			return MOONCLIENT_STYLE_NO_ATELIER;
		// 🔴 LE COMPAGNON SE LIT DANS LA SESSION ÉMETTRICE, jamais par un
		// identifiant du client : la clé n'est que la classe attendue.
		block_list* bl = active_companion(sd, e.view.key);
		const std::optional<s_companion> c = bl != nullptr ? companion_of(*bl) : std::nullopt;
		if (!c)
			return MOONCLIENT_STYLE_NOT_WORN;
		for (const s_companion_change& other : companions)
			if (other.kind == c->kind)
				return MOONCLIENT_STYLE_KEY;
		s_companion_change change{ c->kind, c->companion_id, c->class_, bl->id, std::nullopt };
		if (has_content(e.view)) {
			bytes entry(e.p, e.p + e.view.size);
			entry[7] = e.view.flags & MOONCLIENT_STYLE_LAYER_FLAG_TAIL;
			change.entry = std::move(entry);
		}
		companions.push_back(std::move(change));
	}

	// ── Les effets de chapeau : affichés par la session, posés par ce qu'elle porte
	struct s_effect_change {
		uint64 unique_id;
		t_itemid nameid;
		uint16 number;
		std::optional<bytes> entry; // rien : retirer
	};
	std::vector<s_effect_change> effects;
	for (const s_request_entry& e : entries) {
		if (e.view.layer != MOONCLIENT_STYLE_LAYER_HAT_EFFECT)
			continue;
		if (effects.size() >= MOONCLIENT_STYLE_HAT_EFFECTS_MAX)
			return MOONCLIENT_STYLE_CAP;
		// Auprès du styliste seulement, si l'option l'exige : comme la coiffe (D28).
		if (battle_config.moonclient_style_atelier && !atelier_open(sd, state))
			return MOONCLIENT_STYLE_NO_ATELIER;
		// 🔴 L'EFFET SE LIT DANS LA SESSION ÉMETTRICE : affiché par elle, et posé par
		// un exemplaire qu'elle PORTE. Le CZ ne désigne ni objet ni exemplaire.
		const uint16 number = static_cast<uint16>(e.view.key);
		if (!hat_effect_shown(sd, number))
			return MOONCLIENT_STYLE_NOT_WORN;
		const int16 idx = hat_effect_item(sd, number);
		if (idx < 0)
			return MOONCLIENT_STYLE_NOT_WORN;
		const item& it = sd.inventory.u.items_inventory[idx];
		s_effect_change change{ it.unique_id, it.nameid, number, std::nullopt };
		if (has_content(e.view)) {
			bytes entry(e.p, e.p + e.view.size);
			entry[7] = 0;
			change.entry = std::move(entry);
		}
		effects.push_back(std::move(change));
	}

	// ── L'oiseau et le chariot : ceux que la session porte, là, maintenant ──
	for (const s_request_entry& e : entries) {
		if (!accessory_layer(e.view.layer))
			continue;
		// Auprès du styliste seulement, si l'option l'exige : comme un compagnon.
		if (battle_config.moonclient_style_atelier && !atelier_open(sd, state))
			return MOONCLIENT_STYLE_NO_ATELIER;
		// 🔴 LA CLÉ N'EST QUE L'IMAGE ATTENDUE : l'oiseau sorti et le chariot poussé
		// se lisent dans la session émettrice.
		if (!accessory_shown(sd, e.view.layer, e.view.key))
			return MOONCLIENT_STYLE_NOT_WORN;
	}

	// ── Les teintures du personnage ────────────────────────────────────────
	std::vector<bytes> character = clear_character ? std::vector<bytes>{} : loaded.character;
	const uint32 worn_head = (static_cast<uint32>(sd.status.hair) << HEAD_KEY_SHIFT) | (static_cast<uint32>(sd.status.hair_color) & HEAD_KEY_LOW);
	for (const s_request_entry& e : entries) {
		if (slot_of(e.view.layer) || e.view.layer == MOONCLIENT_STYLE_LAYER_COMPANION || e.view.layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT)
			continue;
		// La place qu'elle prend : la même tête, ou la peau.
		for (size_t i = 0; i < character.size(); ++i) {
			const s_entry_view v = view_of(character[i].data());
			if (v.layer == e.view.layer && v.key == e.view.key) {
				character.erase(character.begin() + i);
				break;
			}
		}
		if (!has_content(e.view))
			continue;
		bytes entry(e.p, e.p + e.view.size);
		entry[7] = e.view.flags & MOONCLIENT_STYLE_LAYER_FLAG_TAIL;
		character.push_back(std::move(entry));
		// Une suite et une peau par corps habillé : au-delà des variantes de la v7,
		// la plus ancienne de ce calque part, comme le corps qu'elle habillait.
		if (body_layer(e.view.layer)) {
			const uint8 layer = e.view.layer;
			const auto same_layer = [layer](const bytes& b) { return view_of(b.data()).layer == layer; };
			if (std::count_if(character.begin(), character.end(), same_layer) > MOONCLIENT_STYLE_MAX_VARIANTS)
				character.erase(std::find_if(character.begin(), character.end(), same_layer));
		}
		// Au plafond, la plus ancienne teinture de cheveux qui dort part ; jamais
		// celle qu'on porte, ni la peau. L'oiseau et le chariot n'y comptent pas :
		// leurs clés les bornent, une teinture par image.
		const auto counted = [&character]() {
			return static_cast<size_t>(std::count_if(character.begin(), character.end(),
				[](const bytes& b) { return !accessory_layer(view_of(b.data()).layer); }));
		};
		while (counted() > MOONCLIENT_STYLE_LAYERS_MAX) {
			auto sleeping = std::find_if(character.begin(), character.end(), [worn_head](const bytes& b) {
				const s_entry_view v = view_of(b.data());
				return v.layer == MOONCLIENT_STYLE_LAYER_HEAD && v.key != worn_head;
			});
			if (sleeping == character.end())
				return MOONCLIENT_STYLE_CAP;
			character.erase(sleeping);
		}
	}

	// ── Un renvoi identique ne fait rien ───────────────────────────────────
	// ⚠ OCTET À OCTET : comparer ne collisionne jamais.
	bool same = character == loaded.character;
	for (const s_item_change& change : items) {
		const std::optional<s_item_dye>& now_dye = item_dye(change.unique_id);
		const bool had = now_dye.has_value() && now_dye->nameid == change.nameid;
		if (change.entry ? !(had && now_dye->entry == *change.entry) : had)
			same = false;
	}
	for (const s_companion_change& change : companions) {
		const std::optional<s_companion_dye>& now_dye = companion_dye(change.kind, change.companion_id);
		const bool had = now_dye.has_value() && now_dye->class_ == change.class_;
		// Une teinture qui dort sous une autre classe compte comme absente : en
		// retirer une qu'on ne voit pas ne fait rien.
		if (change.entry ? !(had && now_dye->entry == *change.entry) : had)
			same = false;
	}
	for (const s_effect_change& change : effects) {
		const std::optional<s_item_dye>& now_dye = item_effect_dye(change.unique_id, change.number);
		const bool had = now_dye.has_value() && now_dye->nameid == change.nameid;
		if (change.entry ? !(had && now_dye->entry == *change.entry) : had)
			same = false;
	}
	if (same)
		return MOONCLIENT_STYLE_SAME;

	// ── La cadence ─────────────────────────────────────────────────────────
	if (state.next_allowed != 0 && DIFF_TICK(state.next_allowed, now) > 0) {
		wait_ms = static_cast<uint16>(std::min<t_tick>(UINT16_MAX, DIFF_TICK(state.next_allowed, now)));
		return MOONCLIENT_STYLE_TOO_SOON;
	}
	state.next_allowed = now + MOONCLIENT_STYLE_LAYERS_CADENCE_MS;

	// ── L'écriture, d'un seul tenant ───────────────────────────────────────
	// Les teintures d'avant, copiées : le cache peut bouger pendant l'écriture.
	std::vector<std::optional<bytes>> befores;
	for (const s_item_change& change : items) {
		const std::optional<s_item_dye>& before = item_dye(change.unique_id);
		befores.push_back(before ? std::optional<bytes>(before->entry) : std::nullopt);
	}
	std::vector<std::optional<bytes>> companion_befores;
	for (const s_companion_change& change : companions) {
		const std::optional<s_companion_dye>& before = companion_dye(change.kind, change.companion_id);
		companion_befores.push_back(before ? std::optional<bytes>(before->entry) : std::nullopt);
	}
	std::vector<std::optional<bytes>> effect_befores;
	for (const s_effect_change& change : effects) {
		const std::optional<s_item_dye>& before = item_effect_dye(change.unique_id, change.number);
		effect_befores.push_back(before ? std::optional<bytes>(before->entry) : std::nullopt);
	}
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle, "START TRANSACTION")) {
		Sql_ShowDebug(mmysql_handle);
		return MOONCLIENT_STYLE_UNAVAILABLE;
	}
	bool written = character == loaded.character || store_character(sd, character);
	for (size_t i = 0; written && i < items.size(); ++i) {
		const s_item_change& change = items[i];
		written = store_item(change.unique_id, change.nameid, change.entry ? &*change.entry : nullptr,
			befores[i] ? &*befores[i] : nullptr, sd.status.account_id, sd.status.char_id, "joueur");
	}
	for (size_t i = 0; written && i < companions.size(); ++i) {
		const s_companion_change& change = companions[i];
		written = store_companion(change.kind, change.companion_id, change.class_, change.entry ? &*change.entry : nullptr,
			companion_befores[i] ? &*companion_befores[i] : nullptr, sd.status.account_id, sd.status.char_id, "joueur");
	}
	for (size_t i = 0; written && i < effects.size(); ++i) {
		const s_effect_change& change = effects[i];
		written = store_item_effect(change.unique_id, change.number, change.nameid, change.entry ? &*change.entry : nullptr,
			effect_befores[i] ? &*effect_befores[i] : nullptr, sd.status.account_id, sd.status.char_id, "joueur");
	}
	if (SQL_SUCCESS != Sql_QueryStr(mmysql_handle, written ? "COMMIT" : "ROLLBACK")) {
		Sql_ShowDebug(mmysql_handle);
		written = false;
	}
	if (!written)
		return MOONCLIENT_STYLE_UNAVAILABLE;
	state.character = std::move(character);
	for (s_item_change& change : items) {
		if (change.entry)
			s_item_dyes[change.unique_id] = s_item_dye{ change.nameid, std::move(*change.entry) };
		else
			s_item_dyes[change.unique_id] = std::nullopt;
	}
	for (s_companion_change& change : companions) {
		const uint64 key = companion_key(change.kind, change.companion_id);
		if (change.entry)
			s_companion_dyes[key] = s_companion_dye{ change.class_, std::move(*change.entry) };
		else
			s_companion_dyes[key] = std::nullopt;
		changed_units.push_back(change.unit_id);
	}
	for (s_effect_change& change : effects) {
		const item_effect_key key{ change.unique_id, change.number };
		if (change.entry)
			s_item_effect_dyes[key] = s_item_dye{ change.nameid, std::move(*change.entry) };
		else
			s_item_effect_dyes[key] = std::nullopt;
	}
	return MOONCLIENT_STYLE_ACCEPTED;
}

} // namespace

void clif_parse_moonclient_style_layers(int32 fd, map_session_data* sd) {
	nullpo_retv(sd);
	if (!sd->state.client_verified)
		return;
	const size_t length = RFIFOW(fd, 2);
	uint16 wait_ms = 0;
	std::vector<int32> changed_units;
	const e_moonclient_style_result result = apply_request(*sd, RFIFOP(fd, 0), length, wait_ms, changed_units);
	style_layers_verdict(*sd, MOONCLIENT_STYLE_SUBJECT_LAYERS, result, wait_ms, 0);
	// L'émetteur reçoit son bloc avec la zone : c'est son écho.
	if (result == MOONCLIENT_STYLE_ACCEPTED && sd->prev != nullptr)
		send_area(*sd, compose_block(*sd), true);
	// [Stingor] L'instantané de la tablée suit la validation : voir
	// `style_shown_save`.
	if (result == MOONCLIENT_STYLE_ACCEPTED)
		style_shown_save(*sd);
	// Et chaque compagnon teint ou déteint, le sien compris : un bloc vide efface.
	for (const int32 unit_id : changed_units)
		if (block_list* bl = map_id2bl(unit_id); bl != nullptr)
			send_companion_area(*bl, true);
}

bool style_layers_readable(map_session_data& owner) {
	return !loaded_state(owner).load_failed;
}

std::vector<uint8> style_layers_shown_entries(map_session_data& owner) {
	const bytes block = compose_block(owner);
	// Le bloc sans son gid : le nombre, puis les entrées.
	return bytes(block.begin() + sizeof(uint32), block.end());
}

size_t style_layers_check_shown_entry(const uint8* p, size_t available) {
	if (available < MOONCLIENT_STYLE_LAYER_ENTRY_HEAD)
		return 0;
	const s_entry_view e = view_of(p);
	// Le personnage : la forme rangée ; un objet, sous l'apparence affichée : la
	// forme d'une teinture d'exemplaire. Toutes deux avec leur queue éventuelle.
	const e_entry_form form = character_layer(e.layer) ? e_entry_form::character
		: e.layer == MOONCLIENT_STYLE_LAYER_HAT_EFFECT ? e_entry_form::hat_effect : e_entry_form::item;
	return check_entry(p, available, form) == MOONCLIENT_STYLE_ACCEPTED ? e.size : 0;
}

// ── Staff ───────────────────────────────────────────────────────────────────

std::vector<std::string> style_layers_describe(map_session_data& sd) {
	std::vector<std::string> lines;
	const s_style_layer_state& state = loaded_state(sd);
	if (state.load_failed) {
		lines.emplace_back("teintures du personnage : base injoignable");
		return lines;
	}
	char line[CHAT_SIZE_MAX];
	for (const bytes& e : state.character) {
		const s_entry_view v = view_of(e.data());
		if (v.layer == MOONCLIENT_STYLE_LAYER_SKIN)
			safesnprintf(line, sizeof(line), "peau du visage : %d reglage(s)", popcount16(v.mask));
		else if (v.layer == MOONCLIENT_STYLE_LAYER_BODY_SKIN)
			safesnprintf(line, sizeof(line), "peau du corps %08X : %d reglage(s)", v.key, popcount16(v.mask));
		else if (v.layer == MOONCLIENT_STYLE_LAYER_BODY_MORE)
			safesnprintf(line, sizeof(line), "suite du corps %08X : %d reglage(s)", v.key, popcount16(v.mask));
		else if (v.layer == MOONCLIENT_STYLE_LAYER_FALCON)
			safesnprintf(line, sizeof(line), "oiseau %u%s : %d reglage(s)", v.key, accessory_shown(sd, v.layer, v.key) ? " (porte)" : "", popcount16(v.mask));
		else if (v.layer == MOONCLIENT_STYLE_LAYER_CART)
			safesnprintf(line, sizeof(line), "chariot %u%s : %d reglage(s)", v.key, accessory_shown(sd, v.layer, v.key) ? " (pousse)" : "", popcount16(v.mask));
		else
			safesnprintf(line, sizeof(line), "cheveux, coupe %u couleur %u : %d reglage(s)", v.key >> HEAD_KEY_SHIFT, v.key & HEAD_KEY_LOW, popcount16(v.mask));
		lines.emplace_back(line);
	}
	for (uint8 slot = MOONCLIENT_STYLE_SLOT_FIRST; slot <= MOONCLIENT_STYLE_SLOT_LAST; ++slot) {
		const std::optional<s_slot> s = slot_of(slot);
		const int16 idx = sd.equip_index[s->eqi];
		if (idx < 0 || sd.inventory_data[idx] == nullptr)
			continue;
		const item& it = sd.inventory.u.items_inventory[idx];
		if (it.unique_id == 0)
			continue;
		const std::optional<s_item_dye>& dye = item_dye(it.unique_id);
		if (!dye)
			continue;
		safesnprintf(line, sizeof(line), "emplacement %u : objet %u, exemplaire %" PRIu64 "%s, %d reglage(s)", slot, it.nameid, it.unique_id,
			dye->nameid == it.nameid ? "" : " (AUTRE OBJET : ignoree)", popcount16(view_of(dye->entry.data()).mask));
		lines.emplace_back(line);
	}
	for (const int16 effect : sd.ud.hatEffects) {
		const uint16 number = static_cast<uint16>(effect);
		const int16 idx = hat_effect_item(sd, number);
		if (idx < 0)
			continue;
		const item& it = sd.inventory.u.items_inventory[idx];
		const std::optional<s_item_dye>& dye = item_effect_dye(it.unique_id, number);
		if (!dye)
			continue;
		safesnprintf(line, sizeof(line), "effet de chapeau %u : objet %u, exemplaire %" PRIu64 "%s", static_cast<uint32>(number), it.nameid, it.unique_id,
			dye->nameid == it.nameid ? "" : " (AUTRE OBJET : ignoree)");
		lines.emplace_back(line);
	}
	for (block_list* bl : { static_cast<block_list*>(sd.hd), static_cast<block_list*>(sd.pd) }) {
		if (bl == nullptr)
			continue;
		const std::optional<s_companion> c = companion_of(*bl);
		if (!c)
			continue;
		const std::optional<s_companion_dye>& dye = companion_dye(c->kind, c->companion_id);
		if (!dye)
			continue;
		safesnprintf(line, sizeof(line), "%s %u (classe %u) : teinture de la classe %u%s, %d reglage(s)",
			c->kind == e_companion_kind::homunculus ? "homoncule" : "familier", c->companion_id, c->class_, dye->class_,
			dye->class_ == c->class_ ? "" : " (EN SOMMEIL)", popcount16(view_of(dye->entry.data()).mask));
		lines.emplace_back(line);
	}
	if (lines.empty())
		lines.emplace_back("aucune teinture de calque");
	return lines;
}

bool style_layers_staff_clear_character(map_session_data& sd, const map_session_data& staff) {
	s_style_layer_state& state = loaded_state(sd);
	if (state.load_failed || !store_character(sd, {}))
		return false;
	state.character.clear();
	ShowInfo("style_layers: teintures du personnage %u retirees par %s (%u).\n", sd.status.char_id, staff.status.name, staff.status.char_id);
	style_layers_look_changed(sd);
	return true;
}

std::string style_layers_describe_item(uint64 unique_id) {
	const std::optional<s_item_dye>& dye = item_dye(unique_id);
	const std::vector<uint16> effects = item_effect_numbers(unique_id);
	if (!dye && effects.empty())
		return std::string();
	char line[CHAT_SIZE_MAX];
	if (dye)
		safesnprintf(line, sizeof(line), "exemplaire %" PRIu64 " : objet %u, %d reglage(s), profil %u, %u effet(s) de chapeau teint(s)", unique_id, dye->nameid,
			popcount16(view_of(dye->entry.data()).mask), view_of(dye->entry.data()).profile, static_cast<uint32>(effects.size()));
	else
		safesnprintf(line, sizeof(line), "exemplaire %" PRIu64 " : %u effet(s) de chapeau teint(s)", unique_id, static_cast<uint32>(effects.size()));
	return line;
}

bool style_layers_staff_clear_item(uint64 unique_id, const map_session_data& staff) {
	bool cleared = false;
	// Les effets de chapeau de l'exemplaire partent avec lui.
	for (const uint16 number : item_effect_numbers(unique_id)) {
		const std::optional<s_item_dye>& effect = item_effect_dye(unique_id, number);
		if (!effect)
			continue;
		const s_item_dye before = *effect;
		if (!store_item_effect(unique_id, number, before.nameid, nullptr, &before.entry, staff.status.account_id, staff.status.char_id, "staff"))
			return false;
		s_item_effect_dyes[item_effect_key{ unique_id, number }] = std::nullopt;
		cleared = true;
	}
	const std::optional<s_item_dye>& dye = item_dye(unique_id);
	if (!dye)
		return cleared;
	const s_item_dye before = *dye;
	if (!store_item(unique_id, before.nameid, nullptr, &before.entry, staff.status.account_id, staff.status.char_id, "staff"))
		return false;
	s_item_dyes[unique_id] = std::nullopt;
	return true;
}
