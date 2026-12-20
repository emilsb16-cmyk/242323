// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <cstdint>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <utility>
#include <algorithm>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <cctype>
#include "..\driver\memory.hpp"
#include "..\util\math.hpp"
#include "offsets.hpp"

struct Entity {
    uint64_t ptr = 0;
    int id = 0;
    Vec3 position{};
    Vec3 head{};
    float height = offsets::Vis::CharacterHeight;
    float radius = offsets::Vis::CharacterRadius;
    bool dead = false;
    bool local = false;
    float health = -1.f;
    float max_health = 100.f;

    uint64_t d_data = 0, d_pd = 0, d_pdprim = 0;
    uint64_t d_hp_model = 0, d_hp_prim = 0;
    int d_hp_model_val = -1, d_hp_pd_val = -1;
    int d_party_hp = -1;
    int d_raw = -2;
    int team = 0;
    std::string name;
    std::string clan;
    int role = -1;
    std::string role_id;
    std::string item;
    bool has_skeleton = false;
    std::vector<Vec3> spine;

    bool has_rot = false;
    float rot[6]{};

    bool has_limbs = false;
    Vec3 arm_l[3]{};
    Vec3 arm_r[3]{};
    Vec3 leg_l[3]{};
    Vec3 leg_r[3]{};

    Vec3 sb[23]{};
    uint32_t sb_ok = 0;
    float sb_q[23][4]{};        // world rotation of the same joint (xyzw)
    uint32_t sb_q_ok = 0;
    uint8_t  sb_src = 0;   // 0 none, 1 view renderer, 2 skeleton model

    int vehicle_id = 0;
    bool in_vehicle = false;
    bool occluded = false;   // true when the player is behind a wall / occluded
    int pos_src = 0;
    float own_car_dist = -1.f;
    Vec3 car_pos{};
    uint32_t seen = 0;
};

inline constexpr int kSkelStd[23] = {
    0, 1, 2, 3, 4, 39, 40, 41, 42, 59, 60, 61, 62,
    84, 85, 86, 87, 88, 89, 90, 91, 92, 93
};
inline constexpr const char* kSkelNames[23] = {
    "M_spine_1_jnt", "M_spine_2_jnt", "M_spine_3_jnt", "M_neck_jnt", "M_head_1_jnt",
    "L_arm_0_jnt", "L_arm_1_jnt", "L_arm_2_jnt", "L_arm_3_jnt",
    "R_arm_0_jnt", "R_arm_1_jnt", "R_arm_2_jnt", "R_arm_3_jnt",
    "L_leg_1_jnt", "L_leg_2_jnt", "L_leg_3_jnt", "L_foot_1_jnt", "L_foot_2_jnt",
    "R_leg_1_jnt", "R_leg_2_jnt", "R_leg_3_jnt", "R_foot_1_jnt", "R_foot_2_jnt"
};

inline constexpr int kSkelPairs[21][2] = {
    { 1, 0 }, { 2, 1 }, { 3, 2 },
    { 5, 2 }, { 6, 5 }, { 7, 6 }, { 8, 7 },
    { 9, 2 }, { 10, 9 }, { 11, 10 }, { 12, 11 },
    { 13, 0 }, { 14, 13 }, { 15, 14 }, { 16, 15 }, { 17, 16 },
    { 18, 0 }, { 19, 18 }, { 20, 19 }, { 21, 20 }, { 22, 21 },
};
struct Quatf { float x = 0.f, y = 0.f, z = 0.f, w = 1.f; };

// A car / traffic vehicle / helicopter as it exists in the world.  The ESP and
// chams both work from this instead of from the player list, because most cars
// are parked and have no character inside them.
struct WorldCar {
    int     id   = 0;
    int     body = 0;          // vehicle body id (model identifier)
    uint8_t kind = 0;          // 1 car, 2 vehicle, 3 helicopter
    uint64_t model = 0;
    uint64_t desc = 0;         // CarDescription for named cars
    char    name[64] = {};     // raw description name, e.g. fukurou_tensa_1
    Vec3    pos{};
    Vec3    com{};
    Quatf   rot{};
    bool    has_rot = false;
    bool    occupied = false;
    bool    local = false;
    Vec3    bb_min{ -0.95f, 0.00f, -2.20f };
    Vec3    bb_max{  0.95f, 1.45f,  2.20f };
    uint32_t seen = 0;
};

// A loot bag / ground drop. Position is read straight from LootModel.Transform
// so the ESP can mark it without touching the item or bag descriptions.
struct WorldLoot {
    int      id = 0;
    uint64_t model = 0;
    uint64_t desc = 0;
    int      role = 0;
    Vec3     pos{};
    bool     has_pos = false;
    uint32_t seen = 0;
};

inline Quatf q_mul(const Quatf& a, const Quatf& b) {
    return Quatf{
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z
    };
}

inline Vec3 q_up(const Quatf& q) {
    const float x2 = q.x + q.x, y2 = q.y + q.y, z2 = q.z + q.z;
    const float xx = q.x * x2, xy = q.x * y2, xz = q.x * z2;
    const float yy = q.y * y2, yz = q.y * z2, zz = q.z * z2;
    const float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    return Vec3{ xy - wz, 1.f - (xx + zz), yz + wx };
}

inline Quatf q_euler_zxy(float rx, float ry, float rz) {
    const float hx = rx * 0.5f, hy = ry * 0.5f, hz = rz * 0.5f;
    const float sx = sinf(hx), cx = cosf(hx);
    const float sy = sinf(hy), cy = cosf(hy);
    const float sz = sinf(hz), cz = cosf(hz);
    Quatf q;
    q.x = sx * cy * cz + cx * sy * sz;
    q.y = cx * sy * cz - sx * cy * sz;
    q.z = cx * cy * sz - sx * sy * cz;
    q.w = cx * cy * cz + sx * sy * sz;
    return q;
}

class GameSDK {
public:
    struct Resolved {
        uint64_t game_assembly_base = 0;
        uint64_t unity_player_base = 0;
        uint64_t game = 0;
        uint64_t game_model = 0;
        uint64_t battle_model = 0;
        uint64_t world_entities = 0;
        uint64_t battle_camera = 0;
        uint64_t battle_entities = 0;
        uint64_t local_character = 0;

        int local_vehicle_id = 0;
        uint64_t local_vehicle = 0;
        uint64_t local_vehicle_transform = 0;
        uint64_t local_vehicle_linear_velocity = 0;
        uint64_t local_vehicle_angular_velocity = 0;
        uint8_t local_vehicle_kind = 0;
        uint64_t updater = 0;
        uint64_t view_matrix_addr = 0;
        float fov = 60.f;
        bool ok = false;
    };

    void bind(const Memory* mem) {
        m_mem = mem;
        m_res = {};
        m_res.fov = 60.f;
        m_entities.clear();
        m_cars.clear();
        m_cars_diag.clear();
        m_loot.clear();
        m_loot_diag.clear();
        m_car_names.clear();
        m_items.clear();
        m_item_tick = 0;
        m_world_ready = false;
        m_initialized = false;
        m_pending_world_reset = false;
        m_reanchor_tick = 0;
        m_lost_ticks = 0;
        m_saw_entities = false;
        m_esp_settle_until = 0;
        m_settle_block = 0;
        m_display_local = m_display_bm = m_display_world = 0;
        m_last_bm = m_last_we = m_last_local = 0;
        m_klass = {};
        m_code = {};
        m_ranges.clear();
        m_cam = {};
        m_local_pos = {};
        m_local_id = 0;
        m_fov_tick = 0;
        m_class_find_tick = 0;
        m_upd_sweep_world = 0;
        m_upd_order_anchored = false;
        m_upd_world_tick = 0;
        m_upd_sweep_order.clear();
        m_upd_sweep_idx = 0;
        m_upd_sweep_pos = 0;
        m_upd_sweep_active = false;
        m_upd_sweep_done_tick = 0;
        m_upd_sweep_scanned = 0;
        m_upd_revalidate_at = 0;
        m_upd_last_good = 0;
        m_upd_candidates.clear();
        m_upd_klass_hits = 0;
        m_upd_validate_fails = 0;
        m_brain = 0;
        m_managed_cam = 0;
        m_native_cam = 0;
        m_have_render_view = false;
        m_cam_locate_tick = 0;
        m_err.clear();
        m_class_diag.clear();
        m_code_diag.clear();
    }

    const Resolved& resolved() const { return m_res; }
    bool resolved_ok() const { return m_res.ok; }
    const std::string& last_error() const { return m_err; }

    uint64_t display_local_character() const { return m_display_local; }
    uint64_t display_battle_model() const { return m_display_bm; }
    uint64_t display_world_entities() const { return m_display_world; }

    bool world_ready() const {
        if (!m_world_ready) return false;
        if (!m_initialized) return true;
        if (m_tick >= m_esp_settle_until) return true;
        return m_settle_block > 120;
    }

    int settle_left() const {
        return (m_tick < m_esp_settle_until) ? (int)(m_esp_settle_until - m_tick) : 0;
    }

    void clear_settle() {
        m_esp_settle_until = 0;
        m_settle_block = 0;
    }

    const std::string& class_diag() const { return m_class_diag; }
    const std::string& code_diag() const { return m_code_diag; }
    const std::string& view_diag() const { return m_view_diag; }
    const std::string& chain_diag() const { return m_chain_diag; }
    const std::string& names_diag() const { return m_names_diag; }
    size_t view_count() const { return m_view_by_id.size(); }

    uint64_t debug_find_updater_full() { return find_updater_instance(0x80000000ULL); }
    uint64_t debug_find_updater_refs() { return find_updater_from_refs(); }

    void debug_dump_rig(int id) {
        m_debug_rig_id = id;
        m_debug_rig_dump.clear();
        m_debug_joint_dump.clear();
        m_rig_cache.clear();
    }
    void debug_dump_rig_local() {
        for (const auto& e : m_entities)
            if (e.local) { debug_dump_rig(e.id); return; }
    }
    const std::string& debug_rig_dump() const { return m_debug_rig_dump; }
    const std::string& debug_joint_dump() const { return m_debug_joint_dump; }

    bool debug_install_updater(uint64_t u) {
        if (!validate_updater(u)) return false;
        m_res.updater = u;
        m_upd_last_good = u;
        m_upd_revalidate_at = m_tick + 240;
        uint64_t vdict = m_mem->read<uint64_t>(u + offsets::ViewChain::Updater_CharacterViews, 0);
        if (!validate_view_dict(vdict)) return false;
        m_view_by_id.clear();
        read_entity_dict(vdict, m_view_by_id);
        return !m_view_by_id.empty();
    }

    void debug_refresh_ranges() { discover_heap_ranges(); }

    std::vector<uint64_t> debug_scan_class(uint64_t klass, size_t max_hits) {
        std::vector<uint64_t> hits;
        if (!klass) return hits;
        for (const auto& r : m_ranges) {
            uint64_t a = r.lo;
            while (a + 0x1000 <= r.hi && hits.size() < max_hits) {
                size_t pages = (size_t)std::min<uint64_t>(7, (r.hi - a) / 0x1000);
                std::vector<BatchReadEntry> entries;
                entries.reserve(pages);
                for (size_t p = 0; p < pages; p++) {
                    BatchReadEntry e{};
                    e.address = a + p * 0x1000;
                    e.size = 0x1000;
                    entries.push_back(e);
                }
                std::vector<drv::BatchResult> rs;
                if (!m_mem->driver()->batchRead(m_mem->pid(), entries, rs)) return hits;
                for (const auto& br : rs) {
                    if (br.data.size() < 8) continue;
                    const size_t n = br.data.size() / 8;
                    for (size_t i = 0; i < n; i++) {
                        uint64_t v = 0;
                        std::memcpy(&v, br.data.data() + i * 8, 8);
                        if (v != klass) continue;
                        hits.push_back(br.address + i * 8);
                        if (hits.size() >= max_hits) return hits;
                    }
                }
                a += pages * 0x1000;
            }
        }
        return hits;
    }

    void take_batch_time(double& ms, size_t& calls, size_t& entries) {
        ms = m_bh_ms; calls = m_bh_n; entries = m_bh_e;
        m_bh_ms = 0; m_bh_n = 0; m_bh_e = 0;
    }
    const std::string& view_dump() const { return m_view_dump; }

    bool resolve() {
        if (!m_mem) { m_err = "no memory"; return false; }

        const Resolved old_res = m_res;
        const Klasses old_klass = m_klass;
        const std::vector<Range> old_ranges = m_ranges;

        const uint64_t ga = m_mem->getModuleBase(L"GameAssembly.dll");
        const uint64_t up = m_mem->getModuleBase(L"UnityPlayer.dll");

        auto fail = [&](std::string why) {
            m_res = old_res;
            m_klass = old_klass;
            m_ranges = old_ranges;
            m_res.game_assembly_base = ga;
            m_res.unity_player_base = up;
            m_err = std::move(why);
            return false;
        };

        if (!ga) return fail("GameAssembly.dll not found");

        m_res.game_assembly_base = ga;
        m_res.unity_player_base = up;

        if (!find_classes()) return fail(m_err.empty() ? std::string("classes not found") : m_err);
        discover_heap_ranges();

        uint64_t game = find_game_via_statics();
        if (!game) game = find_game_instance();
        if (!game) return fail("Game.Game instance not found");

        m_res = {};
        m_res.fov = 60.f;
        m_res.game_assembly_base = ga;
        m_res.unity_player_base = up;
        m_entities.clear();
        m_cars.clear();
        m_cars_diag.clear();
        m_loot.clear();
        m_loot_diag.clear();
        m_car_names.clear();
        m_cam = {};
        m_brain = 0;
        m_upd_sweep_world = 0;
        m_upd_order_anchored = false;
        m_upd_world_tick = 0;
        m_upd_last_good = 0;
        m_upd_candidates.clear();
        m_upd_sweep_active = false;
        m_upd_sweep_done_tick = 0;
        m_upd_revalidate_at = 0;
        m_managed_cam = 0;
        m_native_cam = 0;
        m_have_render_view = false;
        m_cam_locate_tick = 0;
        m_roles.clear();
        m_names.clear();
        m_items.clear();
        m_item_tick = 0;

        m_world_ready = false;
        m_pending_world_reset = false;
        m_reanchor_tick = 0;
        m_lost_ticks = 0;
        m_saw_entities = false;
        m_esp_settle_until = 0;
        m_settle_block = 0;
        m_skel_defs.clear();
        m_view_by_id.clear();
        m_rig_cache.clear();
        m_rig_hits = m_rig_misses = m_ref_live = 0;
        m_xform_off = -1;
        m_view_diag.clear();
        m_class_diag.clear();
        std::memset(m_view_stage_fail, 0, sizeof(m_view_stage_fail));
        m_err.clear();

        m_res.game = game;
        m_res.ok = true;
        refresh();
        return true;
    }

    bool revalidate_game() {
        if (!m_mem) return false;

        const uint64_t g = find_game_via_statics();
        if (!g) return false;

        // A freed Game keeps its class pointer and still answers reads with
        // zeros for a while, so a class match alone is not enough.  The live
        // instance always has a GameModel; that is what the stale root lost.
        std::string n;
        if (!klass_name(g, n) || n != "Game") return false;
        const uint64_t gm = m_mem->read<uint64_t>(g + offsets::Chain::Game_GameModel, 0);
        if (!is_ptr(gm)) return false;
        if (!klass_name(gm, n) || n != "GameModel") return false;

        if (g != m_res.game) {
            m_res.game = g;
            m_res.game_model = m_res.battle_model = 0;
            m_res.world_entities = m_res.battle_camera = m_res.battle_entities = 0;
            m_res.local_character = 0;
            m_res.updater = 0;
            m_pending_world_reset = true;
            m_lost_ticks = 0;
            m_saw_entities = false;
        }
        m_res.ok = true;
        m_err.clear();
        return refresh();
    }

