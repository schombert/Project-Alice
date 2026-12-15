#pragma once

#include <utility>
#include "dcon_generated_ids.hpp"

namespace event {

// The battle province is lexically available only to battle-specific opcodes.
// Keep it off the ordinary FROM operand, including during tooltip evaluation.
class battle_event_scope {
	inline static thread_local dcon::province_id current_province{};
	dcon::province_id previous;

public:
	explicit battle_event_scope(dcon::province_id province)
		: previous(std::exchange(current_province, province)) {}
	~battle_event_scope() { current_province = previous; }
	battle_event_scope(battle_event_scope const&) = delete;
	battle_event_scope& operator=(battle_event_scope const&) = delete;

	static dcon::province_id province() { return current_province; }
};

}
