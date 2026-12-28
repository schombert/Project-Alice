#include "province.hpp"
#include "province_templates.hpp"
#include "dcon_generated_ids.hpp"
#include "demographics.hpp"
#include "nations.hpp"
#include "system_state.hpp"
#include <vector>
#include "rebels.hpp"
#include "math_fns.hpp"
#include "prng.hpp"
#include "triggers.hpp"
#include "economy_stats.hpp"
#include "events.hpp"
#include "economy_templates.hpp"
#include "economy.hpp"
#include <set>
#include "economy.hpp"
#include "military_templates.hpp"
#include "logistics.hpp"
#include "construction.hpp"

namespace province {

template auto is_overseas<ve::tagged_vector<dcon::province_id>>(sys::state const&, ve::tagged_vector<dcon::province_id>);
template void for_each_province_in_state_instance<std::function<void(dcon::province_id)>>(sys::state const &, dcon::state_instance_id, std::function<void(dcon::province_id)> const&);

bool is_sea(const sys::state& state, dcon::province_id prov) {
	return state.province_definitions.first_sea_province.index() <= prov.index();
}

bool is_land(const sys::state& state, dcon::province_id prov) {
	return !is_sea(state, prov);
}

bool prov_is_coastal(const sys::state& state, dcon::province_id prov) {
	return bool(state.world.province_get_port_to(prov));
}

bool adj_is_coastal(const sys::state& state, dcon::province_adjacency_id adj) {
	return bool(state.world.province_adjacency_get_type(adj) & province::border::coastal_bit);
}

bool is_port_connected_to(const sys::state& state, dcon::province_id port, dcon::province_id port_to) {
	return state.world.province_get_port_to(port) == port_to;
}

float movement_cost(const sys::state& state, dcon::province_id prov) {
	return std::max(state.world.province_get_modifier_values(prov, sys::provincial_mod_offsets::movement_cost), 0.01f);

}


bool is_overseas(sys::state const& state, dcon::province_id ids) {
	auto owners = state.world.province_get_nation_from_province_ownership(ids);
	auto owner_cap = state.world.nation_get_capital(owners);
	return (state.world.province_get_continent(ids) != state.world.province_get_continent(owner_cap)) &&
				 (state.world.province_get_connected_region_id(ids) != state.world.province_get_connected_region_id(owner_cap));
}

bool nations_are_adjacent(sys::state& state, dcon::nation_id a, dcon::nation_id b) {
	auto it = state.world.get_nation_adjacency_by_nation_adjacency_pair(a, b);
	return bool(it);
}
bool provinces_are_adjacent(const sys::state& state, dcon::province_id a, dcon::province_id b) {
	auto adj =  state.world.get_province_adjacency_by_province_pair(a, b);
	return bool(adj);
}

bool province_is_deep_waters(const sys::state& state, dcon::province_id prov) {
	assert(prov.index() >= state.province_definitions.first_sea_province.index());
	
	for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(prov)) {
		auto indx = adj.get_connected_provinces(0).id != prov ? 0 : 1;
		auto adj_prov = adj.get_connected_provinces(indx);
		if(adj_prov.id.index() < state.province_definitions.first_sea_province.index()) {
			return false;
		}
	}
	return true;

}

bool sea_province_is_adjacent_to_accessible_coast(const sys::state& state, dcon::province_id prov, dcon::nation_id nation) {
	assert(prov.index() >= state.province_definitions.first_sea_province.index());

	for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(prov)) {
		auto indx = adj.get_connected_provinces(0).id != prov ? 0 : 1;
		auto adj_prov = adj.get_connected_provinces(indx);
		if(adj_prov.id.index() < state.province_definitions.first_sea_province.index()) {
			if(has_naval_access_to_province(state, nation, adj_prov)) {
				return true;

			}
		}
	}
	return false;

}


void update_connected_regions(sys::state& state) {
	if(!state.adjacency_data_out_of_date)
		return;

	state.adjacency_data_out_of_date = false;
	state.world.nation_adjacency_resize(0);

	{
		state.world.for_each_province([&](dcon::province_id id) { state.world.province_set_connected_region_id(id, 0); });
		// TODO get a better allocator
		static std::vector<dcon::province_id> to_fill_list;
		uint16_t current_fill_id = 0;
		state.province_definitions.connected_region_is_coastal.clear();

		to_fill_list.reserve(state.world.province_size());

		for(int32_t i = state.province_definitions.first_sea_province.index(); i-- > 0;) {
			dcon::province_id id{dcon::province_id::value_base_t(i)};
			if(state.world.province_get_connected_region_id(id) == 0) {
				++current_fill_id;

				bool found_coast = false;

				to_fill_list.push_back(id);

				while(!to_fill_list.empty()) {
					auto current_id = to_fill_list.back();
					to_fill_list.pop_back();

					found_coast = found_coast || state.world.province_get_is_coast(current_id);

					state.world.province_set_connected_region_id(current_id, current_fill_id);
					for(auto rel : state.world.province_get_province_adjacency_as_connected_provinces(current_id)) {
						if((rel.get_type() & (province::border::coastal_bit | province::border::impassible_bit)) ==
								0) { // not entering sea, not impassible
							auto owner_a = rel.get_connected_provinces(0).get_nation_from_province_ownership();
							auto owner_b = rel.get_connected_provinces(1).get_nation_from_province_ownership();
							if(owner_a == owner_b) { // both have the same owner
								if(rel.get_connected_provinces(0).get_connected_region_id() == 0)
									to_fill_list.push_back(rel.get_connected_provinces(0));
								if(rel.get_connected_provinces(1).get_connected_region_id() == 0)
									to_fill_list.push_back(rel.get_connected_provinces(1));
							} else {
								state.world.try_create_nation_adjacency(owner_a, owner_b);
							}
						}
					}
				}

				state.province_definitions.connected_region_is_coastal.push_back(found_coast);
				to_fill_list.clear();
			}
		}

		// we also invalidate wargoals here that are now unowned
		military::invalidate_unowned_wargoals(state);
	}

	{
		state.world.for_each_province([&](dcon::province_id id) { state.world.province_set_connected_coast_id(id, 0); });

		static std::vector<dcon::province_id> to_fill_list;
		uint16_t current_fill_id = 0;
		to_fill_list.reserve(state.world.province_size());

		for(int32_t i = state.province_definitions.first_sea_province.index(); i-- > 0;) {
			dcon::province_id id{ dcon::province_id::value_base_t(i) };
			if(state.world.province_get_connected_coast_id(id) == 0 && state.world.province_get_is_coast(id)) {
				++current_fill_id;

				to_fill_list.push_back(id);
				while(!to_fill_list.empty()) {
					auto current_id = to_fill_list.back();
					to_fill_list.pop_back();

					state.world.province_set_connected_coast_id(current_id, current_fill_id);
					for(auto rel : state.world.province_get_province_adjacency_as_connected_provinces(current_id)) {
						if(
							(
								rel.get_type()
								&
								(province::border::coastal_bit | province::border::impassible_bit)
							) == 0
						) { // not entering sea, not impassible
							auto owner_a = rel.get_connected_provinces(0).get_nation_from_province_ownership();
							auto owner_b = rel.get_connected_provinces(1).get_nation_from_province_ownership();

							auto coast_a = rel.get_connected_provinces(0).get_is_coast();
							auto coast_b = rel.get_connected_provinces(1).get_is_coast();

							if(owner_a == owner_b && coast_a == coast_b) { // both have the same owner and are coastal
								if(rel.get_connected_provinces(0).get_connected_coast_id() == 0)
									to_fill_list.push_back(rel.get_connected_provinces(0));
								if(rel.get_connected_provinces(1).get_connected_coast_id() == 0)
									to_fill_list.push_back(rel.get_connected_provinces(1));
							}
						}
					}
				}

				to_fill_list.clear();
			}
		}
	}


	auto const & border_edges = state.map_state.map_data.border_edges;
	auto const& border_nodes = state.map_state.map_data.border_nodes;
	auto const& province_border_vertices = state.map_state.map_data.province_border_vertices;
	auto& national_border_starts = state.map_state.map_data.national_border_starts;
	auto& national_border_counts = state.map_state.map_data.national_border_counts;
	auto& national_border_vertices = state.map_state.map_data.national_border_vertices;

	for(uint8_t group_idx = 0; group_idx < map::national_groups_count; group_idx++) {
		if (state.map_state.map_data.national_group_is_clean[group_idx]) continue;
		national_border_starts[group_idx].clear();
		national_border_counts[group_idx].clear();
		national_border_vertices[group_idx].clear();
	}

	//sys::state const& const_state = state;

	auto good_nation_border = [&state = std::as_const(state), &border_edges](map::border_edge const & edge) {
		auto p_left = edge.associated_province;
		auto n_left = state.world.province_get_nation_from_province_ownership(p_left);
		bool left_is_sea = p_left.index() >= state.province_definitions.first_sea_province.index() || !p_left;

		if(state.map_state.map_data.national_group_is_clean[map::nation_to_group(state, n_left, left_is_sea)]) {
			return false;
		}

		if(edge.sibling == -1) {
			return false;
		}

		auto& sibling = border_edges[edge.sibling];
		auto p_right = sibling.associated_province;
		auto n_right = state.world.province_get_nation_from_province_ownership(p_right);

		//bool coast = false;

		bool rigth_is_sea = state.province_definitions.first_sea_province.index() <= p_right.index() || !p_right;

		if((!rigth_is_sea) != (!left_is_sea)) {
			return true;
		}

		if(n_left == n_right) {
			return false;
		}

		return true;
	};

	auto nation_border = [&state = std::as_const(state)](map::border_edge const & edge, dcon::nation_id n, bool sea) {
		auto p_left = edge.associated_province;
		auto n_left = state.world.province_get_nation_from_province_ownership(p_left);

		bool local_sea = p_left.index() >= state.province_definitions.first_sea_province.index() || !p_left;

		if(sea) {
			return sea == local_sea;
		} else {
			if(local_sea) {
				return false;
			}
		}
		return n_left == n;
	};


	auto weave_nation_border =
	[
		&state = std::as_const(state),
		&good_nation_border,
		&nation_border,
		&province_border_vertices,
		&border_nodes,
		&border_edges
	]
	(
		map::border_edge const & edge,
		bool sea,
		std::vector<map::textured_line_vertex_b_enriched_with_province_index>& target_vertices,
		std::vector<GLsizei> const& target_starts,
		std::vector<GLsizei> const& target_counts,
		uint8_t validation_group,
		bool& first
	) {
		if(!good_nation_border(edge)) {
			return;
		}
		auto p_left = edge.associated_province;
		auto n_left = state.world.province_get_nation_from_province_ownership(p_left);
		bool local_sea = p_left.index() >= state.province_definitions.first_sea_province.index() || !p_left;
		assert(sea == local_sea);
		auto nat_group = map::nation_to_group(state, n_left, sea);
		assert(validation_group == nat_group);

		// weave previous edge into it

		auto old_size = target_vertices.size();
		if(first) {
			old_size += 2;
		}
		for(auto k = edge.offset; k < edge.offset + edge.count; k++) {
		//for(auto k = edge.offset; k < edge.offset + 2; k++) {
			assert((int)province_border_vertices.size() > k);
			assert (k >= 0);
			assert((size_t)(int)(province_border_vertices.size()) == province_border_vertices.size());
			target_vertices.push_back(province_border_vertices[k]);
			if(first) {
				target_vertices.push_back(province_border_vertices[k]);
				target_vertices.push_back(province_border_vertices[k]);
				first = false;
			}
		}
		auto& origin_node = border_nodes[edge.node_start];
		for(uint8_t j = 0; j < origin_node.in_count; j++) {
			auto& previous_edge = border_edges[origin_node.edges_in[j]];
			if(!good_nation_border(previous_edge)) continue;
			if(!nation_border(previous_edge, n_left, sea)) continue;
			target_vertices[old_size].previous_point = province_border_vertices[previous_edge.offset + previous_edge.count - 4].position;
			target_vertices[old_size + 1].previous_point = province_border_vertices[previous_edge.offset + previous_edge.count - 3].position;
		}

		auto& final_node = border_nodes[edge.node_end];
		for(uint8_t j = 0; j < final_node.out_count; j++) {
			auto& next_edge = border_edges[final_node.edges_out[j]];
			if(!good_nation_border(next_edge)) continue;
			if(!nation_border(next_edge, n_left, sea)) continue;
			target_vertices[target_vertices.size() - 1].next_point = province_border_vertices[next_edge.offset + 3].position;
			target_vertices[target_vertices.size() - 2].next_point = province_border_vertices[next_edge.offset + 2].position;
		}
	};

	// start with filling the vertices buffer with long border "snakes"

	std::vector<uint8_t> visited_edges;
	visited_edges.resize(border_edges.size());

	for(size_t idx = 0; idx < border_edges.size(); idx++) {
		if(visited_edges[idx]) {
			continue;
		}
		if(!good_nation_border(border_edges[idx])) {
			visited_edges[idx] = 1;
			continue;
		}


		auto& edge = border_edges[idx];
		auto p_left = edge.associated_province;

		bool sea = p_left.index() >= state.province_definitions.first_sea_province.index() || !p_left;

		auto nation_left = state.world.province_get_nation_from_province_ownership(p_left);
		auto nat_group = map::nation_to_group(state, nation_left, sea);
		if(state.map_state.map_data.national_group_is_clean[nat_group]) {
			visited_edges[idx] = 1;
			continue;
		}


		size_t current_idx = idx;

		int timeout = 500;

		// go back to the start of the chain
		do {
			bool path_found = false;
			auto& origin = border_nodes[edge.node_start];
			for(uint8_t in_idx = 0; in_idx < origin.in_count; in_idx++) {
				auto& previous_edge = border_edges[origin.edges_in[in_idx]];
				if(!good_nation_border(previous_edge)) {
					visited_edges[origin.edges_in[in_idx]] = 1;
					continue;
				}
				if(nation_border(previous_edge, nation_left, sea)  && (size_t) origin.edges_in[in_idx] != current_idx) {
					auto local_p_left = previous_edge.associated_province;
					bool local_sea = local_p_left.index() >= state.province_definitions.first_sea_province.index() || !local_p_left;
					assert(local_sea == sea);
					current_idx = origin.edges_in[in_idx];
					path_found = true;
					break;
				}
			}
			if(!path_found) {
				break;
			}
			timeout--;
		} while (current_idx != idx && timeout > 0);
		/*
		Now we are either
			1) At the start of the loop
			2) At the start of the border chain
		So we can just go forward and push vertices to the buffer
		*/
		timeout = 1000;
		auto starting_amount = (GLsizei)national_border_vertices[nat_group].size();
		national_border_starts[nat_group].push_back(starting_amount);
		size_t marked_idx = current_idx;
		bool first = true;
		auto good = good_nation_border(border_edges[current_idx]) && nation_border(border_edges[current_idx], nation_left, sea);
		do {
			if(!good) {
				continue;
			}

			bool path_found = false;
			// weave
			visited_edges[current_idx] = 1;
			auto& edge_to_add = border_edges[current_idx];

			assert(nat_group >= 0);
			assert(nat_group < map::national_groups_count);

			weave_nation_border(
				edge_to_add,
				sea,
				national_border_vertices[nat_group],
				national_border_starts[nat_group],
				national_border_counts[nat_group],
				nat_group,
				first
			);

			// find the next edge
			auto& end = border_nodes[edge_to_add.node_end];
			for(uint8_t out_idx = 0; out_idx < end.out_count; out_idx++) {
				auto& next_edge = border_edges[end.edges_out[out_idx]];
				if(!good_nation_border(next_edge)) {
					visited_edges[end.edges_out[out_idx]] = 1;
					continue;
				}
				if(nation_border(next_edge, nation_left, sea) && (size_t) end.edges_out[out_idx] != current_idx) {
					current_idx = end.edges_out[out_idx];
					path_found = true;
					break;
				}
			}
			if(!path_found) {
				break;
			}
			timeout--;
		} while(current_idx != marked_idx && timeout > 0 && !visited_edges[current_idx]);

		if(good) {
			auto last = national_border_vertices[nat_group].back();
			national_border_vertices[nat_group].push_back(last);
			national_border_vertices[nat_group].push_back(last);
		}

		auto local_count = GLsizei(national_border_vertices[nat_group].size() - national_border_starts[nat_group].back());
		//assert(local_count > 0);
		national_border_counts[nat_group].push_back(local_count);
	}

	for(uint8_t group_idx = 0; group_idx < map::national_groups_count; group_idx++) {
		state.map_state.map_data.national_group_request_to_commit_borders[group_idx] = !state.map_state.map_data.national_group_is_clean[group_idx];
		state.map_state.map_data.national_group_is_clean[group_idx] = true;
	}


	state.province_ownership_changed.store(true, std::memory_order::release);
}