    bool refresh() {

        const bool was_ready = m_world_ready;
        m_world_ready = false;

        ++m_tick;

        m_cam = {};
        m_local_pos = {};
        m_local_id = 0;
        m_res.game_model = m_res.battle_model = 0;
        m_res.world_entities = m_res.battle_camera = m_res.battle_entities = 0;
        m_res.local_character = 0;
        m_view_by_id.clear();

        if (!m_mem || !m_res.ok || !is_ptr(m_res.game)) {
            return hard_lost(was_ready);
        }

        uint64_t gm = m_mem->read<uint64_t>(m_res.game + offsets::Chain::Game_GameModel, 0);
        if (!is_ptr(gm)) {
            m_err = "Game.GameModel lost";
            return hard_lost(was_ready);
        }
        m_res.game_model = gm;

        uint64_t bm = m_mem->read<uint64_t>(gm + offsets::Chain::GameModel_BattleModel, 0);
        if (!is_ptr(bm)) return soft_lost(was_ready);
        if (!obj_is_class(bm, "BattleModel")) {
            m_err = "battle model pointer is stale/wrong class";
            return hard_lost(was_ready);
        }
        m_res.battle_model = bm;

        if (is_ptr(m_res.updater)) {
            if (!validate_updater(m_res.updater)) {
                m_res.updater = 0;

                m_upd_revalidate_at = m_tick + 1;
            } else {

                m_upd_last_good = m_res.updater;
            }
        }

        uint64_t cam = m_mem->read<uint64_t>(bm + c_cam(), 0);
        if (is_ptr(cam) && read_camera(cam)) m_res.battle_camera = cam;
        if ((m_fov_tick++ & 7) == 0) {
            float fov = read_fov();
            if (fov > 5.f && fov < 170.f) m_res.fov = fov;
        }
        update_render_camera();

        uint64_t be = m_mem->read<uint64_t>(bm + c_be(), 0);
        uint64_t pem = 0, local = 0;
        if (is_ptr(be) && obj_is_class(be, "BattleEntitiesModel")) {
            m_res.battle_entities = be;
            pem = m_mem->read<uint64_t>(be + c_player(), 0);
            if (is_ptr(pem)) {
                local = m_mem->read<uint64_t>(pem + offsets::Chain::PlayerEntity_ServerModel, 0);
                if (!is_ptr(local))
                    local = m_mem->read<uint64_t>(pem + offsets::Chain::PlayerEntity_ClientModel, 0);
                if (!is_ptr(local)) {

                    uint8_t hdr[0x100]{};
                    if (m_mem->readBuf(pem, hdr, sizeof(hdr))) {
                        for (size_t off = 0x10; off + 8 <= sizeof(hdr); off += 8) {
                            uint64_t cand = 0;
                            std::memcpy(&cand, hdr + off, 8);
                            if (!is_heap(cand)) continue;
                            if (!is_ptr(m_mem->read<uint64_t>(cand + c_transform(), 0)))
                                continue;
                            if (!is_ptr(m_mem->read<uint64_t>(cand + offsets::BattleCharacter::ReplicatedTransform, 0)))
                                continue;
                            if (!is_ptr(m_mem->read<uint64_t>(cand + offsets::Noclip::LastPosition, 0)))
                                continue;
                            local = cand;
                            break;
                        }
                    }
                }
                if (is_ptr(local)) {
                    m_res.local_character = local;
                    m_local_id = m_mem->read<int>(local + offsets::BattleCharacter::Id, 0);
                }
            }
        }

        uint64_t we = m_mem->read<uint64_t>(bm + c_world(), 0);

        if (!is_ptr(we) && is_ptr(be))
            we = m_mem->read<uint64_t>(be + offsets::Chain::BattleEntities_WorldEntities, 0);
        if (!is_ptr(we)) return soft_lost(was_ready);
        if (!obj_is_class(we, "WorldEntitiesModel")) {
            m_err = "world entities pointer is stale/wrong class";
            return hard_lost(was_ready);
        }
        m_res.world_entities = we;

        if (!m_klass.battle_entities_updater && m_res.game_assembly_base &&
            (m_tick - m_class_find_tick) >= 600u) {
            m_class_find_tick = m_tick;
            find_classes();
        }

        if (!is_ptr(m_res.updater) && m_klass.battle_entities_updater) {
            if (m_upd_sweep_world != we) {
                m_upd_sweep_world = we;
                m_upd_last_good = 0;
                m_upd_candidates.clear();
                m_upd_klass_hits = 0;
                m_upd_validate_fails = 0;
                m_upd_sweep_scanned = 0;
                m_upd_order_anchored = false;
                m_upd_world_tick = m_tick;
                build_updater_sweep_order(we);
                m_upd_sweep_idx = 0;
                m_upd_sweep_pos = 0;
                m_upd_sweep_active = !m_upd_sweep_order.empty();
                m_upd_sweep_done_tick = 0;
                m_upd_revalidate_at = m_tick;
            }

            if (!m_upd_order_anchored && !m_entities.empty() &&
                (m_tick - m_upd_world_tick) >= 2u) {
                m_upd_order_anchored = true;
                build_updater_sweep_order(we);
                m_upd_sweep_idx = 0;
                m_upd_sweep_pos = 0;
                m_upd_sweep_active = !m_upd_sweep_order.empty();
            }
            if (m_tick >= m_upd_revalidate_at) {
                if (is_ptr(m_upd_last_good) && validate_updater(m_upd_last_good))
                    m_res.updater = m_upd_last_good;
                else {
                    for (uint64_t c : m_upd_candidates)
                        if (validate_updater(c)) { m_res.updater = c; break; }
                }
                if (!is_ptr(m_res.updater))
                    m_res.updater = find_updater_from_refs();
                m_upd_revalidate_at = m_tick + 120;
            }
            if (!is_ptr(m_res.updater)) {

                if (!m_upd_sweep_active && !m_upd_sweep_order.empty() &&
                    (!m_upd_sweep_done_tick ||
                     (m_tick - m_upd_sweep_done_tick) >= 300u)) {
                    m_upd_sweep_idx = 0;
                    m_upd_sweep_pos = 0;
                    m_upd_sweep_active = true;
                }
                if (m_upd_sweep_active) {
                    const uint32_t budget =
                        m_upd_sweep_scanned < (96ull << 20) ? 12000u : 5000u;
                    if (uint64_t hit = updater_sweep_step(budget))
                        m_res.updater = hit;
                }
            }
        }
        m_view_by_id.clear();
        if (is_ptr(m_res.updater)) {
            uint64_t vdict = m_mem->read<uint64_t>(m_res.updater + offsets::ViewChain::Updater_CharacterViews, 0);
            if (!validate_view_dict(vdict)) {

                m_res.updater = 0;
                m_upd_revalidate_at = m_tick + 1;
            } else {
                read_entity_dict(vdict, m_view_by_id);
            }
        }

        {
            std::string nbm, nbe, nwe, nd18, nd488;
            klass_name(bm, nbm);
            klass_name(be, nbe);
            klass_name(we, nwe);
            uint64_t d18 = m_mem->read<uint64_t>(we + 0x18, 0);
            uint64_t d488 = m_mem->read<uint64_t>(we + 0x488, 0);
            klass_name(d18, nd18);
            klass_name(d488, nd488);
            int c18 = is_ptr(d18) ? m_mem->read<int>(d18 + offsets::Dict::Count, 0) : -1;
            int c488 = is_ptr(d488) ? m_mem->read<int>(d488 + offsets::Dict::Count, 0) : -1;
            std::ostringstream o;
            o << std::hex << "bm=0x" << bm << "<" << nbm << ">"
              << " be=0x" << be << "<" << nbe << ">"
              << " pem=0x" << pem << " local=0x" << local
              << " we=0x" << we << "<" << nwe << ">"
              << " d18=0x" << d18 << "<" << nd18 << ">c=" << std::dec << c18
              << " d488=0x" << d488 << "<" << nd488 << ">c=" << c488
              << " upd=0x" << std::hex << m_res.updater
              << " klass=0x" << m_klass.battle_entities_updater
              << " views=" << std::dec << m_view_by_id.size()
              << " swp=" << (m_upd_sweep_active ? 'A' : '-')
              << " scan=" << (m_upd_sweep_scanned >> 20) << "M"
              << " cand=" << m_upd_candidates.size()
              << " khits=" << m_upd_klass_hits
              << " kfail=" << m_upd_validate_fails
              << " party[" << m_party_diag << "]";
            m_chain_diag = o.str();
        }

        const bool hard_change = m_pending_world_reset ||
            (m_initialized && (bm != m_last_bm || we != m_last_we));
        if (hard_change) {
            clear_world_caches();
            if (m_tick >= m_esp_settle_until)
                m_esp_settle_until = m_tick + 8;
            m_settle_block = 0;
        }
        m_pending_world_reset = false;

        struct ChrInfo {
            uint64_t chr = 0;
            int id = 0;
            bool hidden = false;
            uint64_t repl = 0;
            uint64_t dead = 0;
            uint64_t capsule = 0;
            float radius = 0.f, length = 0.f;
            uint64_t data = 0, common = 0, xf = 0, cfg = 0;
            uint64_t pos_prim = 0, pos_prim_cd = 0, dead_prim_cd = 0, vid_prim = 0;
            uint64_t rot_prim[3]{};
            Vec3 pos{};
            Vec3 pos_cd{};
            Vec3 pos_xf{};
            float rot[6]{};
            bool has_rot = false;
            bool rot_live = false;
            int vehicle_id = 0;
            bool dead_cd = false;
            int hp = -1;
            int hp_max = -1;
            uint64_t d_hp_model = 0, d_hp_prim = 0;
            int d_hp_model_val = -1, d_hp_pd_val = -1;
            int d_party_hp = -1;

            uint64_t d_data = 0;
            uint64_t d_pd = 0;
            uint64_t d_pdprim = 0;
            int d_raw = -2;
        };

        static std::unordered_map<int, uint64_t> live_chars, hidden_chars;
        live_chars.clear();
        hidden_chars.clear();
        // get_BattleCharacters returns the <BattleCharacters> backing field
        // (0x488); the older client read the private _battleCharacters (0x18).
        // They normally hold the same dictionary, but during spawn/despawn one
        // can be populated a frame before the other, so fall back instead of
        // going blind for that tick.
        const uint64_t chars_off = c_chars();
        if (!read_entity_dict(m_mem->read<uint64_t>(we + chars_off, 0), live_chars) &&
            chars_off != offsets::Chain::WorldEntities_BattleChars) {
            read_entity_dict(m_mem->read<uint64_t>(we + offsets::Chain::WorldEntities_BattleChars, 0),
                             live_chars);
        }
        read_entity_dict(m_mem->read<uint64_t>(we + offsets::Chain::WorldEntities_NotSpawned, 0), hidden_chars);

        static std::unordered_map<int, int> party_hp;
        read_party_health(party_hp);

        static std::vector<ChrInfo> infos;
        infos.clear();
        infos.reserve(live_chars.size() + hidden_chars.size());
        for (const auto& kv : live_chars) {
            ChrInfo ci; ci.chr = kv.second; ci.id = kv.first;
            infos.push_back(ci);
        }
        for (const auto& kv : hidden_chars) {
            if (live_chars.count(kv.first)) continue;
            ChrInfo ci; ci.chr = kv.second; ci.id = kv.first; ci.hidden = true;
            infos.push_back(ci);
        }
        if (infos.empty()) return soft_lost(was_ready);
        const size_t n = infos.size();

        {
            std::vector<ReadReq> reqs;
            reqs.reserve(n);
            for (const auto& ci : infos) reqs.push_back({ ci.chr + offsets::BattleCharacter::Id, 0xC0 });
            std::vector<drv::BatchResult> res;
            batch_host(reqs, res);
            for (size_t i = 0; i < n && i < res.size(); i++) {
                if (res[i].data.size() < 0xC0) continue;
                const uint8_t* b = res[i].data.data();
                std::memcpy(&infos[i].id, b + 0x00, 4);
                std::memcpy(&infos[i].repl, b + (0x60 - 0x38), 8);
                std::memcpy(&infos[i].dead, b + (0xF0 - 0x38), 8);
                std::memcpy(&infos[i].cfg, b + (0x48 - 0x38), 8);
            }
        }

        std::vector<uint64_t> dead_impl(n, 0);

        std::vector<uint64_t> hp_priv(n, 0), hp_model(n, 0), hp_pdobj(n, 0);
        std::vector<uint64_t> hp_prim(n, 0), hp_pdprim(n, 0);
        std::vector<int> hp_max(n, 0);
        {
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            reqs.reserve(n * 6); map.reserve(n * 6);
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(infos[i].repl)) {
                    reqs.push_back({ infos[i].repl + offsets::ReplicatedTransform::PositionData, 8 });
                    map.push_back({ i, 0 });
                }
                if (is_ptr(infos[i].dead)) {
                    reqs.push_back({ infos[i].dead + 0x10, 8 });
                    map.push_back({ i, 1 });
                }
                reqs.push_back({ infos[i].chr + offsets::BattleCharacter::CapsuleCollider, 8 });
                map.push_back({ i, 2 });
                reqs.push_back({ infos[i].chr + offsets::BattleCharacter::Data, 8 });
                map.push_back({ i, 3 });
                reqs.push_back({ infos[i].chr + c_transform(), 8 });
                map.push_back({ i, 4 });
                reqs.push_back({ infos[i].chr + offsets::BattleCharacter::PrivateModel, 8 });
                map.push_back({ i, 5 });
                if (is_ptr(infos[i].repl)) {
                    reqs.push_back({ infos[i].repl + 0x18, 8 });
                    map.push_back({ i, 7 });
                    reqs.push_back({ infos[i].repl + 0x20, 8 });
                    map.push_back({ i, 8 });
                    reqs.push_back({ infos[i].repl + 0x28, 8 });
                    map.push_back({ i, 9 });
                }
            }
            std::vector<drv::BatchResult> res;
            batch_host(reqs, res);
            for (size_t k = 0; k < map.size() && k < res.size(); k++) {
                if (res[k].data.size() < 8) continue;
                uint64_t p = 0;
                std::memcpy(&p, res[k].data.data(), 8);
                if (!is_ptr(p)) continue;
                size_t i = map[k].first;
                switch (map[k].second) {
                    case 0: infos[i].pos_prim = p; break;
                    case 1: dead_impl[i] = p; break;
                    case 2: infos[i].capsule = p; break;
                    case 3: infos[i].data = p; break;
                    case 4: infos[i].xf = p; break;
                    case 7: infos[i].rot_prim[0] = p; break;
                    case 8: infos[i].rot_prim[1] = p; break;
                    case 9: infos[i].rot_prim[2] = p; break;
                    default: hp_priv[i] = p; break;
                }
            }
        }

        {
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            reqs.reserve(n * 5); map.reserve(n * 5);
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(infos[i].pos_prim)) {
                    reqs.push_back({ infos[i].pos_prim + offsets::PrimitiveData::Value, 12 });
                    map.push_back({ i, 0 });
                }
                if (is_ptr(dead_impl[i])) {
                    reqs.push_back({ dead_impl[i] + offsets::PrimitiveData::Value, 4 });
                    map.push_back({ i, 1 });
                }
                if (is_ptr(infos[i].capsule)) {
                    reqs.push_back({ infos[i].capsule + offsets::Capsule::Radius, 8 });
                    map.push_back({ i, 2 });
                }
                if (is_ptr(infos[i].data)) {
                    reqs.push_back({ infos[i].data + offsets::BattleCharacterData::CommonData, 8 });
                    map.push_back({ i, 3 });
                }
                if (is_ptr(infos[i].xf)) {
                    reqs.push_back({ infos[i].xf + offsets::CharacterTransform::X, 24 });
                    map.push_back({ i, 4 });
                }

                if (is_ptr(hp_priv[i])) {
                    reqs.push_back({ hp_priv[i] + c_health(), 8 });
                    map.push_back({ i, 5 });
                }
                if (is_ptr(infos[i].data)) {
                    reqs.push_back({ infos[i].data + offsets::BattleCharacterData::PrivateData, 8 });
                    map.push_back({ i, 6 });
                }
                for (int q = 0; q < 3; q++) {
                    if (!is_ptr(infos[i].rot_prim[q])) continue;
                    reqs.push_back({ infos[i].rot_prim[q] + offsets::PrimitiveData::Value, 4 });
                    map.push_back({ i, 7 + q });
                }
            }
            std::vector<drv::BatchResult> res;
            batch_host(reqs, res);
            std::vector<uint8_t> dead_val(n, 0);
            for (size_t k = 0; k < map.size() && k < res.size(); k++) {
                const auto& r = res[k];
                size_t i = map[k].first;
                switch (map[k].second) {
                    case 0: if (r.data.size() >= 12) std::memcpy(&infos[i].pos, r.data.data(), 12); break;
                    case 1:
                        if (r.data.size() >= 1) dead_val[i] = (r.data[0] != 0 && r.data[0] <= 1) ? r.data[0] : 0;
                        break;
                    case 2:
                        if (r.data.size() >= 8) {
                            std::memcpy(&infos[i].radius, r.data.data(), 4);
                            std::memcpy(&infos[i].length, r.data.data() + 4, 4);
                        }
                        break;
                    case 3:
                        if (r.data.size() >= 8) {
                            uint64_t p = 0;
                            std::memcpy(&p, r.data.data(), 8);
                            if (is_ptr(p)) infos[i].common = p;
                        }
                        break;
                    case 5:
                        if (r.data.size() >= 8) {
                            uint64_t p = 0;
                            std::memcpy(&p, r.data.data(), 8);
                            if (is_ptr(p)) hp_model[i] = p;
                        }
                        break;
                    case 6:
                        if (r.data.size() >= 8) {
                            uint64_t p = 0;
                            std::memcpy(&p, r.data.data(), 8);
                            if (is_ptr(p)) hp_pdobj[i] = p;
                        }
                        break;
                    case 7:
                    case 8:
                    case 9:
                        if (r.data.size() >= 4) {
                            const int q = map[k].second - 7;
                            std::memcpy(&infos[i].rot[3 + q], r.data.data(), 4);
                            infos[i].rot_live = true;
                        }
                        break;
                    default:
                        if (r.data.size() >= 24) {
                            std::memcpy(infos[i].rot, r.data.data(), 24);

                            auto ok_angle = [](float a) {
                                return std::isfinite(a) && std::fabs(a) <= 12.5664f;
                            };
                            infos[i].has_rot = ok_angle(infos[i].rot[3]) &&
                                               ok_angle(infos[i].rot[4]) &&
                                               ok_angle(infos[i].rot[5]);
                            if (sane_pos(Vec3{ infos[i].rot[0], infos[i].rot[1], infos[i].rot[2] }))
                                infos[i].pos_xf = Vec3{ infos[i].rot[0], infos[i].rot[1], infos[i].rot[2] };
                        }
                        break;
                }
            }
            for (size_t i = 0; i < n; i++) {
                if (!infos[i].rot_live) continue;
                auto ok_angle = [](float a) {
                    return std::isfinite(a) && std::fabs(a) <= 12.5664f;
                };
                infos[i].has_rot = ok_angle(infos[i].rot[3]) &&
                                   ok_angle(infos[i].rot[4]) &&
                                   ok_angle(infos[i].rot[5]);
            }
            for (size_t i = 0; i < n; i++) if (dead_val[i]) infos[i].dead_cd = true;
        }

        {
            std::vector<ReadReq> reqs;
            std::vector<size_t> map;
            for (size_t i = 0; i < n; i++) {
                if (!is_ptr(infos[i].common)) continue;
                reqs.push_back({ infos[i].common + offsets::CommonData::Position, 0xD0 });
                map.push_back(i);
            }
            std::vector<drv::BatchResult> res;
            batch_host(reqs, res);
            for (size_t k = 0; k < map.size() && k < res.size(); k++) {
                const auto& d = res[k].data;
                if (d.size() < 0xD0) continue;
                size_t i = map[k];
                std::memcpy(&infos[i].pos_prim_cd, d.data(), 8);
                std::memcpy(&infos[i].dead_prim_cd, d.data() + (offsets::CommonData::IsDead - offsets::CommonData::Position), 8);
                std::memcpy(&infos[i].vid_prim, d.data() + (offsets::CommonData::VehicleEntityId - offsets::CommonData::Position), 8);
            }
        }

        {
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(infos[i].pos_prim_cd)) {
                    reqs.push_back({ infos[i].pos_prim_cd + offsets::PrimitiveData::Value, 12 });
                    map.push_back({ i, 0 });
                }
                if (is_ptr(infos[i].dead_prim_cd)) {
                    reqs.push_back({ infos[i].dead_prim_cd + offsets::PrimitiveData::Value, 1 });
                    map.push_back({ i, 1 });
                }
                if (is_ptr(infos[i].vid_prim)) {
                    reqs.push_back({ infos[i].vid_prim + offsets::PrimitiveData::Value, 4 });
                    map.push_back({ i, 2 });
                }

                if (is_ptr(hp_model[i])) {
                    reqs.push_back({ hp_model[i] + offsets::HealthModel::HealthData, 8 });
                    map.push_back({ i, 3 });
                    reqs.push_back({ hp_model[i] + offsets::HealthModel::MaxAmount, 4 });
                    map.push_back({ i, 5 });
                }
                if (is_ptr(hp_pdobj[i])) {
                    reqs.push_back({ hp_pdobj[i] + offsets::BattleCharacterPrivateData::Health, 8 });
                    map.push_back({ i, 4 });
                }
                if (is_ptr(infos[i].cfg)) {
                    reqs.push_back({ infos[i].cfg + offsets::BattleCharacterConfig::MaxHealth, 4 });
                    map.push_back({ i, 6 });
                }
            }
            std::vector<drv::BatchResult> res;
            batch_host(reqs, res);
            for (size_t k = 0; k < map.size() && k < res.size(); k++) {
                const auto& r = res[k];
                size_t i = map[k].first;
                if (map[k].second == 0) {
                    if (r.data.size() >= 12) std::memcpy(&infos[i].pos_cd, r.data.data(), 12);
                } else if (map[k].second == 1) {
                    if (r.data.size() >= 1 && r.data[0] == 1) infos[i].dead_cd = true;
                } else if (map[k].second == 2) {
                    if (r.data.size() >= 4) {
                        int v = 0; std::memcpy(&v, r.data.data(), 4);
                        if (v > 0 && v < 0x7FFFFFFF) infos[i].vehicle_id = v;
                    }
                } else if (map[k].second == 3) {
                    if (r.data.size() >= 8) {
                        uint64_t p = 0; std::memcpy(&p, r.data.data(), 8);
                        if (is_ptr(p)) hp_prim[i] = p;
                    }
                } else if (map[k].second == 4) {
                    if (r.data.size() >= 8) {
                        uint64_t p = 0; std::memcpy(&p, r.data.data(), 8);
                        if (is_ptr(p)) hp_pdprim[i] = p;
                    }
                } else if (map[k].second == 6) {
                    if (r.data.size() >= 4) {
                        int v = 0; std::memcpy(&v, r.data.data(), 4);
                        if (v >= 1 && v <= 10000 && hp_max[i] < 1) hp_max[i] = v;
                    }
                } else if (r.data.size() >= 4) {
                    int v = 0; std::memcpy(&v, r.data.data(), 4);
                    if (v >= 1 && v <= 10000) hp_max[i] = v;
                }
            }
        }

        {
            std::vector<int> hp_val(n, -1), hp_val_pd(n, -1);
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            reqs.reserve(n * 2); map.reserve(n * 2);
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(hp_prim[i])) {
                    reqs.push_back({ hp_prim[i] + offsets::PrimitiveData::Value, 4 });
                    map.push_back({ i, 0 });
                }
                if (is_ptr(hp_pdprim[i])) {
                    reqs.push_back({ hp_pdprim[i] + offsets::PrimitiveData::Value, 4 });
                    map.push_back({ i, 1 });
                }
            }
            if (!reqs.empty()) {
                std::vector<drv::BatchResult> res;
                batch_host(reqs, res);
                for (size_t k = 0; k < map.size() && k < res.size(); k++) {
                    if (res[k].data.size() < 4) continue;
                    int v = 0;
                    std::memcpy(&v, res[k].data.data(), 4);
                    if (v < 0 || v > 10000) continue;
                    if (map[k].second == 0) hp_val[map[k].first] = v;
                    else hp_val_pd[map[k].first] = v;
                }
            }
            for (size_t i = 0; i < n; i++) {

                infos[i].d_data = infos[i].data;
                infos[i].d_pd = hp_pdobj[i];
                infos[i].d_pdprim = hp_pdprim[i];
                infos[i].d_hp_model = hp_model[i];
                infos[i].d_hp_prim = hp_prim[i];
                infos[i].d_hp_model_val = hp_val[i];
                infos[i].d_hp_pd_val = hp_val_pd[i];
                infos[i].d_raw = is_ptr(hp_pdprim[i]) ? (hp_val_pd[i] >= 0 ? hp_val_pd[i] : -1) : -2;
                auto pit = party_hp.find(infos[i].id);
                if (pit != party_hp.end()) infos[i].d_party_hp = pit->second;
                int hp = -1, mx = -1;
                if (hp_val[i] >= 0) {
                    hp = hp_val[i];
                    mx = (hp_max[i] >= 1) ? hp_max[i] : -1;
                } else if (hp_val_pd[i] >= 0) {
                    hp = hp_val_pd[i];
                    mx = (hp_max[i] >= 1) ? hp_max[i] : -1;
                } else if (infos[i].d_party_hp >= 0) {
                    // Remote players only replicate health through party data.
                    hp = infos[i].d_party_hp;
                    mx = (hp_max[i] >= 1) ? hp_max[i] : -1;
                }
                if (hp >= 0) {
                    if (mx < 0) mx = (hp <= 100) ? 100 : hp;
                    if (hp > mx) mx = hp;
                    m_hp_cache[infos[i].id] = HpCacheEntry{ hp, mx, m_tick };
                } else {
                    // A single dropped batch must not erase a live health bar.
                    // Reuse the last real sample briefly; never substitute max.
                    auto it = m_hp_cache.find(infos[i].id);
                    if (it != m_hp_cache.end() && m_tick - it->second.seen <= 90) {
                        hp = it->second.hp;
                        mx = it->second.max;
                    }
                }
                // Never present max health as current health. If neither live
                // primitive read landed, the bar must stay hidden rather than
                // freezing every player at a fake 100.
                if (hp < 0) continue;
                if (mx < 0) mx = (hp <= 100) ? 100 : hp;
                if (hp > mx) mx = hp;
                infos[i].hp = hp;
                infos[i].hp_max = mx;
            }
        }

        struct VehPos { Vec3 pos{}; Vec3 com{}; };
        std::unordered_map<int, VehPos> veh_pos;
        m_res.local_vehicle_id = 0;
        m_res.local_vehicle = m_res.local_vehicle_transform = 0;
        m_res.local_vehicle_linear_velocity = m_res.local_vehicle_angular_velocity = 0;
        m_res.local_vehicle_kind = 0;
        for (const auto& ci : infos) {
            if (ci.chr == local || (m_local_id != 0 && ci.id == m_local_id)) {
                m_res.local_vehicle_id = ci.vehicle_id;
                break;
            }
        }
        {
            bool any = m_res.local_vehicle_id > 0;
            for (const auto& ci : infos) if (ci.vehicle_id > 0) { any = true; break; }
            if (any) {

                struct Table {
                    uint64_t off, xf, lv, av;
                    uint8_t kind;
                };
                const Table tables[] = {
                    { offsets::Chain::WorldEntities_Vehicles,
                      offsets::VehicleModel::Transform,
                      offsets::VehicleVel::Linear, offsets::VehicleVel::Angular, 2 },
                    { offsets::Chain::WorldEntities_Cars,
                      offsets::Car::Transform,
                      offsets::CarVelocity::Linear, offsets::CarVelocity::Angular, 1 },
                    { offsets::Chain::WorldEntities_Helicopters,
                      offsets::Helicopter::Transform,
                      offsets::HelicopterVel::Linear, offsets::HelicopterVel::Angular, 3 },
                };
                std::unordered_map<int, uint64_t> models;
                std::unordered_map<int, uint64_t> models_by_table[3];
                std::unordered_map<int, uint8_t> model_kind;
                for (size_t ti = 0; ti < 3; ++ti) {
                    const auto& t = tables[ti];
                    std::unordered_map<int, uint64_t> dict;
                    read_entity_dict(m_mem->read<uint64_t>(we + t.off, 0), dict);
                    if (dict.empty()) continue;
                    std::vector<ReadReq> reqs;
                    std::vector<int> ids;
                    std::vector<uint64_t> vals;
                    for (const auto& kv : dict) {
                        bool want = kv.first == m_res.local_vehicle_id;
                        if (!want)
                            for (const auto& ci : infos)
                                if (ci.vehicle_id == kv.first) { want = true; break; }
                        if (!want || models.count(kv.first)) continue;
                        reqs.push_back({ kv.second + t.xf, 8 });
                        ids.push_back(kv.first);
                        vals.push_back(kv.second);
                    }
                    if (reqs.empty()) continue;
                    std::vector<drv::BatchResult> res;
                    batch_host(reqs, res);
                    for (size_t k = 0; k < ids.size() && k < res.size(); k++) {
                        if (res[k].data.size() < 8) continue;
                        uint64_t p = 0;
                        std::memcpy(&p, res[k].data.data(), 8);
                        if (!is_ptr(p)) continue;
                        models[ids[k]] = p;
                        models_by_table[ti][ids[k]] = vals[k];
                        model_kind[ids[k]] = t.kind;
                    }
                }
                if (!models.empty()) {

                    std::vector<ReadReq> reqs;
                    std::vector<int> ids;
                    std::vector<uint64_t> tms;
                    for (const auto& kv : models) {
                        reqs.push_back({ kv.second + offsets::VehicleTransform::PositionPrim, 8 });
                        reqs.push_back({ kv.second + offsets::VehicleTransform::CenterOfMass, 12 });
                        ids.push_back(kv.first);
                        tms.push_back(kv.second);
                    }
                    std::vector<drv::BatchResult> res;
                    batch_host(reqs, res);
                    std::vector<uint64_t> prims;
                    std::vector<int> prim_ids;
                    for (size_t k = 0; k < ids.size(); k++) {
                        VehPos vp{};
                        const auto& rp = res[k * 2];
                        const auto& rc = res[k * 2 + 1];
                        if (rc.data.size() >= 12) std::memcpy(&vp.com, rc.data.data(), 12);
                        uint64_t prim = 0;
                        if (rp.data.size() >= 8) std::memcpy(&prim, rp.data.data(), 8);
                        veh_pos[ids[k]] = vp;
                        if (is_ptr(prim)) { prims.push_back(prim); prim_ids.push_back(ids[k]); }
                    }

                    reqs.clear(); res.clear();
                    for (uint64_t p : prims) reqs.push_back({ p + offsets::PrimitiveData::Value, 12 });
                    batch_host(reqs, res);
                    for (size_t k = 0; k < prim_ids.size() && k < res.size(); k++) {
                        if (res[k].data.size() < 12) continue;
                        Vec3 v;
                        std::memcpy(&v, res[k].data.data(), 12);
                        if (sane_pos(v)) veh_pos[prim_ids[k]].pos = v;
                    }
                }

                const int vid = m_res.local_vehicle_id;
                auto mit = models.find(vid);
                if (vid > 0 && mit != models.end()) {
                    m_res.local_vehicle_transform = mit->second;
                    m_res.local_vehicle_kind = model_kind[vid];
                    for (size_t ti = 0; ti < 3; ++ti) {
                        auto mt = models_by_table[ti].find(vid);
                        if (mt != models_by_table[ti].end()) { m_res.local_vehicle = mt->second; break; }
                    }
                    uint64_t lv_off = 0, av_off = 0;
                    switch (m_res.local_vehicle_kind) {
                        case 1: lv_off = offsets::CarVelocity::Linear;  av_off = offsets::CarVelocity::Angular;  break;
                        case 2: lv_off = offsets::VehicleVel::Linear;   av_off = offsets::VehicleVel::Angular;   break;
                        case 3: lv_off = offsets::HelicopterVel::Linear; av_off = offsets::HelicopterVel::Angular; break;
                    }
                    if (m_res.local_vehicle && lv_off) {
                        std::vector<ReadReq> vreq;
                        vreq.push_back({ m_res.local_vehicle + lv_off, 8 });
                        vreq.push_back({ m_res.local_vehicle + av_off, 8 });
                        std::vector<drv::BatchResult> vres;
                        batch_host(vreq, vres);
                        if (vres.size() >= 2) {
                            if (vres[0].data.size() >= 8)
                                std::memcpy(&m_res.local_vehicle_linear_velocity, vres[0].data.data(), 8);
                            if (vres[1].data.size() >= 8)
                                std::memcpy(&m_res.local_vehicle_angular_velocity, vres[1].data.data(), 8);
                        }
                    }
                }
            }
        }
        auto veh_lookup = [&](int id, Vec3& pos, Vec3& com) {
            auto it = veh_pos.find(id);
            if (it == veh_pos.end()) return false;
            pos = it->second.pos;
            com = it->second.com;
            return sane_pos(pos) || sane_pos(com);
        };

        m_entities.reserve(infos.size());
        bool have_local = false;
        for (size_t i = 0; i < n; i++) {
            ChrInfo& ci = infos[i];
            const bool in_car = ci.vehicle_id > 0;

            Vec3 own{}; bool have_own = false;
            {
                int& fails = m_pos_fails[ci.id];
                if (sane_pos(ci.pos)) { own = ci.pos; have_own = true; fails = 0; }
                else {
                    auto pc = m_pos_cache.find(ci.id);
                    if (fails < 4 && pc != m_pos_cache.end() && sane_pos(pc->second)) {
                        own = pc->second; have_own = true;
                    } else if (sane_pos(ci.pos_cd)) { own = ci.pos_cd; have_own = true; }
                    else if (sane_pos(ci.pos_xf)) { own = ci.pos_xf; have_own = true; }
                    ++fails;
                }
            }

            Vec3 car{}; Vec3 com{}; bool have_car = false;
            if (in_car && veh_lookup(ci.vehicle_id, car, com)) {

                if (!sane_pos(car)) car = com;
                have_car = sane_pos(car);
            }

            Vec3 p{}; bool have = false; int src = 0;
            const float own_car = (have_own && have_car) ? own.distance(car) : -1.f;
            if (have_car) {

                Vec3 best{}; float best_d = 1.5f;
                auto at_car = [&](const Vec3& v) {
                    if (!sane_pos(v)) return;
                    const float d = v.distance(car);
                    if (d < best_d) { best_d = d; best = v; }
                };
                at_car(own);
                at_car(ci.pos_cd);
                at_car(ci.pos_xf);
                if (best_d < 1.5f) {

                    p = Vec3{ best.x, car.y - offsets::Vis::SeatDrop, best.z };
                    src = 0;
                } else { p = Vec3{ car.x, car.y - offsets::Vis::SeatDrop, car.z }; src = 1; }
                have = true;
            } else if (have_own) {
                p = own; src = 0; have = true;
            }
            if (!have) continue;
            if (ci.hidden && !in_car) continue;

            {
                auto pit = m_pos_cache.find(ci.id);
                if (pit != m_pos_cache.end()) {
                    const float jump = p.distance(pit->second);
                    if (jump > offsets::Vis::MaxJump && src != 0) {
                        if (++m_pos_jumps[ci.id] < offsets::Vis::JumpVotes) { p = pit->second; src = 2; }
                        else m_pos_jumps[ci.id] = 0;
                    } else if (jump <= offsets::Vis::MaxJump) {
                        m_pos_jumps[ci.id] = 0;
                    }
                }
                m_pos_cache[ci.id] = p;
                m_pos_seen[ci.id] = m_tick;
            }

            Entity* ep = nullptr;
            for (auto& q : m_entities) if (q.id == ci.id) { ep = &q; break; }
            if (!ep) { m_entities.emplace_back(); ep = &m_entities.back(); }
            Entity& e = *ep;
            e.seen = m_tick;
            e.ptr = ci.chr;
            e.id = ci.id;
            e.position = p;
            e.pos_src = src;
            e.own_car_dist = own_car;
            e.car_pos = car;

            float h = (e.height > 0.3f && e.height < 4.f) ? e.height
                                                          : offsets::Vis::CharacterHeight;
            float rad = (e.radius > 0.05f && e.radius < 2.f) ? e.radius
                                                             : offsets::Vis::CharacterRadius;
            if (in_car) {
                h = offsets::Vis::SeatedHeight;
                rad = offsets::Vis::SeatedRadius;
            } else {
                const float ch = ci.length + 2.f * ci.radius;
                if (ci.radius > 0.05f && ci.radius < 2.f && ch > offsets::Vis::MinHeight && ch < offsets::Vis::MaxHeight) {
                    h = ch;
                    rad = ci.radius;
                }
            }
            e.height = h;
            e.radius = rad;
            e.head = { p.x, p.y + h, p.z };

            e.dead = ci.dead_cd;
            e.health = (ci.hp >= 0) ? (float)ci.hp : -1.f;
            e.max_health = (ci.hp_max >= 1) ? (float)ci.hp_max : 100.f;
            e.d_data = ci.d_data; e.d_pd = ci.d_pd; e.d_pdprim = ci.d_pdprim; e.d_raw = ci.d_raw;
            e.d_hp_model = ci.d_hp_model; e.d_hp_prim = ci.d_hp_prim;
            e.d_hp_model_val = ci.d_hp_model_val; e.d_hp_pd_val = ci.d_hp_pd_val;
            e.d_party_hp = ci.d_party_hp;
            e.has_rot = ci.has_rot;
            for (int q = 0; q < 6; q++) e.rot[q] = ci.rot[q];
            e.vehicle_id = ci.vehicle_id;
            e.in_vehicle = in_car;
            e.local = (ci.chr == m_res.local_character) ||
                      (m_local_id != 0 && ci.id == m_local_id);
            if (e.local) { m_local_pos = e.position; have_local = true; }
        }

        scan_cars(we);
        scan_loot(we);

        m_entities.erase(std::remove_if(m_entities.begin(), m_entities.end(),
            [this](const Entity& q) { return q.seen != m_tick; }), m_entities.end());
        if (!have_local && m_cam.valid) m_local_pos = m_cam.pos;

        if ((m_tick % 600u) == 0u) {
            for (auto it = m_pos_seen.begin(); it != m_pos_seen.end(); ) {
                if (m_tick - it->second > 600u) it = m_pos_seen.erase(it); else ++it;
            }
            for (auto it = m_pos_cache.begin(); it != m_pos_cache.end(); ) {
                if (!m_pos_seen.count(it->first)) it = m_pos_cache.erase(it); else ++it;
            }
            for (auto it = m_pos_jumps.begin(); it != m_pos_jumps.end(); ) {
                if (!m_pos_seen.count(it->first)) it = m_pos_jumps.erase(it); else ++it;
            }
            for (auto it = m_pos_fails.begin(); it != m_pos_fails.end(); ) {
                if (!m_pos_seen.count(it->first)) it = m_pos_fails.erase(it); else ++it;
            }
        }

        apply_names();
        refresh_names_diag();
        apply_roles();
        apply_items();

        for (auto& e : m_entities) { e.has_skeleton = false; e.spine.clear(); }
        if (m_skeleton_enabled) apply_skeletons();
        apply_limbs();

        m_world_ready = true;
        m_lost_ticks = 0;
        m_saw_entities = true;
        if (m_tick < m_esp_settle_until) ++m_settle_block; else m_settle_block = 0;
        if (m_res.battle_model) m_display_bm = m_res.battle_model;
        if (m_res.world_entities) m_display_world = m_res.world_entities;
        if (m_res.local_character) m_display_local = m_res.local_character;
        m_last_bm = bm;
        m_last_we = we;
        m_last_local = local;
        m_initialized = true;
        return true;
    }

    const std::vector<Entity>& entities() const { return m_entities; }
    const std::vector<WorldCar>& cars() const { return m_cars; }
    const std::string& cars_diag() const { return m_cars_diag; }
    const std::vector<WorldLoot>& loot() const { return m_loot; }
    const std::string& loot_diag() const { return m_loot_diag; }
    Vec3 local_position() const { return m_local_pos; }
    uint64_t local_character() const { return m_res.local_character; }

    // --- look-input actuator -------------------------------------------------
    // The local character builds its rotation from a small LookDirectionInputModel
    // every tick. X/Y are the same units the game's own mouse path writes,
    // Contains marks the pair as fresh. Writing it turns the view exactly like a
    // mouse move: no desktop cursor, no injected input event, so nothing between
    // us and the game can clamp or drop it.
    uint64_t look_input_model() const {
        if (!m_mem || !is_ptr(m_res.local_character)) return 0;
        const uint64_t p = m_mem->read<uint64_t>(
            m_res.local_character + offsets::BattleCharacter::LookDirectionInput, 0);
        return is_ptr(p) ? p : 0;
    }

    uint64_t look_direction_model() const {
        if (!m_mem || !is_ptr(m_res.local_character)) return 0;
        const uint64_t p = m_mem->read<uint64_t>(
            m_res.local_character + offsets::BattleCharacter::LookDirection, 0);
        return is_ptr(p) ? p : 0;
    }

    bool read_look_input(float& x, float& y, bool& fresh) const {
        x = y = 0.f;
        fresh = false;
        const uint64_t m = look_input_model();
        if (!m) return false;
        float v[2]{};
        if (!m_mem->readBuf(m + offsets::LookDirectionInputModel::X, v, sizeof(v))) return false;
        const uint8_t c = m_mem->read<uint8_t>(m + offsets::LookDirectionInputModel::Contains, 0);
        x = v[0]; y = v[1]; fresh = (c != 0);
        return true;
    }

    bool read_look_angles(float& yaw, float& pitch) const {
        yaw = pitch = 0.f;
        const uint64_t d = look_direction_model();
        if (!d) return false;
        float yy = 0.f, pp = 0.f;
        if (!m_mem->readBuf(d + offsets::LookDirectionModel::Yaw, &yy, sizeof(yy))) return false;
        if (!m_mem->readBuf(d + offsets::LookDirectionModel::Pitch, &pp, sizeof(pp))) return false;
        if (!std::isfinite(yy) || !std::isfinite(pp)) return false;
        yaw = yy; pitch = pp;
        return true;
    }

    // Add a look delta in the game's own input units. Overwrites rather than
    // adds: the caller recomputes the remaining error every frame, so a value
    // that survives to the tick is exactly what was asked for.
    bool push_look(int dx, int dy) {
        const uint64_t m = look_input_model();
        if (!m) return false;
        float v[2]{ (float)dx, (float)dy };
        if (!std::isfinite(v[0]) || !std::isfinite(v[1])) return false;
        v[0] = std::max(-8000.f, std::min(8000.f, v[0]));
        v[1] = std::max(-8000.f, std::min(8000.f, v[1]));
        if (!m_mem->writeBuf(m + offsets::LookDirectionInputModel::X, v, sizeof(v))) return false;
        const uint8_t yes = 1;
        m_mem->write<uint8_t>(m + offsets::LookDirectionInputModel::Contains, yes);
        ++m_look_writes;
        return true;
    }

    uint64_t look_writes() const { return m_look_writes; }

    // --- rotation actuator ---------------------------------------------------
    // BattleModel.PlayerRotationInput is the absolute yaw/pitch the camera and
    // character are driven from. Every mouse updater adds a delta to it per
    // tick, so we can read the current angles, add what the aim needs and write
    // it back. It is state, not a one-frame event, so a write that lands is not
    // thrown away by the next input read.
    uint64_t rotation_model() const {
        if (!m_mem || !is_ptr(m_res.battle_model)) return 0;
        const uint64_t p = m_mem->read<uint64_t>(
            m_res.battle_model + offsets::Chain::BattleModel_PlayerRotation, 0);
        return is_ptr(p) ? p : 0;
    }

    bool read_rotation(float& yaw, float& pitch) const {
        yaw = pitch = 0.f;
        const uint64_t r = rotation_model();
        if (!r) return false;
        float y = 0.f, p = 0.f;
        if (!m_mem->readBuf(r + offsets::PlayerRotationInputModel::Yaw, &y, sizeof(y))) return false;
        if (!m_mem->readBuf(r + offsets::PlayerRotationInputModel::Pitch, &p, sizeof(p))) return false;
        if (!std::isfinite(y) || !std::isfinite(p)) return false;
        yaw = y; pitch = p;
        return true;
    }

    // Add a rotation delta in the game's own yaw/pitch units. The pitch limit is
    // picked from the magnitude of the value that is already there, so the same
    // code holds whether the model stores degrees or radians.
    bool push_rotation(int dx, int dy) { return push_rotation_f((float)dx, (float)dy); }

    bool push_rotation_f(float dyaw, float dpitch) {
        const uint64_t r = rotation_model();
        if (!r) return false;
        float v[2]{};
        if (!m_mem->readBuf(r + offsets::PlayerRotationInputModel::Yaw, v, sizeof(v))) return false;
        if (!std::isfinite(v[0]) || !std::isfinite(v[1])) return false;
        const float roll = m_mem->read<float>(r + offsets::PlayerRotationInputModel::Roll, 0.f);

        const float lim = m_rot_deg ? 89.f : 1.5533f;
        float yaw = v[0] + dyaw;
        float pitch = v[1] + dpitch;
        if (m_rot_deg) {
            while (yaw > 180.f) yaw -= 360.f;
            while (yaw < -180.f) yaw += 360.f;
        } else {
            while (yaw > 3.14159265f) yaw -= 6.28318531f;
            while (yaw < -3.14159265f) yaw += 6.28318531f;
        }
        if (pitch > lim) pitch = lim;
        if (pitch < -lim) pitch = -lim;

        float out[2]{ yaw, pitch };
        if (!m_mem->writeBuf(r + offsets::PlayerRotationInputModel::Yaw, out, sizeof(out))) return false;

        // The camera reads the packed Rotation vector, not the loose floats;
        // keep it in step or the view only answers on the axis that happens to
        // be read from the scalar.
        float rot3[3]{ yaw, pitch, std::isfinite(roll) ? roll : 0.f };
        m_mem->writeBuf(r + offsets::PlayerRotationInputModel::Rotation, rot3, sizeof(rot3));

        ++m_rot_writes;
        return true;
    }

    bool rotation_is_degrees() const { return m_rot_deg; }
    void set_rotation_degrees(bool deg) { m_rot_deg = deg; }
    uint64_t rotation_writes() const { return m_rot_writes; }

    // Fallback yaw channel: PlayerClientModel.DesiredYawModel, the yaw the
    // character turns toward. On some states the rotation vector is recomputed
    // from it, so writing here is the only yaw that sticks.
    uint64_t local_player_client() const {
        if (!m_mem || !is_ptr(m_res.battle_entities)) return 0;
        const uint64_t pem = m_mem->read<uint64_t>(
            m_res.battle_entities + offsets::Chain::BattleEntities_Player, 0);
        if (!is_ptr(pem)) return 0;
        const uint64_t cm = m_mem->read<uint64_t>(
            pem + offsets::Chain::PlayerEntity_ClientModel, 0);
        return is_ptr(cm) ? cm : 0;
    }

    uint64_t desired_yaw_model() const {
        const uint64_t cm = local_player_client();
        if (!cm) return 0;
        const uint64_t d = m_mem->read<uint64_t>(cm + 0x298, 0);
        return is_ptr(d) ? d : 0;
    }

    bool read_desired_yaw(float& yaw) const {
        yaw = 0.f;
        const uint64_t d = desired_yaw_model();
        if (!d) return false;
        yaw = m_mem->read<float>(d + 0x10, 0.f);
        return std::isfinite(yaw);
    }

    // --- yaw units -----------------------------------------------------------
    // The absolute yaw models do not all agree on units, and the values are
    // allowed to accumulate past a full turn. Anything above a handful of units
    // is degrees; below that it is radians. (Live: desired yaw reads 165.5 at a
    // 165.6-degree facing, body yaw reads 2.89 rad at the same heading.)
    static float yaw_unit_scale(float v) {
        return (fabsf(v) > 7.f) ? 57.2957795f : 1.f;
    }

    float yaw_scale() const {
        if (m_yaw_scale > 0.f) return m_yaw_scale;
        float y = 0.f;
        if (!read_desired_yaw(y)) return 57.2957795f;
        m_yaw_scale = yaw_unit_scale(y);
        return m_yaw_scale;
    }

    bool push_desired_yaw_f(float dnative) {
        const uint64_t d = desired_yaw_model();
        if (!d) return false;
        float y = m_mem->read<float>(d + 0x10, 0.f);
        if (!std::isfinite(y)) return false;
        // The value accumulates past a turn on this build; adding the delta and
        // leaving the total alone matches how the game itself writes it.
        y += dnative;
        if (!std::isfinite(y)) return false;
        if (!m_mem->write<float>(d + 0x10, y)) return false;
        ++m_yaw_writes;
        return true;
    }

    // --- character facing ----------------------------------------------------
    // BattleCharacter.Transform -> CharacterTransformModel.Yaw. This is the body
    // facing the third-person camera hangs off, and the field the game actually
    // turns when the mouse moves sideways on this build.
    uint64_t char_transform() const {
        if (!m_mem || !is_ptr(m_res.local_character)) return 0;
        const uint64_t t = m_mem->read<uint64_t>(
            m_res.local_character + offsets::BattleCharacter::Transform, 0);
        return is_ptr(t) ? t : 0;
    }

    bool read_char_yaw(float& yaw) const {
        yaw = 0.f;
        const uint64_t t = char_transform();
        if (!t) return false;
        yaw = m_mem->read<float>(t + offsets::CharacterTransform::Yaw, 0.f);
        return std::isfinite(yaw);
    }

    bool push_char_yaw_f(float dnative) {
        const uint64_t t = char_transform();
        if (!t) return false;
        float y = m_mem->read<float>(t + offsets::CharacterTransform::Yaw, 0.f);
        if (!std::isfinite(y)) return false;
        const float scale = yaw_unit_scale(y);
        const float wrap = (scale > 7.f) ? 180.f : 3.14159265f;
        y += dnative;
        while (y > wrap) y -= wrap * 2.f;
        while (y < -wrap) y += wrap * 2.f;
        if (!m_mem->write<float>(t + offsets::CharacterTransform::Yaw, y)) return false;
        ++m_char_yaw_writes;
        return true;
    }

    uint64_t char_yaw_writes() const { return m_char_yaw_writes; }

    void set_yaw_mode(int mode) { m_yaw_mode = mode; }
    int  yaw_mode() const { return m_yaw_mode; }
    uint64_t yaw_writes() const { return m_yaw_writes; }

    uint64_t klass_game() const { return m_klass.game; }
    uint64_t klass_unity_entry() const { return m_klass.unity_entry; }
    uint64_t klass_battle_model() const { return m_klass.battle_model; }
    uint64_t klass_battle_char() const { return m_klass.battle_char; }
    uint64_t brain_object() const { return m_brain; }
    uint64_t find_klass(const char* name) const {
        for (const auto& e : m_class_table)
            if (e.first == name) return e.second;
        return 0;
    }

    bool class_name(uint64_t obj, std::string& out) const { return klass_name(obj, out); }
    size_t class_table_size() const { return m_class_table.size(); }
    const std::vector<std::pair<std::string, uint64_t>>& class_table() const { return m_class_table; }
    size_t heap_range_count() const { return m_ranges.size(); }
    size_t heap_bytes() const {
        uint64_t n = 0;
        for (const auto& r : m_ranges) n += r.hi - r.lo;
        return (size_t)n;
    }
    size_t anchor_seed_count() const { return m_anchor_seeds.size(); }
    bool camera_valid() const { return m_cam.valid; }
    Vec3 camera_position() const { return m_cam.pos; }
    Vec3 camera_forward() const { return m_cam.fwd; }
    Vec3 camera_right() const { return m_cam.right; }
    Vec3 camera_up() const { return m_cam.up; }
    void set_camera_override(const Vec3& pos, const Vec3& fwd, const Vec3& up) {
        m_cam_override = true;
        m_ovr_pos = pos; m_ovr_fwd = fwd; m_ovr_up = up;
        m_ovr_right = Vec3{
            up.y * fwd.z - up.z * fwd.y,
            up.z * fwd.x - up.x * fwd.z,
            up.x * fwd.y - up.y * fwd.x
        };
    }
    void clear_camera_override() { m_cam_override = false; }
    bool camera_overridden() const { return m_cam_override; }

    void camera_basis(Vec3& right, Vec3& up, Vec3& fwd) const {
        if (m_have_render_view) {
            const float* r = m_render_view;
            right = Vec3{ r[0], r[4], r[8] };
            up    = Vec3{ r[1], r[5], r[9] };
            fwd   = Vec3{ -r[2], -r[6], -r[10] };
            return;
        }
        right = m_cam.right; up = m_cam.up; fwd = m_cam.fwd;
    }

    Vec3 aim_camera_position() const {
        if (m_have_render_view) {
            const float* r = m_render_view;
            const Vec3 c0{ r[0], r[1], r[2] };
            const Vec3 c1{ r[4], r[5], r[6] };
            const Vec3 c2{ r[8], r[9], r[10] };
            const Vec3 t { r[12], r[13], r[14] };
            const Vec3 p { -c0.dot(t), -c1.dot(t), -c2.dot(t) };
            if (sane_pos(p)) return p;
        }
        return m_cam.pos;
    }
    std::vector<std::pair<uint64_t, uint64_t>> heap_ranges() const {
        std::vector<std::pair<uint64_t, uint64_t>> v;
        v.reserve(m_ranges.size());
        for (const auto& r : m_ranges) v.push_back({ r.lo, r.hi });
        return v;
    }

    bool read_view_matrix(Matrix4x4& out, int width, int height) const {
        out = Matrix4x4{};
        if (!m_cam.valid || width <= 0 || height <= 0) return false;

        float fov = m_res.fov;
        if (!(fov > 5.f && fov < 170.f)) fov = 60.f;
        const float deg2rad = 0.017453292519943295f;
        float tanV = std::tan(fov * 0.5f * deg2rad);
        if (!(tanV > 0.01f)) tanV = 0.01f;

        const float kx = (float)height / (float)width / tanV;
        const float ky = 1.0f / tanV;

        if (m_have_render_view) {

            const float* r = m_render_view;
            auto at = [&](int row, int col) { return r[col * 4 + row]; };

            out.m[0][0] = kx * at(0, 0); out.m[0][1] = kx * at(0, 1);
            out.m[0][2] = kx * at(0, 2); out.m[0][3] = kx * at(0, 3);

            out.m[1][0] = ky * at(1, 0); out.m[1][1] = ky * at(1, 1);
            out.m[1][2] = ky * at(1, 2); out.m[1][3] = ky * at(1, 3);

            out.m[3][0] = -at(2, 0); out.m[3][1] = -at(2, 1);
            out.m[3][2] = -at(2, 2); out.m[3][3] = -at(2, 3);
            return true;
        }

        const Vec3& p = m_cam_override ? m_ovr_pos : m_cam.pos;
        const Vec3& r = m_cam_override ? m_ovr_right : m_cam.right;
        const Vec3& u = m_cam_override ? m_ovr_up : m_cam.up;
        const Vec3& f = m_cam_override ? m_ovr_fwd : m_cam.fwd;

        out.m[0][0] = kx * r.x;
        out.m[0][1] = kx * r.y;
        out.m[0][2] = kx * r.z;
        out.m[0][3] = -kx * (p.x * r.x + p.y * r.y + p.z * r.z);

        out.m[1][0] = ky * u.x;
        out.m[1][1] = ky * u.y;
        out.m[1][2] = ky * u.z;
        out.m[1][3] = -ky * (p.x * u.x + p.y * u.y + p.z * u.z);

        out.m[3][0] = f.x;
        out.m[3][1] = f.y;
        out.m[3][2] = f.z;
        out.m[3][3] = -(p.x * f.x + p.y * f.y + p.z * f.z);
        return true;
    }

    bool using_render_view() const { return m_have_render_view; }
    uint64_t native_camera() const { return m_native_cam; }

    uint64_t get_view_matrix_addr() const { return 0; }

    int get_character_id(uint64_t chr) const {
        return m_mem ? m_mem->read<int>(chr + offsets::BattleCharacter::Id, 0) : 0;
    }

    Vec3 estimate_head(const Vec3& pos) const {
        return { pos.x, pos.y + offsets::Vis::CharacterHeight, pos.z };
    }

    bool get_position(uint64_t chr, Vec3& out) const {
        if (!m_mem || !is_ptr(chr)) return false;
        uint64_t repl = m_mem->read<uint64_t>(chr + offsets::BattleCharacter::ReplicatedTransform, 0);
        if (!is_ptr(repl)) return false;
        uint64_t data = m_mem->read<uint64_t>(repl + offsets::ReplicatedTransform::PositionData, 0);
        if (!is_ptr(data)) return false;
        Vec3 v;
        if (!m_mem->readBuf(data + offsets::PrimitiveData::Value, &v, sizeof(v))) return false;
        if (!sane_pos(v)) return false;
        out = v;
        return true;
    }

    void set_skeleton_enabled(bool v) { m_skeleton_enabled = v; }
    bool skeleton_enabled() const { return m_skeleton_enabled; }

    static const char* role_name(int idx) {
        switch (idx) {
            case 0: return "Settler";
            case 1: return "Citizen";
            case 2: return "Robber";
            case 3: return "Cop";
            case 4: return "Clan member";
            case 5: return "Prisoner";
            case 6: return "Hubber";
            default: return "";
        }
    }

    bool read_string(uint64_t p, std::string& out) const {
        out.clear();
        if (!m_mem || !is_ptr(p)) return false;
        int len = m_mem->read<int>(p + offsets::ManagedString::Length, 0);
        if (len <= 0 || len > 96) return false;
        wchar_t buf[97]{};
        if (!m_mem->readBuf(p + offsets::ManagedString::Chars, buf, (size_t)len * sizeof(wchar_t))) return false;
        out.resize((size_t)len);
        for (int i = 0; i < len; i++) {
            wchar_t c = buf[i];
            out[(size_t)i] = (c >= 32 && c < 127) ? (char)c : '?';
        }
        return true;
    }

    struct RoleInfo { int index = -1; std::string id; };
    struct NameInfo { std::string nick, clan; };

    RoleInfo read_role(uint64_t chr) const {
        RoleInfo ri;
        if (!m_mem || !is_ptr(chr)) return ri;
        uint64_t wrapper = m_mem->read<uint64_t>(chr + offsets::BattleCharacter::Role, 0);
        uint64_t data = is_ptr(wrapper) ? m_mem->read<uint64_t>(wrapper + 0x10, 0) : 0;
        uint64_t value = is_ptr(data) ? m_mem->read<uint64_t>(data + 0x18, 0) : 0;
        if (!is_ptr(value)) return ri;
        uint64_t idstr = m_mem->read<uint64_t>(value + offsets::RoleDescription::Id, 0);
        if (!read_string(idstr, ri.id)) ri.id.clear();
        ri.index = m_mem->read<int>(value + offsets::RoleDescription::Index, 0);
        if (ri.index < 0 || ri.index > 6) {

            ri.index = -1;
            const char* keys[7] = { "settler", "citizen", "robber", "cop",
                                    "clanbattlemember", "prisoner", "hubber" };
            std::string low;
            for (char c : ri.id) low.push_back((char)tolower((unsigned char)c));
            for (int i = 0; i < 7; i++) if (low == keys[i]) { ri.index = i; break; }
        }
        return ri;
    }

    void apply_roles() {
        if (m_entities.empty()) return;
        const bool refresh = (++m_role_tick % 30) == 0;
        if (refresh) m_roles.clear();
        for (auto& e : m_entities) {
            auto it = m_roles.find(e.ptr);
            if (it == m_roles.end()) {
                RoleInfo ri = read_role(e.ptr);
                it = m_roles.emplace(e.ptr, ri).first;
            }
            e.role = it->second.index;
            e.role_id = it->second.id;
        }
    }

    std::string read_item(uint64_t chr) const {
        std::string s;
        if (!m_mem || !is_ptr(chr)) return s;
        const uint64_t a = m_mem->read<uint64_t>(chr + offsets::ItemHands::InHands, 0);
        const uint64_t b = is_ptr(a) ? m_mem->read<uint64_t>(a + offsets::ItemHands::Wrap, 0) : 0;
        const uint64_t c = is_ptr(b) ? m_mem->read<uint64_t>(b + offsets::ItemHands::Data, 0) : 0;
        const uint64_t d = is_ptr(c) ? m_mem->read<uint64_t>(c + offsets::ItemHands::Value, 0) : 0;
        const uint64_t f = is_ptr(d) ? m_mem->read<uint64_t>(d + offsets::ItemHands::Ident, 0) : 0;
        if (!read_string(f, s)) s.clear();
        return s;
    }

    void apply_items() {
        if (m_entities.empty()) return;

        const bool refresh = (++m_item_tick % 30) == 0;
        if (refresh) m_items.clear();
        for (auto& e : m_entities) {
            auto it = m_items.find(e.ptr);
            if (it == m_items.end()) it = m_items.emplace(e.ptr, read_item(e.ptr)).first;
            e.item = it->second;
        }
    }

    static bool plausible_name(const std::string& s) {
        if (s.size() < 2 || s.size() > 24) return false;
        int alnum = 0;
        for (char c : s) {
            if (c < 32 || c >= 127) return false;
            if (std::isalnum((unsigned char)c)) ++alnum;
        }
        return alnum >= 2;
    }

    // Property models wrap their value behind one or more data objects:
    // PrimitiveModel._data (0x10) -> NicknameData/ClanTagData, and the
    // PrimitiveData base keeps the serializer at 0x10 and the payload at 0x18.
    // Walk the chain until a managed String of sane length falls out; the depth
    // cap keeps us from wandering into unrelated heap objects.
    std::string read_string_chain(uint64_t obj, int depth) const {
        if (!m_mem || !is_ptr(obj) || depth > 2) return std::string();
        std::string cn, s;
        if (!klass_name(obj, cn)) return std::string();
        if (cn == "String") {
            if (read_string(obj, s) && plausible_name(s)) return s;
            return std::string();
        }
        static const uint64_t probe[] = { 0x18, 0x10, 0x20, 0x28 };
        for (uint64_t o : probe) {
            uint64_t v = m_mem->read<uint64_t>(obj + o, 0);
            if (!is_ptr(v)) continue;
            s = read_string_chain(v, depth + 1);
            if (!s.empty()) return s;
        }
        return std::string();
    }

    std::string read_model_string(uint64_t obj, uint64_t off) const {
        if (!m_mem || !is_ptr(obj) || !off) return std::string();
        uint64_t p = m_mem->read<uint64_t>(obj + off, 0);
        return read_string_chain(p, 0);
    }

    std::string read_nickname(uint64_t chr) const {
        std::string s = read_model_string(chr, offsets::BattleCharacter::Nickname);
        if (!s.empty()) return s;
        uint64_t data = m_mem->read<uint64_t>(chr + offsets::BattleCharacter::Data, 0);
        uint64_t pub = is_ptr(data)
            ? m_mem->read<uint64_t>(data + offsets::BattleCharacterData::PublicData, 0) : 0;
        if (is_ptr(pub)) s = read_model_string(pub, offsets::BattleCharacterPublicData::Nickname);
        return s;
    }

    void refresh_names() {
        m_names.clear();
        if (!m_mem || !is_ptr(m_res.battle_entities)) return;
        uint64_t slots = m_mem->read<uint64_t>(m_res.battle_entities + offsets::CharacterSlots::Model, 0);
        if (!is_ptr(slots)) return;
        uint64_t dict = m_mem->read<uint64_t>(slots + offsets::CharacterSlots::SlotByEntity, 0);
        if (!is_ptr(dict)) return;
        uint64_t entries = m_mem->read<uint64_t>(dict + offsets::Dict::Entries, 0);
        int count = m_mem->read<int>(dict + offsets::Dict::Count, 0);
        if (!is_ptr(entries) || count <= 0 || count > 512) return;
        uint32_t cap = m_mem->read<uint32_t>(entries + 0x18, 0);
        int n = count;
        if (cap && n > (int)cap) n = (int)cap;
        std::vector<uint8_t> raw((size_t)n * offsets::Dict::EntrySize);
        if (!m_mem->readBuf(entries + 0x20, raw.data(), raw.size())) return;
        for (int i = 0; i < n; i++) {
            int32_t key = 0;
            uint64_t slot = 0;
            std::memcpy(&key, raw.data() + (size_t)i * offsets::Dict::EntrySize + offsets::Dict::EntryKey, 4);
            std::memcpy(&slot, raw.data() + (size_t)i * offsets::Dict::EntrySize + offsets::Dict::EntryValue, 8);
            if (key <= 0 || !is_ptr(slot)) continue;
            uint64_t data = m_mem->read<uint64_t>(slot + offsets::CharacterSlots::SlotModelData, 0);
            NameInfo ni;
            ni.nick = read_model_string(slot, offsets::CharacterSlots::SlotNickname);
            if (is_ptr(data)) ni.clan = read_model_string(data, offsets::CharacterSlots::SlotClanTag);
            if (!ni.nick.empty()) m_names[key] = ni;
        }
    }

    // One-off diagnostic: where the nickname chain actually breaks.
    void refresh_names_diag() {
        if ((m_tick % 240u) != 0u) return;
        std::ostringstream o;
        o << std::hex;

        auto dump_qwords = [&](const char* tag, uint64_t obj) {
            o << " " << tag << "=0x" << obj;
            if (!is_ptr(obj)) return;
            uint64_t q[10]{};
            if (!m_mem->readBuf(obj, q, sizeof(q))) return;
            for (int i = 0; i < 10; i++) {
                if (i) o << " ";
                o << (i * 8) << ":" << q[i];
                if (!is_ptr(q[i])) continue;
                std::string cn;
                if (!klass_name(q[i], cn)) continue;
                o << "<" << cn << ">";
                if (cn == "String") {
                    std::string s;
                    if (read_string(q[i], s)) o << "='" << s << "'";
                }
            }
        };
        // A slot that never got a nickname message may still carry one in a
        // neighbouring field, so look for any managed string that reads back
        // as a name before giving up on it.
        auto dump_strings = [&](const char* tag, uint64_t obj) {
            if (!is_ptr(obj)) return;
            for (uint64_t off = 0x10; off <= 0x60; off += 8) {
                const uint64_t v = m_mem->read<uint64_t>(obj + off, 0);
                if (!is_ptr(v)) continue;
                std::string cn, s;
                if (!klass_name(v, cn) || cn != "String") continue;
                if (!read_string(v, s) || !plausible_name(s)) continue;
                o << " " << tag << "+0x" << off << "='" << s << "'";
            }
        };

        const uint64_t be = m_res.battle_entities;
        const uint64_t slots = is_ptr(be)
            ? m_mem->read<uint64_t>(be + offsets::CharacterSlots::Model, 0) : 0;
        const uint64_t dict = is_ptr(slots)
            ? m_mem->read<uint64_t>(slots + offsets::CharacterSlots::SlotByEntity, 0) : 0;
        const int count = is_ptr(dict) ? m_mem->read<int>(dict + offsets::Dict::Count, 0) : -1;
        o << " be=0x" << be << " slots=0x" << slots << " dict=0x" << dict
          << " c=" << std::dec << count << std::hex;

        // <Slots> is the entityId -> slot dictionary; _slots is what backs it.
        const uint64_t backing = is_ptr(slots) ? m_mem->read<uint64_t>(slots + 0x10, 0) : 0;
        std::string bc;
        if (is_ptr(backing)) klass_name(backing, bc);
        o << " backing=0x" << backing << "<" << bc << ">";
        if (is_ptr(backing)) {
            const uint64_t items = m_mem->read<uint64_t>(backing + offsets::List::Items, 0);
            const int bsz = m_mem->read<int>(backing + offsets::List::Size, 0);
            o << " bi=0x" << items << " bs=" << std::dec << bsz << std::hex;
            for (int i = 0; i < 2 && i < bsz && bsz < 128; i++) {
                const uint64_t sv = is_ptr(items)
                    ? m_mem->read<uint64_t>(items + offsets::List::ArrayData + (size_t)i * 8, 0) : 0;
                std::string sk;
                if (is_ptr(sv)) klass_name(sv, sk);
                o << " b" << std::dec << i << "=0x" << std::hex << sv << "<" << sk << ">";
                dump_qwords("bq", sv);
                dump_qwords("bd", m_mem->read<uint64_t>(sv + offsets::CharacterSlots::SlotModelData, 0));
                dump_strings("bs", sv);
            }
        }

        const uint64_t entries = is_ptr(dict)
            ? m_mem->read<uint64_t>(dict + offsets::Dict::Entries, 0) : 0;
        const int n = (count > 0 && count < 512) ? count : 0;
        int slot_ok = 0, slot_live = 0;
        if (is_ptr(entries) && n > 0) {
            std::vector<uint8_t> raw((size_t)n * offsets::Dict::EntrySize);
            if (m_mem->readBuf(entries + 0x20, raw.data(), raw.size())) {
                for (int i = 0; i < n; i++) {
                    int32_t key = 0;
                    uint64_t sv = 0;
                    std::memcpy(&key, raw.data() + (size_t)i * offsets::Dict::EntrySize + offsets::Dict::EntryKey, 4);
                    std::memcpy(&sv, raw.data() + (size_t)i * offsets::Dict::EntrySize + offsets::Dict::EntryValue, 8);
                    if (key <= 0 || !is_ptr(sv)) continue;
                    ++slot_live;
                    if (slot_live <= 2) {
                        std::string sk;
                        klass_name(sv, sk);
                        o << " s" << std::dec << slot_live << "=0x" << std::hex << sv << "<" << sk << ">";
                        dump_qwords("sq", sv);
                        dump_qwords("sd", m_mem->read<uint64_t>(sv + offsets::CharacterSlots::SlotModelData, 0));
                        dump_strings("ss", sv);
                    }
                    const std::string v = read_model_string(sv, offsets::CharacterSlots::SlotNickname);
                    if (v.empty()) continue;
                    if (slot_ok < 2) o << " ok=0x" << key << ":'" << v << "'";
                    ++slot_ok;
                }
            }
        }
        o << " live=" << std::dec << slot_live << " slot_ok=" << slot_ok << std::hex;

        const uint64_t lc = m_res.local_character;
        o << " loc=0x" << lc;
        if (is_ptr(lc)) {
            const uint64_t np = m_mem->read<uint64_t>(lc + offsets::BattleCharacter::Nickname, 0);
            const uint64_t data = m_mem->read<uint64_t>(lc + offsets::BattleCharacter::Data, 0);
            const uint64_t pub = is_ptr(data)
                ? m_mem->read<uint64_t>(data + offsets::BattleCharacterData::PublicData, 0) : 0;
            const uint64_t pp = is_ptr(pub)
                ? m_mem->read<uint64_t>(pub + offsets::BattleCharacterPublicData::Nickname, 0) : 0;
            std::string nc, dc, pc, pcl;
            if (is_ptr(np)) klass_name(np, nc);
            if (is_ptr(data)) klass_name(data, dc);
            if (is_ptr(pub)) klass_name(pub, pc);
            if (is_ptr(pp)) klass_name(pp, pcl);
            const std::string v = read_nickname(lc);
            o << " n=0x" << np << "<" << nc << "> d=0x" << data << "<" << dc << ">"
              << " p=0x" << pub << "<" << pc << "> pn=0x" << pp << "<" << pcl << ">"
              << " rn='" << v << "'";

            dump_qwords("nq", np);
            dump_qwords("pq", pp);

            // Same walk on a remote character: only replicated names get
            // filled, the local profile one may legitimately stay empty.
            for (const auto& e : m_entities) {
                if (!is_ptr(e.ptr) || e.ptr == lc) continue;
                const uint64_t rn = m_mem->read<uint64_t>(e.ptr + offsets::BattleCharacter::Nickname, 0);
                const uint64_t rd = m_mem->read<uint64_t>(e.ptr + offsets::BattleCharacter::Data, 0);
                const uint64_t rp = is_ptr(rd)
                    ? m_mem->read<uint64_t>(rd + offsets::BattleCharacterData::PublicData, 0) : 0;
                const uint64_t rpn = is_ptr(rp)
                    ? m_mem->read<uint64_t>(rp + offsets::BattleCharacterPublicData::Nickname, 0) : 0;
                std::string ec, pc, nc2;
                klass_name(e.ptr, ec);
                if (is_ptr(rp)) klass_name(rp, pc);
                if (is_ptr(rn)) klass_name(rn, nc2);
                o << " rem=0x" << e.ptr << "<" << ec << "> id=0x" << (uint32_t)e.id
                  << " rn=0x" << rn << "<" << nc2 << "> rd=0x" << rd << " rp=0x" << rp
                  << "<" << pc << "> rpn=0x" << rpn << " nick='" << read_nickname(e.ptr) << "'";
                dump_qwords("rq", rn);
                dump_qwords("rpq", rpn);
                break;
            }
        }

        // BattleModel keeps its own BattleCharacterSlotsModel (0x4D0). If the
        // nickname message handler fills that instance instead of the one under
        // BattleEntitiesModel, the string lives there and not in the slots we
        // have been reading.
        const uint64_t bm = m_res.battle_model;
        const uint64_t alt = is_ptr(bm) ? m_mem->read<uint64_t>(bm + 0x4D0, 0) : 0;
        o << " bm=0x" << bm << " alt=0x" << alt;
        if (is_ptr(alt)) {
            const uint64_t ad = m_mem->read<uint64_t>(alt + offsets::CharacterSlots::SlotByEntity, 0);
            const int ac = is_ptr(ad) ? m_mem->read<int>(ad + offsets::Dict::Count, 0) : -1;
            const uint64_t ae = is_ptr(ad) ? m_mem->read<uint64_t>(ad + offsets::Dict::Entries, 0) : 0;
            o << " ad=0x" << ad << " ac=" << std::dec << ac << std::hex << " ae=0x" << ae;
            if (is_ptr(ae) && ac > 0) {
                const int k0 = m_mem->read<int>(ae + 0x20 + offsets::Dict::EntryKey, 0);
                const uint64_t s0 = m_mem->read<uint64_t>(ae + 0x20 + offsets::Dict::EntryValue, 0);
                o << " a0=0x" << s0 << " ak=0x" << (uint32_t)k0
                  << " an='" << read_model_string(s0, offsets::CharacterSlots::SlotNickname) << "'";
                dump_qwords("aq", s0);
                dump_strings("as", s0);
            }
        }

        m_names_diag = o.str();
    }

    void apply_names() {
        if (m_entities.empty()) return;
        if ((m_names_tick++ % 90) == 0 || m_names.empty()) refresh_names();
        for (auto& e : m_entities) {
            auto it = m_names.find(e.id);
            if (it == m_names.end() && e.id > 0 && is_ptr(e.ptr)) {
                NameInfo ni;
                ni.nick = read_nickname(e.ptr);
                if (!ni.nick.empty()) it = m_names.emplace(e.id, ni).first;
            }
            if (it == m_names.end()) { e.name.clear(); e.clan.clear(); continue; }
            e.name = it->second.nick;
            e.clan = it->second.clan;
        }
    }

    struct SkeletonDef {
        int count = 0, bsize = 0, lpo = 0, mo = 0, len = 0, max_child = 0;
        int root = -1, legs = -1, sp2 = -1, sp3 = -1, neck = -1, head1 = -1, head2 = -1;
        std::vector<int> children;
    };

    std::vector<int> transform_offset_candidates(uint64_t native, const Entity& e) const {
        std::vector<int> out;
        if (!is_ptr(native)) return out;
        constexpr uint32_t kScan = 0x1000;
        std::vector<uint8_t> raw(kScan);
        if (!m_mem->readBuf(native, raw.data(), raw.size())) return out;
        for (uint32_t off = 0; off + 12 <= kScan; off += 4) {
            Vec3 p{};
            std::memcpy(&p, raw.data() + off, 12);
            if (!sane_pos(p)) continue;
            float dh = sqrtf((p.x - e.position.x) * (p.x - e.position.x) +
                             (p.z - e.position.z) * (p.z - e.position.z));
            float dy = p.y - e.position.y;

            if (dh < 1.3f && dy > 0.9f && dy < 2.5f) out.push_back((int)off);
            if (out.size() >= 16) break;
        }
        return out;
    }

    void debug_dump_native(uint64_t native, const Entity& e,
                           uint64_t managed = 0, uint64_t hc = 0, uint64_t anim = 0) {
        if (m_view_dumped || !is_ptr(native)) return;
        m_view_dumped = true;
        std::ostringstream o;
        o << "native=0x" << std::hex << native << std::dec << " feet=("
          << e.position.x << "," << e.position.y << "," << e.position.z << ") ";

        auto qwords = [&](const char* tag, uint64_t obj, int n) {
            if (!is_ptr(obj)) return;
            o << tag << "=[";
            for (int i = 0; i < n; i++) {
                uint64_t q = m_mem->read<uint64_t>(obj + (uint64_t)i * 8, 0);
                if (i) o << ',';
                o << "0x" << std::hex << q << std::dec;
            }
            o << "] ";
        };

        qwords("managed_head", managed, 4);
        qwords("hc", hc, 8);
        qwords("anim", anim, 6);
        qwords("nat", native, 8);

        size_t got = 0;
        std::vector<uint8_t> raw(0x1000, 0);
        for (size_t chunk = 0x40; chunk <= 0x1000; chunk += 0x40) {
            if (!m_mem->readBuf(native, raw.data(), chunk)) break;
            got = chunk;
        }
        o << "read=" << got << " ";

        int shown = 0;
        o << "trips:";
        for (size_t off = 0; off + 12 <= got && shown < 10; off += 4) {
            Vec3 p{}; std::memcpy(&p, raw.data() + off, 12);
            if (!sane_pos(p)) continue;
            float dh = sqrtf((p.x - e.position.x) * (p.x - e.position.x) +
                             (p.z - e.position.z) * (p.z - e.position.z));
            float dy = p.y - e.position.y;
            o << " +" << off << "=(" << p.x << "," << p.y << "," << p.z
              << "|d" << dh << "/" << dy << ")";
            shown++;
        }
        if (!shown) o << " none";
        m_view_dump = o.str();
    }

    bool apply_view_skeleton(Entity& e) {
        if (m_view_by_id.empty() || e.id <= 0) return false;

        if (m_xform_off == -2) return false;
        auto it = m_view_by_id.find(e.id);
        if (it == m_view_by_id.end() || !is_ptr(it->second)) { m_view_stage_fail[0]++; return false; }
        uint64_t view = it->second;

        uint64_t anim = m_mem->read<uint64_t>(view + offsets::ViewChain::CharacterView_Animation, 0);
        if (!is_ptr(anim)) { m_view_stage_fail[1]++; return false; }

        uint64_t hc = m_mem->read<uint64_t>(anim + offsets::ViewChain::Animation_HeadControl, 0);
        if (!is_ptr(hc)) { m_view_stage_fail[2]++; return false; }

        uint64_t neck = m_mem->read<uint64_t>(hc + offsets::ViewChain::HeadControl_Neck, 0);
        uint64_t head = m_mem->read<uint64_t>(hc + offsets::ViewChain::HeadControl_Head, 0);
        uint64_t spine = m_mem->read<uint64_t>(hc + offsets::ViewChain::HeadControl_SpineTop, 0);
        if (!is_ptr(neck) || !is_ptr(head) || !is_ptr(spine)) { m_view_stage_fail[3]++; return false; }

        uint64_t nn = m_mem->read<uint64_t>(neck + 0x10, 0);
        uint64_t hn = m_mem->read<uint64_t>(head + 0x10, 0);
        uint64_t sn = m_mem->read<uint64_t>(spine + 0x10, 0);
        if (!is_ptr(nn) || !is_ptr(hn) || !is_ptr(sn)) { m_view_stage_fail[4]++; return false; }

        debug_dump_native(hn, e, head, hc, anim);

        auto pose_ok = [&](int off, Vec3& out_neck, Vec3& out_head, Vec3& out_spine) -> bool {
            m_mem->readBuf(nn + off, &out_neck, 12);
            m_mem->readBuf(hn + off, &out_head, 12);
            m_mem->readBuf(sn + off, &out_spine, 12);
            if (!sane_pos(out_neck) || !sane_pos(out_head) || !sane_pos(out_spine)) return false;
            float dh = sqrtf((out_head.x - e.position.x) * (out_head.x - e.position.x) +
                             (out_head.z - e.position.z) * (out_head.z - e.position.z));
            if (dh > 2.f) return false;
            float hdy = out_head.y - e.position.y;
            if (hdy < 0.7f || hdy > 2.6f) return false;
            return out_head.y > out_neck.y && out_neck.y >= out_spine.y - 0.05f;
        };

        Vec3 pn{}, ph{}, ps{};
        if (m_xform_off < 0) {

            if (m_xform_tries >= 12) { m_xform_off = -2; return false; }
            ++m_xform_tries;

            bool found = false;
            const uint64_t natives[3] = { hn, nn, sn };
            for (uint64_t nat : natives) {
                auto cands = transform_offset_candidates(nat, e);
                for (int c : cands) {
                    if (pose_ok(c, pn, ph, ps)) { m_xform_off = c; found = true; break; }
                }
                if (found) break;
            }
            if (!found) {
                m_view_stage_fail[5]++;
                if (m_xform_tries >= 12) m_xform_off = -2;
                return false;
            }
        } else {
            if (!pose_ok(m_xform_off, pn, ph, ps)) { m_view_stage_fail[7]++; return false; }
        }

        if (e.spine.size() == 6) {
            e.spine[2] = ps;
            e.spine[3] = pn;
            e.spine[4] = ph;
            e.spine[5] = ph;
        } else {
            e.spine.assign({ ps, ps, ps, pn, ph, ph });
        }
        e.head = ph;
        e.has_skeleton = true;
        e.has_limbs = false;
        return true;
    }

    struct RigCache {
        int map[23]{};
        uint32_t mask = 0;
        std::vector<int> parents;
        int count = 0;
        uint32_t last = 0;
    };
    std::unordered_map<uint64_t, RigCache> m_rig_cache;
    uint32_t m_rig_tick = 0, m_rig_hits = 0, m_rig_misses = 0, m_ref_live = 0;
    int m_debug_rig_id = 0;
    std::string m_debug_rig_dump;
    std::string m_debug_joint_dump;

    static int match_bone_name(const uint8_t* b, size_t n) {
        auto cmp = [](const char* s, size_t len) -> int {
            if (len < 3) return -1;
            for (int i = 0; i < 23; i++)
                if (std::strlen(kSkelNames[i]) == len && std::memcmp(s, kSkelNames[i], len) == 0)
                    return i;
            return -1;
        };
        auto utf16 = [&](size_t off, size_t maxc) -> int {
            char t[96]; size_t o = 0;
            for (size_t i = 0; i < maxc && o + 1 < sizeof(t); i++) {
                if (off + i * 2 + 1 >= n) break;
                uint16_t ch = (uint16_t)b[off + i * 2] | ((uint16_t)b[off + i * 2 + 1] << 8);
                if (!ch) break;
                if (ch < 0x20 || ch > 0x7e) return -1;
                t[o++] = (char)ch;
            }
            return cmp(t, o);
        };
        auto ascii = [&](size_t off) -> int {
            char t[96]; size_t o = 0;
            while (o + 1 < sizeof(t) && off + o < n) {
                unsigned char ch = b[off + o];
                if (!ch) break;
                if (ch < 0x20 || ch > 0x7e) return -1;
                t[o++] = (char)ch;
            }
            return cmp(t, o);
        };
        if (n >= 0x18) {
            int32_t len = 0;
            std::memcpy(&len, b + 0x10, 4);
            if (len > 0 && len < 96 && 0x14 + (size_t)len * 2 <= n) {
                int r = utf16(0x14, (size_t)len);
                if (r >= 0) return r;
            }
        }
        if (n >= 4) { int r = utf16(0, n / 2); if (r >= 0) return r; }
        return ascii(0);
    }

    static std::string bone_name_str(const uint8_t* b, size_t n) {
        auto utf16 = [&](size_t off, size_t maxc) -> std::string {
            std::string t;
            for (size_t i = 0; i < maxc && t.size() < 94; i++) {
                if (off + i * 2 + 1 >= n) break;
                uint16_t ch = (uint16_t)b[off + i * 2] | ((uint16_t)b[off + i * 2 + 1] << 8);
                if (!ch) break;
                if (ch < 0x20 || ch > 0x7e) return {};
                t.push_back((char)ch);
            }
            return t;
        };
        if (n >= 0x18) {
            int32_t len = 0;
            std::memcpy(&len, b + 0x10, 4);
            if (len > 0 && len < 96 && 0x14 + (size_t)len * 2 <= n) {
                std::string s = utf16(0x14, (size_t)len);
                if (!s.empty()) return s;
            }
        }
        if (n >= 4) {
            std::string s = utf16(0, n / 2);
            if (!s.empty()) return s;
        }
        std::string t;
        for (size_t i = 0; i < n && t.size() < 94; i++) {
            unsigned char ch = b[i];
            if (!ch) break;
            if (ch < 0x20 || ch > 0x7e) return {};
            t.push_back((char)ch);
        }
        return t;
    }

    static bool compose_world(const float* trs, const int* par, int count, int idx, Vec3& out) {
        if (idx < 0 || idx >= count) return false;
        float x = trs[(size_t)idx * 12 + 0];
        float y = trs[(size_t)idx * 12 + 1];
        float z = trs[(size_t)idx * 12 + 2];
        int p = par[idx];
        int steps = 0;
        while (p >= 0) {
            if (p >= count || ++steps > 0x7f) return false;
            const float* t = trs + (size_t)p * 12;
            x *= t[8]; y *= t[9]; z *= t[10];
            const float qx = t[4], qy = t[5], qz = t[6], qw = t[7];
            const float c1 = qy * z - qz * y;
            const float c2 = qz * x - qx * z;
            const float c3 = qx * y - qy * x;
            x = (2.f * c3 * qy - 2.f * c2 * qz) + 2.f * c1 * qw + x + t[0];
            y = (2.f * c1 * qz - 2.f * c3 * qx) + 2.f * c2 * qw + y + t[1];
            z = (2.f * c2 * qx - 2.f * c1 * qy) + 2.f * c3 * qw + z + t[2];
            p = par[p];
        }
        if (p != -1) return false;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
        out.x = x; out.y = y; out.z = z;
        return true;
    }

    // Same walk as compose_world, but keeps the accumulated world rotation and
    // scale: the chams skinned mesh needs the full joint matrix, not just the
    // translation the ESP skeleton draws.
    static bool compose_world_full(const float* trs, const int* par, int count, int idx,
                                   Vec3& out, Quatf& rot, Vec3& scl) {
        if (idx < 0 || idx >= count) return false;
        const float* t0 = trs + (size_t)idx * 12;
        float x = t0[0], y = t0[1], z = t0[2];
        Quatf q{ t0[4], t0[5], t0[6], t0[7] };
        float sx = t0[8], sy = t0[9], sz = t0[10];
        int p = par[idx];
        int steps = 0;
        while (p >= 0) {
            if (p >= count || ++steps > 0x7f) return false;
            const float* t = trs + (size_t)p * 12;
            x *= t[8]; y *= t[9]; z *= t[10];
            const float qx = t[4], qy = t[5], qz = t[6], qw = t[7];
            const float c1 = qy * z - qz * y;
            const float c2 = qz * x - qx * z;
            const float c3 = qx * y - qy * x;
            x = (2.f * c3 * qy - 2.f * c2 * qz) + 2.f * c1 * qw + x + t[0];
            y = (2.f * c1 * qz - 2.f * c3 * qx) + 2.f * c2 * qw + y + t[1];
            z = (2.f * c2 * qx - 2.f * c1 * qy) + 2.f * c3 * qw + z + t[2];
            q = q_mul(Quatf{ qx, qy, qz, qw }, q);
            sx *= t[8]; sy *= t[9]; sz *= t[10];
            p = par[p];
        }
        if (p != -1) return false;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
            !std::isfinite(q.x) || !std::isfinite(q.y) || !std::isfinite(q.z) || !std::isfinite(q.w))
            return false;
        const float ql = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (!(ql > 1e-4f)) return false;
        q.x /= ql; q.y /= ql; q.z /= ql; q.w /= ql;
        out = Vec3{ x, y, z };
        rot = q;
        scl = Vec3{ sx, sy, sz };
        return true;
    }

    void apply_reference_skeletons() {
        if (!m_mem || m_entities.empty() || m_view_by_id.empty()) return;
        const size_t n = m_entities.size();
        ++m_rig_tick;

        struct C {
            uint64_t view = 0, anim = 0, y = 0, z = 0, q = 0;
            uint64_t trs = 0, par = 0, elems = 0;
            int count = 0;
        };
        std::vector<C> c(n);
        std::vector<const RigCache*> rcx(n, nullptr);

        struct RR { size_t ei; uint64_t addr; uint32_t size; int tag; };
        auto round = [&](const std::vector<RR>& list, auto&& fn) {
            if (list.empty()) return;
            std::vector<ReadReq> rq; rq.reserve(list.size());
            for (const RR& r : list) rq.push_back({ r.addr, r.size });
            std::vector<drv::BatchResult> rs;
            batch_host(rq, rs);
            for (size_t k = 0; k < list.size() && k < rs.size(); k++) fn(list[k], rs[k]);
        };
        auto u64 = [](const drv::BatchResult& b) -> uint64_t {
            uint64_t v = 0;
            if (b.data.size() >= 8) std::memcpy(&v, b.data.data(), 8);
            return v;
        };

        auto bulk = [&](uint64_t addr, size_t total, std::vector<uint8_t>& dst) -> bool {
            dst.resize(total);
            std::vector<ReadReq> rq;
            for (size_t off = 0; off < total; off += 4096)
                rq.push_back({ addr + off, (uint32_t)std::min<size_t>(4096, total - off) });
            std::vector<drv::BatchResult> rs;
            batch_host(rq, rs);
            size_t cursor = 0;
            for (size_t k = 0; k < rq.size() && k < rs.size(); k++) {
                if (rs[k].data.size() < rq[k].size) return false;
                std::memcpy(dst.data() + cursor, rs[k].data.data(), rq[k].size);
                cursor += rq[k].size;
            }
            return cursor == total;
        };

        std::vector<RR> rr; rr.reserve(n * 2);
        for (size_t i = 0; i < n; i++) {
            auto it = m_view_by_id.find(m_entities[i].id);
            if (it == m_view_by_id.end() || !is_ptr(it->second)) { m_view_stage_fail[0]++; continue; }
            c[i].view = it->second;
            rr.push_back({ i, c[i].view + offsets::ViewChain::CharacterView_Animation, 8, 0 });
        }
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            uint64_t v = u64(b);
            if (is_ptr(v)) c[r.ei].anim = v; else m_view_stage_fail[1]++;
        });

        rr.clear();
        for (size_t i = 0; i < n; i++) if (c[i].anim) {
            rr.push_back({ i, c[i].anim + offsets::ViewChain::Animation_HeadControl, 8, 0 });
            rr.push_back({ i, c[i].anim + offsets::ViewChain::Animation_Sibling, 8, 1 });
        }
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            uint64_t v = u64(b);
            if (!is_ptr(v)) return;
            if (r.tag == 0) c[r.ei].y = v; else c[r.ei].z = v;
        });

        static const uint64_t kSlotOff[5] = { 0x28, 0x20, 0x30, 0x28, 0x20 };
        std::vector<std::array<uint64_t, 5>> slot(n), pp(n), qq(n);
        rr.clear();
        for (size_t i = 0; i < n; i++) {
            for (int s = 0; s < 5; s++) {
                uint64_t base = (s < 2) ? c[i].y : c[i].z;
                if (base) rr.push_back({ i, base + kSlotOff[s], 8, s });
            }
        }
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            uint64_t v = u64(b);
            if (is_ptr(v)) slot[r.ei][r.tag] = v;
        });

        rr.clear();
        for (size_t i = 0; i < n; i++) for (int s = 0; s < 5; s++)
            if (slot[i][s]) rr.push_back({ i, slot[i][s] + 0x10, 8, s });
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            uint64_t v = u64(b);
            if (is_ptr(v)) pp[r.ei][r.tag] = v;
        });
        rr.clear();
        for (size_t i = 0; i < n; i++) for (int s = 0; s < 5; s++)
            if (pp[i][s]) rr.push_back({ i, pp[i][s] + 0x28, 8, s });
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            uint64_t v = u64(b);
            if (is_ptr(v)) qq[r.ei][r.tag] = v;
        });

        for (size_t i = 0; i < n; i++) {
            if (!c[i].view) continue;
            uint64_t q = 0;
            bool bad = false;
            for (int s = 0; s < 2 && !bad; s++)
                if (qq[i][s]) { if (!q) q = qq[i][s]; else if (qq[i][s] != q) bad = true; }
            if (!q) for (int s = 2; s < 5 && !bad; s++)
                if (qq[i][s]) { if (!q) q = qq[i][s]; else if (qq[i][s] != q) bad = true; }
            if (bad || !q) { m_view_stage_fail[3]++; continue; }
            c[i].q = q;
        }

        rr.clear();
        for (size_t i = 0; i < n; i++) if (c[i].q) rr.push_back({ i, c[i].q + 0x10, 0x28, 0 });
        round(rr, [&](const RR& r, const drv::BatchResult& b) {
            if (b.data.size() < 0x28) { m_view_stage_fail[4]++; return; }
            int cnt = 0;
            uint64_t trs = 0, par = 0, elems = 0;
            std::memcpy(&cnt, b.data.data(), 4);
            std::memcpy(&trs, b.data.data() + 8, 8);
            std::memcpy(&par, b.data.data() + 0x10, 8);
            std::memcpy(&elems, b.data.data() + 0x20, 8);
            if (cnt < 1 || cnt > 0x7ff || !is_ptr(trs) || !is_ptr(par) || !is_ptr(elems)) {
                m_view_stage_fail[4]++; return;
            }
            C& cc = c[r.ei];
            cc.count = cnt; cc.trs = trs; cc.par = par; cc.elems = elems;
        });

        auto build_rig = [&](size_t i, RigCache& out) -> bool {
            const int count = c[i].count;
            out.count = count;
            for (int k2 = 0; k2 < 23; k2++) out.map[k2] = -1;
            out.mask = 0;
            std::vector<uint8_t> praw;
            if (!bulk(c[i].par, (size_t)count * 4, praw)) return false;
            out.parents.resize((size_t)count);
            std::memcpy(out.parents.data(), praw.data(), (size_t)count * 4);
            std::vector<uint8_t> eraw;
            if (!bulk(c[i].elems, (size_t)count * 8, eraw)) return false;
            std::vector<uint64_t> el((size_t)count);
            std::memcpy(el.data(), eraw.data(), (size_t)count * 8);

            if (m_debug_rig_id && m_entities[i].id == m_debug_rig_id) {
                std::ostringstream o;
                o << "rig id=" << m_entities[i].id << " count=" << count
                  << " par=0x" << std::hex << c[i].par << std::dec;
                for (int j = 0; j < count; j++) {
                    o << "\n  [" << j << "] el=0x" << std::hex << el[j] << std::dec;
                    if (!is_ptr(el[j])) { o << " (null)"; continue; }
                    uint64_t n1 = m_mem->read<uint64_t>(el[j] + 0x20, 0);
                    uint64_t n2 = m_mem->read<uint64_t>(el[j] + 0x50, 0);
                    uint64_t s1 = is_ptr(n1) ? m_mem->read<uint64_t>(n1 + 0x50, 0) : 0;
                    uint8_t nb[0x60]{};
                    if (is_ptr(s1) && m_mem->readBuf(s1, nb, sizeof(nb)))
                        o << " name='" << bone_name_str(nb, sizeof(nb)) << "'";
                    if (is_ptr(n2) && m_mem->readBuf(n2, nb, sizeof(nb)))
                        o << " name2='" << bone_name_str(nb, sizeof(nb)) << "'";
                }
                m_debug_rig_dump = o.str();
            }

            const uint32_t full = (1u << 23) - 1;
            for (int base = 0; base < count && out.mask != full; base += 48) {
                const int end = std::min(count, base + 48);
                const int span = end - base;
                std::vector<uint64_t> n1(span, 0), n2(span, 0), s1(span, 0);

                std::vector<RR> a;
                for (int j = base; j < end; j++) {
                    if (!is_ptr(el[j])) continue;
                    a.push_back({ i, el[j] + 0x20, 8, j - base });
                    a.push_back({ i, el[j] + 0x50, 8, 0x1000 + (j - base) });
                }
                round(a, [&](const RR& r, const drv::BatchResult& b) {
                    uint64_t v = u64(b);
                    if (!is_ptr(v)) return;
                    if (r.tag < 0x1000) n1[r.tag] = v; else n2[r.tag - 0x1000] = v;
                });

                std::vector<RR> bq;
                for (int j = base; j < end; j++)
                    if (n1[j - base]) bq.push_back({ i, n1[j - base] + 0x50, 8, j - base });
                round(bq, [&](const RR& r, const drv::BatchResult& b) {
                    uint64_t v = u64(b);
                    if (is_ptr(v)) s1[r.tag] = v;
                });

                std::vector<RR> cq;
                for (int j = base; j < end; j++) {
                    if (s1[j - base]) cq.push_back({ i, s1[j - base], 0x60, j - base });
                    if (n2[j - base]) cq.push_back({ i, n2[j - base], 0x60, 0x1000 + (j - base) });
                }
                round(cq, [&](const RR& r, const drv::BatchResult& b) {
                    if (b.data.size() < 4) return;
                    int s = match_bone_name(b.data.data(), b.data.size());
                    if (s < 0) return;
                    uint32_t bit = 1u << s;
                    if (out.mask & bit) return;
                    int j = (r.tag < 0x1000) ? r.tag : r.tag - 0x1000;
                    out.map[s] = base + j;
                    out.mask |= bit;
                });
            }
            return out.mask != 0;
        };

        for (size_t i = 0; i < n; i++) {
            if (!c[i].count) continue;
            auto it = m_rig_cache.find(c[i].par);
            if (it != m_rig_cache.end() && it->second.count == c[i].count) {
                it->second.last = m_rig_tick;
                rcx[i] = &it->second;
                m_rig_hits++;
                continue;
            }
            m_rig_misses++;
            RigCache built;
            if (!build_rig(i, built)) { m_view_stage_fail[5]++; continue; }

            if (m_rig_cache.size() >= 512) {
                for (auto k2 = m_rig_cache.begin(); k2 != m_rig_cache.end();) {
                    if (k2->second.last + 600 < m_rig_tick) k2 = m_rig_cache.erase(k2);
                    else ++k2;
                }
                if (m_rig_cache.size() >= 512) m_rig_cache.clear();
            }
            built.last = m_rig_tick;
            auto ins = m_rig_cache.emplace(c[i].par, std::move(built));
            rcx[i] = &ins.first->second;
        }

        for (size_t i = 0; i < n; i++) {
            Entity& e = m_entities[i];
            if (e.sb_src == 1) { e.sb_ok = 0; e.sb_src = 0; }
            if (e.sb_src == 0) e.sb_q_ok = 0;
            if (!c[i].count || !rcx[i]) continue;
            const RigCache& rc = *rcx[i];
            if (rc.mask == 0 || (int)rc.parents.size() != c[i].count) { m_view_stage_fail[6]++; continue; }
            std::vector<uint8_t> raw;
            if (!bulk(c[i].trs, (size_t)c[i].count * 0x30, raw)) { m_view_stage_fail[7]++; continue; }
            const float* trs = reinterpret_cast<const float*>(raw.data());
            const int* par = rc.parents.data();
            if (m_debug_rig_id && e.id == m_debug_rig_id) {
                std::ostringstream o;
                o << "joints id=" << e.id << " count=" << c[i].count
                  << " mask=0x" << std::hex << rc.mask << std::dec
                  << " pos=(" << e.position.x << "," << e.position.y << "," << e.position.z << ")";
                for (int s = 0; s < 23; s++) {
                    if (!(rc.mask & (1u << s))) { o << "\n " << s << " unmapped"; continue; }
                    Vec3 w{}, sc{};
                    Quatf q{};
                    bool cok = compose_world_full(trs, par, c[i].count, rc.map[s], w, q, sc);
                    o << "\n " << s << " idx=" << rc.map[s] << " ok=" << (int)cok;
                    if (cok) {
                        const float dx = w.x - e.position.x, dy = w.y - e.position.y, dz = w.z - e.position.z;
                        o << " w=(" << w.x << "," << w.y << "," << w.z << ") d2=" << (dx * dx + dy * dy + dz * dz);
                    }
                }
                m_debug_joint_dump = o.str();
            }
            uint32_t ok = 0, qok = 0;
            for (int s = 0; s < 23; s++) {
                if (!(rc.mask & (1u << s))) continue;
                Vec3 w{}, sc{};
                Quatf q{};
                if (!compose_world_full(trs, par, c[i].count, rc.map[s], w, q, sc)) continue;
                const float dx = w.x - e.position.x, dy = w.y - e.position.y, dz = w.z - e.position.z;
                if (dx * dx + dy * dy + dz * dz > 36.f) continue;
                e.sb[s] = w;
                e.sb_q[s][0] = q.x; e.sb_q[s][1] = q.y;
                e.sb_q[s][2] = q.z; e.sb_q[s][3] = q.w;
                ok  |= (1u << s);
                qok |= (1u << s);
            }
            if (ok) {
                float cx = 0.f, cz = 0.f;
                int cn = 0;
                for (int s = 0; s < 4; s++)
                    if (ok & (1u << s)) { cx += e.sb[s].x; cz += e.sb[s].z; cn++; }
                if (cn) {
                    cx /= (float)cn; cz /= (float)cn;
                    const float ddx = cx - e.position.x, ddz = cz - e.position.z;
                    if (ddx * ddx + ddz * ddz > 1.44f) ok = 0;
                }
            }
            if (!ok) { m_view_stage_fail[7]++; continue; }
            e.sb_ok = ok;
            e.sb_q_ok = qok & ok;
            e.sb_src = 1;
            if ((ok & 0xF) == 0xF) {
                e.has_skeleton = true;
                if (ok & (1u << 4)) e.head = e.sb[4];
                m_ref_live++;
            } else {
                m_view_stage_fail[6]++;
            }
        }

        if ((++m_view_diag_n % 60) == 1) {
            std::ostringstream d;
            d << "views=" << m_view_by_id.size() << " skel=" << m_ref_live
              << " cache=" << m_rig_hits << '/' << (m_rig_hits + m_rig_misses) << " fail=[";
            for (int k2 = 0; k2 < 8; k2++) { if (k2) d << ','; d << m_view_stage_fail[k2]; }
            d << ']';
            m_view_diag = d.str();
        }
    }

    void apply_skeletons() {
        if (!m_mem || m_entities.empty()) return;
        const size_t n = m_entities.size();

        std::vector<uint64_t> model(n, 0);
        {
            std::vector<ReadReq> reqs;
            std::vector<size_t> map;
            reqs.reserve(n); map.reserve(n);
            for (size_t i = 0; i < n; i++) {
                reqs.push_back({ m_entities[i].ptr + offsets::BattleCharacter::SkeletonModel, 8 });
                map.push_back(i);
            }
            std::vector<drv::BatchResult> rs;
            batch_host(reqs, rs);
            for (size_t k = 0; k < map.size() && k < rs.size(); k++) {
                if (rs[k].data.size() < 8) continue;
                uint64_t v = 0; std::memcpy(&v, rs[k].data.data(), 8);
                model[map[k]] = v;
            }
        }

        std::vector<uint64_t> cfg(n, 0), bones(n, 0);
        std::vector<std::array<float, 6>> angles(n);
        std::vector<uint8_t> have_angles(n, 0);
        {
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(model[i])) {
                    reqs.push_back({ model[i] + offsets::Skeleton::Description, 8 }); map.push_back({ i, 0 });
                    reqs.push_back({ model[i] + offsets::Skeleton::BonesData, 8 });   map.push_back({ i, 1 });
                }
                if (m_entities[i].has_rot) {
                    for (int q = 0; q < 6; q++) angles[i][q] = m_entities[i].rot[q];
                    have_angles[i] = 1;
                }
            }
            std::vector<drv::BatchResult> rs;
            batch_host(reqs, rs);
            for (size_t k = 0; k < map.size() && k < rs.size(); k++) {
                const auto& r = rs[k];
                size_t i = map[k].first;
                if (map[k].second == 0) { if (r.data.size() >= 8) std::memcpy(&cfg[i], r.data.data(), 8); }
                else if (map[k].second == 1) { if (r.data.size() >= 8) std::memcpy(&bones[i], r.data.data(), 8); }
            }
        }

        std::vector<uint64_t> hier(n, 0);
        std::vector<int> arrlen(n, 0);
        {
            std::vector<ReadReq> reqs;
            std::vector<std::pair<size_t, int>> map;
            for (size_t i = 0; i < n; i++) {
                if (is_ptr(cfg[i])) { reqs.push_back({ cfg[i] + 0x10, 0x40 }); map.push_back({ i, 0 }); }
                if (is_ptr(bones[i])) { reqs.push_back({ bones[i] + 0x18, 4 }); map.push_back({ i, 1 }); }
            }
            std::vector<drv::BatchResult> rs;
            batch_host(reqs, rs);
            for (size_t k = 0; k < map.size() && k < rs.size(); k++) {
                size_t i = map[k].first;
                if (map[k].second == 0) {
                    const auto& d = rs[k].data;
                    if (d.size() >= 0x40) std::memcpy(&hier[i], d.data() + 0x18, 8);
                } else if (rs[k].data.size() >= 4) {
                    std::memcpy(&arrlen[i], rs[k].data.data(), 4);
                }
            }
        }

        std::vector<uint64_t> need_def;
        std::vector<ReadReq> reqs3;
        std::vector<std::pair<size_t, int>> map3;
        for (size_t i = 0; i < n; i++) {
            if (!is_ptr(cfg[i]) || !is_ptr(bones[i])) continue;
            if (!m_skel_defs.count(cfg[i])) { reqs3.push_back({ cfg[i] + 0x10, 0x40 }); map3.push_back({ i, 0 }); }
        }
        std::vector<drv::BatchResult> res3;
        if (!reqs3.empty()) batch_host(reqs3, res3);

        std::vector<uint64_t> new_cfg;
        for (size_t k = 0; k < map3.size() && k < res3.size(); k++) {
            const auto& d = res3[k].data;
            if (d.size() < 0x40) continue;
            size_t i = map3[k].first;
            SkeletonDef def;
            std::memcpy(&def.count, d.data() + 0x00, 4);
            std::memcpy(&def.bsize, d.data() + 0x04, 4);
            std::memcpy(&def.lpo,   d.data() + 0x08, 4);
            std::memcpy(&def.mo,    d.data() + 0x0C, 4);
            std::memcpy(&def.len,   d.data() + 0x10, 4);
            uint64_t harr = 0;
            std::memcpy(&harr, d.data() + 0x18, 8);
            std::memcpy(&def.max_child, d.data() + 0x20, 4);
            std::memcpy(&def.root,  d.data() + 0x24, 4);
            std::memcpy(&def.legs,  d.data() + 0x28, 4);
            std::memcpy(&def.sp2,   d.data() + 0x2C, 4);
            std::memcpy(&def.sp3,   d.data() + 0x30, 4);
            std::memcpy(&def.neck,  d.data() + 0x34, 4);
            std::memcpy(&def.head1, d.data() + 0x38, 4);
            std::memcpy(&def.head2, d.data() + 0x3C, 4);
            if (def.count <= 0 || def.count > offsets::Skeleton::MaxBones ||
                def.bsize <= 0 || def.bsize > 64 || def.max_child <= 0 || def.max_child > 32) continue;
            if (is_ptr(harr)) {
                std::vector<int> ch((size_t)def.max_child * def.count, -1);
                if (m_mem->readBuf(harr + 0x20, ch.data(), ch.size() * sizeof(int))) {
                    def.children = std::move(ch);
                }
            }
            if (def.children.empty()) continue;
            m_skel_defs[cfg[i]] = std::move(def);
            new_cfg.push_back(cfg[i]);
        }

        std::vector<ReadReq> reqs4;
        std::vector<std::pair<size_t, int>> map4;
        for (size_t i = 0; i < n; i++) {
            if (!is_ptr(cfg[i]) || !is_ptr(bones[i])) continue;
            auto it = m_skel_defs.find(cfg[i]);
            if (it == m_skel_defs.end()) continue;
            size_t bytes = (size_t)it->second.count * it->second.bsize * 4;
            if (bytes == 0 || bytes > 4096) continue;
            if (arrlen[i] > 0 && bytes > (size_t)arrlen[i] * 4) bytes = (size_t)arrlen[i] * 4;
            reqs4.push_back({ bones[i] + 0x20, (uint32_t)bytes });
            map4.push_back({ i, 0 });
        }
        std::vector<drv::BatchResult> res4;
        if (!reqs4.empty()) batch_host(reqs4, res4);
        std::vector<std::vector<uint8_t>> bone_bytes(n);
        for (size_t k = 0; k < map4.size() && k < res4.size(); k++)
            bone_bytes[map4[k].first] = std::move(res4[k].data);

        for (size_t i = 0; i < n; i++) {
            Entity& e = m_entities[i];
            if (!is_ptr(cfg[i]) || bone_bytes[i].empty()) continue;
            auto it = m_skel_defs.find(cfg[i]);
            if (it == m_skel_defs.end()) continue;
            const SkeletonDef& def = it->second;
            const auto& bb = bone_bytes[i];
            const size_t need = (size_t)def.count * def.bsize * 4;
            if (bb.size() < def.bsize * 4) continue;

            const float* root = have_angles[i] ? angles[i].data() : nullptr;
            Quatf W{ 0.f, 0.f, 0.f, 1.f };
            if (root) W = q_euler_zxy(root[3], root[4], root[5]);

            auto bone_M = [&](int b) -> Quatf {
                Quatf q;
                size_t off = (size_t)b * def.bsize + (size_t)def.mo;
                if ((off + 4) * 4 <= bb.size()) std::memcpy(&q, bb.data() + off * 4, 16);
                return q;
            };
            auto bone_len = [&](int b) -> float {
                float v = 0.f;
                size_t off = (size_t)b * def.bsize + (size_t)def.len;
                if ((off + 1) * 4 <= bb.size()) std::memcpy(&v, bb.data() + off * 4, 4);
                return v;
            };

            const float pelvis_y = e.position.y + 0.458f * e.height;
            std::vector<Vec3> tip((size_t)def.count, e.position);
            std::vector<Vec3> origin((size_t)def.count, e.position);
            std::vector<Quatf> qw((size_t)def.count);
            std::vector<int> seen((size_t)def.count, 0);

            int start = (def.root >= 0 && def.root < def.count) ? def.root : 0;
            tip[(size_t)start] = Vec3{ e.position.x, pelvis_y, e.position.z };
            origin[(size_t)start] = tip[(size_t)start];

            struct Job { int idx; int parent; };
            std::vector<Job> stack{ { start, -1 } };
            bool tips_ok = true;
            while (!stack.empty()) {
                Job j = stack.back(); stack.pop_back();
                if (j.idx < 0 || j.idx >= def.count || seen[(size_t)j.idx]) continue;
                seen[(size_t)j.idx] = 1;
                const Quatf local = bone_M(j.idx);
                const Quatf q = q_mul(j.parent >= 0 ? qw[(size_t)j.parent] : W, local);
                qw[(size_t)j.idx] = q;
                if (j.parent >= 0) {
                    const Vec3 d = q_up(q);
                    float l = bone_len(j.idx);
                    if (!(l > 0.f && l < 1.2f)) l = 0.f;
                    const Vec3 p = tip[(size_t)j.parent];
                    // Joint origin is where the parent bone ends; the tip is
                    // one bone further along. Skinned chams need the origin.
                    origin[(size_t)j.idx] = p;
                    tip[(size_t)j.idx] = Vec3{ p.x + d.x * l, p.y + d.y * l, p.z + d.z * l };
                    const float ddx = tip[(size_t)j.idx].x - e.position.x;
                    const float ddy = tip[(size_t)j.idx].y - e.position.y;
                    const float ddz = tip[(size_t)j.idx].z - e.position.z;
                    if (ddx * ddx + ddy * ddy + ddz * ddz > 9.f) tips_ok = false;
                }
                for (int k = 0; k < def.max_child; k++) {
                    int base = j.idx * def.max_child + k;
                    if (base >= (int)def.children.size()) break;
                    int c = def.children[(size_t)base];
                    if (c < 0) break;
                    if (c < def.count) stack.push_back({ c, j.idx });
                }
            }

            // Publish the renderer-style joint set so chams can animate any
            // character with a SkeletonModel, including the local player.
            uint32_t sok = 0, sqok = 0;
            for (int s = 0; s < 23; s++) {
                const int bi = kSkelStd[s];
                if (bi < 0 || bi >= def.count || !seen[(size_t)bi]) continue;
                const Vec3& t = origin[(size_t)bi];
                const float ddx = t.x - e.position.x;
                const float ddy = t.y - e.position.y;
                const float ddz = t.z - e.position.z;
                if (ddx * ddx + ddy * ddy + ddz * ddz > 9.f) continue;
                e.sb[s] = t;
                e.sb_q[s][0] = qw[(size_t)bi].x; e.sb_q[s][1] = qw[(size_t)bi].y;
                e.sb_q[s][2] = qw[(size_t)bi].z; e.sb_q[s][3] = qw[(size_t)bi].w;
                sok  |= (1u << s);
                sqok |= (1u << s);
            }
            if (sok) { e.sb_ok = sok; e.sb_q_ok = sqok; e.sb_src = 2; }

            int chain[6] = { start, def.sp2, def.sp3, def.neck, def.head1, def.head2 };
            bool ok = tips_ok;
            e.spine.clear();
            for (int k = 0; k < 6; k++) {
                int idx = chain[k];
                if (idx < 0 || idx >= def.count || !seen[(size_t)idx]) { ok = false; break; }
                e.spine.push_back(tip[(size_t)idx]);
            }
            if (ok) {
                const float h = e.height > 0.3f ? e.height : offsets::Vis::CharacterHeight;
                const float span = e.spine[5].y - e.spine[0].y;
                const float dx = e.spine[5].x - e.spine[0].x;
                const float dz = e.spine[5].z - e.spine[0].z;
                if (span < 0.34f * h || span > 0.95f * h) ok = false;
                if (dx * dx + dz * dz > 0.09f * h * h) ok = false;
            }
            e.has_skeleton = ok && e.spine.size() == 6;
            if (e.has_skeleton) {
                const Vec3& ht = e.spine.back();
                float dy = ht.y - e.position.y;
                float dh = sqrtf((ht.x - e.position.x) * (ht.x - e.position.x) +
                                 (ht.z - e.position.z) * (ht.z - e.position.z));
                if (dy > 0.9f && dy < 2.3f && dh < 1.5f && sane_pos(ht)) e.head = ht;
            }
        }

        for (size_t i = 0; i < n; i++) {
            Entity& e = m_entities[i];
            if (e.has_skeleton && e.spine.size() == 6) continue;
            build_spine_from_rot(e);
        }

        if (!m_view_by_id.empty()) {
            apply_reference_skeletons();
        } else {
            for (size_t i = 0; i < n; i++) {
                if (m_entities[i].sb_src == 1) { m_entities[i].sb_ok = 0; m_entities[i].sb_src = 0; }
            }
        }
    }

    static void build_spine_from_rot(Entity& e) {
        const float h = e.height > 0.3f ? e.height : offsets::Vis::CharacterHeight;

        Quatf q{ 0.f, 0.f, 0.f, 1.f };
        if (e.has_rot) q = q_euler_zxy(e.rot[3], e.rot[4], e.rot[5]);
        Vec3 up = e.has_rot ? q_up(q) : Vec3{ 0.f, 1.f, 0.f };
        if (!(up.y > 0.4f && up.y < 1.6f)) up = Vec3{ 0.f, 1.f, 0.f };
        float l = sqrtf(up.x * up.x + up.y * up.y + up.z * up.z);
        if (l > 1e-4f) { up.x /= l; up.y /= l; up.z /= l; }

        {
            const float hx = up.x, hz = up.z;
            const float hl = sqrtf(hx * hx + hz * hz);
            const float kMax = 0.18f;
            if (hl > kMax) {
                const float k = kMax / hl;
                up.x = hx * k;
                up.z = hz * k;
                const float l2 = sqrtf(up.x * up.x + up.y * up.y + up.z * up.z);
                if (l2 > 1e-4f) { up.x /= l2; up.y /= l2; up.z /= l2; }
            }
        }
        static const float frac[6] = { 0.47f, 0.58f, 0.69f, 0.79f, 0.88f, 0.97f };
        static const float seated[6] = { 0.28f, 0.38f, 0.48f, 0.58f, 0.67f, 0.76f };

        float yaw = e.has_rot ? e.rot[4] : 0.f;
        if (!std::isfinite(yaw) || std::fabs(yaw) > 6.3f) yaw = 0.f;
        const Vec3 fwd{ -sinf(yaw), 0.f, -cosf(yaw) };

        e.spine.clear();
        e.spine.reserve(6);
        for (int k = 0; k < 6; k++) {
            const float t = (e.in_vehicle ? seated[k] : frac[k]) * h;
            float fx = 0.f, fz = 0.f;
            if (e.in_vehicle && k >= 3) {
                const float lean = (float)(k - 2) * 0.02f * h;
                fx = fwd.x * lean;
                fz = fwd.z * lean;
            }
            e.spine.push_back(Vec3{ e.position.x + up.x * t + fx,
                                    e.position.y + up.y * t,
                                    e.position.z + up.z * t + fz });
        }
        e.has_skeleton = sane_pos(e.spine.back());
    }

    void apply_limbs() {
        for (auto& e : m_entities) {
            const float h = e.height > 0.3f ? e.height : offsets::Vis::CharacterHeight;
            float yaw = e.has_rot ? e.rot[4] : 0.f;

            if (!std::isfinite(yaw) || std::fabs(yaw) > 6.3f) yaw = 0.f;
            const Vec3 right{ cosf(yaw), 0.f, -sinf(yaw) };

            Vec3 pelvis, neck;
            if (e.has_skeleton && e.spine.size() == 6) {
                pelvis = e.spine[0];
                neck = e.spine[3];
            } else {
                pelvis = Vec3{ e.position.x, e.position.y + 0.47f * h, e.position.z };
                neck   = Vec3{ e.position.x, e.position.y + 0.80f * h, e.position.z };
            }
            const Vec3 ground{ e.position.x, e.position.y + 0.02f * h, e.position.z };
            const float sw = h * 0.135f;
            const float hw = h * 0.080f;

            auto lerp = [](const Vec3& a, const Vec3& b, float t) {
                return Vec3{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
            };

            const Vec3 sh_l{ neck.x - right.x * sw, neck.y - h * 0.06f, neck.z - right.z * sw };
            const Vec3 sh_r{ neck.x + right.x * sw, neck.y - h * 0.06f, neck.z + right.z * sw };

            const Vec3 fwd{ -sinf(yaw), 0.f, -cosf(yaw) };

            if (e.in_vehicle) {
                const float reach = 0.30f * h;
                const float drop = 0.10f * h;
                e.arm_l[0] = sh_l;
                e.arm_r[0] = sh_r;
                e.arm_l[2] = Vec3{ sh_l.x + fwd.x * reach - right.x * sw * 0.35f,
                                   sh_l.y - drop,
                                   sh_l.z + fwd.z * reach - right.z * sw * 0.35f };
                e.arm_r[2] = Vec3{ sh_r.x + fwd.x * reach + right.x * sw * 0.35f,
                                   sh_r.y - drop,
                                   sh_r.z + fwd.z * reach + right.z * sw * 0.35f };
                e.arm_l[1] = lerp(e.arm_l[0], e.arm_l[2], 0.5f);
                e.arm_l[1].y -= h * 0.03f;
                e.arm_r[1] = lerp(e.arm_r[0], e.arm_r[2], 0.5f);
                e.arm_r[1].y -= h * 0.03f;

                const float thigh = 0.30f * h;
                e.leg_l[0] = Vec3{ pelvis.x - right.x * hw, pelvis.y, pelvis.z - right.z * hw };
                e.leg_r[0] = Vec3{ pelvis.x + right.x * hw, pelvis.y, pelvis.z + right.z * hw };
                e.leg_l[1] = Vec3{ e.leg_l[0].x + fwd.x * thigh, e.leg_l[0].y, e.leg_l[0].z + fwd.z * thigh };
                e.leg_r[1] = Vec3{ e.leg_r[0].x + fwd.x * thigh, e.leg_r[0].y, e.leg_r[0].z + fwd.z * thigh };
                e.leg_l[2] = Vec3{ e.leg_l[1].x + fwd.x * 0.04f * h, pelvis.y - 0.24f * h, e.leg_l[1].z + fwd.z * 0.04f * h };
                e.leg_r[2] = Vec3{ e.leg_r[1].x + fwd.x * 0.04f * h, pelvis.y - 0.24f * h, e.leg_r[1].z + fwd.z * 0.04f * h };
                e.has_limbs = sane_pos(e.arm_l[2]) && sane_pos(e.leg_r[2]);
                continue;
            }

            const float hand_y = pelvis.y - h * 0.07f;
            e.arm_l[0] = sh_l;
            e.arm_l[2] = Vec3{ sh_l.x - right.x * sw * 0.20f, hand_y, sh_l.z - right.z * sw * 0.20f };
            e.arm_r[0] = sh_r;
            e.arm_r[2] = Vec3{ sh_r.x + right.x * sw * 0.20f, hand_y, sh_r.z + right.z * sw * 0.20f };

            e.arm_l[1] = lerp(e.arm_l[0], e.arm_l[2], 0.5f);
            e.arm_l[1].x -= right.x * sw * 0.14f;
            e.arm_l[1].z -= right.z * sw * 0.14f;
            e.arm_r[1] = lerp(e.arm_r[0], e.arm_r[2], 0.5f);
            e.arm_r[1].x += right.x * sw * 0.14f;
            e.arm_r[1].z += right.z * sw * 0.14f;

            e.leg_l[0] = Vec3{ pelvis.x - right.x * hw, pelvis.y, pelvis.z - right.z * hw };
            e.leg_r[0] = Vec3{ pelvis.x + right.x * hw, pelvis.y, pelvis.z + right.z * hw };
            e.leg_l[2] = Vec3{ ground.x - right.x * hw * 1.05f, ground.y, ground.z - right.z * hw * 1.05f };
            e.leg_r[2] = Vec3{ ground.x + right.x * hw * 1.05f, ground.y, ground.z + right.z * hw * 1.05f };
            e.leg_l[1] = lerp(e.leg_l[0], e.leg_l[2], 0.52f);
            e.leg_r[1] = lerp(e.leg_r[0], e.leg_r[2], 0.52f);

            e.has_limbs = sane_pos(e.arm_l[2]) && sane_pos(e.leg_r[2]);
        }
    }

private:
    struct Klasses {
        uint64_t game = 0;
        uint64_t game_model = 0;
        uint64_t battle_model = 0;
        uint64_t world_entities = 0;
        uint64_t battle_camera = 0;
        uint64_t battle_entities = 0;
        uint64_t battle_entities_updater = 0;
        uint64_t player_entity = 0;
        uint64_t battle_char = 0;
        uint64_t cin_core = 0;
        uint64_t cin_brain = 0;
        uint64_t unity_entry = 0;
    };

    struct CodeOff {
        uint64_t world_entities   = 0;
        uint64_t battle_camera    = 0;
        uint64_t battle_characters = 0;
        uint64_t battle_entities  = 0;
        uint64_t player           = 0;
        uint64_t health           = 0;
        uint64_t transform        = 0;
        uint64_t game_klass       = 0;
        uint64_t battle_klass     = 0;
    };

    uint64_t c_world()        const { return m_code.world_entities   ? m_code.world_entities   : offsets::Chain::BattleModel_WorldEntities; }
    uint64_t c_cam()          const { return m_code.battle_camera    ? m_code.battle_camera    : offsets::Chain::BattleModel_BattleCamera; }
    uint64_t c_chars()        const { return m_code.battle_characters ? m_code.battle_characters : offsets::Chain::WorldEntities_BattleChars; }
    uint64_t c_be_world()     const { return offsets::Chain::BattleEntities_WorldEntities; }
    uint64_t c_be()           const { return m_code.battle_entities  ? m_code.battle_entities  : offsets::Chain::BattleModel_BattleEntities; }
    uint64_t c_player()       const { return m_code.player           ? m_code.player           : offsets::Chain::BattleEntities_Player; }
    uint64_t c_health()       const { return m_code.health           ? m_code.health           : offsets::BattleCharacterPrivate::Health; }
    uint64_t c_transform()    const { return m_code.transform        ? m_code.transform        : offsets::BattleCharacter::Transform; }

    struct ReadReq { uint64_t addr = 0; uint32_t size = 0; };
    struct Range { uint64_t lo = 0, hi = 0; };
    struct Cam {
        Vec3 pos{}, fwd{}, right{}, up{};
        bool valid = false;
    };
    struct Section { char name[9]{}; uint32_t va = 0, vsz = 0; };

    static bool is_ptr(uint64_t p) {
        return p >= 0x10000ULL && p < 0x7F0000000000ULL && (p & 7) == 0;
    }
    static bool is_addr(uint64_t p) {
        return p >= 0x10000ULL && p < 0x7FFFFFFFFFFFULL;
    }

    static bool is_heap(uint64_t p) {
        return p >= 0x10000000ULL && p < 0x7F0000000000ULL && (p & 7) == 0;
    }
    static bool sane_pos(const Vec3& v) {
        auto ok = [](float f) { return std::isfinite(f) && std::fabs(f) < 200000.f; };
        return ok(v.x) && ok(v.y) && ok(v.z) && !(v.x == 0.f && v.y == 0.f && v.z == 0.f);
    }

    // Reads every car / traffic vehicle / helicopter in the world (not just the
    // ones a player is sitting in) and keeps their world transform so the ESP,
    // chams and paint renderer can draw them.  The dicts can be large in a busy
    // city, so the list is capped and refreshed every other tick.
    void scan_cars(uint64_t we) {
        if (!m_mem || !is_ptr(we)) { m_cars.clear(); m_cars_diag.clear(); return; }
        if (!m_cars.empty() && (m_tick & 1u)) return;
        m_cars_diag.clear();

        // Vehicles first: the traffic dict entry has the live transform, while
        // the CarModel entry with the same id carries the readable name.
        struct Table { uint64_t dict_off, xf_off; uint8_t kind; };
        const Table tables[3] = {
            { offsets::Chain::WorldEntities_Vehicles,    offsets::VehicleModel::Transform, 2 },
            { offsets::Chain::WorldEntities_Cars,        offsets::Car::Transform,         1 },
            { offsets::Chain::WorldEntities_Helicopters, offsets::Helicopter::Transform,  3 },
        };

        struct Raw {
            int id = 0, body = 0;
            uint8_t kind = 0;
            uint64_t model = 0, xf = 0, desc = 0;
            Vec3 com{}, bb_local{}, bb_size{};
        };
        static std::vector<Raw> raw;
        raw.clear();

        for (int ti = 0; ti < 3; ++ti) {
            std::unordered_map<int, uint64_t> dict;
            read_entity_dict(m_mem->read<uint64_t>(we + tables[ti].dict_off, 0), dict);
            for (const auto& kv : dict) {
                if (raw.size() >= 96) break;
                Raw r;
                r.id    = kv.first;
                r.kind  = tables[ti].kind;
                r.model = kv.second;
                raw.push_back(r);
            }
        }
        if (raw.empty()) { m_cars.clear(); return; }

        // id/body and the transform pointer live in the same 0xC0-byte window
        // for all three model types (CarModel's transform is at 0xC0).
        std::vector<ReadReq> reqs;
        reqs.reserve(raw.size());
        for (const auto& r : raw) reqs.push_back({ r.model + 0x10, 0xC0 });
        std::vector<drv::BatchResult> res;
        batch_host(reqs, res);

        for (size_t i = 0; i < raw.size() && i < res.size(); ++i) {
            const auto& d = res[i].data;
            if (d.size() < 0xB8) continue;
            std::memcpy(&raw[i].id,   d.data(),     4);   // Id     @ model+0x10
            std::memcpy(&raw[i].body, d.data() + 4, 4);   // BodyId @ model+0x14
            if (raw[i].body < 0 || raw[i].body > 1000000) continue;
            const size_t xo = (size_t)(tables[raw[i].kind == 1 ? 1 : raw[i].kind == 2 ? 0 : 2].xf_off - 0x10);
            if (xo + 8 > d.size()) continue;
            std::memcpy(&raw[i].xf, d.data() + xo, 8);
            if (raw[i].kind == 1) std::memcpy(&raw[i].desc, d.data() + (0x78 - 0x10), 8);
            if (raw[i].kind == 2 && d.size() >= 0xB0) {
                std::memcpy(&raw[i].bb_local, d.data() + (0xA8 - 0x10), 12);
                std::memcpy(&raw[i].bb_size,  d.data() + (0xB4 - 0x10), 12);
            }
        }

        // Resolve each CarDescription name once and key it by entity id, so the
        // live vehicle entry (which wins the dedupe) inherits the label.
        std::unordered_map<int, std::string> names_by_id;
        for (const auto& r : raw) {
            if (r.kind != 1 || !is_ptr(r.desc)) continue;
            auto it = m_car_names.find(r.desc);
            if (it == m_car_names.end()) {
                std::string nm;
                const uint64_t sp = m_mem->read<uint64_t>(r.desc + 0x10, 0);
                if (is_ptr(sp)) read_string(sp, nm);
                it = m_car_names.emplace(r.desc, nm).first;
            }
            if (!it->second.empty() && r.id != 0)
                names_by_id[r.id] = it->second;
        }

        reqs.clear();
        std::vector<size_t> xf_idx;
        std::unordered_set<int> used_ids;
        for (size_t i = 0; i < raw.size(); ++i) {
            if (!is_ptr(raw[i].xf)) continue;
            if (raw[i].id != 0 && !used_ids.insert(raw[i].id).second) continue;
            reqs.push_back({ raw[i].xf + offsets::VehicleTransform::PositionPrim, 8 });
            reqs.push_back({ raw[i].xf + offsets::VehicleTransform::OrientationPrim, 8 });
            reqs.push_back({ raw[i].xf + offsets::VehicleTransform::CenterOfMass, 12 });
            xf_idx.push_back(i);
        }
        res.clear();
        batch_host(reqs, res);

        struct Pending { size_t raw_i = 0; uint64_t pos_prim = 0, rot_prim = 0; Vec3 com{}; };
        static std::vector<Pending> pend;
        pend.clear();
        for (size_t k = 0; k < xf_idx.size(); ++k) {
            if (k * 3 + 2 >= res.size()) break;
            Pending p;
            p.raw_i = xf_idx[k];
            if (res[k * 3].data.size() >= 8)     std::memcpy(&p.pos_prim, res[k * 3].data.data(), 8);
            if (res[k * 3 + 1].data.size() >= 8) std::memcpy(&p.rot_prim, res[k * 3 + 1].data.data(), 8);
            if (res[k * 3 + 2].data.size() >= 12) std::memcpy(&p.com, res[k * 3 + 2].data.data(), 12);
            raw[p.raw_i].com = p.com;
            pend.push_back(p);
        }

        reqs.clear();
        std::vector<int> kinds;
        for (const auto& p : pend) {
            if (is_ptr(p.pos_prim)) reqs.push_back({ p.pos_prim + offsets::PrimitiveData::Value, 12 });
            if (is_ptr(p.rot_prim)) reqs.push_back({ p.rot_prim + offsets::PrimitiveData::Value, 16 });
            kinds.push_back((is_ptr(p.pos_prim) ? 1 : 0) | (is_ptr(p.rot_prim) ? 2 : 0));
        }
        res.clear();
        batch_host(reqs, res);

        static std::vector<WorldCar> next;
        next.clear();
        size_t ri = 0;
        for (size_t k = 0; k < pend.size(); ++k) {
            const auto& p = pend[k];
            WorldCar c;
            c.id    = raw[p.raw_i].id;
            c.body  = raw[p.raw_i].body;
            c.kind  = raw[p.raw_i].kind;
            c.model = raw[p.raw_i].model;
            c.desc  = raw[p.raw_i].desc;
            c.com   = p.com;
            c.has_rot = false;

            if (kinds[k] & 1) {
                if (res[ri].data.size() >= 12) std::memcpy(&c.pos, res[ri].data.data(), 12);
                ri++;
            }
            if (kinds[k] & 2) {
                if (res[ri].data.size() >= 16) {
                    float q[4];
                    std::memcpy(q, res[ri].data.data(), 16);
                    const float len2 = q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3];
                    if (std::isfinite(len2) && len2 > 0.25f && len2 < 4.f) {
                        const float inv = 1.f / std::sqrt(len2);
                        c.rot = Quatf{ q[0]*inv, q[1]*inv, q[2]*inv, q[3]*inv };
                        c.has_rot = true;
                    }
                }
                ri++;
            }
            if (!sane_pos(c.pos)) c.pos = c.com;
            if (!sane_pos(c.pos)) continue;

            if (c.kind == 3) {
                c.bb_min = Vec3{ -2.60f, 0.00f, -5.20f };
                c.bb_max = Vec3{  2.60f, 2.60f,  5.20f };
            } else if (c.kind == 2) {
                const Vec3 sz = raw[p.raw_i].bb_size;
                if (std::isfinite(sz.x) && std::isfinite(sz.y) && std::isfinite(sz.z) &&
                    sz.x > 0.5f && sz.x < 20.f && sz.y > 0.5f && sz.y < 20.f &&
                    sz.z > 0.5f && sz.z < 30.f) {
                    const Vec3 lc = raw[p.raw_i].bb_local;
                    c.bb_min = Vec3{ lc.x - sz.x * 0.5f, lc.y - sz.y * 0.5f, lc.z - sz.z * 0.5f };
                    c.bb_max = Vec3{ lc.x + sz.x * 0.5f, lc.y + sz.y * 0.5f, lc.z + sz.z * 0.5f };
                }
            }

            // The live entry usually comes from the traffic dict (no
            // CarDescription), so the label resolved from the CarModel twin is
            // looked up by entity id.
            if (c.id != 0) {
                auto nit = names_by_id.find(c.id);
                if (nit != names_by_id.end())
                    std::snprintf(c.name, sizeof(c.name), "%s", nit->second.c_str());
            }
            if (!c.name[0] && c.kind == 1 && is_ptr(c.desc)) {
                auto it = m_car_names.find(c.desc);
                if (it == m_car_names.end()) {
                    std::string nm;
                    const uint64_t sp = m_mem->read<uint64_t>(c.desc + 0x10, 0);
                    if (is_ptr(sp)) read_string(sp, nm);
                    it = m_car_names.emplace(c.desc, nm).first;
                }
                if (!it->second.empty())
                    std::snprintf(c.name, sizeof(c.name), "%s", it->second.c_str());
            }

            c.occupied = false;
            for (const auto& e : m_entities) {
                if (e.vehicle_id == c.id) { c.occupied = true; break; }
            }
            c.local = (c.id == m_res.local_vehicle_id) ||
                      (m_res.local_vehicle_id > 0 && c.id == m_res.local_vehicle_id);
            c.seen = m_tick;
            next.push_back(c);
        }

        m_cars.swap(next);

        {
            std::ostringstream o;
            int shown = 0;
            for (size_t i = 0; i < m_cars.size(); ++i) {
                const auto& c = m_cars[i];
                if (shown++ >= 8) break;
                o << (shown > 1 ? " " : "") << c.id << ":" << c.body << ":" << (int)c.kind
                  << "@" << std::fixed << std::setprecision(1) << c.pos.x << "," << c.pos.y
                  << "," << c.pos.z << (c.has_rot ? "R" : "-");
                if (c.kind != 3) {
                    o << " bb" << std::setprecision(2) << c.bb_min.x << "," << c.bb_min.y << ","
                      << c.bb_min.z << ".." << c.bb_max.x << "," << c.bb_max.y << "," << c.bb_max.z;
                }
                if (c.name[0]) o << "=\"" << c.name << "\"";
            }
            m_cars_diag = o.str();
        }
    }

    // Loot bags come out of WorldEntitiesModel._loots as an id -> LootModel
    // dict. LootModel.Transform is a TransformModel holding one primitive per
    // axis, so the read is: dict -> model -> transform -> 3 primitives -> float.
    void scan_loot(uint64_t we) {
        if (!m_mem || !is_ptr(we)) { m_loot.clear(); m_loot_diag.clear(); return; }
        if (!m_loot.empty() && (m_tick & 1u)) return;

        std::unordered_map<int, uint64_t> dict;
        read_entity_dict(m_mem->read<uint64_t>(we + offsets::Chain::WorldEntities_Loots, 0), dict);
        if (dict.empty()) { m_loot.clear(); m_loot_diag = "no loot dict"; return; }

        struct Pending { int id = 0; uint64_t model = 0, xf = 0; int role = 0; };
        static std::vector<Pending> pend;
        static std::vector<ReadReq> reqs;
        static std::vector<drv::BatchResult> res;
        pend.clear(); reqs.clear(); res.clear();

        for (const auto& kv : dict) {
            if (pend.size() >= 160) break;
            Pending p; p.id = kv.first; p.model = kv.second;
            pend.push_back(p);
        }
        for (const auto& p : pend) reqs.push_back({ p.model + offsets::LootModel::Id, 0x18 });
        batch_host(reqs, res);
        for (size_t i = 0; i < pend.size() && i < res.size(); ++i) {
            const auto& d = res[i].data;
            if (d.size() < 0x18) continue;
            int id = 0; std::memcpy(&id, d.data(), 4);
            uint64_t xf = 0; std::memcpy(&xf, d.data() + (offsets::LootModel::Transform - offsets::LootModel::Id), 8);
            if (id != 0) pend[i].id = id;
            pend[i].xf = xf;
        }

        // TransformModel -> one primitive pointer per axis.
        reqs.clear(); res.clear();
        std::vector<size_t> axis_idx;
        for (size_t i = 0; i < pend.size(); ++i) {
            if (!is_ptr(pend[i].xf)) continue;
            reqs.push_back({ pend[i].xf + offsets::TransformModel::X, 8 });
            reqs.push_back({ pend[i].xf + offsets::TransformModel::Y, 8 });
            reqs.push_back({ pend[i].xf + offsets::TransformModel::Z, 8 });
            axis_idx.push_back(i);
        }
        if (axis_idx.empty()) { m_loot.clear(); m_loot_diag = "no transforms"; return; }
        batch_host(reqs, res);

        struct Axes { uint64_t x = 0, y = 0, z = 0; };
        static std::vector<Axes> axes;
        axes.assign(pend.size(), Axes{});
        for (size_t k = 0; k < axis_idx.size(); ++k) {
            if (k * 3 + 2 >= res.size()) break;
            Axes a;
            if (res[k * 3].data.size() >= 8)     std::memcpy(&a.x, res[k * 3].data.data(), 8);
            if (res[k * 3 + 1].data.size() >= 8) std::memcpy(&a.y, res[k * 3 + 1].data.data(), 8);
            if (res[k * 3 + 2].data.size() >= 8) std::memcpy(&a.z, res[k * 3 + 2].data.data(), 8);
            axes[axis_idx[k]] = a;
        }

        reqs.clear(); res.clear();
        std::vector<size_t> prim_idx;
        std::vector<uint8_t> which;
        for (size_t i = 0; i < pend.size(); ++i) {
            const Axes& a = axes[i];
            if (is_ptr(a.x)) { reqs.push_back({ a.x + offsets::PrimitiveData::Value, 4 }); prim_idx.push_back(i); which.push_back(0); }
            if (is_ptr(a.y)) { reqs.push_back({ a.y + offsets::PrimitiveData::Value, 4 }); prim_idx.push_back(i); which.push_back(1); }
            if (is_ptr(a.z)) { reqs.push_back({ a.z + offsets::PrimitiveData::Value, 4 }); prim_idx.push_back(i); which.push_back(2); }
        }
        batch_host(reqs, res);

        static std::vector<WorldLoot> next;
        next.clear();
        std::vector<float> vals(pend.size() * 3, 0.f);
        std::vector<uint8_t> got(pend.size(), 0);
        for (size_t k = 0; k < prim_idx.size() && k < res.size(); ++k) {
            if (res[k].data.size() < 4) continue;
            float v = 0.f; std::memcpy(&v, res[k].data.data(), 4);
            if (!std::isfinite(v) || std::fabs(v) > 200000.f) continue;
            vals[prim_idx[k] * 3 + which[k]] = v;
            got[prim_idx[k]] |= (uint8_t)(1u << which[k]);
        }
        for (size_t i = 0; i < pend.size(); ++i) {
            if (got[i] != 7) continue;
            WorldLoot l;
            l.id = pend[i].id;
            l.model = pend[i].model;
            l.role = pend[i].role;
            l.pos = Vec3{ vals[i * 3], vals[i * 3 + 1], vals[i * 3 + 2] };
            if (!sane_pos(l.pos)) continue;
            l.has_pos = true;
            l.seen = m_tick;
            next.push_back(l);
        }
        m_loot.swap(next);

        {
            std::ostringstream o;
            int shown = 0;
            for (const auto& l : m_loot) {
                if (shown++ >= 6) break;
                o << (shown > 1 ? " " : "") << l.id << ":" << l.role << "@"
                  << std::fixed << std::setprecision(1) << l.pos.x << "," << l.pos.y << "," << l.pos.z;
            }
            o << " n=" << m_loot.size();
            m_loot_diag = o.str();
        }
    }

    size_t read_entity_dict(uint64_t dict, std::unordered_map<int, uint64_t>& out) const {
        if (!m_mem || !is_ptr(dict)) return 0;
        uint64_t entries = m_mem->read<uint64_t>(dict + offsets::Dict::Entries, 0);
        int count = m_mem->read<int>(dict + offsets::Dict::Count, 0);
        if (!is_ptr(entries) || count <= 0 || count > 1024) return 0;
        uint32_t cap = m_mem->read<uint32_t>(entries + 0x18, 0);
        int n = count;
        if (cap && n > (int)cap) n = (int)cap;
        if (n <= 0) return 0;
        std::vector<uint8_t> raw((size_t)n * offsets::Dict::EntrySize);
        if (!m_mem->readBuf(entries + 0x20, raw.data(), raw.size())) return 0;
        size_t added = 0;
        for (int i = 0; i < n; i++) {
            const uint8_t* e = raw.data() + (size_t)i * offsets::Dict::EntrySize;
            int32_t key = 0;
            uint64_t val = 0;
            std::memcpy(&key, e + offsets::Dict::EntryKey, 4);
            std::memcpy(&val, e + offsets::Dict::EntryValue, 8);
            if (key <= 0 || !is_ptr(val)) continue;
            if (out.emplace(key, val).second) added++;
        }
        return added;
    }

    // Replicated squad health lives in PlayerPartyData -> BattlePartyMembersData.
    // BattleCharacterPrivateData is only populated for the local character, so
    // this is the only live remote HP source exposed by the SDK dump.
    size_t read_party_health(std::unordered_map<int, int>& out) {
        out.clear();
        m_party_diag.clear();
        if (!m_mem || !is_ptr(m_res.battle_model)) return 0;

        uint64_t dm = m_mem->read<uint64_t>(m_res.battle_model + 0xA0, 0);
        uint64_t ppm = is_ptr(dm) ? m_mem->read<uint64_t>(dm + 0x50, 0) : 0;
        uint64_t pdata = is_ptr(ppm) ? m_mem->read<uint64_t>(ppm + 0x38, 0) : 0;
        uint64_t members = is_ptr(pdata) ? m_mem->read<uint64_t>(pdata + 0x30, 0) : 0;
        if (!is_ptr(members)) return 0;

        std::string mn;
        if (class_name(members, mn) && !mn.empty() && mn != "BattlePartyMembersData") return 0;

        // BattlePartyMembersData keeps two ReadOnlyEnum caches: +0x10 keys,
        // +0x18 BattlePartyMemberData values. Each cache is a List<T> whose
        // backing array pointer is at +0x10 and length at +0x18.
        uint64_t values = m_mem->read<uint64_t>(members + 0x18, 0);
        int count = is_ptr(values) ? m_mem->read<int>(values + 0x18, 0) : 0;
        uint64_t arr = is_ptr(values) ? m_mem->read<uint64_t>(values + 0x10, 0) : 0;
        uint32_t cap = is_ptr(arr) ? m_mem->read<uint32_t>(arr + 0x18, 0) : 0;
        int n = (count > 0 && count <= 64) ? count : 0;
        if (cap && n > (int)cap) n = (int)cap;
        m_party_diag = "n=" + std::to_string(n);
        if (!is_ptr(arr) || n <= 0) return 0;

        int good = 0;
        for (int i = 0; i < n; i++) {
            uint64_t item = m_mem->read<uint64_t>(arr + 0x20 + (uint64_t)i * 8, 0);
            if (!is_ptr(item)) continue;
            uint64_t ep = m_mem->read<uint64_t>(item + offsets::PartyMember::EntityId, 0);
            uint64_t hpprim = m_mem->read<uint64_t>(item + offsets::PartyMember::Health, 0);
            int eid = is_ptr(ep) ? m_mem->read<int>(ep + offsets::PrimitiveData::Value, -1) : -1;
            int hp = is_ptr(hpprim) ? m_mem->read<int>(hpprim + offsets::PrimitiveData::Value, -1) : -1;
            if (eid <= 0 || hp < 0 || hp > 10000) continue;
            out[eid] = hp;
            good++;
        }
        m_party_diag += " good=" + std::to_string(good);
        return (size_t)good;
    }

    uint64_t resolve_readonly_dict(uint64_t wrapper) const {
        if (!m_mem || !is_ptr(wrapper)) return 0;

        for (uint64_t off : { offsets::ReadOnlyDict::Dictionary, (uint64_t)0x18, (uint64_t)0x0 }) {
            uint64_t inner = (off == 0) ? wrapper : m_mem->read<uint64_t>(wrapper + off, 0);
            if (!is_ptr(inner)) continue;
            uint64_t entries = m_mem->read<uint64_t>(inner + offsets::Dict::Entries, 0);
            int count = m_mem->read<int>(inner + offsets::Dict::Count, 0);
            if (!is_ptr(entries) || count < 0 || count > 4096) continue;
            uint32_t cap = m_mem->read<uint32_t>(entries + 0x18, 0);
            if (!cap || cap > 65536 || (uint32_t)count > cap) continue;
            return inner;
        }
        return 0;
    }

    void batch_host(const std::vector<ReadReq>& reqs, std::vector<drv::BatchResult>& out) const {
        out.assign(reqs.size(), drv::BatchResult{});
        if (!m_mem || !m_mem->driver()) return;
        const auto bts = std::chrono::steady_clock::now();
        size_t io_calls = 0, io_entries = 0;
        size_t i = 0;
        while (i < reqs.size()) {
            if (!reqs[i].addr || reqs[i].size == 0 || reqs[i].size > 4096) { i++; continue; }

            std::vector<BatchReadEntry> entries;
            size_t bytes = 0;
            while (i + entries.size() < reqs.size() &&
                   entries.size() < (size_t)shm::maxBatch) {
                const ReadReq& r = reqs[i + entries.size()];
                if (!r.addr || r.size == 0 || r.size > 4096) break;
                if (bytes + r.size > 0x7000) break;
                BatchReadEntry e{};
                e.address = r.addr;
                e.size = r.size;
                entries.push_back(e);
                bytes += r.size;
            }
            if (entries.empty()) { i++; continue; }

            std::vector<drv::BatchResult> rs;
            if (m_mem->driver()->batchRead(m_mem->pid(), entries, rs)) {
                for (size_t k = 0; k < rs.size() && k < entries.size(); k++)
                    out[i + k] = rs[k];
            }
            io_calls++;
            io_entries += entries.size();
            i += entries.size();
        }
        const auto bte = std::chrono::steady_clock::now();
        m_bh_ms += std::chrono::duration<double, std::milli>(bte - bts).count();
        m_bh_n += io_calls;
        m_bh_e += io_entries;
    }

    bool read_sections(std::vector<Section>& out, uint32_t* image_size = nullptr) const {
        out.clear();
        if (image_size) *image_size = 0;
        uint8_t hdr[0x1000]{};
        if (!m_mem->readBuf(m_res.game_assembly_base, hdr, sizeof(hdr))) return false;
        auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(hdr);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        uint32_t nt_off = (uint32_t)dos->e_lfanew;
        if (nt_off + 0x108 > sizeof(hdr)) return false;
        auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(hdr + nt_off);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
        if (image_size) *image_size = nt->OptionalHeader.SizeOfImage;
        auto sec = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
            Section s{};
            std::memcpy(s.name, sec[i].Name, 8);
            s.va = sec[i].VirtualAddress;
            s.vsz = sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData;
            out.push_back(s);
        }
        return !out.empty();
    }

    bool scan_code_layout(const std::vector<Section>&) {
        m_code = {};
        m_code_diag.clear();
        const uint64_t ga = m_res.game_assembly_base;
        if (!m_mem || !ga) { m_code_diag = "no memory"; return false; }

        // Getters live in the ~100 MB `il2cpp` section and the driver moves
        // 4 KB per exchange, so a whole-section AOB scan would stall the game
        // for minutes.  The RVA comes from the generated offset table instead;
        // only 8 bytes are read per getter.  Guard on `mov rax,[rcx+disp]; ret`
        // so a stale RVA falls back to the static field offset rather than
        // silently reading a different field.
        std::string note;
        auto getter = [&](const char* tag, uint64_t rva, uint8_t op2, int width) -> uint64_t {
            uint8_t b[8]{};
            if (!m_mem->readBuf(ga + rva, b, sizeof(b))) {
                note += std::string(" ") + tag + "=rd-fail";
                return 0;
            }
            if (b[0] != 0x48 || b[1] != 0x8B || b[2] != op2 || b[7] != 0xC3) {
                char tmp[64];
                std::snprintf(tmp, sizeof(tmp), " %s=%02X%02X%02X..%02X", tag, b[0], b[1], b[2], b[7]);
                note += tmp;
                return 0;
            }
            if (width == 4) {
                int32_t d = 0;
                std::memcpy(&d, b + 3, 4);
                return (uint64_t)(int64_t)d;
            }
            return (uint64_t)(int64_t)(int8_t)b[3];
        };

        m_code.world_entities    = getter("we",   offsets::Getter::WorldEntitiesModel,    0x81, 4);
        m_code.battle_camera     = getter("cam",  offsets::Getter::BattleCameraModel,     0x81, 4);
        m_code.battle_characters = getter("chars", offsets::Getter::BattleCharacters,     0x81, 4);
        m_code.battle_entities   = getter("be",   offsets::Getter::BattleEntitiesModel,  0x81, 4);
        m_code.player            = getter("ply",  offsets::Getter::BattleEntitiesPlayer, 0x81, 4);
        m_code.health            = getter("hp",   offsets::Getter::BattleCharacterHealth, 0x81, 4);
        m_code.transform         = getter("xf",   offsets::Getter::BattleCharacterTransform, 0x41, 1);

        // game_klass / battle_klass stay 0 on purpose.  find_classes() already
        // finds them by scanning .data for class-name pointers; that path does
        // not need a code scan and is what the live probe has been using.
        std::ostringstream o;
        o << "code ga=" << std::hex << ga << note << std::dec
          << " we=" << std::hex << m_code.world_entities
          << " cam=" << m_code.battle_camera
          << " chars=" << m_code.battle_characters
          << " be=" << m_code.battle_entities
          << " player=" << m_code.player
          << " hp=" << m_code.health
          << " xf=" << m_code.transform
          << " kgame=" << m_code.game_klass
          << " kbm=" << m_code.battle_klass;
        m_code_diag = o.str();
        return true;
    }

    bool find_classes() {
        m_game_class_hits.clear();
        m_game_klass_confirmed.clear();
        std::vector<Section> secs;
        uint32_t image_size = 0;
        if (!read_sections(secs, &image_size)) { m_err = "PE headers unreadable"; return false; }

        scan_code_layout(secs);

        const Section* data = nullptr;
        for (auto& s : secs) if (!std::strcmp(s.name, ".data")) data = &s;
        if (!data) {
            for (auto& s : secs) if (!data || s.vsz > data->vsz) data = &s;
        }
        if (!data || !data->vsz) { m_err = "no .data section"; return false; }

        const uint64_t ga = m_res.game_assembly_base;
        const uint64_t img_lo = ga;
        const uint64_t img_hi = ga + (image_size ? image_size : 0x10000000u);

        std::vector<uint64_t> cands;
        std::vector<uint64_t> anchors;
        std::vector<uint8_t> buf(0x1000, 0);
        const uint32_t chunk = 0x1000;
        for (uint64_t off = 0; off < data->vsz; off += chunk) {
            uint32_t want = (uint32_t)std::min<uint64_t>(chunk, data->vsz - off);
            if (!m_mem->readBuf(m_res.game_assembly_base + data->va + off, buf.data(), want))
                continue;
            for (uint32_t i = 0; i + 8 <= want; i += 8) {
                uint64_t v = 0;
                std::memcpy(&v, buf.data() + i, 8);

                if (!is_heap(v)) continue;
                if (v >= img_lo && v < img_hi) continue;
                cands.push_back(v);
                if ((v & 0xffff) == 0) anchors.push_back(v);
            }
        }

        if (m_code.game_klass)   cands.push_back(m_code.game_klass);
        if (m_code.battle_klass) cands.push_back(m_code.battle_klass);

        std::sort(cands.begin(), cands.end());
        cands.erase(std::unique(cands.begin(), cands.end()), cands.end());
        std::sort(anchors.begin(), anchors.end());
        anchors.erase(std::unique(anchors.begin(), anchors.end()), anchors.end());
        m_anchor_seeds = anchors;

        if (cands.empty()) { m_err = "no class candidates"; return false; }

        std::vector<std::string> names(cands.size());
        {
            std::vector<ReadReq> reqs;
            reqs.reserve(cands.size());
            for (uint64_t c : cands) reqs.push_back({ c + offsets::Il2Cpp::Class_Name, 8 });
            std::vector<drv::BatchResult> rs;
            batch_host(reqs, rs);
            std::vector<size_t> idx;
            std::vector<ReadReq> reqs2;
            for (size_t i = 0; i < rs.size() && i < cands.size(); i++) {
                if (rs[i].data.size() < 8) continue;
                uint64_t p = 0;
                std::memcpy(&p, rs[i].data.data(), 8);
                if (!is_addr(p)) continue;
                idx.push_back(i);
                reqs2.push_back({ p, 64 });
            }
            std::vector<drv::BatchResult> rs2;
            batch_host(reqs2, rs2);
            for (size_t k = 0; k < rs2.size() && k < idx.size(); k++) {
                const auto& r = rs2[k];
                if (r.data.empty()) continue;
                const char* s = reinterpret_cast<const char*>(r.data.data());
                size_t n = 0;
                while (n < r.data.size() && s[n]) n++;
                if (!n) continue;
                bool ascii = true;
                for (size_t j = 0; j < n; j++) {
                    unsigned char c = (unsigned char)s[j];
                    if (c < 0x20 || c > 0x7e) { ascii = false; break; }
                }
                if (!ascii) continue;
                names[idx[k]].assign(s, n);
            }
        }

        m_class_table.clear();
        m_class_table.reserve(names.size());
        size_t named = 0;
        for (size_t i = 0; i < names.size(); i++)
            if (!names[i].empty()) { m_class_table.push_back({ names[i], cands[i] }); ++named; }
        {
            std::ostringstream o;
            o << "cands=" << cands.size() << " named=" << named
              << " anchors=" << anchors.size();
            m_class_diag = o.str();
        }

        auto pick = [&](const char* want, const char* want_ns) -> uint64_t {
            std::vector<uint64_t> hits;
            for (size_t i = 0; i < names.size(); i++)
                if (names[i] == want) hits.push_back(cands[i]);
            if (hits.empty()) return 0;
            if (hits.size() == 1) return hits[0];

            std::vector<ReadReq> rq;
            rq.reserve(hits.size());
            for (uint64_t h : hits) rq.push_back({ h + offsets::Il2Cpp::Class_Namespace, 8 });
            std::vector<drv::BatchResult> rs;
            batch_host(rq, rs);
            std::vector<uint64_t> nsp(hits.size(), 0);
            for (size_t i = 0; i < rs.size() && i < hits.size(); i++) {
                if (rs[i].data.size() < 8) continue;
                uint64_t p = 0;
                std::memcpy(&p, rs[i].data.data(), 8);
                if (is_addr(p)) nsp[i] = p;
            }
            std::vector<ReadReq> rq2;
            std::vector<size_t> idx;
            for (size_t i = 0; i < nsp.size(); i++) {
                if (!nsp[i]) continue;
                idx.push_back(i);
                rq2.push_back({ nsp[i], 64 });
            }
            std::vector<drv::BatchResult> rs2;
            batch_host(rq2, rs2);
            for (size_t k = 0; k < rs2.size() && k < idx.size(); k++) {
                const auto& r = rs2[k];
                if (r.data.empty()) continue;
                const char* s = reinterpret_cast<const char*>(r.data.data());
                size_t n = 0;
                while (n < r.data.size() && s[n]) n++;
                if (std::string(s, n) == want_ns) return hits[idx[k]];
            }
            return hits[0];
        };

        m_klass.game            = pick("Game", "Game");
        m_klass.game_model      = pick("GameModel", "Game");
        m_klass.battle_model    = pick("BattleModel", "Game.Battle");
        m_klass.world_entities  = pick("WorldEntitiesModel", "Models.Models.WorldEntities");
        m_klass.battle_camera   = pick("BattleCameraModel", "Game.Battle.Entities.Player.Camera");
        m_klass.battle_entities = pick("BattleEntitiesModel", "Game.Battle");
        m_klass.battle_entities_updater = pick("BattleEntitiesUpdater", "Game.Battle");
        m_klass.player_entity   = pick("PlayerEntityModel", "Game.Battle.EntityModel.Player");
        m_klass.battle_char     = pick("BattleCharacterModel", "Models.Models.BattleCharacter");
        m_klass.cin_core        = pick("CinemachineCore", "Cinemachine");
        m_klass.cin_brain       = pick("CinemachineBrain", "Cinemachine");
        m_klass.unity_entry     = pick("UnityEntry", "Start");

        for (size_t i = 0; i < names.size(); i++)
            if (names[i] == "Game") m_game_class_hits.push_back(cands[i]);

        if (!m_klass.game && !m_klass.unity_entry) {
            std::string miss;
            auto need = [&](uint64_t k, const char* n) {
                if (k) return;
                if (!miss.empty()) miss += ",";
                miss += n;
            };
            need(m_klass.game,        "Game");
            need(m_klass.unity_entry, "UnityEntry");
            m_err = "required classes not found [" + m_class_diag + " missing:" + miss + "]";
            return false;
        }
        return true;
    }

    bool page_live(uint64_t addr) const {
        static thread_local std::vector<uint8_t> page(0x1000);
        return m_mem->readBuf(addr & ~0xfffULL, page.data(), page.size());
    }

    void discover_extent(uint64_t anchor, uint64_t& lo, uint64_t& hi) const {
        lo = hi = 0;
        uint64_t start = anchor & ~0xfffULL;
        if (!page_live(start)) return;

        uint64_t good = start, bad = 0, step = 0x1000;
        for (int it = 0; it < 40; it++) {
            if (good < step + 0x20000ULL) break;
            uint64_t t = good - step;
            if (!page_live(t)) { bad = t; break; }
            good = t;
            step <<= 1;
        }
        if (bad) {
            uint64_t b = bad, g = good;
            while (g - b > 0x1000) {
                uint64_t mid = ((b + g) / 2) & ~0xfffULL;
                if (mid <= b || mid >= g) break;
                if (page_live(mid)) g = mid; else b = mid;
            }
            good = g;
        }
        lo = good;

        good = start + 0x1000;
        bad = 0;
        step = 0x1000;
        for (int it = 0; it < 40; it++) {
            uint64_t t = good + step;
            if (t < good) break;
            if (!page_live(t)) { bad = t; break; }
            good = t;
            step <<= 1;
        }
        if (bad) {
            uint64_t b = bad, g = good;
            while (b - g > 0x1000) {
                uint64_t mid = ((b + g) / 2) & ~0xfffULL;
                if (mid <= g || mid >= b) break;
                if (page_live(mid)) g = mid; else b = mid;
            }
            good = g;
        }
        hi = good + 0x1000;
    }

    void discover_heap_ranges() {
        m_ranges.clear();
        std::vector<uint64_t> anchors = m_anchor_seeds;
        for (uint64_t k : { m_klass.game, m_klass.game_model, m_klass.battle_model,
                            m_klass.world_entities, m_klass.battle_camera,
                            m_klass.battle_entities, m_klass.player_entity,
                            m_klass.battle_char, m_klass.cin_core, m_klass.cin_brain }) {
            if (!is_addr(k)) continue;
            uint64_t st = m_mem->read<uint64_t>(k + offsets::Il2Cpp::Class_StaticFields, 0);
            if (is_heap(st)) anchors.push_back(st);
        }
        std::sort(anchors.begin(), anchors.end());
        anchors.erase(std::unique(anchors.begin(), anchors.end()), anchors.end());
        if (anchors.size() > 4096) anchors.resize(4096);

        auto inside = [&](uint64_t a) {
            for (const auto& r : m_ranges)
                if (a >= r.lo && a < r.hi) return true;
            return false;
        };

        for (uint64_t a : anchors) {
            if (!is_heap(a) || inside(a)) continue;
            uint64_t lo = 0, hi = 0;
            discover_extent(a, lo, hi);
            if (!lo || hi <= lo || hi - lo > 0x80000000ULL) continue;
            m_ranges.push_back({ lo, hi });
        }

        std::sort(m_ranges.begin(), m_ranges.end(),
                  [](const Range& a, const Range& b) { return a.lo < b.lo; });
        std::vector<Range> merged;
        for (const auto& r : m_ranges) {
            if (!merged.empty() && r.lo <= merged.back().hi)
                merged.back().hi = std::max(merged.back().hi, r.hi);
            else
                merged.push_back(r);
        }
        m_ranges.swap(merged);

        std::sort(m_ranges.begin(), m_ranges.end(),
                  [](const Range& a, const Range& b) { return (a.hi - a.lo) < (b.hi - b.lo); });
    }

    bool obj_is_class(uint64_t obj, const char* want) const {
        std::string n;
        return klass_name(obj, n) && n == want;
    }

    bool validate_game(uint64_t obj) const {
        if (!is_ptr(obj)) return false;

        return validate_game_chain(obj);
    }

    bool validate_game_chain(uint64_t g) const {
        if (!is_ptr(g)) return false;
        const uint64_t gm = m_mem->read<uint64_t>(g + offsets::Chain::Game_GameModel, 0);
        if (!is_ptr(gm)) return false;
        const uint64_t bm = m_mem->read<uint64_t>(gm + offsets::Chain::GameModel_BattleModel, 0);
        if (!is_ptr(bm) || !obj_is_class(bm, "BattleModel")) return false;
        const uint64_t be = m_mem->read<uint64_t>(bm + c_be(), 0);
        if (!is_ptr(be) || !obj_is_class(be, "BattleEntitiesModel")) return false;

        const uint64_t we1 = m_mem->read<uint64_t>(be + offsets::Chain::BattleEntities_WorldEntities, 0);
        const uint64_t we2 = m_mem->read<uint64_t>(bm + c_world(), 0);
        const uint64_t we = is_ptr(we1) ? we1 : we2;
        return is_ptr(we) && obj_is_class(we, "WorldEntitiesModel");
    }

    uint64_t find_game_via_statics() {
        if (m_klass.unity_entry) {
            const uint64_t st = m_mem->read<uint64_t>(
                m_klass.unity_entry + offsets::Il2Cpp::Class_StaticFields, 0);
            if (is_ptr(st)) {
                const uint64_t g = m_mem->read<uint64_t>(st + offsets::Chain::UnityEntry_Game, 0);
                if (is_ptr(g) && (validate_game_chain(g) || validate_game(g))) return g;
            }
        }
        if (m_class_table.empty()) return 0;

        std::vector<ReadReq> rq;
        rq.reserve(m_class_table.size());
        for (const auto& kv : m_class_table)
            rq.push_back({ kv.second + offsets::Il2Cpp::Class_StaticFields, 8 });
        std::vector<drv::BatchResult> rs;
        batch_host(rq, rs);

        std::vector<uint64_t> blocks;
        blocks.reserve(rs.size());
        for (const auto& r : rs) {
            if (r.data.size() < 8) continue;
            uint64_t p = 0;
            std::memcpy(&p, r.data.data(), 8);
            if (is_ptr(p)) blocks.push_back(p);
        }
        std::sort(blocks.begin(), blocks.end());
        blocks.erase(std::unique(blocks.begin(), blocks.end()), blocks.end());
        if (blocks.empty()) return 0;

        std::vector<ReadReq> rq2;
        rq2.reserve(blocks.size());
        for (uint64_t b : blocks) rq2.push_back({ b, 0x800 });
        std::vector<drv::BatchResult> rs2;
        batch_host(rq2, rs2);

        std::vector<uint64_t> objs;
        {
            size_t cap = 0;
            for (const auto& r : rs2) cap += r.data.size() / 8;
            objs.reserve(cap);
        }
        for (const auto& r : rs2) {
            for (size_t i = 0; i + 8 <= r.data.size(); i += 8) {
                uint64_t p = 0;
                std::memcpy(&p, r.data.data() + i, 8);
                if (is_heap(p)) objs.push_back(p);
            }
        }
        std::sort(objs.begin(), objs.end());
        objs.erase(std::unique(objs.begin(), objs.end()), objs.end());
        if (objs.empty()) return 0;

        auto read_field = [&](const std::vector<uint64_t>& bases, uint64_t field) {
            std::vector<uint64_t> out(bases.size(), 0);
            std::vector<ReadReq> q;
            q.reserve(bases.size());
            for (uint64_t a : bases) q.push_back({ a + field, 8 });
            std::vector<drv::BatchResult> r;
            batch_host(q, r);
            for (size_t i = 0; i < r.size() && i < bases.size(); i++) {
                if (r[i].data.size() < 8) continue;
                uint64_t p = 0;
                std::memcpy(&p, r[i].data.data(), 8);
                if (is_heap(p)) out[i] = p;
            }
            return out;
        };
        auto confirm = [&](uint64_t obj) -> uint64_t {
            uint64_t k = m_mem->read<uint64_t>(obj, 0);
            if (is_ptr(k) &&
                std::find(m_game_klass_confirmed.begin(), m_game_klass_confirmed.end(), k) ==
                    m_game_klass_confirmed.end()) {
                m_game_klass_confirmed.push_back(k);
            }
            return obj;
        };

        std::vector<uint64_t> gm = read_field(objs, offsets::Chain::Game_GameModel);
        std::vector<size_t> i1;
        for (size_t i = 0; i < gm.size(); i++) if (gm[i]) i1.push_back(i);
        if (i1.empty()) return 0;

        std::vector<uint64_t> gm1, obj1;
        gm1.reserve(i1.size()); obj1.reserve(i1.size());
        for (size_t i : i1) { gm1.push_back(gm[i]); obj1.push_back(objs[i]); }

        std::vector<uint64_t> bm = read_field(gm1, offsets::Chain::GameModel_BattleModel);
        std::vector<size_t> i2;
        for (size_t i = 0; i < bm.size(); i++)
            if (bm[i] && obj_is_class(bm[i], "BattleModel")) i2.push_back(i);
        if (i2.empty()) return 0;

        std::vector<uint64_t> bm2, obj2;
        bm2.reserve(i2.size()); obj2.reserve(i2.size());
        for (size_t i : i2) { bm2.push_back(bm[i]); obj2.push_back(obj1[i]); }

        std::vector<uint64_t> be = read_field(bm2, c_be());
        std::vector<size_t> i3;
        for (size_t i = 0; i < be.size(); i++)
            if (be[i] && obj_is_class(be[i], "BattleEntitiesModel")) i3.push_back(i);
        if (i3.empty()) return 0;

        std::vector<uint64_t> be3, bm3, obj3;
        be3.reserve(i3.size()); bm3.reserve(i3.size()); obj3.reserve(i3.size());
        for (size_t i : i3) {
            be3.push_back(be[i]); bm3.push_back(bm2[i]); obj3.push_back(obj2[i]);
        }

        std::vector<uint64_t> we_be = read_field(be3, offsets::Chain::BattleEntities_WorldEntities);
        std::vector<uint64_t> we_bm = read_field(bm3, c_world());
        for (size_t i = 0; i < obj3.size(); i++) {
            uint64_t we = we_be[i] ? we_be[i] : we_bm[i];
            if (!we || !obj_is_class(we, "WorldEntitiesModel")) continue;
            // Field reads past the end of an unrelated object can still land on
            // a live GameModel chain, so the owner itself must be Game.Game.
            if (!obj_is_class(obj3[i], "Game")) continue;
            return confirm(obj3[i]);
        }
        return 0;
    }

    uint64_t find_game_instance() {

        auto is_game_klass = [&](uint64_t v) {
            for (uint64_t c : m_game_klass_confirmed) if (v == c) return true;
            for (uint64_t c : m_game_class_hits) if (v == c) return true;
            return m_klass.game && v == m_klass.game;
        };
        if (!m_klass.game && m_game_class_hits.empty() && m_game_klass_confirmed.empty()) return 0;
        uint64_t scanned = 0;
        for (const auto& r : m_ranges) {
            uint64_t a = r.lo;
            while (a + 0x1000 <= r.hi && scanned < 0x80000000ULL) {
                size_t pages = (size_t)std::min<uint64_t>(8, (r.hi - a) / 0x1000);
                std::vector<BatchReadEntry> entries;
                entries.reserve(pages);
                for (size_t p = 0; p < pages; p++) {
                    BatchReadEntry e{};
                    e.address = a + p * 0x1000;
                    e.size = 0x1000;
                    entries.push_back(e);
                }
                std::vector<drv::BatchResult> rs;
                if (!m_mem->driver()->batchRead(m_mem->pid(), entries, rs)) break;
                for (const auto& br : rs) {
                    if (br.data.size() < 8) continue;
                    const size_t n = br.data.size() / 8;
                    for (size_t i = 0; i < n; i++) {
                        uint64_t v = 0;
                        std::memcpy(&v, br.data.data() + i * 8, 8);
                        if (!is_game_klass(v)) continue;
                        uint64_t obj = br.address + i * 8;
                        if (validate_game(obj)) return obj;
                    }
                }
                a += pages * 0x1000;
                scanned += pages * 0x1000;
            }
        }
        return 0;
    }

    bool validate_view_dict(uint64_t dict) const {
        if (!is_ptr(dict)) return false;
        uint64_t entries = m_mem->read<uint64_t>(dict + offsets::Dict::Entries, 0);
        int count = m_mem->read<int>(dict + offsets::Dict::Count, 0);
        if (!is_ptr(entries) || count <= 0 || count > 1024) return false;
        uint32_t cap = m_mem->read<uint32_t>(entries + 0x18, 0);
        return cap != 0 && (uint32_t)count <= cap && cap <= 1u << 20;
    }

    bool validate_updater(uint64_t obj) const {
        if (m_mem->read<uint64_t>(obj, 0) != m_klass.battle_entities_updater) return false;
        return validate_view_dict(m_mem->read<uint64_t>(obj + offsets::ViewChain::Updater_CharacterViews, 0));
    }

    uint64_t scan_updater_window(uint64_t lo, uint64_t hi) {
        const uint64_t klass = m_klass.battle_entities_updater;
        if (!klass || hi <= lo) return 0;
        for (const auto& r : m_ranges) {
            uint64_t a = std::max(r.lo, lo);
            uint64_t b = std::min(r.hi, hi);
            while (a + 0x1000 <= b) {
                size_t pages = (size_t)std::min<uint64_t>(7, (b - a) / 0x1000);
                std::vector<BatchReadEntry> entries;
                entries.reserve(pages);
                for (size_t p = 0; p < pages; p++) {
                    BatchReadEntry e{};
                    e.address = a + p * 0x1000;
                    e.size = 0x1000;
                    entries.push_back(e);
                }
                std::vector<drv::BatchResult> rs;
                if (!m_mem->driver()->batchRead(m_mem->pid(), entries, rs)) break;
                for (const auto& br : rs) {
                    if (br.data.size() < 8) continue;
                    const size_t n = br.data.size() / 8;
                    for (size_t i = 0; i < n; i++) {
                        uint64_t v = 0;
                        std::memcpy(&v, br.data.data() + i * 8, 8);
                        if (v != klass) continue;

                        m_upd_klass_hits++;
                        uint64_t obj = br.address + i * 8;
                        if (validate_updater(obj)) return obj;
                        m_upd_validate_fails++;
                        remember_upd_candidate(obj);
                    }
                }
                a += pages * 0x1000;
            }
        }
        return 0;
    }

    void remember_upd_candidate(uint64_t obj) {
        for (uint64_t c : m_upd_candidates)
            if (c == obj) return;
        if (m_upd_candidates.size() < 8) m_upd_candidates.push_back(obj);
    }

    uint64_t find_updater_from_refs() {
        const uint64_t klass = m_klass.battle_entities_updater;
        if (!klass || !m_mem) return 0;

        std::vector<uint64_t> roots;
        for (uint64_t r : { m_res.battle_model, m_res.battle_entities,
                            m_res.world_entities, m_res.local_character,
                            m_res.game_model, m_res.game }) {
            if (is_ptr(r)) roots.push_back(r);
        }
        uint64_t st = m_mem->read<uint64_t>(klass + offsets::Il2Cpp::Class_StaticFields, 0);
        if (is_ptr(st)) roots.push_back(st);

        std::vector<uint64_t> cands;
        auto scan_buf = [&](uint64_t base) {
            uint8_t buf[0x400]{};
            if (!is_ptr(base) || !m_mem->readBuf(base, buf, sizeof(buf))) return;
            for (size_t off = 0; off + 8 <= sizeof(buf); off += 8) {
                uint64_t v = 0;
                std::memcpy(&v, buf + off, 8);
                if (is_heap(v)) cands.push_back(v);
            }
        };
        for (uint64_t r : roots) scan_buf(r);

        if (is_ptr(st)) {
            uint64_t blob = m_mem->read<uint64_t>(st, 0);
            if (is_heap(blob)) scan_buf(blob);
        }
        if (cands.empty()) return 0;

        std::vector<ReadReq> rq;
        rq.reserve(cands.size());
        for (uint64_t c : cands) rq.push_back({ c, 8 });
        std::vector<drv::BatchResult> rs;
        batch_host(rq, rs);
        std::vector<uint64_t> hits;
        for (size_t i = 0; i < rs.size() && i < cands.size(); i++) {
            if (rs[i].data.size() < 8) continue;
            uint64_t v = 0;
            std::memcpy(&v, rs[i].data.data(), 8);
            if (v == klass) hits.push_back(cands[i]);
        }
        for (uint64_t h : hits) {
            m_upd_klass_hits++;
            if (validate_updater(h)) return h;
            m_upd_validate_fails++;
            remember_upd_candidate(h);
        }
        return 0;
    }

    void build_updater_sweep_order(uint64_t we) {
        (void)we;
        m_upd_sweep_order.clear();

        // The sweep must cover exactly what the full scan covers.  Splitting
        // ranges around priority windows used to duplicate/overlap regions and
        // never reached the real updater, so keep it simple: merge the heap
        // ranges and walk them in one pass, closest first.
        // Keep the discovery order used by find_updater_instance(): the live
        // updater shows up early in that list.  Sorting by distance or address
        // pushed its range behind a gigabyte of unrelated heap.
        std::vector<Range> out;
        out.reserve(m_ranges.size());
        for (const Range& r : m_ranges) {
            if (r.hi <= r.lo) continue;
            bool covered = false;
            for (const Range& q : out) {
                if (r.lo >= q.lo && r.hi <= q.hi) { covered = true; break; }
            }
            if (!covered) out.push_back(r);
        }
        m_upd_sweep_order = std::move(out);
    }

    uint64_t updater_sweep_step(uint32_t budget_us) {
        const auto t0 = std::chrono::steady_clock::now();
        auto elapsed_us = [&] {
            return (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - t0).count();
        };
        while (m_upd_sweep_idx < m_upd_sweep_order.size()) {
            const Range& r = m_upd_sweep_order[m_upd_sweep_idx];
            if (m_upd_sweep_pos < r.lo || m_upd_sweep_pos >= r.hi)
                m_upd_sweep_pos = r.lo;
            while (m_upd_sweep_pos + 0x1000 <= r.hi) {

                const uint64_t start = m_upd_sweep_pos;
                const uint64_t b = std::min<uint64_t>(
                    r.hi, start + 7ull * 0x1000);
                uint64_t hit = scan_updater_window(start, b);
                m_upd_sweep_pos = b;
                m_upd_sweep_scanned += b - start;
                if (hit) return hit;
                if (elapsed_us() >= budget_us) return 0;
            }
            m_upd_sweep_idx++;
            m_upd_sweep_pos = 0;
        }
        m_upd_sweep_active = false;
        m_upd_sweep_done_tick = m_tick;
        return 0;
    }

    uint64_t find_updater_instance(uint64_t max_scan = 0x80000000ULL) {
        const uint64_t klass = m_klass.battle_entities_updater;
        if (!klass) return 0;
        uint64_t scanned = 0;
        for (const auto& r : m_ranges) {
            uint64_t a = r.lo;
            while (a + 0x1000 <= r.hi && scanned < max_scan) {
                size_t pages = (size_t)std::min<uint64_t>(7, (r.hi - a) / 0x1000);
                uint64_t hit = scan_updater_window(a, a + pages * 0x1000);
                if (hit) return hit;
                a += pages * 0x1000;
                scanned += pages * 0x1000;
            }
        }
        return 0;
    }

    bool read_camera(uint64_t cam) {
        uint8_t f[0x60]{};
        if (!m_mem->readBuf(cam + offsets::Camera::FloatsFromBase, f, sizeof(f))) return false;
        Vec3 pos{}, fwd{}, right{}, up{};
        std::memcpy(&pos,   f + 0x00, 12);
        std::memcpy(&fwd,   f + 0x2c, 12);
        std::memcpy(&right, f + 0x38, 12);
        std::memcpy(&up,    f + 0x44, 12);
        if (!sane_pos(pos) || !sane_pos(fwd) || !sane_pos(right) || !sane_pos(up))
            return false;

        auto near1 = [](float v) { return v > 0.5f && v < 1.5f; };
        if (!near1(fwd.length()) || !near1(right.length()) || !near1(up.length()))
            return false;
        m_cam.pos = pos; m_cam.fwd = fwd; m_cam.right = right; m_cam.up = up;
        m_cam.valid = true;
        return true;
    }

    float read_fov() {
        if (!m_klass.cin_core) return 0.f;
        uint64_t st = m_mem->read<uint64_t>(m_klass.cin_core + offsets::Il2Cpp::Class_StaticFields, 0);
        if (!is_ptr(st)) return 0.f;
        uint64_t core = m_mem->read<uint64_t>(st + offsets::Cinemachine::Core_Instance, 0);
        if (!is_ptr(core)) return 0.f;
        uint64_t list = m_mem->read<uint64_t>(core + offsets::Cinemachine::Core_Brains, 0);
        if (!is_ptr(list)) return 0.f;
        uint64_t items = m_mem->read<uint64_t>(list + offsets::Cinemachine::List_Items, 0);
        int size = m_mem->read<int>(list + offsets::Cinemachine::List_Size, 0);
        if (!is_ptr(items) || size <= 0 || size > 64) return 0.f;
        uint64_t brain = m_mem->read<uint64_t>(items + offsets::Cinemachine::List_DataPtr, 0);
        if (!is_ptr(brain)) return 0.f;
        m_brain = brain;

        // The active lens lives on the highest-weight MixingCamera child, not on
        // the brain itself. brain+0xA0 is the MixingCamera; its _cameras/_weights
        // lists (0xA8/0xB0) pick the live child, whose m_Lens.FieldOfView is at
        // +0xB8.  Do not read brain+0xB0 (CurrentCameraState) or brain+0xA0+0xB8
        // (MixingCamera::_indexMap) as a lens FOV.
        uint64_t mix = m_mem->read<uint64_t>(brain + 0xA0, 0);
        if (!is_ptr(mix)) mix = m_mem->read<uint64_t>(brain + 0x98, 0);
        if (!is_ptr(mix)) return 0.f;
        uint64_t clist = m_mem->read<uint64_t>(mix + 0xA8, 0);
        if (!is_ptr(clist)) return 0.f;
        uint64_t citems = m_mem->read<uint64_t>(clist + 0x10, 0);
        int cn = m_mem->read<int>(clist + 0x18, 0);
        if (!is_ptr(citems) || cn <= 0 || cn > 32) return 0.f;
        uint64_t wlist = m_mem->read<uint64_t>(mix + 0xB0, 0);
        uint64_t witems = is_ptr(wlist) ? m_mem->read<uint64_t>(wlist + 0x10, 0) : 0;
        int best = 0;
        float bw = -1.f;
        for (int i = 0; i < cn; ++i) {
            float w = 1.f;
            if (is_ptr(witems) && !m_mem->readBuf(witems + 0x20 + (uint64_t)i * 4, &w, 4))
                continue;
            if (w > bw) { bw = w; best = i; }
        }
        uint64_t ch = m_mem->read<uint64_t>(citems + 0x20 + (uint64_t)best * 8, 0);
        if (!is_ptr(ch)) return 0.f;
        float fov = m_mem->read<float>(ch + 0xB8, 0.f);
        if (!(fov > 5.f && fov < 170.f)) return 0.f;
        return fov;
    }

    bool klass_name(uint64_t obj, std::string& out) const {
        out.clear();
        if (!m_mem || !is_ptr(obj)) return false;
        uint64_t k = m_mem->read<uint64_t>(obj, 0);
        if (!is_ptr(k)) return false;
        uint64_t np = m_mem->read<uint64_t>(k + offsets::Il2Cpp::Class_Name, 0);
        if (!is_addr(np)) return false;
        char s[96]{};
        if (!m_mem->readBuf(np, s, sizeof(s) - 1)) return false;
        out.assign(s);
        return !out.empty();
    }

    static bool valid_render_view(const float* v, const Vec3& expect) {
        if (std::fabs(v[3]) > 1e-4f || std::fabs(v[7]) > 1e-4f ||
            std::fabs(v[11]) > 1e-4f || std::fabs(v[15] - 1.f) > 1e-3f)
            return false;
        Vec3 c0{ v[0], v[1], v[2] }, c1{ v[4], v[5], v[6] }, c2{ v[8], v[9], v[10] };
        auto near1 = [](float x) { return x > 0.9f && x < 1.1f; };
        if (!near1(c0.length()) || !near1(c1.length()) || !near1(c2.length())) return false;
        if (std::fabs(c0.dot(c1)) > 0.02f || std::fabs(c0.dot(c2)) > 0.02f ||
            std::fabs(c1.dot(c2)) > 0.02f)
            return false;

        Vec3 t{ v[12], v[13], v[14] };
        Vec3 implied{ -c0.dot(t), -c1.dot(t), -c2.dot(t) };
        return sane_pos(implied) && implied.distance(expect) < 6.f;
    }

    void update_render_camera() {
        if (!m_cam.valid) { m_have_render_view = false; return; }

        if (!m_native_cam) {
            m_have_render_view = false;
            if (!m_brain || (m_cam_locate_tick++ & 15) != 0) return;

            uint64_t mcam = m_mem->read<uint64_t>(m_brain + offsets::Cinemachine::Brain_OutputCam, 0);
            if (!is_ptr(mcam)) return;
            std::string nm;
            if (!klass_name(mcam, nm) || nm != "Camera") return;
            uint64_t nat = m_mem->read<uint64_t>(mcam + offsets::UnityCamera::CachedPtr, 0);
            if (!is_ptr(nat)) return;
            m_managed_cam = mcam;
            m_native_cam = nat;
        }

        float v[16];
        if (!m_mem->readBuf(m_native_cam + offsets::UnityCamera::WorldToCameraMatrix, v, sizeof(v)) ||
            !valid_render_view(v, m_cam.pos)) {

            m_have_render_view = false;
            m_managed_cam = 0;
            m_native_cam = 0;
            return;
        }
        std::memcpy(m_render_view, v, sizeof(v));
        m_have_render_view = true;
    }

