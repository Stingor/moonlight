// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

// [Stingor] Les événements en cours : voir l'en-tête.

#include "moonlight_events.hpp"

#include <array>
#include <cstdarg>
#include <cstring>
#include <ctime>
#include <vector>

#include <common/socket.hpp>
#include <common/strlib.hpp>

#include "clif.hpp"
#include "map.hpp"
#include "packets.hpp"
#include "pc.hpp"

namespace {

struct s_moonlight_event_state {
	bool on = false;
	// L'instant de la fin, en secondes depuis l'époque ; 0 : inconnue.
	time_t ends_at = 0;
	uint16 value = 0;
	char detail[sizeof(PACKET_ZC_MOONLIGHT_EVENTS_sub::detail)] = {};

	bool operator==(const s_moonlight_event_state& other) const {
		return on == other.on && ends_at == other.ends_at && value == other.value &&
			std::strncmp(detail, other.detail, sizeof(detail)) == 0;
	}
};

std::array<s_moonlight_event_state, MOONLIGHT_EVENT_MAX> states;

std::vector<uint8> moonlight_events_packet() {
	const time_t now = std::time(nullptr);
	std::vector<PACKET_ZC_MOONLIGHT_EVENTS_sub> entries;
	for (size_t kind = MOONLIGHT_EVENT_WOE; kind < MOONLIGHT_EVENT_MAX; ++kind) {
		const s_moonlight_event_state& state = states[kind];
		if (!state.on)
			continue;
		PACKET_ZC_MOONLIGHT_EVENTS_sub entry = {};
		entry.kind = static_cast<uint8>(kind);
		// ⚠ UNE FIN DÉPASSÉE SE DIT INCONNUE : le script qui l'éteint est en retard,
		// et un compte à rebours négatif mentirait.
		entry.secondsLeft = state.ends_at > now ? static_cast<uint32>(state.ends_at - now) : 0;
		entry.value = state.value;
		safestrncpy(entry.detail, state.detail, sizeof(entry.detail));
		entries.push_back(entry);
	}
	const size_t length = sizeof(PACKET_ZC_MOONLIGHT_EVENTS) + entries.size() * sizeof(PACKET_ZC_MOONLIGHT_EVENTS_sub);
	std::vector<uint8> packet(length);
	PACKET_ZC_MOONLIGHT_EVENTS* p = reinterpret_cast<PACKET_ZC_MOONLIGHT_EVENTS*>(packet.data());
	p->packetType = HEADER_ZC_MOONLIGHT_EVENTS;
	p->packetLength = static_cast<int16>(length);
	if (!entries.empty())
		std::memcpy(packet.data() + sizeof(PACKET_ZC_MOONLIGHT_EVENTS), entries.data(), length - sizeof(PACKET_ZC_MOONLIGHT_EVENTS));
	return packet;
}

void moonlight_events_send_packet(map_session_data& sd, const std::vector<uint8>& packet) {
	if (!sd.state.client_verified || !session_isActive(sd.fd))
		return;
	clif_send(packet.data(), static_cast<int32>(packet.size()), &sd, SELF);
}

int32 moonlight_events_broadcast_sub(map_session_data* sd, va_list args) {
	const std::vector<uint8>* packet = va_arg(args, const std::vector<uint8>*);
	if (sd != nullptr)
		moonlight_events_send_packet(*sd, *packet);
	return 0;
}

void moonlight_events_broadcast() {
	const std::vector<uint8> packet = moonlight_events_packet();
	map_foreachpc(&moonlight_events_broadcast_sub, &packet);
}

}  // namespace

bool moonlight_event_valid(int64 kind) {
	return kind >= MOONLIGHT_EVENT_WOE && kind < MOONLIGHT_EVENT_MAX;
}

void moonlight_event_on(e_moonlight_event kind, uint32 seconds_left, uint16 value, const char* detail) {
	if (!moonlight_event_valid(kind))
		return;
	s_moonlight_event_state wanted;
	wanted.on = true;
	wanted.ends_at = seconds_left > 0 ? std::time(nullptr) + static_cast<time_t>(seconds_left) : 0;
	wanted.value = value;
	if (detail != nullptr)
		safestrncpy(wanted.detail, detail, sizeof(wanted.detail));
	if (states[kind] == wanted)
		return;
	states[kind] = wanted;
	moonlight_events_broadcast();
}

void moonlight_event_flagged_on(e_moonlight_event kind, uint16 value) {
	if (!moonlight_event_valid(kind) || states[kind].on)
		return;
	moonlight_event_on(kind, 0, value, nullptr);
}

void moonlight_event_off(e_moonlight_event kind) {
	if (!moonlight_event_valid(kind) || !states[kind].on)
		return;
	states[kind] = s_moonlight_event_state();
	moonlight_events_broadcast();
}

void moonlight_events_send(map_session_data& sd) {
	moonlight_events_send_packet(sd, moonlight_events_packet());
}