dcon::province_id pick_capital(sys::state& state, dcon::nation_id n) {
	auto trad_cap = state.world.national_identity_get_capital(state.world.nation_get_identity_from_identity_holder(n));
	if(state.world.province_get_nation_from_province_ownership(trad_cap) == n) {
		return trad_cap;
	}
	dcon::province_id best_choice;
	float best_demographics = -999.0f; // start as negative number incase there are 0 pops in all owned provinces
	for(auto prov : state.world.nation_get_province_ownership(n)) {
		auto prov_demographics = prov.get_province().get_demographics(demographics::total);
		if(!prov.get_province().get_is_owner_core()) {
			prov_demographics *= 0.0000001f; // de-prio non-owner-score provinces as capital candinates
		}
		if(prov_demographics > best_demographics) {
			best_choice = prov.get_province().id;
			best_demographics = prov_demographics;
		}
	}
	return best_choice;
}

void set_state_controller(sys::state& state, dcon::state_instance_id state_inst, dcon::nation_id new_controller) {
	auto market = state.world.state_instance_get_market_from_local_market(state_inst);
	auto old_controller = state.world.state_instance_get_nation_from_state_control(state_inst);
	state.world.force_create_state_control(state_inst, new_controller);
	economy::for_each_commodity_no_money(state, [&](dcon::commodity_id commodity) {
		auto curr_local_stockpile = state.world.market_get_government_stockpile(market, commodity);
		if(old_controller) {
			economy::subtract_total_govt_stockpile(state, old_controller, commodity, curr_local_stockpile);
		}
		if(new_controller) {
			economy::add_total_govt_stockpile(state, new_controller, commodity, curr_local_stockpile);
		}
	});
}

void set_province_controller(sys::state& state, dcon::province_id p, dcon::nation_id n) {
	auto old_con = state.world.province_get_nation_from_province_control(p);
	auto curr_owner = state.world.province_get_nation_from_province_ownership(p);
	// don't switch controllership on an uncolonized province
	if(!curr_owner) {
		return;
	}
	auto rebel_nation = state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id);
	if(n == rebel_nation) {
		// Intercept attempts to change controller to the rebel nation, and change it to the invalid nation. Tons of code assumes invalid nation id == rebels, and some mods like to be funny and set controllership to REB directly
		n = dcon::nation_id{ };
	}
	if(old_con != n) {
		auto state_inst = state.world.province_get_state_membership(p);
		// Check if the state needs to also change controller
		if(state_inst && state.world.state_instance_get_capital(state_inst) == p) {
			set_state_controller(state, state_inst, n);
		}
		state.world.province_set_last_control_change(p, state.current_date);
		state.trade_route_cached_values_out_of_date = true;
		auto rc = state.world.province_get_rebel_faction_from_province_rebel_control(p);
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		if(rc && owner) {
			state.world.nation_set_rebel_controlled_count(owner, uint16_t(state.world.nation_get_rebel_controlled_count(owner) - uint16_t(1)));
			if(!is_overseas(state, p)) {
				state.world.nation_set_central_rebel_controlled(owner, uint16_t(state.world.nation_get_central_rebel_controlled(owner) - uint16_t(1)));
			}
		}
		if(owner) {
			if(old_con == owner) {
				state.world.nation_set_occupied_count(owner, uint16_t(state.world.nation_get_occupied_count(owner) + uint16_t(1)));
				if(state.world.province_get_is_blockaded(p) && !is_overseas(state, p)) {
					state.world.nation_set_central_blockaded(owner, uint16_t(state.world.nation_get_central_blockaded(owner) - uint16_t(1)));
					assert(state.world.nation_get_central_blockaded(owner) >= 0);
				}
			} else if(n == owner) {
				state.world.nation_set_occupied_count(owner, uint16_t(state.world.nation_get_occupied_count(owner) - uint16_t(1)));
			}
		}
		state.world.province_set_rebel_faction_from_province_rebel_control(p, dcon::rebel_faction_id{});
		state.world.province_set_nation_from_province_control(p, n);
		// Schedule supply route update for routes which pass through this province
		logistics::schedule_prov_all_supply_paths_update(state, p);
		// Schedule update for all enemy routes which pass through adjacencies which might be blocked by us occupying this canal
		for (auto blocked_adj : state.world.province_get_province_adjacency_as_blocking_prov(p)) {
			logistics::schedule_prov_enemy_supply_paths_update(state, blocked_adj.get_connected_provinces(0), n);
			logistics::schedule_prov_enemy_supply_paths_update(state, blocked_adj.get_connected_provinces(1), n);
		}
		state.military_definitions.pending_blackflag_update = true;
		// Delete unit constructions in the occupied province
		for(auto pop_loc : state.world.province_get_pop_location(p)) {
			auto land_cons = pop_loc.get_pop().get_province_land_construction();
			while(land_cons.begin() != land_cons.end()) {
				auto con = *(land_cons.begin());
				economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
			}
		}
		auto naval_cons = state.world.province_get_province_naval_construction(p);
		while(naval_cons.begin() != naval_cons.end()) {
			auto con = *(naval_cons.begin());
			economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
		}
	}
}

void set_province_controller(sys::state& state, dcon::province_id p, dcon::rebel_faction_id rf) {
	auto old_con = state.world.province_get_rebel_faction_from_province_rebel_control(p);
	auto curr_owner = state.world.province_get_nation_from_province_ownership(p);
	// don't switch controllership on an uncolonized province
	if(!curr_owner) {
		return;
	}
	if(old_con != rf) {
		auto state_inst = state.world.province_get_state_membership(p);
		// Check if the state needs to also change controller
		if(state_inst && state.world.state_instance_get_capital(state_inst) == p) {
			set_state_controller(state, state_inst, dcon::nation_id{});
		}
		state.world.province_set_last_control_change(p, state.current_date);
		state.trade_route_cached_values_out_of_date = true;
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		if(!old_con && owner) {
			state.world.nation_set_rebel_controlled_count(owner, uint16_t(state.world.nation_get_rebel_controlled_count(owner) + uint16_t(1)));
			if(!is_overseas(state, p)) {
				state.world.nation_set_central_rebel_controlled(owner, uint16_t(state.world.nation_get_central_rebel_controlled(owner) + uint16_t(1)));
			}
		}
		if(owner && state.world.province_get_nation_from_province_control(p) == owner) {
			state.world.nation_set_occupied_count(owner, uint16_t(state.world.nation_get_occupied_count(owner) + uint16_t(1)));
			if(state.world.province_get_is_blockaded(p) && !is_overseas(state, p)) {
				state.world.nation_set_central_blockaded(owner, uint16_t(state.world.nation_get_central_blockaded(owner) - uint16_t(1)));
				assert(state.world.nation_get_central_blockaded(owner) >= 0);
			}
		}
		state.world.province_set_rebel_faction_from_province_rebel_control(p, rf);
		state.world.province_set_nation_from_province_control(p, dcon::nation_id{});
		// Schedule supply route update for routes which pass through this province
		logistics::schedule_prov_all_supply_paths_update(state, p);
		// Schedule update for all routes which pass through adjacencies which might be blocked by rebels occupying this canal
		for (auto blocked_adj : state.world.province_get_province_adjacency_as_blocking_prov(p)) {
			logistics::schedule_prov_all_supply_paths_update(state, blocked_adj.get_connected_provinces(1));
			logistics::schedule_prov_all_supply_paths_update(state, blocked_adj.get_connected_provinces(1));
		}
		state.military_definitions.pending_blackflag_update = true;
	}
}

void restore_cached_values(sys::state& state) {

	state.trade_route_cached_values_out_of_date = true;
	
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_central_province_count(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_central_blockaded(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation(
			[&](auto ids) { state.world.nation_set_central_rebel_controlled(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_rebel_controlled_count(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_central_ports(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_central_crime_count(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_total_ports(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_occupied_count(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_owned_state_count(ids, ve::int_vector()); });
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_is_colonial_nation(ids, ve::mask_vector()); });

	// need to set owner cores first because capital selection depends on them

	for(auto n : state.world.in_nation) {
		auto orange = n.get_province_ownership();
		n.set_owned_province_count(uint16_t(orange.end() - orange.begin()));
	}

	for(int32_t i = 0; i < state.province_definitions.first_sea_province.index(); ++i) {
		dcon::province_id pid{dcon::province_id::value_base_t(i)};

		auto owner = state.world.province_get_nation_from_province_ownership(pid);
		if(owner) {
			bool owner_core = false;
			for(auto c : state.world.province_get_core(pid)) {
				if(c.get_identity().get_nation_from_identity_holder() == owner) {
					owner_core = true;
					break;
				}
			}
			state.world.province_set_is_owner_core(pid, owner_core);
		} else {
			state.world.province_set_is_owner_core(pid, false);
		}
	}

	for(auto n : state.world.in_nation) {
		if(n.get_capital().get_nation_from_province_ownership() != n) {
			n.set_capital(pick_capital(state, n));
		}
	}

	for(int32_t i = 0; i < state.province_definitions.first_sea_province.index(); ++i) {
		dcon::province_id pid{dcon::province_id::value_base_t(i)};

		auto owner = state.world.province_get_nation_from_province_ownership(pid);
		if(owner) {

			bool reb_controlled = bool(state.world.province_get_rebel_faction_from_province_rebel_control(pid));

			if(reb_controlled) {
				state.world.nation_set_rebel_controlled_count(owner, uint16_t(state.world.nation_get_rebel_controlled_count(owner) + uint16_t(1)));
			}
			if(state.world.province_get_is_coast(pid)) {
				state.world.nation_set_total_ports(owner, uint16_t(state.world.nation_get_total_ports(owner) + uint16_t(1)));
			}
			if(auto c = state.world.province_get_nation_from_province_control(pid); bool(c) && c != owner) {
				state.world.nation_set_occupied_count(owner, uint16_t(state.world.nation_get_occupied_count(owner) + uint16_t(1)));
			}
			if(state.world.province_get_is_colonial(pid)) {
				state.world.nation_set_is_colonial_nation(owner, true);
			}
			if(!is_overseas(state, pid)) {
				state.world.nation_set_central_province_count(owner, uint16_t(state.world.nation_get_central_province_count(owner) + uint16_t(1)));

				if(military::province_is_blockaded(state, pid) && owner == state.world.province_get_nation_from_province_control(pid)) {
					state.world.nation_set_central_blockaded(owner, uint16_t(state.world.nation_get_central_blockaded(owner) + uint16_t(1)));
				}
				if(state.world.province_get_is_coast(pid)) {
					state.world.nation_set_central_ports(owner, uint16_t(state.world.nation_get_central_ports(owner) + uint16_t(1)));
				}
				assert(state.world.nation_get_central_blockaded(owner) <= state.world.nation_get_central_ports(owner));
				if(reb_controlled) {
					state.world.nation_set_central_rebel_controlled(owner, uint16_t(state.world.nation_get_central_rebel_controlled(owner) + uint16_t(1)));
				}
				if(state.world.province_get_crime(pid)) {
					state.world.nation_set_central_crime_count(owner, uint16_t(state.world.nation_get_central_crime_count(owner) + uint16_t(1)));
				}
			}
		}
	}
	state.world.for_each_state_instance([&](dcon::state_instance_id s) {
		auto owner = state.world.state_instance_get_nation_from_state_ownership(s);
		state.world.nation_set_owned_state_count(owner, uint16_t(state.world.nation_get_owned_state_count(owner) + uint16_t(1)));
	});
}

void update_cached_values(sys::state& state) {
	if(!state.national_cached_values_out_of_date)
		return;

	state.national_cached_values_out_of_date = false;

	restore_cached_values(state);
}

void update_blockaded_cache(sys::state& state) {
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_central_blockaded(ids, ve::int_vector()); });
	for(int32_t i = 0; i < state.province_definitions.first_sea_province.index(); ++i) {
		dcon::province_id pid{ dcon::province_id::value_base_t(i) };

		auto owner = state.world.province_get_nation_from_province_ownership(pid);
		auto controller = state.world.province_get_nation_from_province_control(pid);
		if(owner && owner == controller) {
			if(!is_overseas(state, pid)) {
				if(military::province_is_blockaded(state, pid)) {
					state.world.nation_set_central_blockaded(owner, uint16_t(state.world.nation_get_central_blockaded(owner) + uint16_t(1)));
				}
			}
		}
	}
}

void restore_unsaved_values(sys::state& state) {
	for(int32_t i = 0; i < state.province_definitions.first_sea_province.index(); ++i) {
		dcon::province_id pid{dcon::province_id::value_base_t(i)};

		for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(pid)) {
			if((state.world.province_adjacency_get_type(adj) & province::border::coastal_bit) != 0 &&
					(state.world.province_adjacency_get_type(adj) & province::border::impassible_bit) == 0) {
				state.world.province_set_is_coast(pid, true);
				break;
			}
		}
	}

	for(auto si : state.world.in_state_instance) {
		province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
			if(state.world.province_get_building_level(p, uint8_t(economy::province_building_type::naval_base)) > 0) {
				state.world.state_instance_set_naval_base_is_taken(si, true);
			} else {
				for(auto pc : state.world.province_get_province_building_construction(p)) {
					if(pc.get_type() == uint8_t(economy::province_building_type::naval_base))
						state.world.state_instance_set_naval_base_is_taken(si, true);
				}
			}
		});
	}
	military::update_blockade_status(state);
	restore_cached_values(state);
}

bool has_railroads_being_built(sys::state& state, dcon::province_id id) {
	for(auto pb : state.world.province_get_province_building_construction(id)) {
		if(economy::province_building_type(pb.get_type()) == economy::province_building_type::railroad)
			return true;
	}
	return false;
}

bool generic_can_build_railroads(sys::state& state, dcon::province_id id, dcon::nation_id n) {
	if(n != state.world.province_get_nation_from_province_control(id))
		return false;
	if(military::province_is_under_siege(state, id))
		return false;

	int32_t current_rails_lvl = state.world.province_get_building_level(id, uint8_t(economy::province_building_type::railroad));
	int32_t max_local_rails_lvl = state.world.nation_get_max_building_level(n, uint8_t(economy::province_building_type::railroad));
	int32_t min_build_railroad =
			int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_railroad));

	return (max_local_rails_lvl - current_rails_lvl - min_build_railroad > 0) && !has_railroads_being_built(state, id);
}
bool can_build_railroads(sys::state& state, dcon::province_id id, dcon::nation_id n) {
	auto owner = state.world.province_get_nation_from_province_ownership(id);

	if(owner != state.world.province_get_nation_from_province_control(id))
		return false;
	if(military::province_is_under_siege(state, id))
		return false;

	if(owner != n) {
		return false; // Foreign investment is disabled temporarily due to the ownership model/logistics not supporting it at the moment
		/*if(state.world.nation_get_is_great_power(n) == false || state.world.nation_get_is_great_power(owner) == true)
			return false;
		if(state.world.nation_get_is_civilized(owner) == false)
			return false;

		auto rules = state.world.nation_get_combined_issue_rules(owner);
		if((rules & issue_rule::allow_foreign_investment) == 0)
			return false;

		if(military::are_at_war(state, n, owner))
			return false;*/
	} else {
		auto rules = state.world.nation_get_combined_issue_rules(n);
		if((rules & issue_rule::build_railway) == 0)
			return false;
	}

	int32_t current_rails_lvl = state.world.province_get_building_level(id, uint8_t(economy::province_building_type::railroad));
	int32_t max_local_rails_lvl = state.world.nation_get_max_building_level(n, uint8_t(economy::province_building_type::railroad));
	int32_t min_build_railroad =
			int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_railroad));

	return (max_local_rails_lvl - current_rails_lvl - min_build_railroad > 0) && !has_railroads_being_built(state, id);
}
bool has_fort_being_built(sys::state& state, dcon::province_id id) {
	for(auto pb : state.world.province_get_province_building_construction(id)) {
		if(economy::province_building_type(pb.get_type()) == economy::province_building_type::fort)
			return true;
	}
	return false;
}
bool can_build_fort(sys::state& state, dcon::province_id id, dcon::nation_id n) {
	if(state.world.province_get_nation_from_province_ownership(id) != n)
		return false;
	if(state.world.province_get_nation_from_province_ownership(id) != state.world.province_get_nation_from_province_control(id))
		return false;
	if(military::province_is_under_siege(state, id))
		return false;

	int32_t current_lvl = state.world.province_get_building_level(id, uint8_t(economy::province_building_type::fort));
	int32_t max_local_lvl = state.world.nation_get_max_building_level(n, uint8_t(economy::province_building_type::fort));
	int32_t min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_fort));

	return (max_local_lvl - current_lvl - min_build > 0) && !has_fort_being_built(state, id);
}
bool has_naval_base_being_built(sys::state& state, dcon::province_id id) {
	for(auto pb : state.world.province_get_province_building_construction(id)) {
		if(economy::province_building_type(pb.get_type()) == economy::province_building_type::naval_base)
			return true;
	}
	return false;
}
bool can_build_naval_base(sys::state& state, dcon::province_id id, dcon::nation_id n) {
	if(state.world.province_get_nation_from_province_ownership(id) != n)
		return false;
	if(state.world.province_get_is_coast(id) == false)
		return false;
	if(state.world.province_get_nation_from_province_ownership(id) != state.world.province_get_nation_from_province_control(id))
		return false;
	if(military::province_is_under_siege(state, id))
		return false;

	auto si = state.world.province_get_state_membership(id);

	int32_t current_lvl = state.world.province_get_building_level(id, uint8_t(economy::province_building_type::naval_base));
	int32_t max_local_lvl = state.world.nation_get_max_building_level(n, uint8_t(economy::province_building_type::naval_base));
	int32_t min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_naval_base));

	return (max_local_lvl - current_lvl - min_build > 0) && (current_lvl > 0 || !si.get_naval_base_is_taken()) && !has_naval_base_being_built(state, id);
}