public:

    void dump_brain(uint64_t& managed_camera, std::vector<std::pair<uint32_t, uint64_t>>& fields,
                    std::vector<std::pair<uint32_t, std::string>>* names = nullptr) const {
        managed_camera = 0;
        fields.clear();
        if (names) names->clear();
        if (!m_mem || !is_ptr(m_brain)) return;
        uint8_t buf[0x200]{};
        if (!m_mem->readBuf(m_brain, buf, sizeof(buf))) return;
        for (uint32_t off = 0; off + 8 <= sizeof(buf); off += 8) {
            uint64_t v = 0;
            std::memcpy(&v, buf + off, 8);
            if (!is_ptr(v)) continue;
            fields.push_back({ off, v });

            uint64_t k = 0;
            if (!m_mem->readBuf(v, &k, 8) || !is_ptr(k)) continue;
            uint64_t np = 0;
            if (!m_mem->readBuf(k + offsets::Il2Cpp::Class_Name, &np, 8) || !is_addr(np)) continue;
            char s[80]{};
            if (!m_mem->readBuf(np, s, sizeof(s) - 1)) continue;
            s[sizeof(s) - 1] = 0;
            std::string nm(s);
            if (names) names->push_back({ off, nm });
            if ((nm == "Camera" || nm == "Camera[]") && !managed_camera) managed_camera = v;
        }
    }

