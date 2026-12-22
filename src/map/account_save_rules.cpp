// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "account_save_rules.hpp"

#include <algorithm>
#include <utility>

namespace {

constexpr std::array<uint32, 64> SHA256_ROUNDS = {
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
	0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
	0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
	0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
	0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };

uint32 rotate_right(uint32 value, int32 bits) {
	return (value >> bits) | (value << (32 - bits));
}

void sha256_block(std::array<uint32, 8>& state, const uint8* block) {
	std::array<uint32, 64> w{};
	for (size_t i = 0; i < 16; ++i)
		w[i] = static_cast<uint32>(block[i * 4]) << 24 | static_cast<uint32>(block[i * 4 + 1]) << 16
			| static_cast<uint32>(block[i * 4 + 2]) << 8 | static_cast<uint32>(block[i * 4 + 3]);
	for (size_t i = 16; i < 64; ++i) {
		const uint32 s0 = rotate_right(w[i - 15], 7) ^ rotate_right(w[i - 15], 18) ^ (w[i - 15] >> 3);
		const uint32 s1 = rotate_right(w[i - 2], 17) ^ rotate_right(w[i - 2], 19) ^ (w[i - 2] >> 10);
		w[i] = w[i - 16] + s0 + w[i - 7] + s1;
	}
	std::array<uint32, 8> v = state;
	for (size_t i = 0; i < 64; ++i) {
		const uint32 s1 = rotate_right(v[4], 6) ^ rotate_right(v[4], 11) ^ rotate_right(v[4], 25);
		const uint32 t1 = v[7] + s1 + ((v[4] & v[5]) ^ (~v[4] & v[6])) + SHA256_ROUNDS[i] + w[i];
		const uint32 s0 = rotate_right(v[0], 2) ^ rotate_right(v[0], 13) ^ rotate_right(v[0], 22);
		const uint32 t2 = s0 + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
		v = { t1 + t2, v[0], v[1], v[2], v[3] + t1, v[4], v[5], v[6] };
	}
	for (size_t i = 0; i < 8; ++i)
		state[i] += v[i];
}

} // namespace

t_account_save_sha256 account_save_sha256(const uint8* bytes, size_t length) {
	std::array<uint32, 8> state = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
	size_t done = 0;
	for (; length - done >= 64; done += 64)
		sha256_block(state, bytes + done);

	// Le reste, l'octet 0x80, puis la longueur en bits sur 8 octets gros-boutistes.
	std::array<uint8, 128> tail{};
	const size_t left = length - done;
	std::copy_n(bytes + done, left, tail.begin());
	tail[left] = 0x80;
	const size_t tail_bytes = left < 56 ? 64 : 128;
	const uint64 bits = static_cast<uint64>(length) * 8;
	for (size_t i = 0; i < 8; ++i)
		tail[tail_bytes - 1 - i] = static_cast<uint8>(bits >> (8 * i));
	for (size_t at = 0; at < tail_bytes; at += 64)
		sha256_block(state, tail.data() + at);

	t_account_save_sha256 digest{};
	for (size_t i = 0; i < digest.size(); ++i)
		digest[i] = static_cast<uint8>(state[i / 4] >> (24 - 8 * (i % 4)));
	return digest;
}

std::string account_save_hex(const uint8* bytes, size_t length) {
	static constexpr char digits[] = "0123456789abcdef";
	std::string hex;
	hex.reserve(length * 2);
	for (size_t i = 0; i < length; ++i) {
		hex.push_back(digits[bytes[i] >> 4]);
		hex.push_back(digits[bytes[i] & 0x0F]);
	}
	return hex;
}

bool s_account_save_head::operator==(const s_account_save_head& other) const {
	return base_revision == other.base_revision && base_sha == other.base_sha && format == other.format
		&& total == other.total && sha == other.sha;
}

bool AccountSaveDesk::take_get(uint32 user_id, uint8 document, int64 now_ms) {
	s_pace& pace = paces_[pace_key(user_id, document)];
	if (now_ms < pace.next_get_ms)
		return false;
	pace.next_get_ms = now_ms + ACCOUNT_SAVE_GET_EVERY_MS;
	return true;
}

bool AccountSaveDesk::queued(uint32 user_id) const {
	return std::any_of(queue_.begin(), queue_.end(),
		[user_id](const s_account_save_transfer& held) { return held.user_id == user_id; });
}