bool has_province_building_being_built(sys::state& state, dcon::province_id id, economy::province_building_type t) {
	for(auto pb : state.world.province_get_province_building_construction(id)) {
		if(economy::province_building_type(pb.get_type()) == t)
			return true;
	}
	return false;
}

bool can_build_province_building(sys::state& state, dcon::province_id id, dcon::nation_id n, economy::province_building_type t) {
	auto owner = state.world.province_get_nation_from_province_ownership(id);

	if(owner != state.world.province_get_nation_from_province_control(id))
		return false;
	if(military::province_is_under_siege(state, id))
		return false;

	if(owner != n) {
		return false; // Foreign investment is disabled temporarily due to the ownership model/logistics not supporting it at the moment
		/*if(state.world.nation_get_is_great_power(n) == false || state.world.nation_get_is_great_power(owner) == true)
			return false;
		if(state.world.nation_get_is_civilized(owner) == false)
			return false;

		auto rules = state.world.nation_get_combined_issue_rules(owner);
		if((rules & issue_rule::allow_foreign_investment) == 0)
			return false;

		if(military::are_at_war(state, n, owner))
			return false;*/
	} else {
		auto rules = state.world.nation_get_combined_issue_rules(n);
		if(t == economy::province_building_type::bank && (rules & issue_rule::build_bank) == 0)
			return false;
		if(t == economy::province_building_type::university && (rules & issue_rule::build_university) == 0)
			return false;
	}

	int32_t current_lvl = state.world.province_get_building_level(id, uint8_t(t));
	int32_t max_local_lvl = state.world.nation_get_max_building_level(n, uint8_t(t));
	int32_t min_build = 0;
	if(t == economy::province_building_type::railroad) {
		min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_railroad));
	} else if(t == economy::province_building_type::bank) {
		min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_bank));
	} else if(t == economy::province_building_type::university) {
		min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_university));
	}
	return (max_local_lvl - current_lvl - min_build > 0) && !has_province_building_being_built(state, id, t);
}

bool has_an_owner(sys::state& state, dcon::province_id id) {
	return bool(dcon::fatten(state.world, id).get_nation_from_province_ownership());
}

float effective_life_rating_growth(sys::state& state, dcon::province_id prov) {
	auto base_life_rating = float(state.world.province_get_life_rating(prov));
	return std::min(
			base_life_rating * (state.world.province_get_modifier_values(prov, sys::provincial_mod_offsets::life_rating) + 1.0f), 40.0f);
}

float state_accepted_bureaucrat_size(sys::state& state, dcon::state_instance_id id) {
	float bsum = 0.f;
	for_each_province_in_state_instance(state, id, [&](dcon::province_id p) {
		for(auto po : state.world.province_get_pop_location(p)) {
			if(po.get_pop().get_is_primary_or_accepted_culture() &&
					po.get_pop().get_poptype() == state.culture_definitions.bureaucrat) {
				bsum += po.get_pop().get_size();
			}
		}
	});
	return bsum;
}

/* Unused function. Vanilla State Admin efficiency: previously used for integrating colonial states and thus still counts only accepted/primary culture bureaucrats */
float state_admin_efficiency(sys::state& state, dcon::state_instance_id id) {
	auto owner = state.world.state_instance_get_nation_from_state_ownership(id);

	auto admin_mod = state.world.nation_get_modifier_values(owner, sys::national_mod_offsets::administrative_efficiency_modifier);

	float issue_sum = 0.0f;
	for(auto i : state.culture_definitions.social_issues) {
		issue_sum += state.world.issue_option_get_administrative_multiplier(state.world.nation_get_issues(owner, i));
	}
	auto from_issues = issue_sum * state.defines.bureaucracy_percentage_increment + state.defines.max_bureaucracy_percentage;
	float non_core_effect = 0.0f;
	float bsum = 0.0f;
	for_each_province_in_state_instance(state, id, [&](dcon::province_id p) {
		if(!state.world.province_get_is_owner_core(p)) {
			non_core_effect += state.defines.noncore_tax_penalty;
		}
		for(auto po : state.world.province_get_pop_location(p)) {
			if(po.get_pop().get_is_primary_or_accepted_culture() &&
					po.get_pop().get_poptype() == state.culture_definitions.bureaucrat) {
				bsum += po.get_pop().get_size();
			}
		}
	});
	auto total_pop = state.world.state_instance_get_demographics(id, demographics::total);
	auto total =
			total_pop > 0
					? std::clamp(admin_mod + non_core_effect + state.defines.base_country_admin_efficiency +
													 std::min(state.culture_definitions.bureaucrat_tax_efficiency * bsum / total_pop, 1.0f) / from_issues,
								0.0f, 1.0f)
					: 0.0f;

	return total;
}
float crime_fighting_efficiency(sys::state& state, dcon::province_id id) {
	// TODO
	/*
	Crime is apparently the single place where the following value matters:
	- state administrative efficiency: = define:NONCORE_TAX_PENALTY x number-of-non-core-provinces + (bureaucrat-tax-efficiency x
	total-number-of-primary-or-accepted-culture-bureaucrats / population-of-state)v1 / x
	(sum-of-the-administrative_multiplier-for-social-issues-marked-as-being-administrative x
	define:BUREAUCRACY_PERCENTAGE_INCREMENT + define:MAX_BUREAUCRACY_PERCENTAGE)), all clamped between 0 and 1. The crime fighting
	percent of a province is then calculated as: (state-administration-efficiency x define:ADMIN_EFFICIENCY_CRIMEFIGHT_PERCENT +
	administration-spending-setting x (1 - ADMIN_EFFICIENCY_CRIMEFIGHT_PERCENT)) x (define:MAX_CRIMEFIGHTING_PERCENT -
	define:MIN_CRIMEFIGHTING_PERCENT) + define:MIN_CRIMEFIGHTING_PERCENT
	*/
	// we have agreed to replace admin spending with national admin efficiency

	// changed to local control/enforcement ratio
	// it would be logical if decent control would be enough to fight against crime
	// so we multiply control by 3: 33% of control would represent an ability to fight against crimes

	auto si = state.world.province_get_state_membership(id);
	auto owner = state.world.province_get_nation_from_province_ownership(id);
	if(si && owner)
		return state.world.province_get_control_ratio(id) * 3.f
			* (1.f + state.world.nation_get_administrative_efficiency(owner))
			* (
				state.defines.max_crimefight_percent
				- state.defines.min_crimefight_percent
			)
			+
			state.defines.min_crimefight_percent;
	else
		return 0.0f;
}
float revolt_risk(sys::state& state, dcon::province_id id) {
	auto total_pop = state.world.province_get_demographics(id, demographics::total);
	if(total_pop == 0) {
		return 0;
	}

	auto militancy = state.world.province_get_demographics(id, demographics::militancy);
	return militancy / total_pop;
}

dcon::province_id get_connected_province(sys::state& state, dcon::province_adjacency_id adj, dcon::province_id curr) {
	auto first = state.world.province_adjacency_get_connected_provinces(adj, 0);
	if(first == curr) {
		return state.world.province_adjacency_get_connected_provinces(adj, 1);
	} else {
		return first;
	}
}

struct queue_node {
	float priority;
	dcon::province_id prov_id;
};



float state_distance(sys::state& state, dcon::state_instance_id state_id, dcon::province_id prov_id) {
	return direct_distance(state, state.world.state_instance_get_capital(state_id), prov_id);
}

float state_sorting_distance(sys::state& state, dcon::state_instance_id state_id, dcon::province_id prov_id) {
	return sorting_distance(state, state.world.state_instance_get_capital(state_id), prov_id);
}

bool can_integrate_colony(sys::state& state, dcon::state_instance_id id) {
	if(state.world.state_instance_get_capital(id).get_is_colonial() == false)
		return false;

	auto dkey = demographics::to_key(state, state.culture_definitions.bureaucrat);
	auto bureaucrat_size = state_accepted_bureaucrat_size(state, id);
	auto total_size = state.world.state_instance_get_demographics(id, demographics::total);
	if(bureaucrat_size / total_size >= state.defines.state_creation_admin_limit) {
		auto owner = state.world.state_instance_get_nation_from_state_ownership(id);
		auto cost = colony_integration_cost(state, id);
		return cost == 0.0f || cost <= nations::free_colonial_points(state, owner);
	} else {
		return false;
	}
}

float colony_integration_cost(sys::state& state, dcon::state_instance_id id) {
	/*
	The point requirement is: define:COLONIZATION_CREATE_STATE_COST x number of provinces x 1v(either distance to capital /
	COLONIZATION_COLONY_STATE_DISTANCE or 0 if it has a land connection to the capital).
	*/
	bool entirely_overseas = true;
	float prov_count = 0.0f;
	for_each_province_in_state_instance(state, id, [&](dcon::province_id prov) {
		entirely_overseas &= is_overseas(state, prov);
		prov_count++;
	});
	if(entirely_overseas) {
		auto owner = state.world.state_instance_get_nation_from_state_ownership(id);
		float distance = state_distance(state, id, state.world.nation_get_capital(owner).id);
		return state.defines.colonization_create_state_cost * prov_count * std::max(distance / state.defines.colonization_colony_state_distance, 1.0f);
	} else {
		return 0.0f;
	}
}

void upgrade_colonial_state(sys::state& state, dcon::nation_id source, dcon::state_instance_id si) {
	province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
		// Provinces in the state stop being colonial.
		state.world.province_set_is_colonial(p, false);

		// All timed modifiers active for provinces in the state expire
		auto timed_modifiers = state.world.province_get_current_modifiers(p);
		for(uint32_t i = timed_modifiers.size(); i-- > 0;) {
			if(bool(timed_modifiers[i].expiration)) {
				timed_modifiers.remove_at(i);
			}
		}
	});

	// Gain define:COLONY_TO_STATE_PRESTIGE_GAIN x(1.0 + colony - prestige - from - tech) x(1.0 + prestige - from - tech)
	nations::adjust_prestige(state, source,
			state.defines.colony_to_state_prestige_gain *
					(1.0f + state.world.nation_get_modifier_values(source, sys::national_mod_offsets::colonial_prestige)));

	// An event from `on_colony_to_state` happens(with the state in scope)
	event::fire_fixed_event(state, state.national_definitions.on_colony_to_state, trigger::to_generic(si), event::slot_type::state,
			source, -1, event::slot_type::none);

	// An event from `on_colony_to_state_free_slaves` happens(with the state in scope)
	event::fire_fixed_event(state, state.national_definitions.on_colony_to_state_free_slaves, trigger::to_generic(si),
			event::slot_type::state, source, -1, event::slot_type::none);

	// Update is colonial nation
	state.world.nation_set_is_colonial_nation(source, false);
	for(auto p : state.world.nation_get_province_ownership(source)) {
		if(p.get_province().get_is_colonial()) {
			state.world.nation_set_is_colonial_nation(source, true);
			return;
		}
	}
}

void reset_all_state_capitals(sys::state& state) {
	state.world.for_each_state_instance([&](dcon::state_instance_id s) {
		auto owner = state.world.state_instance_get_nation_from_state_ownership(s);
		state.world.nation_set_owned_state_count(owner, uint16_t(state.world.nation_get_owned_state_count(owner) + uint16_t(1)));
		dcon::province_id p;

		int16_t min_priority = (int16_t)state.world.abstract_state_membership_size();

		for(auto prv : state.world.state_definition_get_abstract_state_membership(state.world.state_instance_get_definition(s))) {
			auto priority = state.world.abstract_state_membership_get_priority(prv);
			if(priority < min_priority && state.world.province_get_nation_from_province_ownership(prv.get_province()) == owner) {
				p = prv.get_province().id;
				min_priority = priority;
			}
		}

		state.world.state_instance_set_capital(s, p);
	});
}