private:

    // A dead Game root (or a null GameModel) is a hard break: the main loop
    // should revalidate and, if that fails, run a full resolve.
    bool hard_lost(bool was_ready) {
        note_chain_gap(was_ready);
        m_lost_ticks = 0;
        return false;
    }

    // The world can be missing while the root is still fine: menus, loading
    // screens and, most importantly, the game root being re-created after a
    // server switch.  Freed pages keep looking like a Game and answer every
    // field with null, which used to freeze the ESP on "waiting for world"
    // until the cheat was restarted.  Stay "ok" here so the main loop does
    // not spam resolve(), but once a world we actually had stops answering,
    // re-read the root from the class statics.
    bool soft_lost(bool was_ready) {
        if (m_lost_ticks < 0x3FFFFFFFu) ++m_lost_ticks;
        if (m_lost_ticks >= 15u) note_chain_gap(was_ready);
        else m_world_ready = false;

        if (m_saw_entities && m_lost_ticks >= 20u &&
            ((m_lost_ticks - 20u) % 150u) == 0u) {
            if (try_reanchor_root()) return refresh();
        }
        return true;
    }

    // The Game root can be recreated when the player leaves a server and
    // joins another one.  Re-read the live root from the class statics
    // (throttled, full-chain validated).
    bool try_reanchor_root() {
        if (!m_initialized) return false;
        if (m_reanchor_tick && (m_tick - m_reanchor_tick) < 150u) return false;
        m_reanchor_tick = m_tick;
        uint64_t g = find_game_via_statics();
        if (!g || g == m_res.game) return false;
        m_res.game = g;
        m_res.ok = true;
        m_res.game_model = m_res.battle_model = 0;
        m_res.world_entities = m_res.battle_camera = m_res.battle_entities = 0;
        m_res.local_character = 0;
        m_res.updater = 0;
        m_pending_world_reset = true;
        m_err.clear();
        m_lost_ticks = 0;
        m_saw_entities = false;
        return true;
    }

    void note_chain_gap(bool was_ready) {
        if (was_ready) m_pending_world_reset = true;
        m_world_ready = false;
        m_entities.clear();
    }

    void clear_world_caches() {
        m_entities.clear();
        m_view_by_id.clear();
        m_rig_cache.clear();
        m_rig_hits = m_rig_misses = m_ref_live = 0;
        m_pos_cache.clear();
        m_pos_jumps.clear();
        m_pos_fails.clear();
        m_pos_seen.clear();
        m_hp_cache.clear();
        m_roles.clear();
        m_names.clear();
        m_items.clear();
        m_skel_defs.clear();
        m_xform_off = -1;
        m_xform_tries = 0;
        m_view_diag.clear();
        m_have_render_view = false;
        m_native_cam = m_managed_cam = m_brain = 0;
        m_cam_locate_tick = 0;
        m_cam = {};
    }

    const Memory* m_mem = nullptr;
    Resolved m_res{};

    uint64_t m_display_local = 0;
    uint64_t m_display_bm = 0;
    uint64_t m_display_world = 0;
    uint64_t m_last_bm = 0, m_last_we = 0, m_last_local = 0;
    bool m_world_ready = false;
    bool m_initialized = false;
    bool m_pending_world_reset = false;
    uint64_t m_reanchor_tick = 0;
    uint32_t m_lost_ticks = 0;
    bool m_saw_entities = false;
    uint32_t m_esp_settle_until = 0;
    uint32_t m_settle_block = 0;
    Klasses m_klass{};
    CodeOff m_code{};
    std::vector<Range> m_ranges;
    std::vector<uint64_t> m_anchor_seeds;
    std::vector<std::pair<std::string, uint64_t>> m_class_table;

    std::vector<uint64_t> m_game_class_hits;
    std::vector<uint64_t> m_game_klass_confirmed;
    uint64_t m_brain = 0;
    uint64_t m_look_writes = 0;
    uint64_t m_rot_writes = 0;
    uint64_t m_yaw_writes = 0;
    uint64_t m_char_yaw_writes = 0;
    mutable float m_yaw_scale = 0.f;
    int m_yaw_mode = 0;
    bool m_rot_deg = true;
    uint64_t m_managed_cam = 0;
    uint64_t m_native_cam = 0;
    float m_render_view[16]{};
    bool m_have_render_view = false;
    int m_cam_locate_tick = 0;
    std::vector<Entity> m_entities;
    std::vector<WorldCar> m_cars;
    std::vector<WorldLoot> m_loot;
    std::unordered_map<uint64_t, std::string> m_car_names;
    std::string m_cars_diag;
    std::string m_loot_diag;
    Cam m_cam{};
    bool m_cam_override = false;
    Vec3 m_ovr_pos{}, m_ovr_fwd{}, m_ovr_right{}, m_ovr_up{};
    Vec3 m_local_pos{};
    int m_local_id = 0;
    int m_fov_tick = 0;
    std::string m_err;
    std::string m_class_diag;
    std::string m_code_diag;
    std::string m_chain_diag;
    std::string m_names_diag;
    std::string m_party_diag;

    struct HpCacheEntry { int hp = -1, max = -1; uint32_t seen = 0; };

    std::unordered_map<int, Vec3> m_pos_cache;
    std::unordered_map<int, int> m_pos_jumps;
    std::unordered_map<int, int> m_pos_fails;
    std::unordered_map<int, uint32_t> m_pos_seen;
    std::unordered_map<int, HpCacheEntry> m_hp_cache;
    uint32_t m_tick = 0;
    uint32_t m_class_find_tick = 0;

    uint64_t m_upd_sweep_world = 0;
    bool     m_upd_order_anchored = false;
    uint32_t m_upd_world_tick = 0;
    std::vector<Range> m_upd_sweep_order;
    size_t   m_upd_sweep_idx = 0;
    uint64_t m_upd_sweep_pos = 0;
    bool     m_upd_sweep_active = false;
    uint32_t m_upd_sweep_done_tick = 0;
    uint64_t m_upd_sweep_scanned = 0;
    uint32_t m_upd_revalidate_at = 0;
    uint64_t m_upd_last_good = 0;
    std::vector<uint64_t> m_upd_candidates;
    uint64_t m_upd_klass_hits = 0;
    uint64_t m_upd_validate_fails = 0;

    bool m_skeleton_enabled = true;
    int m_role_tick = 0;
    int m_names_tick = 0;
    int m_item_tick = 0;
    std::unordered_map<uint64_t, RoleInfo> m_roles;
    std::unordered_map<int, NameInfo> m_names;
    std::unordered_map<uint64_t, std::string> m_items;
    std::unordered_map<uint64_t, SkeletonDef> m_skel_defs;

    std::unordered_map<int, uint64_t> m_view_by_id;
    int m_xform_off = -1;
    int m_xform_tries = 0;
    std::string m_view_diag;
    std::string m_view_dump;

    mutable double m_bh_ms = 0;
    mutable size_t m_bh_n = 0;
    mutable size_t m_bh_e = 0;
    bool m_view_dumped = false;
    int m_view_diag_n = 0;

    int m_view_stage_fail[8]{};
};
