// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] LES GARDES DES DOCUMENTS DE COMPTE : bornes, cadences, transferts et
// file d'écriture. Ni session, ni base, ni horloge ici : tout se passe en
// argument, et tools/account_save_test.cpp y rejoue des trames forgées.

#ifndef ACCOUNT_SAVE_RULES_HPP
#define ACCOUNT_SAVE_RULES_HPP

#include <array>
#include <cstddef>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>

#include <common/cbasetypes.hpp>

using t_account_save_sha256 = std::array<uint8, 32>;

t_account_save_sha256 account_save_sha256(const uint8* bytes, size_t length);
// Rien que des chiffres hexadécimaux : le texte peut entrer dans une requête.
std::string account_save_hex(const uint8* bytes, size_t length);

constexpr size_t ACCOUNT_SAVE_MAX_BYTES     = 256 * 1024;
constexpr size_t ACCOUNT_SAVE_CHUNK_BYTES   = 1024;
constexpr size_t ACCOUNT_SAVE_HELD_BYTES    = 8 * 1024 * 1024; ///< tous les transferts et la file
constexpr size_t ACCOUNT_SAVE_HELD_MOST     = 64;              ///< de même, en nombre
constexpr size_t ACCOUNT_SAVE_PER_ADDRESS   = 3;
constexpr int64  ACCOUNT_SAVE_TRANSFER_MS   = 30 * 1000;
constexpr int64  ACCOUNT_SAVE_PUT_EVERY_MS  = 30 * 1000;
constexpr int64  ACCOUNT_SAVE_GET_EVERY_MS  = 10 * 1000;
constexpr uint32 ACCOUNT_SAVE_PUTS_PER_DAY  = 200;

// ⚠ Valeurs sur le fil et en base : on AJOUTE en fin.
enum e_account_save_document : uint8 {
	ACCOUNT_SAVE_SURVIVORS = 0, ///< le carnet du mode survivors
	ACCOUNT_SAVE_SETTINGS  = 1, ///< les réglages du client
	ACCOUNT_SAVE_DOCUMENTS,     ///< le nombre de documents servis
};
constexpr bool account_save_known(uint8 document) { return document < ACCOUNT_SAVE_DOCUMENTS; }

// ⚠ Valeurs sur le fil : on AJOUTE en fin.
enum e_account_save_verdict : uint8 {
	ACCOUNT_SAVE_STORED   = 0,
	ACCOUNT_SAVE_CONFLICT = 1, ///< la version de départ n'est pas celle de la base
	ACCOUNT_SAVE_TOO_SOON = 2, ///< cadence, ou plafond du jour
	ACCOUNT_SAVE_BUSY     = 3, ///< un transfert du compte est en cours, ou plus de place
	ACCOUNT_SAVE_REFUSED  = 4, ///< document inconnu, trame hors des bornes, en désordre, ou somme fausse
	ACCOUNT_SAVE_DB_DOWN  = 5,
	ACCOUNT_SAVE_UNLINKED = 6, ///< compte de jeu sans compte Moonlight
};

// Ce que chaque morceau d'un envoi redit à l'identique.
struct s_account_save_head {
	uint32 base_revision = 0; ///< 0 : le compte n'a pas encore ce document
	t_account_save_sha256 base_sha{};
	uint16 format = 0;
	uint32 total = 0;
	t_account_save_sha256 sha{};
	bool operator==(const s_account_save_head& other) const;
};

struct s_account_save_transfer {
	uint32 user_id = 0;
	uint8 document = 0;
	uint32 account_id = 0; ///< le compte de jeu qui envoie, à qui va le verdict
	uint32 address = 0;
	int64 opened_ms = 0;
	s_account_save_head head;
	std::vector<uint8> bytes;
};

enum class e_account_save_step : uint8 {
	WAITING, ///< rien à dire : le morceau est pris, ou n'appartient à aucun transfert
	QUEUED,  ///< entier et vérifié : son verdict viendra de la base
	JUDGED,  ///< refusé : `verdict` se dit maintenant
};
struct s_account_save_judged {
	e_account_save_step step = e_account_save_step::WAITING;
	e_account_save_verdict verdict = ACCOUNT_SAVE_REFUSED;
};

// Un envoi reçoit UN verdict : après un refus, ses morceaux suivants se taisent.
// Les cadences se comptent par document ; le transfert ouvert est UN par compte,
// tous documents confondus.
class AccountSaveDesk {
public:
	bool take_get(uint32 user_id, uint8 document, int64 now_ms);
	s_account_save_judged put(uint32 user_id, uint8 document, uint32 account_id, uint32 address, const s_account_save_head& head,
		uint32 offset, const uint8* chunk, size_t length, int64 now_ms, int64 day);
	// Un transfert INACHEVÉ se jette avec sa session ; un envoi entier s'écrira.
	void drop(uint32 user_id, uint32 account_id);
	void expire(int64 now_ms);
	// Le plus ancien envoi entier ; faux si la file est vide.
	bool next(s_account_save_transfer& out);

	size_t held_bytes() const { return held_bytes_; }
	size_t held_count() const { return transfers_.size() + queue_.size(); }

private:
	struct s_pace {
		int64 next_get_ms = 0;
		int64 next_put_ms = 0;
		int64 day = 0;
		uint32 puts = 0;
	};
	bool queued(uint32 user_id) const;
	size_t held_from(uint32 address) const;
	void forget(std::unordered_map<uint32, s_account_save_transfer>::iterator found);

	static uint64 pace_key(uint32 user_id, uint8 document) { return static_cast<uint64>(user_id) << 8 | document; }

	std::unordered_map<uint64, s_pace> paces_;                          ///< par compte Moonlight et document
	std::unordered_map<uint32, s_account_save_transfer> transfers_;   ///< par compte Moonlight
	std::deque<s_account_save_transfer> queue_;
	size_t held_bytes_ = 0; ///< la somme des tailles ANNONCÉES
};

#endif // ACCOUNT_SAVE_RULES_HPP