void change_province_owner(sys::state& state, dcon::province_id id, dcon::nation_id new_owner) {
	assert(id);
	auto state_def = state.world.province_get_state_from_abstract_state_membership(id);
	auto old_si = state.world.province_get_state_membership(id);
	auto old_market = state.world.state_instance_get_market_from_local_market(old_si);
	auto old_owner = state.world.province_get_nation_from_province_ownership(id);
	// Some mods are lazy and use secede_province = REB when they actually mean to change controllership. REB shouldn't own any provinces anyway so intecept this call and change controller instead
	if(new_owner == state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id)) {
		set_province_controller(state, id, dcon::nation_id{ });
		return;
	}
	else if(new_owner == old_owner) {
		return;
	}

	if (new_owner) state.map_state.map_data.national_group_is_clean[map::nation_to_group(state, new_owner, false)] = false;
	if (old_owner) state.map_state.map_data.national_group_is_clean[map::nation_to_group(state, old_owner, false)] = false;

	state.adjacency_data_out_of_date = true;
	state.national_cached_values_out_of_date = true;

	// Schedule an update on all routes passing through
	logistics::schedule_prov_all_supply_paths_update(state, id);

	bool state_is_new = false;
	dcon::state_instance_id new_si;

	auto pmods = state.world.province_get_current_modifiers(id);
	pmods.clear();

	bool will_be_colonial = state.world.province_get_is_colonial(id)
		|| (old_owner && state.world.nation_get_is_civilized(old_owner) == false
		&& state.world.nation_get_is_civilized(new_owner) == true)
		|| (!old_owner);
	if(old_si) {
		if(state.world.province_get_building_level(id, uint8_t(economy::province_building_type::naval_base)) > 0) {
			state.world.state_instance_set_naval_base_is_taken(old_si, false);
		} else {
			for(auto pc : state.world.province_get_province_building_construction(id)) {
				if(pc.get_type() == uint8_t(economy::province_building_type::naval_base)) {
					state.world.state_instance_set_naval_base_is_taken(old_si, false);
				}
			}
		}
	}

	if(new_owner) {
		for(auto si : state.world.nation_get_state_ownership(new_owner)) {
			if(si.get_state().get_definition().id == state_def) {
				new_si = si.get_state().id;
				break;
			}
		}
		bool was_slave_state = !old_owner || state.world.province_get_is_slave(id);
		if(!new_si) {
			new_si = state.world.create_state_instance();
			state.world.state_instance_set_definition(new_si, state_def);
			state.world.try_create_state_ownership(new_si, new_owner);
			state.world.try_create_state_control(new_si, new_owner);

			state.world.state_instance_set_capital(new_si, id);
			state.world.province_set_is_colonial(id, will_be_colonial);
			state.world.province_set_is_slave(id, false);
			if(will_be_colonial)
				state.world.nation_set_is_colonial_nation(new_owner, true);
			if(state.world.province_get_building_level(id, uint8_t(economy::province_building_type::naval_base)) > 0)
				state.world.state_instance_set_naval_base_is_taken(new_si, true);

			auto new_market = state.world.create_market();
			economy::initialize_needs_weights(state, new_market);

			// set prices to something to avoid infinite demand:
			if(old_market) {
				state.world.for_each_commodity([&](auto cid){
					state.world.market_set_price(new_market, cid, state.world.market_get_price(old_market, cid));
				});
			} else {
				state.world.for_each_commodity([&](auto cid) {
					state.world.market_set_price(new_market, cid, economy::median_price_slow(state, cid));
				});
			}

			auto new_local_market = state.world.force_create_local_market(new_market, new_si);

			// new state, new trade routes
			std::set<dcon::state_instance_id::value_base_t> trade_route_candidates{};

			// try to create trade routes to neighbors
			for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(id)) {
				if((adj.get_type() & (province::border::impassible_bit | province::border::coastal_bit)) == 0) {
					auto other =
						adj.get_connected_provinces(0) != id
						? adj.get_connected_provinces(0)
						: adj.get_connected_provinces(1);

					if(!other.get_state_membership())
						continue;
					if(other.get_state_membership() == new_si)
						continue;
					if(trade_route_candidates.contains(other.get_state_membership().id.value))
						continue;

					trade_route_candidates.insert(other.get_state_membership().id.value);
				}
			}

			/*
			Create trade routes through lakes.
			Lake coasts have both impassible bit and coastal bit
			*/
			for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(id)) {
				auto bits = adj.get_type();
				if((bits & province::border::impassible_bit) == 0) {
					continue;
				}
				if((bits & province::border::coastal_bit) == 0) {
					continue;
				}

				auto through =
					adj.get_connected_provinces(0) != id
					? adj.get_connected_provinces(0)
					: adj.get_connected_provinces(1);

				auto area = state.map_state.map_data.province_area_km2[province::to_map_id(through)];
				// larger than the caspian sea
				if(area > 500'000.f) {
					continue;
				}

				for(auto adj2 : state.world.province_get_province_adjacency_as_connected_provinces(through)) {
					auto bits2 = adj2.get_type();
					if((bits2 & province::border::impassible_bit) == 0) {
						continue;
					}
					if((bits2 & province::border::coastal_bit) == 0) {
						continue;
					}
					auto other =
						adj2.get_connected_provinces(0) != through
						? adj2.get_connected_provinces(0)
						: adj2.get_connected_provinces(1);
					if(!other.get_state_membership())
						continue;
					if(other.get_state_membership() == new_si)
						continue;
					if(trade_route_candidates.contains(other.get_state_membership().id.value))
						continue;

					trade_route_candidates.insert(other.get_state_membership().id.value);
				}
			}

			for(auto candidate_trade_partner_val : trade_route_candidates) {
				auto si = dcon::state_instance_id{ uint16_t(candidate_trade_partner_val - 1) };
				auto target_market = state.world.state_instance_get_market_from_local_market(si);
				auto market = new_market;
				{
					auto new_route = state.world.force_create_trade_route(market, target_market);
					state.world.trade_route_set_is_sea_route(new_route, false);
					state.world.trade_route_set_owner(new_route, market);
				}
				{
					auto opposite_route = state.world.force_create_trade_route(target_market, market);
					state.world.trade_route_set_is_sea_route(opposite_route, false);
					state.world.trade_route_set_owner(opposite_route, market);
				}
				{
					auto new_route = state.world.force_create_trade_route(market, target_market);
					state.world.trade_route_set_is_sea_route(new_route, false);
					state.world.trade_route_set_owner(new_route, target_market);
				}
				{
					auto opposite_route = state.world.force_create_trade_route(target_market, market);
					state.world.trade_route_set_is_sea_route(opposite_route, false);
					state.world.trade_route_set_owner(opposite_route, target_market);
				}
			}

			state_is_new = true;
		} else {
			auto sc = state.world.state_instance_get_capital(new_si);
			state.world.province_set_is_colonial(id, state.world.province_get_is_colonial(sc));
			state.world.province_set_is_slave(id, state.world.province_get_is_slave(sc));
			if(state.world.province_get_building_level(id, uint8_t(economy::province_building_type::naval_base)) > 0) {
				if(state.world.state_instance_get_naval_base_is_taken(new_si)) {
					state.world.province_set_building_level(id, uint8_t(economy::province_building_type::naval_base), 0);
				} else {
					state.world.state_instance_set_naval_base_is_taken(new_si, true);
				}
			}

			//new province can potentially unlock new trade routes


			// save old trade routes
			auto market = state.world.state_instance_get_market_from_local_market(new_si);
			std::set<dcon::state_instance_id::value_base_t> old_trade_routes;
			for(auto item : state.world.market_get_trade_route_as_origin(market)) {
				auto other = item.get_target();
				old_trade_routes.insert(other.get_zone_from_local_market().id.value);
			}

			std::set<dcon::state_instance_id::value_base_t> trade_route_candidates{};

			// try to create trade routes to neighbors
			for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(id)) {
				if((adj.get_type() & (province::border::impassible_bit | province::border::coastal_bit)) == 0) {
					auto other =
						adj.get_connected_provinces(0) != id
						? adj.get_connected_provinces(0)
						: adj.get_connected_provinces(1);

					if(!other.get_state_membership())
						continue;
					if(other.get_state_membership() == new_si)
						continue;
					if(old_trade_routes.contains(other.get_state_membership().id.value))
						continue;
					if(trade_route_candidates.contains(other.get_state_membership().id.value))
						continue;

					trade_route_candidates.insert(other.get_state_membership().id.value);
				}
			}

			/*
			Create trade routes through lakes.
			Lake coasts have both impassible bit and coastal bit
			*/
			for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(id)) {
				auto bits = adj.get_type();
				if((bits & province::border::impassible_bit) == 0) {
					continue;
				}
				if((bits & province::border::coastal_bit) == 0) {
					continue;
				}

				auto through =
					adj.get_connected_provinces(0) != id
					? adj.get_connected_provinces(0)
					: adj.get_connected_provinces(1);

				auto area = state.map_state.map_data.province_area_km2[province::to_map_id(through)];
				// larger than the caspian sea
				if(area > 500'000.f) {
					continue;
				}

				for(auto adj2 : state.world.province_get_province_adjacency_as_connected_provinces(through)) {
					auto bits2 = adj2.get_type();
					if((bits2 & province::border::impassible_bit) == 0) {
						continue;
					}
					if((bits2 & province::border::coastal_bit) == 0) {
						continue;
					}
					auto other =
						adj2.get_connected_provinces(0) != through
						? adj2.get_connected_provinces(0)
						: adj2.get_connected_provinces(1);
					if(!other.get_state_membership())
						continue;
					if(other.get_state_membership() == new_si)
						continue;
					if(old_trade_routes.contains(other.get_state_membership().id.value))
						continue;
					if(trade_route_candidates.contains(other.get_state_membership().id.value))
						continue;

					trade_route_candidates.insert(other.get_state_membership().id.value);
				}
			}

			for(auto candidate_trade_partner_val : trade_route_candidates) {
				auto si = dcon::state_instance_id{ uint16_t(candidate_trade_partner_val - 1) };
				auto target_market = state.world.state_instance_get_market_from_local_market(si);
				{
					auto new_route = state.world.force_create_trade_route(market, target_market);
					state.world.trade_route_set_is_sea_route(new_route, false);
					state.world.trade_route_set_owner(new_route, market);
				}
				{
					auto opposite_route = state.world.force_create_trade_route(target_market, market);
					state.world.trade_route_set_is_sea_route(opposite_route, false);
					state.world.trade_route_set_owner(opposite_route, market);
				}
				{
					auto new_route = state.world.force_create_trade_route(market, target_market);
					state.world.trade_route_set_is_sea_route(new_route, false);
					state.world.trade_route_set_owner(new_route, target_market);
				}
				{
					auto opposite_route = state.world.force_create_trade_route(target_market, market);
					state.world.trade_route_set_is_sea_route(opposite_route, false);
					state.world.trade_route_set_owner(opposite_route, target_market);
				}
			}
		}
		if(was_slave_state) {
			culture::fix_slaves_in_province(state, new_owner, id);
		}

		state.world.province_set_state_membership(id, new_si);

		for(auto p : state.world.province_get_pop_location(id)) {
			[&]() {
				if(state.world.nation_get_primary_culture(new_owner) == p.get_pop().get_culture()) {
					p.get_pop().set_is_primary_or_accepted_culture(true);
					return;
				}
				if(state.world.nation_get_accepted_cultures(new_owner, p.get_pop().get_culture())) {
					p.get_pop().set_is_primary_or_accepted_culture(true);
					return;
				}
				p.get_pop().set_is_primary_or_accepted_culture(false);
			}();
		}
		uint16_t prev_prov_count = state.world.nation_get_owned_province_count(new_owner);
		if(prev_prov_count == 0) {
			// If the nation just popped into existance, give it an arbitrary capital for now to prevent logic failures. Later effects may change it
			state.world.nation_set_capital(new_owner, id);
		}
		state.world.nation_set_owned_province_count(new_owner, uint16_t(state.world.nation_get_owned_province_count(new_owner) + uint16_t(1)));
	} else {
		state.world.province_set_state_membership(id, dcon::state_instance_id{});
		for(auto t = economy::province_building_type::railroad; t != economy::province_building_type::last; t = economy::province_building_type(uint8_t(t) + 1)) {
			state.world.province_set_building_level(id, uint8_t(t), uint8_t(0));
		}

		auto province_fac_range = state.world.province_get_factory_location(id);
		while(province_fac_range.begin() != province_fac_range.end()) {
			state.world.delete_factory((*province_fac_range.begin()).get_factory().id);
		}

		for(auto p : state.world.province_get_pop_location(id)) {
			p.get_pop().set_is_primary_or_accepted_culture(false);
		}
	}

	
	if(new_owner) {
		std::vector<dcon::regiment_id> to_be_deleted;
		for(auto p : state.world.province_get_pop_location(id)) {
			rebel::remove_pop_from_movement(state, p.get_pop());
			rebel::remove_pop_from_rebel_faction(state, p.get_pop());
			for(const auto src : p.get_pop().get_regiment_source()) {
				if(!src.get_regiment().get_army_from_army_membership().get_is_retreating()
				&& !src.get_regiment().get_army_from_army_membership().get_navy_from_army_transport()
				&& !src.get_regiment().get_army_from_army_membership().get_battle_from_army_battle_participation()
				&& !src.get_regiment().get_army_from_army_membership().get_controller_from_army_rebel_control()) {
					auto loc = src.get_regiment().get_army_from_army_membership().get_location_from_army_location();
					auto old_army = src.get_regiment().get_army_from_army_membership();
					auto new_u = fatten(state.world, state.world.create_army());
					new_u.set_controller_from_army_control(new_owner);
					src.get_regiment().set_army_from_army_membership(new_u);
					// if the previous army is now empty, clean it up early so incoming collitions with enemy armies on the same day can be handled properly
					if(old_army.get_army_membership().begin() == old_army.get_army_membership().end()) {
						military::cleanup_army(state, old_army);
					}
					//src.get_regiment().set_org(0.01f); // remove this so regiments keeps the same org as previously, otherwise civil wars/seceding nations have no chance as they start on 0 org.
					military::army_arrives_in_province(state, new_u, loc, military::crossing_type::none);
				} else {
					// if the army is in a battle, is retreating, is on a transport, or is controlled by rebels,add to the delete list
					to_be_deleted.push_back(src.get_regiment());
				}
			}
			auto lc = p.get_pop().get_province_land_construction();
			while(lc.begin() != lc.end()) {
				auto con = *(lc.begin());
				economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
			}
		}
		//  safely delete the regiment instead of transferring it to the new owner
		for(auto reg : to_be_deleted) {
			military::delete_regiment_safe_wrapper(state, reg);
		}
	}

	state.world.province_set_nation_from_province_ownership(id, new_owner);
	state.world.province_set_rebel_faction_from_province_rebel_control(id, dcon::rebel_faction_id{});
	state.world.province_set_last_control_change(id, state.current_date);
	state.world.province_set_nation_from_province_control(id, new_owner);
	military::set_siege_progress(state, id, 0.0f);
	state.world.province_set_siege_progress(id, 0.0f);
	state.world.province_set_control_ratio(id, 0.f);
	state.world.province_set_control_scale(id, 0.f);

	military::eject_ships(state, id);
	military::update_blackflag_status(state, id);

	state.world.province_set_is_owner_core(id,
		bool(state.world.get_core_by_prov_tag_key(id, state.world.nation_get_identity_from_identity_holder(new_owner))));

	if(old_si) {
		dcon::province_id a_province;
		province::for_each_province_in_state_instance(state, old_si, [&](auto p) { a_province = p; });
		if(!a_province) {

			if(state.crisis_attacker_wargoals.size() > 0) {
				auto first_wg = state.crisis_attacker_wargoals.at(0);
				if(old_si.get_definition() == first_wg.state)
					nations::cleanup_crisis(state);
			}
			auto local_market = state.world.state_instance_get_market_from_local_market(old_si);

			// Update total stockpile count
			// If a new state was created in its place and there is both a owner to take the state from and an owner to receive the state (ie no uncolonized), transfer stockpile contents to the new state
			if(new_si && old_owner && new_owner) {
				economy::for_each_commodity_no_money(state, [&](dcon::commodity_id commodity) {
					auto new_market = state.world.state_instance_get_market_from_local_market(new_si);
					float move_stockpile_amount = state.world.market_get_government_stockpile(local_market, commodity);
					float old_owner_total_stockpile = state.world.nation_get_total_stockpiles(old_owner, commodity);
					float new_owner_total_stockpile = state.world.nation_get_total_stockpiles(new_owner, commodity);
					float current_stockpile_amount = state.world.market_get_government_stockpile(new_market, commodity);
					economy::add_government_stockpile(state, new_owner, new_market, commodity, move_stockpile_amount);
					economy::subtract_government_stockpile(state, old_owner, local_market, commodity, move_stockpile_amount);
				});
			}
			// Otherwise, simply delete stockpile contents from the old owner if applicable
			else if(old_owner) {
				economy::for_each_commodity_no_money(state, [&](dcon::commodity_id commodity) {
					float move_stockpile_amount = state.world.market_get_government_stockpile(local_market, commodity);
					float old_owner_total_stockpile = state.world.nation_get_total_stockpiles(old_owner, commodity);
					state.world.nation_set_total_stockpiles(old_owner, commodity, std::max(old_owner_total_stockpile - move_stockpile_amount, 0.0f));
				});
			}

			state.world.delete_market(local_market);
			state.world.delete_state_instance(old_si);
		} else if(state.world.state_instance_get_capital(old_si) == id) {
			state.world.state_instance_set_capital(old_si, a_province);
		}
	}

	if(old_owner) {
		state.world.nation_set_owned_province_count(old_owner, uint16_t(state.world.nation_get_owned_province_count(old_owner) - uint16_t(1)));
		auto lprovs = state.world.nation_get_province_ownership(old_owner);
		if(!nations::exists_or_is_utility_tag(state, old_owner) ) {
			state.world.nation_set_marked_for_gc(old_owner, true);
		}
		// Set new capital if this province was the prev. owner's capital
		if(id == state.world.nation_get_capital(old_owner) && nations::exists(state, old_owner)) {
			state.world.nation_set_capital(old_owner, pick_capital(state, old_owner));
		}
	}

	// remove rally points
	state.world.province_set_naval_rally_point(id, false);
	state.world.province_set_land_rally_point(id, false);

	// update admin capitals of the victim nation
	// for now delete admin regions if they had lost their capital
	{
		std::vector<dcon::administration_id> to_delete{};
		state.world.nation_for_each_nation_administration(old_owner, [&](auto nadid) {
			auto adid = state.world.nation_administration_get_administration(nadid);
			auto capital = state.world.administration_get_capital(adid);
			auto current_owner_of_capital = state.world.province_get_nation_from_province_ownership(capital);
			if(current_owner_of_capital != old_owner) {
				to_delete.push_back(adid);
			}
		});
		for(auto deleted : to_delete) {
			state.world.delete_administration(deleted);
		}
	}

	// cancel constructions

	{
		auto rng = state.world.province_get_province_building_construction(id);
		while(rng.begin() != rng.end()) {
			state.world.delete_province_building_construction(*(rng.begin()));
		}
	}

	{
		auto rng = state.world.province_get_factory_construction(id);
		while(rng.begin() != rng.end()) {
			state.world.delete_factory_construction(*(rng.begin()));
		}
	}

	{
		auto rng = state.world.province_get_province_naval_construction(id);
		while(rng.begin() != rng.end()) {
			auto con = *(rng.begin());
			economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
		}
	}

	for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(id)) {
		auto other = adj.get_connected_provinces(0) != id ? adj.get_connected_provinces(0) : adj.get_connected_provinces(1);
		if(other.get_nation_from_province_ownership() == new_owner) {
			adj.set_type(adj.get_type() & ~province::border::national_bit);
		} else {
			adj.set_type(adj.get_type() | province::border::national_bit);
		}
	}

	/* Properly cleanup rebels when the province ownership changes */
	for(auto ar : state.world.province_get_army_location_as_location(id)) {
		if(ar.get_army() && ar.get_army().get_army_rebel_control().get_controller()) {
			assert(!ar.get_army().get_army_control().get_controller());
			state.world.army_set_controller_from_army_control(ar.get_army(), dcon::nation_id{});
			state.world.army_set_controller_from_army_rebel_control(ar.get_army(), dcon::rebel_faction_id{});
			state.world.army_set_is_retreating(ar.get_army(), true);
		}
	}

	if(state_is_new && old_owner) {
		/*
		spawn event
		*/
		event::fire_fixed_event(state, state.national_definitions.on_state_conquest, trigger::to_generic(new_si),
				event::slot_type::state, new_owner, -1, event::slot_type::none);
	}
}
// returns true if a strait between the two provinces are blocked by an enemy navy from the perspective of thisnation
// Reads sea adjacency data from the v2 adjacencies file to determine if it is blocked
bool is_crossing_blocked(const sys::state& state, dcon::nation_id thisnation, dcon::province_id from, dcon::province_id to) {
	auto adjacency = state.world.get_province_adjacency_by_province_pair(to, from);
	return is_crossing_blocked(state, thisnation, adjacency);
}