size_t AccountSaveDesk::held_from(uint32 address) const {
	const auto open = std::count_if(transfers_.begin(), transfers_.end(),
		[address](const auto& held) { return held.second.address == address; });
	const auto waiting = std::count_if(queue_.begin(), queue_.end(),
		[address](const s_account_save_transfer& held) { return held.address == address; });
	return static_cast<size_t>(open + waiting);
}

void AccountSaveDesk::forget(std::unordered_map<uint32, s_account_save_transfer>::iterator found) {
	held_bytes_ -= found->second.head.total;
	transfers_.erase(found);
}

s_account_save_judged AccountSaveDesk::put(uint32 user_id, uint8 document, uint32 account_id, uint32 address, const s_account_save_head& head,
	uint32 offset, const uint8* chunk, size_t length, int64 now_ms, int64 day) {
	const auto judged = [](e_account_save_verdict verdict) {
		return s_account_save_judged{ e_account_save_step::JUDGED, verdict };
	};
	// Avant toute place prise : un document inconnu n'a ni cadence ni transfert.
	if (!account_save_known(document))
		return offset == 0 ? judged(ACCOUNT_SAVE_REFUSED) : s_account_save_judged{};
	expire(now_ms);
	auto found = transfers_.find(user_id);

	if (offset == 0) {
		// Un refus compte aussi : redemander sans fin ne coûte jamais plus que le jour.
		s_pace& pace = paces_[pace_key(user_id, document)];
		if (pace.day != day) {
			pace.day = day;
			pace.puts = 0;
		}
		if (pace.puts >= ACCOUNT_SAVE_PUTS_PER_DAY)
			return judged(ACCOUNT_SAVE_TOO_SOON);
		++pace.puts;
		if (head.total == 0 || head.total > ACCOUNT_SAVE_MAX_BYTES)
			return judged(ACCOUNT_SAVE_REFUSED);
		if (found != transfers_.end() || queued(user_id))
			return judged(ACCOUNT_SAVE_BUSY);
		if (now_ms < pace.next_put_ms)
			return judged(ACCOUNT_SAVE_TOO_SOON);
		if (held_count() >= ACCOUNT_SAVE_HELD_MOST || held_bytes_ + head.total > ACCOUNT_SAVE_HELD_BYTES
		||  held_from(address) >= ACCOUNT_SAVE_PER_ADDRESS)
			return judged(ACCOUNT_SAVE_BUSY);
		pace.next_put_ms = now_ms + ACCOUNT_SAVE_PUT_EVERY_MS;
		s_account_save_transfer opened;
		opened.user_id = user_id;
		opened.document = document;
		opened.account_id = account_id;
		opened.address = address;
		opened.opened_ms = now_ms;
		opened.head = head;
		opened.bytes.reserve(head.total);
		held_bytes_ += head.total;
		found = transfers_.emplace(user_id, std::move(opened)).first;
	}
	// Le morceau d'un envoi déjà jugé, d'un autre document, ou d'une autre session
	// du même compte.
	if (found == transfers_.end() || found->second.account_id != account_id || found->second.document != document)
		return {};

	s_account_save_transfer& transfer = found->second;
	const size_t left = transfer.head.total - transfer.bytes.size();
	if (!(head == transfer.head) || offset != transfer.bytes.size() || length == 0
	||  length > ACCOUNT_SAVE_CHUNK_BYTES || length > left) {
		forget(found);
		return judged(ACCOUNT_SAVE_REFUSED);
	}
	transfer.bytes.insert(transfer.bytes.end(), chunk, chunk + length);
	if (length < left)
		return {};
	if (account_save_sha256(transfer.bytes.data(), transfer.bytes.size()) != transfer.head.sha) {
		forget(found);
		return judged(ACCOUNT_SAVE_REFUSED);
	}
	queue_.push_back(std::move(transfer));
	transfers_.erase(found);
	return { e_account_save_step::QUEUED, ACCOUNT_SAVE_STORED };
}

void AccountSaveDesk::drop(uint32 user_id, uint32 account_id) {
	auto found = transfers_.find(user_id);
	if (found != transfers_.end() && found->second.account_id == account_id)
		forget(found);
}

void AccountSaveDesk::expire(int64 now_ms) {
	for (auto it = transfers_.begin(); it != transfers_.end();) {
		auto held = it++;
		if (now_ms - held->second.opened_ms >= ACCOUNT_SAVE_TRANSFER_MS)
			forget(held);
	}
}

bool AccountSaveDesk::next(s_account_save_transfer& out) {
	if (queue_.empty())
		return false;
	out = std::move(queue_.front());
	queue_.pop_front();
	held_bytes_ -= out.head.total;
	return true;
}