bool is_crossing_blocked(const sys::state& state, dcon::nation_id thisnation, dcon::province_adjacency_id adjacency) {
	auto canal_or_block_prov  = state.world.province_adjacency_get_blocking_prov(adjacency);
	if(canal_or_block_prov) { // strait crossing or canal control province
		// if canal, check if we own the canal control province
		if(is_land(state, canal_or_block_prov)) {
			auto controller = state.world.province_get_nation_from_province_control(canal_or_block_prov);
			return military::are_enemies(state, thisnation, controller);
		}
		// otherwise, its a blockadable strait
		else {
			return military::province_has_fleet<military::battle_included::yes, military::retreat_included::no, military::participants_included::enemies>(state, canal_or_block_prov, thisnation);
		}
	}
	return false;
}

bool is_adjacency_impassable(const sys::state& state, dcon::nation_id thisnation, dcon::province_adjacency_id adj) {
	// if impassable bit is set, always return true
	auto type = state.world.province_adjacency_get_type(adj);
	if((type & province::border::impassible_bit) != 0) {
		return true;
	}
	// if non_adjacent bit is set, check for potential strait or canal blocking
	if((type & province::border::non_adjacent_bit) != 0) {
		return is_crossing_blocked(state, thisnation, adj);
	}
	return false;

}

void conquer_province(sys::state& state, dcon::province_id id, dcon::nation_id new_owner) {
	bool was_colonial = state.world.province_get_is_colonial(id);
	change_province_owner(state, id, new_owner);

	/*
	- The conqueror may gain research points:
	First, figure out how many research points the pops in the province would generate as if they were a tiny nation (i.e. for
	each pop type that generates research points, multiply that number by the fraction of the population it is compared to its
	optimal fraction (capped at one) and sum them all together). Then multiply that value by (1.0 + national modifier to research
	points modifier + tech increase research modifier). That value is then multiplied by define:RESEARCH_POINTS_ON_CONQUER_MULT
	and added to the conquering nation's research points. Ok, so what about the nations research points on conquer modifier??
	Yeah, that appears to be bugged. The nation gets research points only if that multiplier is positive, but otherwise it doesn't
	affect the result.
	*/

	if(!state.world.nation_get_is_civilized(new_owner)) {
		auto rp_mod_mod = 0.75f + state.world.nation_get_modifier_values(new_owner, sys::national_mod_offsets::research_points_modifier);

		float sum_from_pops = 0;
		float total_pop = state.world.province_get_demographics(id, demographics::total);
		state.world.for_each_pop_type([&](dcon::pop_type_id t) {
			auto rp = state.world.pop_type_get_research_points(t);
			if(rp > 0) {
				sum_from_pops += rp * std::min(1.0f, state.world.province_get_demographics(id, demographics::to_key(state, t)) / (total_pop * state.world.pop_type_get_research_optimum(t)));
			}
		});

		auto amount = total_pop > 0.0f ? (state.defines.research_points_on_conquer_mult * sum_from_pops) * (rp_mod_mod + 1.0f) : 0.0f;
		state.world.nation_set_research_points(new_owner, state.world.nation_get_research_points(new_owner) + amount);
	}

	/*
	- If the province is not a core of the new owner and is not a colonial province (prior to conquest), any pops that are not of
	an accepted or primary culture get define:MIL_HIT_FROM_CONQUEST militancy
	*/
	if(state.world.province_get_is_owner_core(id) == false && !was_colonial) {
		for(auto pop : state.world.province_get_pop_location(id)) {
			if(!pop.get_pop().get_is_primary_or_accepted_culture()) {
				pop_demographics::set_militancy(state, pop.get_pop(), std::clamp(pop_demographics::get_militancy(state, pop.get_pop()) + state.defines.mil_hit_from_conquest, 0.0f, 10.0f));
			}
		}
	}

	/*
	- The province gets nationalism equal to define:YEARS_OF_NATIONALISM
	*/
	state.world.province_set_nationalism(id, state.defines.years_of_nationalism);
}

void update_nationalism(sys::state& state) {
	province::ve_for_each_land_province(state, [&](auto ids) {
		auto old_n = state.world.province_get_nationalism(ids);
		auto new_nat = ve::max(old_n - 0.083f, 0.0f);
		state.world.province_set_nationalism(ids, new_nat);
	});
}

void update_crimes(sys::state& state) {
	for_each_land_province(state, [&](dcon::province_id p) {
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		if(!owner)
			return;

		/*
		Once per month (the 1st) province crimes are updated. If the province has a crime, the crime fighting percent is the
		probability of that crime being removed. If there is no crime, the crime fighting percent is the probability that it will
		remain crime free. If a crime is added to the province, it is selected randomly (with equal probability) from the crimes
		that are possible for the province (determined by the crime being activated and its trigger passing).
		*/

		auto chance = uint32_t(province::crime_fighting_efficiency(state, p) * 256.0f);
		auto rvalues = rng::get_random_pair(state, uint32_t((p.index() << 2) + 1));
		if((rvalues.high & 0xFF) <= chance) {
			if(state.world.province_get_crime(p)) {
				if(!province::is_overseas(state, p))
					state.world.nation_set_central_crime_count(owner, uint16_t(state.world.nation_get_central_crime_count(owner) - uint16_t(1)));
			}
			state.world.province_set_crime(p, dcon::crime_id{});
		} else {
			if(!state.world.province_get_crime(p)) {
				static std::vector<dcon::crime_id> possible_crimes;
				possible_crimes.clear();

				for(uint32_t i = 0; i < state.culture_definitions.crimes.size(); ++i) {
					dcon::crime_id c{dcon::crime_id::value_base_t(i)};
					if(state.culture_definitions.crimes[c].available_by_default || state.world.nation_get_active_crime(owner, c)) {
						if(auto t = state.culture_definitions.crimes[c].trigger; t) {
							if(trigger::evaluate(state, t, trigger::to_generic(p), trigger::to_generic(owner), 0))
								possible_crimes.push_back(c);
						} else {
							possible_crimes.push_back(c);
						}
					}
				}

				if(auto count = possible_crimes.size(); count != 0) {
					auto selected = possible_crimes[rvalues.low % count];
					state.world.province_set_crime(p, selected);
					if(!province::is_overseas(state, p))
						state.world.nation_set_central_crime_count(owner, uint16_t(state.world.nation_get_central_crime_count(owner) + uint16_t(1)));
				}
			}
		}
	});
}

bool is_colonizing(sys::state& state, dcon::nation_id n, dcon::state_definition_id d) {
	for(auto rel : state.world.state_definition_get_colonization(d)) {
		if(rel.get_colonizer() == n) {
			return true;
		}
	}
	return false;
}

float get_infrastructure(const sys::state& state, dcon::province_id province) {
	return state.world.province_get_building_level(province, uint8_t(economy::province_building_type::railroad)) *
		state.economy_definitions.building_definitions[int32_t(economy::province_building_type::railroad)].infrastructure;
}

bool can_invest_in_colony(sys::state& state, dcon::nation_id n, dcon::state_definition_id d) {
	// Your country must be of define:COLONIAL_RANK or less.
	if(state.world.nation_get_rank(n) > uint16_t(state.defines.colonial_rank))
		return false; // too low rank to colonize;

	if(state.world.state_definition_get_colonization_stage(d) > uint8_t(2))
		return false; // too late

	// The state may not be the current target of a crisis, nor may your country be involved in an active crisis war.

	auto first_wg = state.crisis_attacker_wargoals.at(0);
	if(first_wg.state == d)
		return false;
	for(auto par : state.world.war_get_war_participant(state.crisis_war)) {
		if(par.get_nation() == n)
			return false;
	}

	// Must have colonization in progress
	dcon::colonization_id colony_status;
	auto crange = state.world.state_definition_get_colonization(d);
	for(auto rel : crange) {
		if(rel.get_colonizer() == n) {
			colony_status = rel.id;
			break;
		}
	}

	if(!colony_status)
		return false;
	if(crange.end() - crange.begin() <= 1) // no competition
		return false;

	/*
	If you have put a colonist in the region, and colonization is in phase 1 or 2, you can invest if it has been at least
	define:COLONIZATION_DAYS_BETWEEN_INVESTMENT since your last investment, and you have enough free colonial points.
	*/

	if(state.world.colonization_get_last_investment(colony_status) + int32_t(state.defines.colonization_days_between_investment) > state.current_date)
		return false;

	/*
	Steps cost define:COLONIZATION_INTEREST_COST while in phase 1. In phase two, each point of investment cost
	define:COLONIZATION_INFLUENCE_COST up to the fourth point. After reaching the fourth point, further points cost
	define:COLONIZATION_EXTRA_GUARD_COST x (points - 4) + define:COLONIZATION_INFLUENCE_COST.
	*/

	auto free_points = nations::free_colonial_points(state, n);
	if(state.world.state_definition_get_colonization_stage(d) == 1) {
		return free_points >= int32_t(state.defines.colonization_interest_cost);
	} else if(state.world.colonization_get_level(colony_status) <= 4) {
		return free_points >= int32_t(state.defines.colonization_influence_cost);
	} else {
		return free_points >=
					 int32_t(state.defines.colonization_extra_guard_cost * (state.world.colonization_get_level(colony_status) - 4) +
									 state.defines.colonization_influence_cost);
	}
}

float get_province_modifier_without_hostile_buildings(const sys::state& state, dcon::nation_id as_nation, dcon::province_id prov, dcon::provincial_modifier_value prov_mod_val) {
	auto modifier_val = state.world.province_get_modifier_values(prov, prov_mod_val);
	// if the "as_nation" is not at war with the controller, we don't need to subtract anything
	auto prov_controller = state.world.province_get_nation_from_province_control(prov);
	if(prov_controller == as_nation || !military::are_enemies(state, as_nation, prov_controller)) {
		return modifier_val;
	}
	for_each_province_building(state, [&](economy::province_building_type building) {
		if(!bool(state.economy_definitions.building_definitions[uint8_t(building)].province_modifier)) {
			return;
		}
		const auto& mod_vals = state.world.modifier_get_province_values(state.economy_definitions.building_definitions[uint8_t(building)].province_modifier);
		for(uint32_t i = 0; i < mod_vals.modifier_definition_size; i++) {
			if(mod_vals.offsets[i] == prov_mod_val) {
				modifier_val -= mod_vals.values[i] * state.world.province_get_building_level(prov, uint8_t(building));
				return;
			}
		}
	});
	return modifier_val;
}

bool state_borders_nation(sys::state& state, dcon::nation_id n, dcon::state_instance_id si) {
	auto d = state.world.state_instance_get_definition(si);
	auto owner = state.world.state_instance_get_nation_from_state_ownership(si);
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(p.get_province().get_nation_from_province_ownership() == owner) {
			for(auto adj : p.get_province().get_province_adjacency_as_connected_provinces()) {
				auto indx = adj.get_connected_provinces(0) != p.get_province() ? 0 : 1;
				auto o = adj.get_connected_provinces(indx).get_nation_from_province_ownership();
				if(o == n)
					return true;
				if(o.get_overlord_as_subject().get_ruler() == n)
					return true;
			}
		}
	}
	return false;
}

bool can_start_colony(sys::state& state, dcon::nation_id n, dcon::state_definition_id d) {
	if(state.world.state_definition_get_colonization_stage(d) > uint8_t(1))
		return false; // too late

	auto mem = state.world.state_definition_get_abstract_state_membership(d);
	if(mem.begin() == mem.end() || (*mem.begin()).get_province().id.index() >= state.province_definitions.first_sea_province.index())
		return false;

	// Your country must be of define:COLONIAL_RANK or less.
	if(state.world.nation_get_rank(n) > uint16_t(state.defines.colonial_rank))
		return false; // too low rank to colonize;

	// The state may not be the current target of a crisis, nor may your country be involved in an active crisis war.
	if(state.crisis_attacker_wargoals.size() > 0) {
		auto first_wg = state.crisis_attacker_wargoals.at(0);
		if(first_wg.state == d)
			return false;
		for(auto par : state.world.war_get_war_participant(state.crisis_war)) {
			if(par.get_nation() == n)
				return false;
		}
	}

	float max_life_rating = -1.0f;
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(!p.get_province().get_nation_from_province_ownership()) {
			max_life_rating = std::max(max_life_rating, float(p.get_province().get_life_rating()));
		}
	}

	if(max_life_rating < 0.0f) {
		return false; // no uncolonized province
	}

	/*
	You must have colonial life rating points from technology + define:COLONIAL_LIFERATING less than or equal to the *greatest*
	life rating of an unowned province in the state
	*/

	if(state.defines.colonial_liferating + state.world.nation_get_modifier_values(n, sys::national_mod_offsets::colonial_life_rating) > max_life_rating) {
		return false;
	}

	auto colonizers = state.world.state_definition_get_colonization(d);
	auto num_colonizers = colonizers.end() - colonizers.begin();

	// You can invest colonially in a region if there are fewer than 4 other colonists there (or you already have a colonist
	// there)
	if(num_colonizers >= 4)
		return false;

	for(auto c : colonizers) {
		if(c.get_colonizer() == n)
			return false; // already started a colony
	}

	/*
	If you haven't yet put a colonist into the region, you must be in range of the region. Any region adjacent to your country or
	to one of your vassals or substates is considered to be in range. Otherwise it must be in range of one of your naval bases,
	with the range depending on the colonial range value provided by the naval base building x the level of the naval base.
	*/

	bool adjacent = [&]() {
		for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
			if(!p.get_province().get_nation_from_province_ownership()) {
				for(auto adj : p.get_province().get_province_adjacency_as_connected_provinces()) {
					auto indx = adj.get_connected_provinces(0) != p.get_province() ? 0 : 1;
					auto o = adj.get_connected_provinces(indx).get_nation_from_province_ownership();
					if(o == n)
						return true;
					if(o.get_overlord_as_subject().get_ruler() == n)
						return true;
				}
			}
		}
		return false;
	}();

	/*
	// OLD WAY: just check if it is coastal
	bool nation_has_port = state.world.nation_get_central_ports(n) != 0;
	bool reachable_by_sea = nation_has_port && [&]() {
		for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
			if(!p.get_province().get_nation_from_province_ownership()) {
				if(p.get_province().get_is_coast())
					return true;
			}
		}
		return false;
	}();
	*/
	bool reachable_by_sea = false;

	dcon::province_id coastal_target = [&]() {
		for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
			if(!p.get_province().get_nation_from_province_ownership()) {
				if(p.get_province().get_is_coast())
					return p.get_province().id;
			}
		}
		return dcon::province_id{};
	}();

	if(!adjacent && coastal_target  && state.world.nation_get_central_ports(n) != 0) {
		for(auto p : state.world.nation_get_province_ownership(n)) {
			if(auto nb_level = p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)); nb_level > 0 && p.get_province().get_nation_from_province_control() == n) {
				auto dist = province::direct_distance(state, p.get_province(), coastal_target);
				auto arbitrary_circumference = state.map_state.map_data.world_circumference / 10.0f;
				if(dist <= arbitrary_circumference * state.defines.alice_naval_base_to_colonial_distance_factor * nb_level) {
					reachable_by_sea = true;
					break;
				}
			}
		}
	}

	if(!adjacent && !reachable_by_sea)
		return false;

	/*
	Investing in a colony costs define:COLONIZATION_INVEST_COST_INITIAL + define:COLONIZATION_INTEREST_COST_NEIGHBOR_MODIFIER (if
	a province adjacent to the region is owned) to place the initial colonist.
	*/

	auto free_points = nations::free_colonial_points(state, n);

	return free_points >= int32_t(state.defines.colonization_interest_cost_initial +
																(adjacent ? state.defines.colonization_interest_cost_neighbor_modifier : 0.0f));
}

bool fast_can_start_colony(sys::state& state, dcon::nation_id n, dcon::state_definition_id d, int32_t free_points, dcon::province_id coastal_target, bool& adjacent) {
	if(state.world.state_definition_get_colonization_stage(d) > uint8_t(1))
		return false; // too late

	if(free_points < int32_t(state.defines.colonization_interest_cost_initial + state.defines.colonization_interest_cost_neighbor_modifier))
		return false;

	auto mem = state.world.state_definition_get_abstract_state_membership(d);
	if(mem.begin() == mem.end() || (*mem.begin()).get_province().id.index() >= state.province_definitions.first_sea_province.index())
		return false;

	// Your country must be of define:COLONIAL_RANK or less.
	if(state.world.nation_get_rank(n) > uint16_t(state.defines.colonial_rank))
		return false; // too low rank to colonize;

	// The state may not be the current target of a crisis, nor may your country be involved in an active crisis war.
	if(state.crisis_attacker_wargoals.size() > 0) {
		auto first_wg = state.crisis_attacker_wargoals.at(0);
		if(first_wg.state == d)
			return false;
	}

	float max_life_rating = -1.0f;
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(!p.get_province().get_nation_from_province_ownership()) {
			max_life_rating = std::max(max_life_rating, float(p.get_province().get_life_rating()));
		}
	}

	if(max_life_rating < 0.0f) {
		return false; // no uncolonized province
	}

	/*
	You must have colonial life rating points from technology + define:COLONIAL_LIFERATING less than or equal to the *greatest*
	life rating of an unowned province in the state
	*/

	if(state.defines.colonial_liferating + state.world.nation_get_modifier_values(n, sys::national_mod_offsets::colonial_life_rating) > max_life_rating) {
		return false;
	}

	auto colonizers = state.world.state_definition_get_colonization(d);
	auto num_colonizers = colonizers.end() - colonizers.begin();

	// You can invest colonially in a region if there are fewer than 4 other colonists there (or you already have a colonist
	// there)
	if(num_colonizers >= 4)
		return false;

	for(auto c : colonizers) {
		if(c.get_colonizer() == n)
			return false; // already started a colony
	}

	/*
	If you haven't yet put a colonist into the region, you must be in range of the region. Any region adjacent to your country or
	to one of your vassals or substates is considered to be in range. Otherwise it must be in range of one of your naval bases,
	with the range depending on the colonial range value provided by the naval base building x the level of the naval base.
	*/

	adjacent = [&]() {
		for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
			if(!p.get_province().get_nation_from_province_ownership()) {
				for(auto adj : p.get_province().get_province_adjacency_as_connected_provinces()) {
					auto indx = adj.get_connected_provinces(0) != p.get_province() ? 0 : 1;
					auto o = adj.get_connected_provinces(indx).get_nation_from_province_ownership();
					if(o == n)
						return true;
					if(o.get_overlord_as_subject().get_ruler() == n)
						return true;
				}
			}
		}
		return false;
	}();

	bool reachable_by_sea = false;

	if(!adjacent && coastal_target && state.world.nation_get_central_ports(n) != 0) {
		for(auto p : state.world.nation_get_province_ownership(n)) {
			if(auto nb_level = p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)); nb_level > 0 && p.get_province().get_nation_from_province_control() == n) {
				auto dist = province::direct_distance(state, p.get_province(), coastal_target);
				auto arbitrary_circumference = state.map_state.map_data.world_circumference / 10.0f;
				if(dist <= arbitrary_circumference * 0.04f * nb_level) {
					reachable_by_sea = true;
					break;
				}
			}
		}
	}

	if(!adjacent && !reachable_by_sea)
		return false;

	/*
	Investing in a colony costs define:COLONIZATION_INVEST_COST_INITIAL + define:COLONIZATION_INTEREST_COST_NEIGHBOR_MODIFIER (if
	a province adjacent to the region is owned) to place the initial colonist.
	*/

	return free_points >= int32_t(state.defines.colonization_interest_cost_initial +
																(adjacent ? state.defines.colonization_interest_cost_neighbor_modifier : 0.0f));
}

void increase_colonial_investment(sys::state& state, dcon::nation_id source, dcon::state_definition_id state_def) {
	uint8_t greatest_other_level = 0;
	dcon::nation_id second_colonizer;
	for(auto rel : state.world.state_definition_get_colonization(state_def)) {
		if(rel.get_colonizer() != source) {
			if(rel.get_level() >= greatest_other_level) {
				greatest_other_level = rel.get_level();
				second_colonizer = rel.get_colonizer();
			}
		}
	}

	for(auto rel : state.world.state_definition_get_colonization(state_def)) {
		if(rel.get_colonizer() == source) {

			if(state.world.state_definition_get_colonization_stage(state_def) == 1) {
				rel.set_points_invested(uint16_t(rel.get_points_invested() + uint16_t(state.defines.colonization_interest_cost)));
			} else if(rel.get_level() <= 4) {
				rel.set_points_invested(uint16_t(rel.get_points_invested() + uint16_t(state.defines.colonization_influence_cost)));
			} else {
				rel.set_points_invested(uint16_t(rel.get_points_invested() + uint16_t(
					state.defines.colonization_extra_guard_cost * (rel.get_level() - 4) + state.defines.colonization_influence_cost)));
			}
			rel.set_level(uint8_t(rel.get_level() + uint8_t(1)));
			rel.set_last_investment(state.current_date);

			/*
			If you get define:COLONIZATION_INTEREST_LEAD points it moves into phase 2, kicking out all but the second-most
			colonizer (in terms of points). In phase 2 if you get define:COLONIZATION_INFLUENCE_LEAD points ahead of the other
			colonizer, the other colonizer is kicked out and the phase moves to 3.
			*/
			if(state.world.state_definition_get_colonization_stage(state_def) == 1) {
				if(rel.get_level() >= int32_t(state.defines.colonization_interest_lead)) {

					state.world.state_definition_set_colonization_stage(state_def, uint8_t(2));
					auto col_range = state.world.state_definition_get_colonization(state_def);
					while(int32_t(col_range.end() - col_range.begin()) > 2) {
						for(auto r : col_range) {
							if(r.get_colonizer() != source && r.get_colonizer() != second_colonizer) {
								state.world.delete_colonization(r);
								break;
							}
						}
					}
				}
			} else if(rel.get_level() >= int32_t(state.defines.colonization_interest_lead) + greatest_other_level) {
				state.world.state_definition_set_colonization_stage(state_def, uint8_t(3));
				auto col_range = state.world.state_definition_get_colonization(state_def);
				while(int32_t(col_range.end() - col_range.begin()) > 1) {
					for(auto r : col_range) {
						if(r.get_colonizer() != source) {
							state.world.delete_colonization(r);
							break;
						}
					}
				}
			}
			return;
		}
	}
}

void update_colonization(sys::state& state) {
	for(auto d : state.world.in_state_definition) {
		auto colonizers = state.world.state_definition_get_colonization(d);
		auto num_colonizers = colonizers.end() - colonizers.begin();

		if(num_colonizers > 0) { // check for states that have become un-colonizable
			int32_t unowned_provs = 0;
			for(auto p : d.get_abstract_state_membership()) {
				if(!(p.get_province().get_nation_from_province_ownership())) {
					++unowned_provs;
					break;
				}
			}
			if(unowned_provs == 0) {
				while(colonizers.begin() != colonizers.end()) {
					state.world.delete_colonization(*(colonizers.begin()));
				}
				d.set_colonization_stage(uint8_t(0));
				continue;
			}
		}

		if(num_colonizers == 0 && d.get_colonization_stage() != 0) {
			d.set_colonization_stage(uint8_t(0));
		}
		else if(num_colonizers > 1 && d.get_colonization_stage() == uint8_t(2)) {
			/*
			In phase 2 if there are competing colonizers, the "temperature" in the colony will rise by
			define:COLONIAL_INFLUENCE_TEMP_PER_DAY + maximum-points-invested x define:COLONIAL_INFLUENCE_TEMP_PER_LEVEL +
			define:TENSION_WHILE_CRISIS (if there is some other crisis going on) + define:AT_WAR_TENSION_DECAY (if either of the
			two colonizers are at war or disarmed)
			*/

			int32_t max_points = 0;
			float at_war_adjust = 0.0f;
			for(auto c : colonizers) {
				max_points = std::max(max_points, int32_t(c.get_level()));
				if(state.world.nation_get_is_at_war(c.get_colonizer()) ||
						(state.world.nation_get_disarmed_until(c.get_colonizer()) &&
								state.current_date <= state.world.nation_get_disarmed_until(c.get_colonizer()))) {
					at_war_adjust = state.defines.at_war_tension_decay;
				}
			}

			float adjust = state.defines.colonization_influence_temperature_per_day +
				float(max_points) * state.defines.colonization_influence_temperature_per_level +
				(state.current_crisis_state == sys::crisis_state::inactive ? 0.0f : state.defines.tension_while_crisis) + at_war_adjust;

			// Colonial tension does not grow if neither of participants has an army
			// Colonial tension grows by 50% faster per each GP participant
			bool anyone_has_army = false;
			for(auto c : colonizers) {
				if(c.get_colonizer().get_is_great_power())
					adjust *= 1.5f;

				if(c.get_colonizer().get_active_regiments())
					anyone_has_army = true;
			}

			if(!anyone_has_army)
				adjust *= 0.f;

			d.set_colonization_temperature(std::clamp(d.get_colonization_temperature() + adjust, 0.0f, 100.0f));
		} else if(num_colonizers == 1 &&
							(*colonizers.begin()).get_last_investment() + int32_t(state.defines.colonization_days_for_initial_investment) <=
									state.current_date) {
			/*
			If you have put in a colonist in a region and it goes at least define:COLONIZATION_DAYS_FOR_INITIAL_INVESTMENT without
			any other colonizers, it then moves into phase 3 with define:COLONIZATION_INTEREST_LEAD points.
			*/

			d.set_colonization_stage(uint8_t(3));
			(*colonizers.begin()).set_last_investment(state.current_date);
		} else if(d.get_colonization_stage() == uint8_t(3) && num_colonizers != 0) {
			/*
			If you leave a colony in phase 3 for define:COLONIZATION_MONTHS_TO_COLONIZE months, the colonization will reset to
			phase 0 (no colonization in progress).
			*/
			if((*colonizers.begin()).get_last_investment() + 31 * int32_t(state.defines.colonization_months_to_colonize) <=
					state.current_date) {

				d.set_colonization_stage(uint8_t(0));
				do {
					state.world.delete_colonization(*(colonizers.begin()));
				} while(colonizers.end() != colonizers.begin());
			} else if(state.world.nation_get_is_player_controlled((*colonizers.begin()).get_colonizer()) == false) { // ai colonization finishing
				auto source = (*colonizers.begin()).get_colonizer();

				for(auto pr : state.world.state_definition_get_abstract_state_membership(d)) {
					if(!pr.get_province().get_nation_from_province_ownership()) {
						province::change_province_owner(state, pr.get_province(), source);
					}
				}

				state.world.state_definition_set_colonization_temperature(d, 0.0f);
				state.world.state_definition_set_colonization_stage(d, uint8_t(0));

				while(colonizers.begin() != colonizers.end()) {
					state.world.delete_colonization(*colonizers.begin());
				}
			}
		}
		else if(num_colonizers == 1 && d.get_colonization_stage() != 3) {
			// If there is only a single colonizer which has atleast level 3 investment and is not at stage 3 yet, jump directly to the last colonization stage to allow protectorate
			auto only_colony = (*colonizers.begin());
			if(only_colony.get_level() >= 3) {
				only_colony.set_level(std::max(uint8_t(5), only_colony.get_level()));
				d.set_colonization_stage(3);
			}
		}
	}
}

dcon::province_id state_get_coastal_capital(sys::state const& state, dcon::state_instance_id s) {
	auto actual_capital = state.world.state_instance_get_capital(s);
	if(state.world.province_get_port_to(actual_capital)) {
		return actual_capital;
	}
	auto d = state.world.state_instance_get_definition(s);
	auto o = state.world.state_instance_get_nation_from_state_ownership(s);
	auto max_pop = -100.0f; // start as negative number so that states w/ only 0 pops can pick a coastal capital
	dcon::province_id result = { };
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(p.get_province().get_nation_from_province_ownership() != o)
			continue;
		if(!p.get_province().get_port_to())
			continue;
		if(
			state.world.province_get_demographics(
				p.get_province(),
				demographics::total
			) > max_pop
		) {
			max_pop = state.world.province_get_demographics(
				p.get_province(),
				demographics::total
			);
			result = p.get_province();
		}
	}
	return result;
}

bool state_is_coastal(sys::state const& state, dcon::state_instance_id s) {
	auto d = state.world.state_instance_get_definition(s);
	auto o = state.world.state_instance_get_nation_from_state_ownership(s);
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(p.get_province().get_nation_from_province_ownership() == o) {
			if(p.get_province().get_port_to())
				return true;
		}
	}
	return false;
}

bool state_is_coastal_non_core_nb(sys::state& state, dcon::state_instance_id s) {
	auto d = state.world.state_instance_get_definition(s);
	auto o = state.world.state_instance_get_nation_from_state_ownership(s);
	bool coast = false;
	for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
		if(p.get_province().get_nation_from_province_ownership() == o) {
			if(p.get_province().get_port_to()) {
				if(p.get_province().get_is_owner_core())
					return false;
				coast = true;
			}
		}
	}
	return coast;
}

void add_core(sys::state& state, dcon::province_id prov, dcon::national_identity_id tag) {
	if(tag && prov) {
		state.world.try_create_core(prov, tag);
		if(state.world.province_get_nation_from_province_ownership(prov) ==
				state.world.national_identity_get_nation_from_identity_holder(tag)) {
			state.world.province_set_is_owner_core(prov, true);
		}
	}
}

void remove_core(sys::state& state, dcon::province_id prov, dcon::national_identity_id tag) {
	auto core_rel = state.world.get_core_by_prov_tag_key(prov, tag);
	if(core_rel) {
		state.world.delete_core(core_rel);
		if(state.world.province_get_nation_from_province_ownership(prov) ==
				state.world.national_identity_get_nation_from_identity_holder(tag)) {
			state.world.province_set_is_owner_core(prov, false);
		}
	}
}

void set_rgo(sys::state& state, dcon::province_id prov, dcon::commodity_id c) {
	auto old_rgo = state.world.province_get_rgo(prov);
	state.world.province_set_rgo(prov, c);
	auto next_size = state.world.province_get_rgo_base_size(prov);
	float pop_amount = 0.0f;
	for(auto pt : state.world.in_pop_type) {
		if(pt == state.culture_definitions.slaves) {
			pop_amount += state.world.province_get_demographics(prov, demographics::to_key(state, state.culture_definitions.slaves));
		} else if(pt.get_is_paid_rgo_worker()) {
			pop_amount += state.world.province_get_demographics(prov, demographics::to_key(state, pt));
		}
	}
	if(pop_amount * 5.f < next_size) {
		next_size = pop_amount * 5.f;
	}
	state.world.province_set_rgo_size(prov, c, state.world.province_get_rgo_size(prov, c) + next_size);
	// immediately employ workers
	state.world.province_set_rgo_target_employment(prov, c, state.world.province_get_rgo_target_employment(prov, c) + next_size);
	state.world.province_set_rgo_max_size(prov, c, state.world.province_get_rgo_max_size(prov, c) + next_size);
	state.world.province_set_rgo_efficiency(prov, c, 2.f);
	state.world.province_set_rgo_max_efficiency(prov, c, 10.f);
	state.world.province_set_rgo_base_efficiency(prov, c, 2.f);

	if(state.world.commodity_get_is_mine(c)) {			
		state.world.province_set_rgo_potential(prov, c, state.world.province_get_rgo_potential(prov, c) + next_size);
	} else {
		state.world.province_set_rgo_potential(prov, c, state.world.province_get_rgo_base_size(prov));
	}

	if(state.world.commodity_get_is_mine(old_rgo) != state.world.commodity_get_is_mine(c)) {
		if(state.world.commodity_get_is_mine(c)) {
			for(auto pop : state.world.province_get_pop_location(prov)) {
				if(pop.get_pop().get_poptype() == state.culture_definitions.farmers) {
					pop.get_pop().set_poptype(state.culture_definitions.laborers);
				}
			}
		} else {
			for(auto pop : state.world.province_get_pop_location(prov)) {
				if(pop.get_pop().get_poptype() == state.culture_definitions.laborers) {
					pop.get_pop().set_poptype(state.culture_definitions.farmers);
				}
			}
		}
	}
}

void enable_canal(sys::state& state, int32_t id) {
	if(auto can_id = state.province_definitions.canals[id]; can_id) {
		auto current = state.world.province_adjacency_get_type(can_id);
		state.world.province_adjacency_set_type(can_id, uint8_t(current & ~province::border::impassible_bit));
	}
}

// distance between to adjacent provinces
float distance(const sys::state& state, dcon::province_adjacency_id pair) {
	return state.world.province_adjacency_get_distance(pair);
}

// distance in kilometers between to adjacent provinces
float distance_km(sys::state const& state, dcon::province_adjacency_id pair) {
	return state.world.province_adjacency_get_distance_km(pair);
}


// direct distance between two provinces; does not pathfind
float direct_distance(sys::state const& state, dcon::province_id a, dcon::province_id b) {
	auto apos = state.world.province_get_mid_point_b(a);
	auto bpos = state.world.province_get_mid_point_b(b);
	auto dot = (apos.x * bpos.x + apos.y * bpos.y) + apos.z * bpos.z;
	auto arbitrary_circumference = state.map_state.map_data.world_circumference / 10.0f;
	return math::acos(dot) * (arbitrary_circumference / (2.0f * math::pi));
}


float direct_distance_km(sys::state const& state, dcon::province_id a, dcon::province_id b) {
	auto apos = state.world.province_get_mid_point_b(a);
	auto bpos = state.world.province_get_mid_point_b(b);
	auto dot = (apos.x * bpos.x + apos.y * bpos.y) + apos.z * bpos.z;
	return math::acos(dot) * state.defines.alice_globe_mean_radius_km;
	/*return (math::acos(dot) / math::pi) * ((state.defines.alice_globe_mean_radius_km * 2) * math::pi) / 2.0f;*/
}

// naval range distance between a port and a sea province. Must take the distance of a naval path instead of direct distance
naval_range_data naval_range_distance(const sys::state& state, dcon::province_id port_prov, dcon::province_id sea_prov, dcon::nation_id nation_as) {
	assert(port_prov.index() < state.province_definitions.first_sea_province.index());
	assert(sea_prov.index() >= state.province_definitions.first_sea_province.index());
	const std::vector<dcon::province_id> path = make_naval_unit_path(state, port_prov, sea_prov, nation_as);
	naval_range_data range_data{.distance = 0.0f, .is_reachable = false };
	if(path.empty()) {
		return range_data;
	}
	auto cur_prov = port_prov;
	for(auto iterator = path.rbegin(); iterator != path.rend(); iterator++) {
		range_data.distance += distance(state, state.world.get_province_adjacency_by_province_pair(cur_prov, *iterator)) * naval_range_distance_mult;
		cur_prov = *iterator;
	}
	range_data.is_reachable = true;
	return range_data;
}

float sorting_distance(sys::state& state, dcon::province_id a, dcon::province_id b) {
	auto apos = state.world.province_get_mid_point_b(a);
	auto bpos = state.world.province_get_mid_point_b(b);
	auto dot = (apos.x * bpos.x + apos.y * bpos.y) + apos.z * bpos.z;
	return -dot;
}

// whether a ship can dock at a land province
bool has_naval_access_to_province(const sys::state& state, dcon::nation_id nation_as, dcon::province_id prov) {
	auto controller = state.world.province_get_nation_from_province_control(prov);

	if(!controller)
		return false;

	if(controller == nation_as)
		return true;

	if (military::are_enemies(state, nation_as, controller)) {
		return false;
	}

	if(state.world.nation_get_in_sphere_of(controller) == nation_as)
		return true;

	auto coverl = state.world.nation_get_overlord_as_subject(controller);
	if(state.world.overlord_get_ruler(coverl) == nation_as)
		return true;

	if(military::has_military_access_to(state, nation_as, controller))
		return true;

	if(military::are_on_same_side_in_common_war(state, nation_as, controller))
		return true;

	return false;
}

// determines whether a land unit is allowed to move to / be in a province
bool has_access_to_province(const sys::state& state, dcon::nation_id nation_as, dcon::province_id prov) {
	auto controller = state.world.province_get_nation_from_province_control(prov);

	if(!controller)
		return true;

	if(!nation_as) // rebels go everywhere
		return true;

	if(controller == nation_as)
		return true;

	if(state.world.nation_get_in_sphere_of(controller) == nation_as)
		return true;

	auto coverl = state.world.nation_get_overlord_as_subject(controller);
	if(state.world.overlord_get_ruler(coverl) == nation_as)
		return true;

	if(military::has_military_access_to(state, nation_as, controller))
		return true;

	if(military::are_in_common_war(state, nation_as, controller))
		return true;

	return false;
}

bool has_safe_access_to_province(sys::state& state, dcon::nation_id nation_as, dcon::province_id prov) {
	auto controller = state.world.province_get_nation_from_province_control(prov);

	if(controller == nation_as)
		return true;

	if (military::are_enemies(state, nation_as, controller)) {
		return false;
	}

	if(state.world.nation_get_in_sphere_of(controller) == nation_as)
		return true;

	auto coverl = state.world.nation_get_overlord_as_subject(controller);
	if(state.world.overlord_get_ruler(coverl) == nation_as)
		return true;

	if(military::has_military_access_to(state, nation_as, controller))
		return true;

	if(military::are_on_same_side_in_common_war(state, nation_as, controller))
		return true;

	return false;
}


bool has_supply_access_to_province(const sys::state& state, dcon::nation_id nation_as, dcon::province_id prov) {
	assert(nation_as);

	bool is_sea = province::is_sea(state, prov);// Sea provinces are always accessible. Blockades are resolved elsewhere
	if (is_sea) {
		return true;
	}

	auto controller = state.world.province_get_nation_from_province_control(prov);
	// War check is fairly cheap. Do that before more expensive checks
	if(military::are_enemies(state, nation_as, controller)) {
		return false;
	}
	auto coverl = state.world.nation_get_overlord_as_subject(controller);
	bool is_controller = (controller == nation_as);
	bool is_spherelord = (state.world.nation_get_in_sphere_of(controller) == nation_as);
	bool is_overlord = (state.world.overlord_get_ruler(coverl) == nation_as);

	if(is_spherelord || is_controller || is_overlord) {
		return true;
	}

	if(military::has_military_access_to(state, nation_as, controller))
		return true;

	if(military::are_on_same_side_in_common_war(state, nation_as, controller))
		return true;

	return false;
}

void make_adjacency_path_from_prov_path(const sys::state& state, std::span<const dcon::province_id> prov_path, std::vector<dcon::province_adjacency_id>& adj_path_out) {
	for(uint32_t i = 1; i < prov_path.size(); i++) {
		auto prov = prov_path[i - 1];
		auto next_prov = prov_path[i];
		auto adj = state.world.get_province_adjacency_by_province_pair(prov, next_prov);
		assert(adj);
		adj_path_out.push_back(adj);
	}
}
void make_adjacency_path_from_prov_path(const sys::state& state, std::span<const dcon::province_id> prov_path, dcon::dcon_vv_fat_id<dcon::province_adjacency_id>& adj_path_out) {
	for(uint32_t i = 1; i < prov_path.size(); i++) {
		auto prov = prov_path[i - 1];
		auto next_prov = prov_path[i];
		auto adj = state.world.get_province_adjacency_by_province_pair(prov, next_prov);
		assert(adj);
		adj_path_out.push_back(adj);
	}
}



void assert_path_result(std::vector<dcon::province_id>& v) {
	for(auto const e : v)
		assert(bool(e));
}




bool make_land_unit_path_adjacency_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_adjacency_id adj, dcon::army_id army) {
	return !is_adjacency_impassable(state, nation_as, adj);
}

template<blackflagged_state BlackflagState>
bool make_land_unit_path_province_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_id to, dcon::army_id army) {
	if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
		if constexpr(BlackflagState == blackflagged_state::blackflagged) {
			return true;
		}
		else {
			return has_access_to_province(state, nation_as, to);
		}
	} else {
		return military::can_embark_onto_sea_tile(state, nation_as, to, army);
	}
}

template bool make_land_unit_path_province_valid<blackflagged_state::blackflagged>(sys::state& state, dcon::nation_id nation_as, dcon::province_id to, dcon::army_id army);
template bool make_land_unit_path_province_valid<blackflagged_state::not_blackflagged>(sys::state& state, dcon::nation_id nation_as, dcon::province_id to, dcon::army_id army);

// normal pathfinding
std::vector<dcon::province_id> make_land_unit_path(sys::state& state, dcon::province_id start, dcon::province_id end, dcon::nation_id nation_as, dcon::army_id a) {

	if(state.world.army_get_black_flag(a)) { // with blackflag on, dont need to check if the unit has access to the province or not
		auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
			return make_land_unit_path_adjacency_valid(state, nation_as, adj, a);
		};
		auto province_func = [&](dcon::province_id to) {
			return make_land_unit_path_province_valid<blackflagged_state::blackflagged>(state, nation_as, to, a);

		};
		auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
			float danger_factor = (to != end && military::province_has_army<military::battle_included::yes, military::retreat_included::no, military::blackflag_included::no, military::participants_included::enemies>(state, to, nation_as)) ? 4.f : 1.f;
			return distance * military::get_avg_movement_cost_modifier(state, nation_as, from, to) * danger_factor;

		};

		return make_path_to_prov<0.5f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 0.5 for more optimal path (maybe add other func for ai pathfinding with 1.0f aswell?)
	}
	else {
		auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
			return make_land_unit_path_adjacency_valid(state, nation_as, adj, a);
		};
		auto province_func = [&](dcon::province_id to) {
			return make_land_unit_path_province_valid<blackflagged_state::not_blackflagged>(state, nation_as, to, a);

		};
		auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
			float danger_factor = (to != end && military::province_has_army<military::battle_included::yes, military::retreat_included::no, military::blackflag_included::no, military::participants_included::enemies>(state, to, nation_as)) ? 4.f : 1.f;
			return distance * military::get_avg_movement_cost_modifier(state, nation_as, from, to) * danger_factor;

		};

		return make_path_to_prov<0.5f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 0.5 for more optimal path (maybe add other func for ai pathfinding with 1.0f aswell?)
	}


}

std::vector<dcon::province_id> make_safe_land_path(sys::state& state, dcon::province_id start, dcon::province_id end, dcon::nation_id nation_as) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		return !is_adjacency_impassable(state, nation_as, adj);
	};
	auto province_func = [&](dcon::province_id to) {
		if(to.index() < state.province_definitions.first_sea_province.index())  { // is land
			return state.world.province_get_siege_progress(to) == 0 && has_safe_access_to_province(state, nation_as, to);
		}
		else {
			return false; // cannot embark on ships as we cannot know the exact army size
		}

	};
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		return distance * military::get_avg_movement_cost_modifier(state, nation_as, from, to);

	};

	return make_path_to_prov<1.0f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 1 for faster path (mainly used by ai)

}

/*
Generates the path for land trade
Allowed to path through sea provinces.
Becase there states which can have land  connection with other states while being split by sea
*/
std::vector<dcon::province_id> make_land_trade_path(sys::state const& state, dcon::province_id start, dcon::province_id end) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		auto bits = state.world.province_adjacency_get_type(adj);
		// allow going into lakes
		return
			(bits & province::border::impassible_bit) == 0
			|| (
				(bits & province::border::impassible_bit) != 0
				&& (bits & province::border::coastal_bit) != 0
			);
	};

	auto province_func = [&](dcon::province_id to) {
		return true;
	};

	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		auto bits = state.world.province_adjacency_get_type(adj);
		auto railroad_origin = state.world.province_get_building_level(from, uint8_t(economy::province_building_type::railroad));
		auto railroad_target = state.world.province_get_building_level(to, uint8_t(economy::province_building_type::railroad));
		if(railroad_origin > 0 && railroad_target > 0) {
			distance = distance / 2.f;
		}
		distance -= 0.03f * std::min(railroad_target, railroad_origin) * distance;
		if(bits & province::border::river_connection_bit) {
			distance = distance / 2.f;
		}
		// lakes reduce distance even further:
		if(bits & province::border::coastal_bit) {
			distance = distance / 2.f;
		}
		return distance;
	};

	return make_path_to_prov<0.25f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 0.25 for more optimal paths (and the paths generally being small)

}


std::vector<dcon::province_id> make_unowned_land_path(sys::state& state, dcon::province_id start, dcon::province_id end) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		auto bits = state.world.province_adjacency_get_type(adj);
		return (bits & province::border::impassible_bit) == 0;
	};
	auto province_func = [&](dcon::province_id to) {
		return to.index() < state.province_definitions.first_sea_province.index(); // to_prov must be land

	};
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		return distance * military::get_avg_movement_cost_modifier_unowned(state, from, to);
	};

	return make_path_to_prov<0.5f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 0.5 for more optimal paths

}



bool make_naval_unit_path_adjacency_valid(const sys::state& state, dcon::nation_id nation_as, dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
	bool to_prov_is_land = to.index() < state.province_definitions.first_sea_province.index();
	bool from_prov_is_land = from.index() < state.province_definitions.first_sea_province.index();
	if(to_prov_is_land) { // is land
		if(from_prov_is_land) {
			return false; // cant move directly between land provs
		} else {
			return !is_adjacency_impassable(state, nation_as, adj) && state.world.province_get_port_to(to) == from;
		}
	} else { // is sea
		if(from_prov_is_land) {
			return !is_adjacency_impassable(state, nation_as, adj) && state.world.province_get_port_to(from) == to;
		} else {
			return !is_adjacency_impassable(state, nation_as, adj);
		}
	}
}

bool make_naval_unit_path_province_valid(const sys::state& state, dcon::nation_id nation_as, dcon::province_id to) {
	if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
		// Land prov must be coastal and have naval access to be considered
		return state.world.province_get_is_coast(to) && province::has_naval_access_to_province(state, nation_as, to);

	} else { // is sea
		return true;
	}
}

// naval unit pathfinding; start and end provinces may be land provinces; function assumes you have naval access to both
std::vector<dcon::province_id> make_naval_unit_path(const sys::state& state, dcon::province_id start, dcon::province_id end, dcon::nation_id nation_as) {



	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		return make_naval_unit_path_adjacency_valid(state, nation_as, to, from, adj);

	};
	auto province_func = [&](dcon::province_id to) {
		return make_naval_unit_path_province_valid(state, nation_as, to);

	};
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		return distance * military::get_avg_movement_cost_modifier(state, nation_as, from, to);
	};

	return make_path_to_prov<1.0f>(state, start, end, adjacency_func, province_func, modifier_func); // use default heuristic mod 1.0f as the heuristic is permissble due to no movement_cost modifiers in sea provs

}

// for sea trade routes
std::vector<dcon::province_id> make_sea_trade_route_path(sys::state const& state, dcon::province_id start, dcon::province_id end) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		auto bits = state.world.province_adjacency_get_type(adj);
		bool to_prov_is_land = to.index() < state.province_definitions.first_sea_province.index();
		bool from_prov_is_land = from.index() < state.province_definitions.first_sea_province.index();
		// move freely in target state.
		if (state.world.province_get_state_membership(end) == state.world.province_get_state_membership(to)) {
			return true;
		}
		// move freely in origin state
		if (state.world.province_get_state_membership(start) == state.world.province_get_state_membership(to)) {
			return true;
		}

		if(to_prov_is_land) { // is land
			if(from_prov_is_land) {
				return false; // cant move directly between land provs
			}
			else {
				return (bits & province::border::impassible_bit) == 0 && state.world.province_get_port_to(to) == from;
			}
		}
		else { // is sea
			if(from_prov_is_land) {
				return (bits & province::border::impassible_bit) == 0 && state.world.province_get_port_to(from) == to;
			}
			else {
				return (bits & province::border::impassible_bit) == 0;
			}
		}

	};
	auto province_func = [&](dcon::province_id to) {
		if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
			// move freely in target state.
			if (state.world.province_get_state_membership(end) == state.world.province_get_state_membership(to)) {
				return true;
			}
			// move freely in origin state
			if (state.world.province_get_state_membership(start) == state.world.province_get_state_membership(to)) {
				return true;
			}
			// Land prov must be coastal to be considered
			return state.world.province_get_is_coast(to);

		} else { // is sea
			return true;
		}

		};
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		// prefer sea:
		float mod = 0.2f;
		if(to.index() < state.province_definitions.first_sea_province.index()) {
			mod = 1.f;
		}
		return distance * mod;
	};

	return make_path_to_prov<1.0f>(state, start, end, adjacency_func, province_func, modifier_func); // use default heuristic mod 1.0f to prio faster paths over accurate ones

}


std::vector<dcon::province_id> make_naval_retreat_path(sys::state& state, dcon::nation_id nation_as, dcon::province_id start) {


	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		auto bits = state.world.province_adjacency_get_type(adj);
		bool to_prov_is_land = to.index() < state.province_definitions.first_sea_province.index();
		bool from_prov_is_land = from.index() < state.province_definitions.first_sea_province.index();
		if(to_prov_is_land) { // is land
			if(from_prov_is_land) {
				return false;
			}
			else {
				return !is_adjacency_impassable(state, nation_as, adj) && state.world.province_get_port_to(to) == from; // must be passable, and the port-to prov of the to_prov must match the from_prov
			}
		}
		else { // is sea
			if(from_prov_is_land) {
				return  state.world.province_get_port_to(from) == to && !is_adjacency_impassable(state, nation_as, adj);
			}
			else {
				return !is_adjacency_impassable(state, nation_as, adj);
			}
		}
		
	};
	auto province_func = [&](dcon::province_id to) {
		if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
			return state.world.province_get_is_coast(to) &&  has_naval_access_to_province(state, nation_as, to) && state.world.province_get_building_level(to, uint8_t(economy::province_building_type::naval_base)) > 0;

		} else { // is sea
			return true;
		}
	};
	
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		float modifier = military::get_avg_movement_cost_modifier(state, nation_as, to, from);
		return distance * modifier;
	};
	// The final province must pass the checks in the province_func (have access, and atleast lvl 1 port, is coastal), and in addition it must be a land province
	auto end_func = [&](dcon::province_id to) {
		return to.index() < state.province_definitions.first_sea_province.index(); // is land
		};
	return make_path_to_expression(state, start, adjacency_func, province_func, modifier_func, end_func);

}

bool make_land_manual_retreat_path_adjacency_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_adjacency_id adj) {
	return !is_adjacency_impassable(state, nation_as, adj);
}

bool make_land_manual_retreat_path_province_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_id start, dcon::province_id to, dcon::army_id a) {
	if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
		// Province must be accelsible, and must not be both adjacent to the start province AND have an enemy unit on it
		return has_access_to_province(state, nation_as, to) && !(province::provinces_are_adjacent(state, to, start) && military::province_has_army<military::battle_included::yes, military::retreat_included::no, military::blackflag_included::no, military::participants_included::enemies>(state, to, nation_as));

	} else { // is sea
		return military::can_embark_onto_sea_tile(state, nation_as, to, a);
	}
}


std::vector<dcon::province_id> make_land_manual_retreat_path(sys::state& state, dcon::province_id start, dcon::province_id end, dcon::nation_id nation_as, dcon::army_id a) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		return make_land_manual_retreat_path_adjacency_valid(state, nation_as, adj);
	};
	auto province_func = [&](dcon::province_id to) {
		return make_land_manual_retreat_path_province_valid(state, nation_as, start, to, a);

	};
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		auto armies = state.world.province_get_army_location(to);
		float danger_factor = (to != end && military::province_has_army<military::battle_included::yes, military::retreat_included::no, military::blackflag_included::no, military::participants_included::enemies>(state, to, nation_as)) ? 4.0f : 1.0f;
		float movement_cost_mod = military::get_avg_movement_cost_modifier(state, nation_as, to, from);
		return distance * movement_cost_mod * danger_factor;
	};

	return make_path_to_prov<0.5f>(state, start, end, adjacency_func, province_func, modifier_func); // multiply heuristic by 0.5 for more optimal paths
}

bool make_land_auto_retreat_path_adjacency_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_adjacency_id adj) {
	return !is_adjacency_impassable(state, nation_as, adj);
}

bool make_land_auto_retreat_path_province_valid(sys::state& state, dcon::nation_id nation_as, dcon::province_id start, dcon::province_id to) {
	if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
		// Province must be accelsible, adjecent to the start province, and cannot have an enemy unit on it
		return has_access_to_province(state, nation_as, to) && province::provinces_are_adjacent(state, to, start) && !military::province_has_army<military::battle_included::yes, military::retreat_included::no, military::blackflag_included::no, military::participants_included::enemies>(state, to, nation_as);

	} else { // is sea
		/*return military::can_embark_onto_sea_tile(state, nation_as, other_prov, a);*/
		return false;
	}
}


std::vector<dcon::province_id> make_land_auto_retreat_path(sys::state& state, dcon::nation_id nation_as, dcon::province_id start) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		return !is_adjacency_impassable(state, nation_as, adj);
	};
	auto province_func = [&](dcon::province_id to) {
		return make_land_auto_retreat_path_province_valid(state, nation_as, start, to);

	};
	// Increase prioitiy of provinces which are controlled by an ally, or has an allied army present by reducing the estimated distance with a modifier
	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		float modifier = military::get_avg_movement_cost_modifier(state, nation_as, to, from);
		distance *= modifier;
		auto to_prov_controller = state.world.province_get_nation_from_province_control(to);
		if(!military::are_enemies(state, nation_as, to_prov_controller)) {
			distance *= 0.01f;
		}
		if(military::province_has_army<military::battle_included::no, military::retreat_included::no, military::blackflag_included::no, military::participants_included::in_common_war>(state, to, nation_as)) {
			distance *= 0.01f;
		}
		return distance;
	};
	// The final province must pass the checks in the province_func, and in addition it must not be equal to the start province
	auto end_func = [&](dcon::province_id to) {
		return to != start;
	};
	return make_path_to_expression(state, start, adjacency_func, province_func, modifier_func, end_func);

}


std::vector<dcon::province_id> make_path_to_nearest_coast(sys::state& state, dcon::nation_id nation_as, dcon::province_id start) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		return !is_adjacency_impassable(state, nation_as, adj);

	};
	auto province_func = [&](dcon::province_id to) {
		if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
			return has_naval_access_to_province(state, nation_as, to);

		} else { // is sea
			return false;
		}
	};

	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		float modifier = military::get_avg_movement_cost_modifier(state, nation_as, to, from);
		return distance * modifier;
	};
	// The final province must pass the checks in the province_func (have access, and atleast lvl 1 port, is coastal), and in addition it must be a land province
	auto end_func = [&](dcon::province_id to) {
		return state.world.province_get_is_coast(to);
	};
	return make_path_to_expression(state, start, adjacency_func, province_func, modifier_func, end_func);

}
std::vector<dcon::province_id> make_unowned_path_to_nearest_coast(sys::state& state, dcon::province_id start) {

	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj) {
		auto bits = state.world.province_adjacency_get_type(adj);
		return (bits & province::border::impassible_bit) == 0;

	};
	auto province_func = [&](dcon::province_id to) {
		if(to.index() < state.province_definitions.first_sea_province.index()) { // is land
			return true;

		} else { // is sea
			return false;
		}
	};

	auto modifier_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance) {
		float modifier = military::get_avg_movement_cost_modifier_unowned(state, from, to);
		return distance * modifier;
	};
	// The final province must pass the checks in the province_func (have access, and atleast lvl 1 port, is coastal), and in addition it must be a land province
	auto end_func = [&](dcon::province_id to) {
		return state.world.province_get_is_coast(to);
	};
	return make_path_to_expression(state, start, adjacency_func, province_func, modifier_func, end_func);

}


constexpr float supply_loss_path_factor = 10000.0f;
constexpr float excess_supply_throughput_path_factor = 0.1f;
constexpr float lacking_supply_throughput_path_factor = 100.0f;
constexpr float lacking_navalbase_path_factor = 5.0f; // penalty to pathfind weight if the adjacency is sea->land or vice verca, and the land province does not have atleast a lvl 1 naval base

// Creates a military supply path, but will actively try to find the path with good supply thoughput and supply attrition. Path is inserted into the passed-in buffer. Buffer must be cleared first
bool make_logistics_path(const sys::state& state, dcon::province_id origin_prov, dcon::province_id destination, dcon::nation_id nation_as, float expected_volume, std::vector<dcon::province_id>& path_result, std::vector<dcon::province_adjacency_id>& adjacency_path_result) {

	// Will store data relavent to each pathfind iteration, and initalized when a new iteration begins. Saves some duplicate computations
	struct iteration_data {
		bool is_land_to_sea{};
		bool port_connection{};
		uint8_t highest_naval_base_level{ };
		float to_prov_supply_throughput{ };
		float from_prov_supply_throughput{ };
		float to_prov_port_capacity{ };
		float from_prov_port_capacity{ };
		float adj_supply_throughput{};
		float from_prov_supply_loss{ };
		float to_prov_supply_loss{ };
		float adj_supply_loss{};
		float free_supply_throughput{};
		float supply_efficiency{};
	};
	auto adjacency_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, const iteration_data& data) {
		// Most of the checks were done in the province func already. We do have to check supply throughput again, since it may change in the adjacency init func if its a port
		
		if(data.is_land_to_sea && !data.port_connection) {
			return false;
		}
		return data.adj_supply_throughput > 0.0 && !is_adjacency_impassable(state, nation_as, adj);
	};
	auto to_province_func = [&](dcon::province_id to, const iteration_data& data) {
		// If the province supply throughput of the to-province is 0 (eg. by being at war with the controller), then we may only path to it as long as there is a friendly army due to the special condition
		if(data.to_prov_supply_throughput == 0.0f && data.to_prov_port_capacity == 0.0f) {
			return military::province_has_army<military::battle_included::yes, military::retreat_included::yes, military::blackflag_included::no, military::participants_included::ourselves>(state, to, nation_as);
		}
		else {
			return true;
		}

	};
	auto movement_cost_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance, const iteration_data& data) {
		// Take into account the expected supply throughput, and supply loss. Increase perceived distance based on them to nudge the pathfinding to find a better path
		assert(data.adj_supply_throughput > 0.0f);
		assert(data.supply_efficiency > 0.0f);
		assert(data.adj_supply_loss > 0.0f);
		bool no_naval_base = (data.highest_naval_base_level == 0);
		bool lacking_navalbase_penalty = (data.is_land_to_sea && no_naval_base);

		float supply_loss_factor = (1.0f - data.adj_supply_loss) * supply_loss_path_factor + 1.0f;
		float lacking_navalbase_factor = lacking_navalbase_path_factor * lacking_navalbase_penalty + 1.0f; // Apply lacking naval base weight
		// if there is free supply throughput, the percived distance will be reduced. If there is no free throughput, then the percieved distance will be increased the lower the supply efficiency is (0.0-1.0)
		float supply_throughput_factor = (data.free_supply_throughput > 0.0f ? data.free_supply_throughput * excess_supply_throughput_path_factor + 1.0f : data.supply_efficiency / lacking_supply_throughput_path_factor);
		return distance * supply_loss_factor * lacking_navalbase_factor / supply_throughput_factor;

	};
	auto to_province_init_func = [&](dcon::province_id to, iteration_data& data) {
		data.to_prov_supply_throughput = logistics::calculate_supply_throughput_in_province(state, to, nation_as);
		data.to_prov_supply_loss = logistics::calculate_supply_loss_in_province(state, to, nation_as);
		bool is_coastal = province::prov_is_coastal(state, to);
		data.to_prov_port_capacity = (is_coastal ? logistics::port_supply_capacity_in_province(state, to, nation_as) : 0.0f);
	}; 
	auto from_province_init_func = [&](dcon::province_id from, iteration_data& data) {
		data.from_prov_supply_throughput = logistics::calculate_supply_throughput_in_province(state, from, nation_as);
		data.from_prov_supply_loss = logistics::calculate_supply_loss_in_province(state, from, nation_as);
		bool is_coastal = province::prov_is_coastal(state, from);
		data.from_prov_port_capacity = (is_coastal ? logistics::port_supply_capacity_in_province(state, from, nation_as) : 0.0f);
	}; 

	auto adj_init_func = [&](dcon::province_id to, dcon::province_id from, dcon::province_adjacency_id adj, float distance, iteration_data& data) {
		float supply_loss = 1.0f - logistics::calculate_adjacency_avg_supply_loss(state, from, to, data.from_prov_supply_loss, data.to_prov_supply_loss, nation_as) / state.map_state.map_data.world_circumference; // Get the supply loss measured in loss per km
		data.adj_supply_loss = std::max(supply_loss, 0.00000001f); // Clamp so that it cannot be zero, but is allowed to be a very small value
		float used_throughput = state.world.province_adjacency_get_used_supply_throughput(adj) + expected_volume;
		float adj_throughput = [&]() {
			if(province::adj_is_coastal(state, adj)) {
				return logistics::calculate_supply_throughput_in_coastal_adjacency(state, adj, from, to, data.from_prov_port_capacity, data.to_prov_port_capacity, nation_as);
			}
			else {
				return logistics::calculate_supply_throughput_in_noncoastal_adjacency(state, adj, from, to, data.from_prov_supply_throughput, data.to_prov_supply_throughput, nation_as);
			}
		}();
		data.adj_supply_throughput = adj_throughput;
		data.free_supply_throughput = data.adj_supply_throughput - used_throughput;
		data.supply_efficiency = logistics::compute_efficiency(used_throughput, data.adj_supply_throughput);

		dcon::province_id from_port_to = state.world.province_get_port_to(from);
		dcon::province_id to_port_to = state.world.province_get_port_to(to);
		bool land_to_sea = (province::is_sea(state, to) != province::is_sea(state, from));
		bool from_prov_is_connected_to_to = (from_port_to == to);
		bool to_prov_is_connected_to_from = (to_port_to == from);
		data.port_connection = (from_prov_is_connected_to_to || to_prov_is_connected_to_from);
		data.is_land_to_sea = land_to_sea;
		// Get the highest naval base lvl of the two provinces. Non-coast provinces or sea provinces should always have level 0 naval base
		data.highest_naval_base_level = std::max(state.world.province_get_building_level(to, uint8_t(economy::province_building_type::naval_base)), state.world.province_get_building_level(from, uint8_t(economy::province_building_type::naval_base)));

	};
	// We are passing "origin" province as end, and "destination" as start. This is because creating the path in reverse has some desired effects. For example it means the province the army is on will not be path of the path (so that you wont lose supply instantly when adjacen to a friendly province)
	// And will enable faster early-exits if units are deep in enemy territory
	bool valid_path = make_path_to_prov<1.0f, iteration_data>(state, destination, origin_prov, path_result, adjacency_func, to_province_func, movement_cost_func, to_province_init_func, adj_init_func, from_province_init_func); // multiply heuristic by 1 for faster path ( is called as part of supply logic)
	if(valid_path) {
		path_result.push_back(destination); // Include the destination in the path (which normally is not included)
		// Create the adjacency path. Maybe this can be done directly in the pathing algoritm?
		make_adjacency_path_from_prov_path(state, path_result, adjacency_path_result);
	}
	return valid_path;
}





void restore_distances(sys::state& state) {
	for(auto p : state.world.in_province) {
		auto tile_pos = p.get_mid_point();
		auto scaled_pos = tile_pos / glm::vec2{float(state.map_state.map_data.size_x), float(state.map_state.map_data.size_y)};

		glm::vec3 new_world_pos;
		float angle_x = 2 * scaled_pos.x * math::pi;
		new_world_pos.x = math::cos(angle_x);
		new_world_pos.y = math::sin(angle_x);

		float angle_y = scaled_pos.y * math::pi;
		new_world_pos.x *= math::sin(angle_y);
		new_world_pos.y *= math::sin(angle_y);
		new_world_pos.z = math::cos(angle_y);

		p.set_mid_point_b(new_world_pos);
	}
	for(auto adj : state.world.in_province_adjacency) {
		auto dist = direct_distance(state, adj.get_connected_provinces(0), adj.get_connected_provinces(1));
		auto dist_km = direct_distance_km(state, adj.get_connected_provinces(0), adj.get_connected_provinces(1));
		adj.set_distance(dist);
		adj.set_distance_km(dist_km);
	}
}


template<command::actor actor>
bool can_move_state_capital(const sys::state& state, dcon::nation_id source, dcon::province_id move_to) {
	if constexpr(actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
	}
	auto state_inst = state.world.province_get_state_membership(move_to);
	auto state_owner = state.world.state_instance_get_nation_from_state_ownership(state_inst);
	if(state_owner != source) {
		return false;
	}
	if(state.world.state_instance_get_capital(state_inst) == move_to)
		return false;
	sys::date last_change = state_inst.get_last_state_capital_change();
	if(last_change && last_change + state_cap_move_days_cooldown > state.current_date) {
		return false;
	}
	bool occupation_siege_check = true;
	// Cannot move state capital if any province in the state is controlled by someone else or is being sieged
	province::for_each_province_in_state_instance(state, state_inst, [&](dcon::province_id prov) {
		if(state.world.province_get_nation_from_province_control(prov) != source || state.world.province_get_siege_progress(prov) > 0.0f) {
			occupation_siege_check = false;
			return;
		}
	});
	return occupation_siege_check;
}
template bool can_move_state_capital<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::province_id move_to);
template bool can_move_state_capital<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::province_id move_to);

template<command::actor actor>
void move_state_capital(sys::state& state, dcon::nation_id source, dcon::province_id move_to) {
	auto state_inst = state.world.province_get_state_membership(move_to);
	state_inst.set_capital(move_to);
	state_inst.set_last_state_capital_change(state.current_date);
	auto market = state_inst.get_market_from_local_market();
	// Schedules update on all paths which have this market as their origin, so they wont be out of date
	logistics::schedule_immediate_supply_path_update_on_origin_market(state, market);
}
template void move_state_capital<command::actor::ai>(sys::state& state, dcon::nation_id source, dcon::province_id move_to);
template void move_state_capital<command::actor::player>(sys::state& state, dcon::nation_id source, dcon::province_id move_to);

} // namespace province
