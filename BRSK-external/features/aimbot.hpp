// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <vector>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <windows.h>
#include "../game/sdk.hpp"
#include "../util/math.hpp"

struct AimbotConfig {
    bool  enabled = true;
    int   aim_key = 0;
    int   region = 0;
    float smooth_ms = 25.0f;
    // Pickup radius in screen pixels around the crosshair. The old 130 px ring
    // is a ~5 degree cone on a 1080p screen, so most of the time nobody is ever
    // inside it and the bot just reported "no target". 340 px is ~16 degrees:
    // still selective, but it actually grabs the nearest player on screen.
    float fov = 340.0f;
    // World units. Rob Run maps are big enough that 300 dropped everyone.
    float max_range = 1000.0f;

    // Lock quality: 100 = every held lock uses the real aim point. Below 100
    // some holds deliberately land beside the target. Kept for people who want
    // a less obvious pattern, but it defaults to 100 so the thing actually hits.
    int   hit_chance = 100;
    bool  closest_bone = false;
    bool  bone_random = false;

    // Lead a moving target by its measured velocity. Off by default: hitscan
    // guns register at the crosshair, so sitting AHEAD of a running target is
    // exactly how an aimbot misses. Turn on for projectile weapons.
    bool  predict = false;
    float lead_ms = 55.0f;

    // Learn degrees-per-mouse-count from the game itself on the first hold.
    // The old hardcoded 0.0383 is only right for one sensitivity setting.
    bool  auto_calibrate = true;

    // Drive the game's own look channel (the per-tick look delta the character
    // reads) before falling back to injected mouse events. Same result on
    // screen, but it does not depend on the game accepting synthetic input and
    // it never moves the desktop cursor.
    bool  use_look_input = true;
};

class Aimbot {
public:
    Aimbot() { m_rng = GetTickCount() | 1u; }

    enum State { Off, Released, NoTarget, Acquired, Tracking, Lost };
    State state() const { return m_state; }
    uint64_t target() const { return m_target; }
    const char* state_name() const {
        switch (m_state) {
            case Off: return "off";
            case Released: return "released";
            case NoTarget: return "no target";
            case Acquired: return "acquired";
            case Tracking: return "tracking";
            case Lost: return "lost";
        }
        return "?";
    }
    Vec2 screen_error() const { return m_err; }
    Vec2 aim_screen() const { return m_aim_screen; }
    int sent_x() const { return m_sent_x; }
    int sent_y() const { return m_sent_y; }

    bool has_aim_dir() const { return m_has_aim_dir; }
    Vec3 aim_dir() const { return m_aim_dir; }
    bool locked_hot() const { return m_hot; }
    int  locked_bone() const { return m_use_bone ? m_bone : -1; }

    Vec3 aim_point_world() const { return m_aim_point; }

    // Degrees of camera rotation produced by one mouse count, measured live.
    // X and Y are kept apart because games often use different pitch limits.
    float deg_per_count_x() const { return m_dpc_x; }
    float deg_per_count_y() const { return m_dpc_y; }
    bool  calibrated() const { return m_cal_done; }
    bool  calibrating() const { return m_cal_step != CalNone; }

    void set_game_window(HWND hwnd) { m_game = hwnd; }

    // The SDK's memory look channel. Returning true means the delta was queued
    // in the game's own input; false means the caller must use the mouse path.
    void set_look_pusher(std::function<bool(int, int)> push) { m_push_look = std::move(push); }
    bool using_look_input() const { return m_look_enabled && m_look_ok; }

    // Absolute rotation channel: BattleModel.PlayerRotationInput. This is the
    // state the camera is driven from, so a write here is not a one-frame event
    // the game's input reader can discard.
    void set_rotation_pusher(std::function<bool(float, float)> push) { m_push_rot = std::move(push); }
    void set_yaw_pusher(std::function<bool(float)> push) { m_push_yaw_b = std::move(push); }
    void set_char_yaw_pusher(std::function<bool(float)> push) { m_push_char_yaw = std::move(push); }
    void set_yaw_scale_getter(std::function<float()> get) { m_get_yaw_scale = std::move(get); }
    void set_rotation_units(std::function<void(bool)> set) { m_set_rot_units = std::move(set); }
    void set_yaw_mode(std::function<void(int)> set) { m_set_yaw_mode = std::move(set); }
    bool using_rotation() const { return m_look_enabled && m_rot_ok && m_push_rot; }
    bool look_ready() const { return m_look_enabled && m_look_ready; }
    bool look_pitch_ready() const { return look_ready() && m_look_pitch_ok; }
    float look_dpc_x() const { return m_look_dpc_x; }
    float look_dpc_y() const { return m_look_dpc_y; }
    float gain_x() const { return m_kx; }
    float gain_y() const { return m_ky; }
    int look_tries() const { return m_look_tries; }
    float look_probe_peak_x() const { return m_look_peak_x; }
    float look_probe_peak_y() const { return m_look_peak_y; }
    const char* actuator_name() const {
        if (look_ready()) return m_look_pitch_ok ? "look" : "look+yaw";
        if (!using_rotation()) {
            if (using_look_input() && m_push_look) return "mem";
            return "mouse";
        }
        switch (m_yaw_chan) {
            case 0: return "rot";
            case 1: return "rot+des";
            case 2: return "rot+body";
            case 3: return "rot+mouse";
            default: return "probing";
        }
    }

    static int key_vk(int idx) {
        switch (idx) {
            case 1: return VK_XBUTTON2;
            case 2: return VK_XBUTTON1;
            case 3: return VK_LBUTTON;
            default: return VK_RBUTTON;
        }
    }

    static Vec3 aim_point(const Entity& e, int region) {
        const float h = (e.height > 0.3f && e.height < 4.f) ? e.height
                                                            : offsets::Vis::CharacterHeight;
        const float t = (region == 0) ? 0.92f : (region == 1) ? 0.85f
                       : (region == 2) ? 0.65f : 0.45f;

        const Vec3 column{ e.position.x, e.position.y + h * t, e.position.z };

        if (region <= 1 && std::isfinite(e.head.x) && std::isfinite(e.head.y) &&
            std::isfinite(e.head.z)) {
            const float dx = e.head.x - e.position.x;
            const float dz = e.head.z - e.position.z;
            const float horiz = sqrtf(dx * dx + dz * dz);
            const float vert = e.head.y - e.position.y;
            const float horiz_lim = e.in_vehicle ? 1.6f * h : 0.9f * h;
            if (vert > 0.3f * h && vert < 1.5f * h && horiz < horiz_lim)
                return e.head;
        }

        if (e.has_skeleton && e.spine.size() == 6) {
            Vec3 p;
            switch (region) {
                case 0: p = Vec3{ (e.spine[4].x + e.spine[5].x) * 0.5f,
                                  (e.spine[4].y + e.spine[5].y) * 0.5f,
                                  (e.spine[4].z + e.spine[5].z) * 0.5f }; break;
                case 1: p = e.spine[3]; break;
                case 2: p = e.spine[2]; break;
                default: p = e.spine[0]; break;
            }

            const float dx = p.x - e.position.x;
            const float dz = p.z - e.position.z;
            const float horiz = sqrtf(dx * dx + dz * dz);
            const float vert = p.y - e.position.y;
            if (std::isfinite(horiz) && std::isfinite(vert) &&
                horiz <= 0.45f * h && vert >= 0.35f * h && vert <= 1.35f * h)
                return p;
            return column;
        }
        return column;
    }

    // Every joint we are allowed to aim at, closest first is decided by the
    // caller. The list is deliberately short: a joint that is further than a
    // body height from the root is stale and gets dropped instead of pulling
    // the crosshair off to a frozen pose.
    static int bone_candidates(const Entity& e, Vec3* out, int max) {
        if (!out || max <= 0) return 0;
        int n = 0;
        auto push = [&](const Vec3& v) {
            if (n >= max) return;
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) return;
            const float d = v.distance(e.position);
            if (!(d > 0.02f) || d > 6.f) return;
            for (int i = 0; i < n; ++i)
                if (out[i].distance(v) < 0.02f) return;
            out[n++] = v;
        };

        if (e.sb_ok) {
            for (int i = 0; i < 23; ++i)
                if ((e.sb_ok >> i) & 1u) push(e.sb[i]);
        }
        if (e.has_skeleton && e.spine.size() == 6) {
            push(e.spine[0]);
            push(e.spine[2]);
            push(e.spine[3]);
            push(e.spine[5]);
        }
        push(e.head);
        return n;
    }

    static Vec3 aim_point_bone(const Entity& e, int idx) {
        Vec3 c[40];
        const int n = bone_candidates(e, c, 40);
        if (idx >= 0 && idx < n) return c[idx];
        return aim_point(e, 2);
    }

    void run(const std::vector<Entity>& entities, const Vec3& cam_pos,
             const Vec3& right, const Vec3& up, const Vec3& fwd,
             const Matrix4x4& view, int w, int h,
             const AimbotConfig& cfg, float dt) {

        if (!cfg.enabled) { reset_all(); m_state = Off; return; }

        m_look_enabled = cfg.use_look_input;

        const bool key_down = (GetAsyncKeyState(key_vk(cfg.aim_key)) & 0x8000) != 0;
        if (!key_down) {
            // A probe that was mid-flight when the key came up owns a pending
            // offset; hand the view back before dropping it.
            if (m_yaw_step == YawApply || m_yaw_step == YawWait)
                yaw_apply(m_yaw_probe_chan, -m_yaw_units);
            if (m_look_step == LkWaitYaw) m_push_look(-(int)m_look_units, 0);
            if (m_look_step == LkWaitPitch) m_push_look(0, -(int)m_look_units);
            m_look_step = LkIdle;
            reset_all();
            m_state = Released;
            m_cal_step = CalNone;
            m_rot_step = RotIdle;
            m_yaw_step = YawIdle;
            return;
        }
        m_has_aim_dir = false;

        // Only drive the cursor while the game owns the foreground. Otherwise a
        // held key over the desktop or another app would fling the system
        // pointer around.
        const HWND fg = GetForegroundWindow();
        const bool focused = (m_game == nullptr) || (fg == m_game);
        if (!focused) {
            m_state = NoTarget;
            return;
        }

        if (cfg.auto_calibrate != m_cal_enabled_prev) {
            m_cal_enabled_prev = cfg.auto_calibrate;
            if (cfg.auto_calibrate) m_cal_done = false;   // force a fresh measurement
        }

        // Look input first. It is the tick the game actually derives the view
        // from, so if it answers it is the only actuator that survives a held
        // aim key; the absolute rotation model gets recomputed underneath us.
        if (m_look_enabled && m_push_look && m_look_supported && !m_look_ready) {
            const bool probing = (m_look_step != LkIdle);
            if (probing || m_target == 0) {
                look_probe_tick(fwd);
                m_state = Acquired;
                return;   // measuring this frame; do not aim yet
            }
        }

        // Rotation channel next: it drives the view directly, so its probe is
        // one small poke per axis instead of a stream of counts.
        if (m_push_rot && m_rot_ok && (cfg.auto_calibrate || m_cal_attempts == 0) && !m_rot_cal_done) {
            const bool probing = (m_rot_step != RotIdle);
            if (probing || (m_target == 0 && m_cal_attempts < 3)) {
                rotation_cal_tick(right, up, fwd);
                m_state = Acquired;
                return;   // measuring this frame; do not aim yet
            }
        }

        // Rotation could not move yaw. Hunt for a channel that genuinely turns
        // the view before any aim is sent: desired yaw, body yaw, then mouse.
        if (m_push_rot && m_rot_ok && m_rot_cal_done && m_yaw_chan < 0 && !m_look_ready) {
            yaw_probe_tick(fwd);
            m_state = Acquired;
            return;
        }

        if ((!m_push_rot || !m_rot_ok) && (cfg.auto_calibrate || m_cal_attempts == 0) && !m_cal_done) {
            const bool probing = (m_cal_step != CalNone);
            // Only probe in the gaps (no held lock) so the measuring yank cannot
            // fight an active aim. The first couple of attempts block the aim
            // while they run; later retries let the current guess keep aiming.
            if (probing || (m_target == 0 && m_cal_attempts < 4)) {
                const bool measuring = calibration_tick(right, up, fwd);
                if (measuring && (probing || m_cal_attempts <= 1)) {
                    m_state = Acquired;
                    return;   // measuring this frame; do not aim yet
                }
            }
        }

        const Vec2 center{ w * 0.5f, h * 0.5f };
        const float max_distance = (cfg.max_range > 10.f) ? cfg.max_range : 300.f;

        const Entity* target = nullptr;
        if (m_target) {
            for (const auto& e : entities) {
                if (e.ptr != m_target) continue;
                if (e.dead || e.local) break;
                if (cam_pos.distance(e.position) > max_distance) break;
                target = &e;
                break;
            }
            if (!target) { m_target = 0; m_state = Lost; }
        }
        if (!target) {
            float best = cfg.fov;
            float best_angle = 1e9f;
            float best_dist = 1e9f;
            const Entity* fallback = nullptr;
            for (const auto& e : entities) {
                if (e.local || e.dead) continue;
                if (cam_pos.distance(e.position) > max_distance) continue;
                const Vec3 ap = aim_point(e, cfg.region);

                // Primary pass: anything inside the on-screen pickup ring wins,
                // nearest to the crosshair.
                Vec2 s;
                if (world_to_screen(ap, s, view, w, h)) {
                    const float dx = s.x - center.x, dy = s.y - center.y;
                    const float d = sqrtf(dx * dx + dy * dy);
                    if (d < best) { best = d; target = &e; }
                }

                // Fallback pass: keep an in-front candidate by view angle so a
                // ring that is momentarily empty does not lose the enemy next
                // to it. No screen projection needed, so it survives a stale
                // view matrix as long as the camera basis is sane.
                const Vec3 d{ ap.x - cam_pos.x, ap.y - cam_pos.y, ap.z - cam_pos.z };
                const float len = d.length();
                if (!(len > 0.01f)) continue;
                const float fwd_d = d.dot(fwd);
                if (fwd_d <= 0.05f) continue;
                const float ang = acosf(fminf(1.f, fmaxf(-1.f, fwd_d / len))) * 57.29577951308232f;
                const float dist = cam_pos.distance(e.position);
                if (ang > 32.f) continue;
                if (ang < best_angle - 0.5f || (fabsf(ang - best_angle) <= 0.5f && dist < best_dist)) {
                    best_angle = ang;
                    best_dist = dist;
                    fallback = &e;
                }
            }
            if (!target) target = fallback;
            if (target) {
                m_target = target->ptr;
                m_state = Acquired;
                m_accum_x = m_accum_y = 0.f;
                m_sm_yaw = m_sm_pitch = 0.f;
                m_cmd_vy = m_cmd_vp = 0.f;
                m_in_zone = false;
                m_engage_at = GetTickCount64();
                m_vel_valid = false;
                pick_lock(*target, cfg, view, w, h, center);
            } else {
                m_state = NoTarget;
                return;
            }
        }

        Vec3 p = m_use_bone ? aim_point_bone(*target, m_bone)
                            : aim_point(*target, cfg.region);
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            p = aim_point(*target, cfg.region);

        // A held lock that has slid well outside the pickup circle is stale:
        // drop it so the next frame can grab whoever is actually on screen.
        {
            Vec2 sp;
            if (world_to_screen(p, sp, view, w, h)) {
                m_err = Vec2{ sp.x - center.x, sp.y - center.y };
                m_aim_screen = sp;
                const float drift = sqrtf(m_err.x * m_err.x + m_err.y * m_err.y);
                if (drift > cfg.fov * 1.35f + 40.f) {
                    m_target = 0;
                    m_state = Lost;
                    m_accum_x = m_accum_y = 0.f;
                    return;
                }
                // Sitting on the aim point already: let off entirely so the
                // view does not buzz around a sub-pixel error.
                if (drift < 2.5f) {
                    m_accum_x = m_accum_y = 0.f;
                    m_sm_yaw = m_sm_pitch = 0.f;
                    m_cmd_vy = m_cmd_vp = 0.f;
                    m_in_zone = true;
                    m_state = Tracking;
                    return;
                }
            }
        }

        adapt_step(m_err, m_target);

        const uint64_t now_ms = GetTickCount64();
        const float dt_s = (dt > 1e-4f && dt < 0.5f) ? dt : 0.016f;

        // Velocity lead from the aim point itself, so bone sway and vehicle
        // translation both feed the prediction.
        if (cfg.predict && cfg.lead_ms > 0.f) {
            if (m_vel_valid && m_vel_target == m_target && m_vel_t != 0) {
                const float age = (float)(now_ms - m_vel_t) * 0.001f;
                if (age > 0.f && age < 0.25f) {
                    Vec3 v{ (p.x - m_vel_point.x) / age,
                            (p.y - m_vel_point.y) / age,
                            (p.z - m_vel_point.z) / age };
                    const float speed = v.length();
                    if (std::isfinite(speed) && speed < 120.f) {
                        const float lead = (cfg.lead_ms * 0.001f);
                        Vec3 q{ p.x + v.x * lead, p.y + v.y * lead, p.z + v.z * lead };
                        if (std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z))
                            p = q;
                    }
                }
            }
            m_vel_point = p;
            m_vel_target = m_target;
            m_vel_t = now_ms;
            m_vel_valid = true;
        } else {
            m_vel_valid = false;
        }

        // A lock that lost the hit roll is pushed sideways by a fixed world
        // offset. It keeps the same (honest) error for the whole hold, so the
        // outgoing silent write misses the body without flickering.
        if (!m_hot) {
            const float ox = (rng_unit() * 2.f - 1.f) * 0.95f;
            const float oy = (rng_unit() * 2.f - 1.f) * 0.45f;
            p = p + right * ox + up * oy;
        }

        // Smooth the aim point itself. Bone transforms and the game's own
        // replication step jump a little every tick; feeding those jumps
        // straight into the controller is what reads as a shaky lock.
        if (m_smooth_pt_target != m_target) {
            m_smooth_pt = p;
            m_smooth_pt_target = m_target;
        } else if (dt_s > 1e-4f) {
            const float a = 1.f - expf(-dt_s / 0.02f);
            m_smooth_pt.x += (p.x - m_smooth_pt.x) * a;
            m_smooth_pt.y += (p.y - m_smooth_pt.y) * a;
            m_smooth_pt.z += (p.z - m_smooth_pt.z) * a;
        }
        p = m_smooth_pt;

        const Vec3 d{ p.x - cam_pos.x, p.y - cam_pos.y, p.z - cam_pos.z };
        float fwd_d = d.dot(fwd);
        if (fwd_d <= 0.05f) {
            m_target = 0;
            m_accum_x = m_accum_y = 0.f;
            m_has_aim_dir = false;
            m_use_bone = false;
            m_state = Lost;
            return;
        }

        m_aim_dir = d;
        m_aim_point = p;
        m_has_aim_dir = true;

        const float dr = d.dot(right);
        const float du = d.dot(up);
        float denom = sqrtf(dr * dr + fwd_d * fwd_d);
        if (!(denom > 1e-4f)) denom = 1e-4f;
        float yaw_deg = atan2f(dr, fwd_d) * 57.29577951308232f;
        float pitch_deg = atan2f(du, denom) * 57.29577951308232f;
        if (!std::isfinite(yaw_deg)) yaw_deg = 0.f;
        if (!std::isfinite(pitch_deg)) pitch_deg = 0.f;

        // Measured scale; the old fixed 0.0383 deg/count undershot on low
        // sensitivities and overshot on high ones, which is what made the
        // crosshair either crawl or saw back and forth.
        const float dpc_y = (m_dpc_y > 1e-4f) ? m_dpc_y : 0.0383f;
        const float dpc_x = (m_yaw_dpc > 1e-4f) ? m_yaw_dpc : 57.2958f;

        // Deadzone with hysteresis: settle inside the cone, then stay quiet
        // until the target genuinely leaves it. A single threshold either buzzes
        // or drags; two thresholds hold still.
        if (m_in_zone) {
            if (fabsf(yaw_deg) < 0.9f && fabsf(pitch_deg) < 0.9f) {
                m_accum_x = m_accum_y = 0.f;
                m_sm_yaw = 0.f; m_sm_pitch = 0.f;
                m_cmd_vy = m_cmd_vp = 0.f;
                m_state = Tracking;
                return;
            }
            m_in_zone = false;
        } else if (fabsf(yaw_deg) < 0.45f && fabsf(pitch_deg) < 0.45f) {
            m_in_zone = true;
            m_accum_x = m_accum_y = 0.f;
            m_sm_yaw = 0.f; m_sm_pitch = 0.f;
            m_cmd_vy = m_cmd_vp = 0.f;
            m_state = Tracking;
            return;
        }

        // A proportional write straight off the live error over-corrects every
        // frame, because the view answers a few frames late. Low-pass the error
        // and cap angular speed so the camera glides onto the target instead of
        // rattling around it.
        float tau = 0.11f;
        if (cfg.smooth_ms > 5.f) tau = cfg.smooth_ms / 1000.f;
        const float alpha = (dt_s > 1e-4f) ? (1.f - expf(-dt_s / tau)) : 0.2f;
        m_sm_yaw += (yaw_deg - m_sm_yaw) * alpha;
        m_sm_pitch += (pitch_deg - m_sm_pitch) * alpha;

        // Degrees of correction this frame. A proportional step held at a flat
        // cap, then dropped the instant the error fell under it, is the robotic
        // part: constant cruise, hard shoulder, crawl. Velocity servo instead:
        // accelerate toward the target, brake on the stopping curve, arrive.
        float yaw_cap = (fabsf(yaw_deg) > 40.f) ? 58.f : 105.f;
        float pitch_cap = (fabsf(pitch_deg) > 25.f) ? 46.f : 72.f;

        // Ease in on a fresh lock. Snapping straight to full speed the frame a
        // target appears is the twitch the first aim shows; a short ramp reads
        // as the camera settling onto him.
        if (m_engage_at != 0 && now_ms > m_engage_at) {
            float e = (float)(now_ms - m_engage_at) * 0.001f / 0.30f;
            if (e > 1.f) e = 1.f;
            const float ramp = 0.22f + 0.78f * e;
            yaw_cap *= ramp;
            pitch_cap *= ramp;
        }

        auto servo = [&](float err, float cap, float& v, float brake_decel) {
            const float tau_v = 0.075f;
            float want = err / tau_v;
            if (want > cap) want = cap;
            if (want < -cap) want = -cap;
            const float abs_err = fabsf(err);
            const float brake = sqrtf(2.f * brake_decel * abs_err);
            if (want > brake) want = brake;
            if (want < -brake) want = -brake;
            const float a_up = 780.f * dt_s;
            const float a_dn = 980.f * dt_s;
            const float d = want - v;
            if (d > 0.f) v += (d < a_up) ? d : a_up;
            else v -= (-d < a_dn) ? -d : a_dn;
            return v * dt_s;
        };

        const float yaw_out = servo(m_sm_yaw, yaw_cap, m_cmd_vy, 430.f);
        const float pitch_out = servo(m_sm_pitch, pitch_cap, m_cmd_vp, 380.f);

        // Proven look-input path: submit the per-frame delta in the game's own
        // units and let its tick integrate it. No absolute writes, so nothing
        // gets reconciled out from under the camera.
        if (m_look_enabled && m_look_ready && m_push_look) {
            const float dx = (fabsf(m_look_dpc_x) > 1e-4f) ? m_look_dpc_x : 0.08f;
            const float dyaw_counts = (yaw_out / dx) * m_look_sign_x * m_kx;
            float dpitch_counts = 0.f;
            if (m_look_pitch_ok) {
                const float dy = (fabsf(m_look_dpc_y) > 1e-4f) ? m_look_dpc_y : 0.08f;
                dpitch_counts = (pitch_out / dy) * m_look_sign_y * m_ky;
            }
            // The tick accepts a bounded delta. Anything over that is discarded
            // by the game, so carrying it forward only builds a burst that fires
            // when the bound opens -- that burst is a full-circle spin. Keep the
            // pending remainder inside one frame's budget.
            const float lcap = 60.f;
            m_accum_x += dyaw_counts;
            m_accum_y += dpitch_counts;
            if (!std::isfinite(m_accum_x)) m_accum_x = 0.f;
            if (!std::isfinite(m_accum_y)) m_accum_y = 0.f;
            if (m_accum_x > lcap) m_accum_x = lcap;
            if (m_accum_x < -lcap) m_accum_x = -lcap;
            if (m_accum_y > lcap) m_accum_y = lcap;
            if (m_accum_y < -lcap) m_accum_y = -lcap;
            const int ix = (int)(m_accum_x >= 0.f ? floorf(m_accum_x) : ceilf(m_accum_x));
            const int iy = (int)(m_accum_y >= 0.f ? floorf(m_accum_y) : ceilf(m_accum_y));
            if (ix || iy) {
                if (m_push_look(ix, iy)) {
                    m_accum_x -= (float)ix;
                    m_accum_y -= (float)iy;
                    m_sent_x = ix;
                    m_sent_y = iy;
                } else {
                    // The channel moved or closed. Stop pretending it is live
                    // and let the absolute rotation path take over next frame.
                    // The remainder is in look counts, so it cannot carry into
                    // a rotation-unit accumulator.
                    m_accum_x = m_accum_y = 0.f;
                    m_look_ready = false;
                    m_look_supported = false;
                }
            }
            m_state = Tracking;
            return;
        }

        float mx = (yaw_out / dpc_x) * m_yaw_sign * m_kx;
        float my = (pitch_out / dpc_y) * m_sign_y * m_ky;

        if (fabsf(mx) < 0.02f && fabsf(my) < 0.02f) { m_state = Tracking; return; }

        float cap = 900.f;
        if (mx > cap) mx = cap; if (mx < -cap) mx = -cap;
        if (my > cap) my = cap; if (my < -cap) my = -cap;

        m_accum_x += mx; m_accum_y += my;
        if (!std::isfinite(m_accum_x)) m_accum_x = 0.f;
        if (!std::isfinite(m_accum_y)) m_accum_y = 0.f;

        // The rotation channel takes fractional units, so send the whole
        // remainder instead of truncating it into oblivion. Pitch rides the
        // rotation model because that axis is proven; yaw rides whichever
        // channel the probe found alive.
        if (m_look_enabled && m_rot_ok && m_push_rot && m_yaw_chan >= 0) {
            const float send_fx = m_accum_x, send_fy = m_accum_y;
            m_accum_x = m_accum_y = 0.f;
            const bool want_yaw = fabsf(send_fx) >= 0.01f;
            const bool want_pitch = fabsf(send_fy) >= 0.01f;
            if (m_yaw_chan == 0) {
                if (want_yaw || want_pitch) m_push_rot(send_fx, send_fy);
            } else {
                if (want_pitch) m_push_rot(0.f, send_fy);
                if (want_yaw) {
                    switch (m_yaw_chan) {
                        case 1: m_push_yaw_b(send_fx); break;
                        case 2: m_push_char_yaw(send_fx); break;
                        case 3: inject_mouse((int)(send_fx >= 0.f ? floorf(send_fx + 0.5f) : ceilf(send_fx - 0.5f)), 0); break;
                        default: break;
                    }
                }
            }
            m_sent_x = (int)(send_fx >= 0.f ? floorf(send_fx) : ceilf(send_fx));
            m_sent_y = (int)(send_fy >= 0.f ? floorf(send_fy) : ceilf(send_fy));
            m_state = Tracking;
            return;
        }

        int send_x = (int)(m_accum_x >= 0.f ? floorf(m_accum_x) : ceilf(m_accum_x));
        int send_y = (int)(m_accum_y >= 0.f ? floorf(m_accum_y) : ceilf(m_accum_y));
        m_accum_x -= (float)send_x;
        m_accum_y -= (float)send_y;

        if (send_x || send_y) send_move(send_x, send_y);
        m_sent_x = send_x; m_sent_y = send_y;
        m_state = Tracking;
    }

    // Raw desktop move, no memory channel. Used by the yaw probe and by the
    // last-resort yaw channel when every absolute yaw field turns out inert.
    bool inject_mouse(int dx, int dy) {
        if (!dx && !dy) return false;
        const int ax = (dx >= 0) ? dx : -dx;
        const int ay = (dy >= 0) ? dy : -dy;
        int parts = 1;
        if (ax > 75 || ay > 75) {
            parts = (ax > ay ? ax : ay) / 75 + 1;
            if (parts > 12) parts = 12;
        }
        bool sent = false;
        int left_x = dx, left_y = dy;
        for (int i = 0; i < parts; ++i) {
            const int cx = left_x / (parts - i);
            const int cy = left_y / (parts - i);
            if (!cx && !cy) continue;
            left_x -= cx;
            left_y -= cy;
            INPUT in{};
            in.type = INPUT_MOUSE;
            in.mi.dx = cx;
            in.mi.dy = cy;
            in.mi.dwFlags = MOUSEEVENTF_MOVE;
            if (SendInput(1, &in, sizeof(in)) == 1) sent = true;
        }
        return sent;
    }

    bool send_move(int dx, int dy) {
        if (!dx && !dy) return false;

        // Preferred path: add the delta to the absolute player rotation.
        if (m_look_enabled && m_rot_ok && m_push_rot) {
            if (m_push_rot((float)dx, (float)dy)) return true;
        }

        // Next: queue the delta in the character's own look input.
        if (m_look_enabled && m_look_ok && m_push_look) {
            if (m_push_look(dx, dy)) return true;
        }

        POINT before{};
        const bool have_pt = GetCursorPos(&before) != 0;

        // Engines clamp how much one input event may carry, so a single 900
        // count burst lands as a fraction of it. Break the same total into small
        // events; a clamped event then loses less and a per-frame clamp still
        // sees the frames that follow.
        const int ax = (dx >= 0) ? dx : -dx;
        const int ay = (dy >= 0) ? dy : -dy;
        int parts = 1;
        if (ax > 75 || ay > 75) {
            parts = (ax > ay ? ax : ay) / 75 + 1;
            if (parts > 12) parts = 12;
        }

        bool sent = false;
        int left_x = dx, left_y = dy;
        for (int i = 0; i < parts; ++i) {
            const int cx = left_x / (parts - i);
            const int cy = left_y / (parts - i);
            if (!cx && !cy) continue;
            left_x -= cx;
            left_y -= cy;

            INPUT in{};
            in.type = INPUT_MOUSE;
            in.mi.dx = cx;
            in.mi.dy = cy;
            in.mi.dwFlags = MOUSEEVENTF_MOVE;
            if (SendInput(1, &in, sizeof(in)) == 1) sent = true;
        }

        // Some engines sample the desktop cursor instead of the injected move
        // event, and a locked cursor gets recentred between frames. If the
        // pointer did not travel by the amount we asked, place it by hand so the
        // delta exists on both input paths.
        if (have_pt) {
            POINT after{};
            if (GetCursorPos(&after)) {
                const int mx = after.x - before.x;
                const int my = after.y - before.y;
                const int tx = ax / 2 + 1;
                const int ty = ay / 2 + 1;
                if ((mx - dx > tx || dx - mx > tx) || (my - dy > ty || dy - my > ty))
                    SetCursorPos(before.x + dx, before.y + dy);
            }
        }
        return sent;
    }

private:
    enum CalStep { CalNone, CalProbeX, CalWaitX, CalProbeY, CalWaitY, CalRestX };
    enum RotStep { RotIdle, RotWaitYaw, RotRestYaw, RotWaitPitch, RotRestPitch };
    enum YawStep { YawIdle, YawApply, YawWait, YawRestore };
    enum LookStep { LkIdle, LkWaitYaw, LkRestYaw, LkWaitPitch, LkRestPitch };

    void reset_all() {
        m_target = 0;
        m_accum_x = m_accum_y = 0.f;
        m_sm_yaw = m_sm_pitch = 0.f;
        m_cmd_vy = m_cmd_vp = 0.f;
        m_in_zone = false;
        m_sent_x = m_sent_y = 0;
        m_err = Vec2{};
        m_has_aim_dir = false;
        m_use_bone = false;
        m_bone = -1;
        m_hot = true;
        m_vel_valid = false;
        m_adapt_target = 0;
    }

    // Signed angle of `to` away from the probe's start direction `from`, around
    // the camera's own right (horizontal) or up (vertical) axis. Expressed in
    // the same right/up-positive convention the aim math uses, so the measured
    // sign can be applied directly.
    static float angle_between_about(const Vec3& from, const Vec3& to,
                                     const Vec3& ref_right, const Vec3& ref_fwd,
                                     const Vec3& ref_up, bool horizontal) {
        (void)from;
        if (horizontal) {
            const float x = to.dot(ref_right);
            const float z = to.dot(ref_fwd);
            return atan2f(x, z) * 57.29577951308232f;
        }
        const float y = to.dot(ref_up);
        const float z = to.dot(ref_fwd);
        return atan2f(y, z) * 57.29577951308232f;
    }

    // One-shot, non-blocking sensitivity probe. Sends a known count, waits two
    // or three frames for the camera to settle, reads how far it turned, then
    // sends the inverse so the view returns to where the player had it.
    // Returns true while a probe/restore is in progress.
    bool calibration_tick(const Vec3& right, const Vec3& up, const Vec3& fwd) {
        const uint64_t now = GetTickCount64();
        const int n = 400;

        switch (m_cal_step) {
            case CalNone: {
                // Two probes that turned the view less than half a degree mean
                // the game is not consuming the memory look channel (or the
                // channel moved). Switch this session to injected events and
                // start measuring again with the path that is left.
                if (m_look_ok && m_push_look && m_cal_attempts >= 2) {
                    m_look_ok = false;
                    m_cal_attempts = 0;
                    m_cal_retry_at = 0;
                    return false;
                }
                if (m_cal_attempts >= 4) {
                    // Four tries and the game never reported a usable turn.
                    // Stop blocking the aim, treat both axes as guesses and let
                    // the live trim find the scale.
                    m_fallback_x = true;
                    m_fallback_y = true;
                    m_cal_done = true;
                    m_cal_step = CalNone;
                    return false;
                }
                if (now < m_cal_retry_at) return false;
                ++m_cal_attempts;
                m_cal_failed_x = false;
                m_cal_failed_y = false;
                m_cal_base_right = right;
                m_cal_base_fwd = fwd;
                m_cal_base_up = up;
                m_cal_start = now;
                m_cal_counts = n;
                send_move(n, 0);
                m_cal_step = CalWaitX;
                return true;
            }
            case CalWaitX: {
                const float delta = angle_between_about(m_cal_base_fwd, fwd,
                                                        m_cal_base_right, m_cal_base_fwd,
                                                        m_cal_base_up, true);
                // A cached render view can lag the input by a frame or two. Do
                // not measure a stale camera and throw a good axis away.
                if (fabsf(delta) < 0.15f && now - m_cal_start < 450) return true;
                if (now - m_cal_start < 70) return true;
                send_move(-m_cal_counts, 0);
                const float scale = fabsf(delta) / (float)m_cal_counts;
                if (fabsf(delta) > 0.4f && scale > 0.0005f && scale < 0.35f) {
                    m_dpc_x = scale;
                    m_sign_x = (delta >= 0.f) ? 1.f : -1.f;
                    m_fallback_x = false;
                } else {
                    m_cal_failed_x = true;
                }
                m_cal_restore_at = now;
                m_cal_step = CalRestX;
                return true;
            }
            case CalRestX: {
                if (now - m_cal_restore_at < 55) return true;
                m_cal_base_right = right;
                m_cal_base_fwd = fwd;
                m_cal_base_up = up;
                m_cal_start = now;
                send_move(0, m_cal_counts);
                m_cal_step = CalWaitY;
                return true;
            }
            case CalWaitY: {
                const float delta = angle_between_about(m_cal_base_fwd, fwd,
                                                        m_cal_base_right, m_cal_base_fwd,
                                                        m_cal_base_up, false);
                if (fabsf(delta) < 0.15f && now - m_cal_start < 450) return true;
                if (now - m_cal_start < 70) return true;
                send_move(0, -m_cal_counts);
                const float scale = fabsf(delta) / (float)m_cal_counts;
                if (fabsf(delta) > 0.4f && scale > 0.0005f && scale < 0.35f) {
                    m_dpc_y = scale;
                    m_sign_y = (delta >= 0.f) ? 1.f : -1.f;
                    m_fallback_y = false;
                } else {
                    m_cal_failed_y = true;
                }

                // A failed axis is not a reason to aim with a number that is six
                // times off. Games use one sensitivity for both axes, so copy
                // the axis that did measure and keep the conventional sign.
                if (m_cal_failed_x && !m_cal_failed_y) {
                    m_dpc_x = m_dpc_y;
                    m_sign_x = 1.f;
                    m_fallback_x = true;
                    m_kx = 1.f;
                } else if (m_cal_failed_y && !m_cal_failed_x) {
                    m_dpc_y = m_dpc_x;
                    m_sign_y = -1.f;
                    m_fallback_y = true;
                    m_ky = 1.f;
                }

                if (m_cal_failed_x && m_cal_failed_y) {
                    m_dpc_x = 0.0383f; m_sign_x = 1.f;
                    m_dpc_y = 0.0383f; m_sign_y = -1.f;
                    // Nothing measured at all. Mark both axes as guesses so the
                    // live trim takes over instead of locking in a wrong scale.
                    m_fallback_x = true;
                    m_fallback_y = true;
                    m_cal_retry_at = now + 2500;
                    m_cal_done = false;
                } else {
                    m_cal_done = true;
                }
                m_cal_step = CalNone;
                return true;
            }
            default:
                m_cal_step = CalNone;
                return false;
        }
    }

    // Rotation probe: nudge yaw with a known number of units, wait for the view
    // to finish moving, read the turn, undo it. A settle wait is the whole point
    // here; sampling early under-reads a damped camera and that was what turned
    // 0.02 deg/count into 0.0013.
    bool rotation_cal_tick(const Vec3& right, const Vec3& up, const Vec3& fwd) {
        const uint64_t now = GetTickCount64();
        const float probe = 0.08f;

        auto settle_point = [&](float& out_signed) {
            const float d = angle_between_about(m_rot_base_fwd, fwd,
                                                m_cal_base_right, m_cal_base_fwd,
                                                m_cal_base_up, m_rot_horizontal);
            if (fabsf(d) > fabsf(m_rot_peak)) { m_rot_peak = d; m_rot_stable_at = now; }
            const bool settled = (now - m_rot_stable_at) > 40 && (now - m_cal_start) > 90;
            if (!settled && now - m_cal_start < 350) return false;
            out_signed = m_rot_peak;
            return true;
        };

        switch (m_rot_step) {
            case RotIdle: {
                if (now < m_cal_retry_at) return false;
                if (m_cal_attempts >= 3) {
                    // The rotation does not answer. Fall back for this session.
                    m_rot_ok = false;
                    m_cal_attempts = 0;
                    m_cal_retry_at = 0;
                    m_rot_step = RotIdle;
                    return false;
                }
                ++m_cal_attempts;
                m_cal_base_right = right;
                m_cal_base_up = up;
                m_cal_base_fwd = fwd;
                m_rot_base_fwd = fwd;
                m_rot_peak = 0.f;
                m_rot_horizontal = true;
                m_cal_start = now;
                m_rot_stable_at = now;
                if (!m_push_rot(probe, 0.f)) { m_rot_ok = false; return false; }
                m_rot_step = RotWaitYaw;
                return true;
            }
            case RotWaitYaw: {
                float d = 0.f;
                if (!settle_point(d)) return true;
                m_rot_delta_x = d;
                m_push_rot(-probe, 0.f);
                m_cal_restore_at = now;
                m_rot_step = RotRestYaw;
                return true;
            }
            case RotRestYaw: {
                if (now - m_cal_restore_at < 120) return true;
                m_cal_base_right = right;
                m_cal_base_up = up;
                m_cal_base_fwd = fwd;
                m_rot_base_fwd = fwd;
                m_rot_peak = 0.f;
                m_rot_horizontal = false;
                m_cal_start = now;
                m_rot_stable_at = now;
                m_push_rot(0.f, probe);
                m_rot_step = RotWaitPitch;
                return true;
            }
            case RotWaitPitch: {
                float d = 0.f;
                if (!settle_point(d)) return true;
                m_rot_delta_y = d;
                m_push_rot(0.f, -probe);
                m_cal_restore_at = now;
                m_rot_step = RotRestPitch;
                return true;
            }
            case RotRestPitch: {
                if (now - m_cal_restore_at < 120) return true;
                const float sx = fabsf(m_rot_delta_x) / probe;
                const float sy = fabsf(m_rot_delta_y) / probe;
                if (sy > 0.05f && sy < 400.f) {
                    m_dpc_y = sy;
                    m_sign_y = (m_rot_delta_y >= 0.f) ? 1.f : -1.f;
                    if (m_set_rot_units) m_set_rot_units(sy < 5.f);
                }
                if (sx > 0.05f && sx < 400.f) {
                    // The rotation model owns yaw as well; nothing else to probe.
                    m_dpc_x = sx;
                    m_sign_x = (m_rot_delta_x >= 0.f) ? 1.f : -1.f;
                    m_yaw_dpc = sx;
                    m_yaw_sign = m_sign_x;
                    m_yaw_chan = 0;
                    m_fallback_x = false;
                    m_kx = 1.f;
                    m_trim_x = 0;
                    m_adapt_flips_x = 0;
                    m_accum_x = 0.f;
                    if (m_set_yaw_mode) m_set_yaw_mode(0);
                    m_cal_done = (sy > 0.05f);
                } else {
                    // Pitch answers on this model but yaw does not. Keep pitch
                    // here and hunt for a yaw channel that actually turns the
                    // view; this is the exact failure that left the crosshair
                    // riding the sky.
                    m_yaw_chan = -1;
                    m_yaw_probe_chan = 1;
                    m_yaw_probe_mask = 0;
                    m_yaw_step = YawIdle;
                }
                m_cal_attempts = 0;
                m_cal_retry_at = now + 800;
                m_rot_step = RotIdle;
                m_rot_cal_done = true;
                return true;
            }
            default:
                m_rot_step = RotIdle;
                return false;
        }
    }

    static float dot2(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

    // World-space yaw of the camera direction. Unity is Y-up, so the XZ plane
    // gives the heading even while the view pitches.
    static float fwd_yaw_deg(const Vec3& f) {
        return atan2f(f.x, f.z) * 57.29577951308232f;
    }

    static float fwd_pitch_deg(const Vec3& f) {
        float y = f.y;
        if (y > 1.f) y = 1.f;
        if (y < -1.f) y = -1.f;
        return asinf(y) * 57.29577951308232f;
    }

    static float wrap180(float a) {
        while (a > 180.f) a -= 360.f;
        while (a < -180.f) a += 360.f;
        return a;
    }

    bool yaw_channel_ok(int c) const {
        switch (c) {
            case 1: return (bool)m_push_yaw_b;
            case 2: return (bool)m_push_char_yaw;
            case 3: return true;   // mouse is always present
            default: return false;
        }
    }

    bool yaw_apply(int c, float units) {
        switch (c) {
            case 1: return m_push_yaw_b(units);
            case 2: return m_push_char_yaw(units);
            case 3: return inject_mouse((int)units, 0);
            case 0: return m_push_rot(units, 0.f);
            default: return false;
        }
    }

    // A yaw channel is only trusted after a poke of known size moves the actual
    // camera. The old build wrote to a field that held pitch but silently ate
    // yaw, which is why the crosshair climbed and never turned.
    bool yaw_probe_tick(const Vec3& fwd) {
        const uint64_t now = GetTickCount64();

        if (m_yaw_step == YawIdle) {
            while (m_yaw_probe_chan <= 3 && !yaw_channel_ok(m_yaw_probe_chan))
                ++m_yaw_probe_chan;
            if (m_yaw_probe_chan > 3) {
                m_yaw_chan = 3;                 // nothing else answers; use mouse
                if (m_set_yaw_mode) m_set_yaw_mode(3);
                return false;
            }
            float units = 0.06f;
            if (m_yaw_probe_chan == 3) {
                units = 20.f;                   // mouse counts
            } else {
                const float scale = m_get_yaw_scale ? m_get_yaw_scale() : 57.2957795f;
                units = 0.06f * (scale > 1.f ? scale : 1.f);
            }
            m_yaw_units = units;
            m_yaw_base = fwd_yaw_deg(fwd);
            m_yaw_peak = 0.f;
            m_yaw_start = now;
            m_yaw_step = YawApply;
            return true;
        }

        if (m_yaw_step == YawApply) {
            if (!yaw_apply(m_yaw_probe_chan, m_yaw_units)) {
                m_yaw_probe_chan = 4;           // unusable, fall through to mouse
                m_yaw_step = YawIdle;
                return true;
            }
            m_yaw_start = now;
            m_yaw_step = YawWait;
            return true;
        }

        if (m_yaw_step == YawWait) {
            const float d = wrap180(fwd_yaw_deg(fwd) - m_yaw_base);
            if (fabsf(d) > fabsf(m_yaw_peak)) m_yaw_peak = d;
            if (now - m_yaw_start < 150) return true;
            yaw_apply(m_yaw_probe_chan, -m_yaw_units);
            m_yaw_start = now;
            m_yaw_step = YawRestore;
            return true;
        }

        // YawRestore
        if (now - m_yaw_start < 140) return true;
        const float peak = m_yaw_peak;
        const float ap = fabsf(peak);
        if (ap >= 0.8f && ap <= 120.f) {
            m_yaw_dpc = ap / m_yaw_units;
            m_yaw_sign = (peak >= 0.f) ? 1.f : -1.f;
            m_yaw_chan = m_yaw_probe_chan;
            m_dpc_x = m_yaw_dpc;
            m_sign_x = m_yaw_sign;
            m_rot_cal_done = true;
            // A fresh, proven scale must start from neutral gain; the trim had
            // wound itself up while the old channel did nothing.
            m_fallback_x = false;
            m_kx = 1.f;
            m_ky = 1.f;
            m_trim_x = 0;
            m_adapt_flips_x = 0;
            m_accum_x = 0.f;
            m_accum_y = 0.f;
            if (m_set_yaw_mode) m_set_yaw_mode(m_yaw_chan);
            m_yaw_step = YawIdle;
            return true;
        }
        m_yaw_probe_chan++;
        m_yaw_step = YawIdle;
        return true;
    }

    // The game recomputes its absolute rotation from the look input on every
    // input tick. With the aim key held that tick runs constantly, so a write
    // to the absolute rotation model is absorbed before it can reach the
    // camera: pitch stays level and a fast yaw write gets reconciled back,
    // which is the rubber-band on the view. The look input is the game's own
    // per-tick delta, so measure that path first and ride it when it answers.
    bool look_probe_tick(const Vec3& fwd) {
        const uint64_t now = GetTickCount64();

        if (m_look_step == LkIdle) {
            if (now < m_look_retry_at) return false;
            if (m_look_tries >= 3) {
                m_look_supported = false;
                return false;
            }
            ++m_look_tries;
            // A live channel only needs proof that it moves, not a scale: the
            // game consumes only the part of a look delta its own tick accepts,
            // so a big poke under-measures degrees-per-count and the controller
            // then over-commands by an order of magnitude and spins the player.
            // Small poke = proof. The gain is found by feedback while aiming.
            static const float kProbeSizes[3] = { 24.f, 32.f, 40.f };
            m_look_units = kProbeSizes[(m_look_tries - 1) < 3 ? (m_look_tries - 1) : 2];
            m_look_base_yaw = fwd_yaw_deg(fwd);
            m_look_base_pitch = fwd_pitch_deg(fwd);
            m_look_peak_x = 0.f;
            m_look_peak_y = 0.f;
            m_look_start = now;
            if (!m_push_look((int)m_look_units, 0)) {
                m_look_supported = false;
                return false;
            }
            m_look_step = LkWaitYaw;
            return true;
        }

        if (m_look_step == LkWaitYaw) {
            const float d = wrap180(fwd_yaw_deg(fwd) - m_look_base_yaw);
            if (fabsf(d) > fabsf(m_look_peak_x)) m_look_peak_x = d;
            if (now - m_look_start < 170) return true;
            m_push_look(-(int)m_look_units, 0);
            m_look_start = now;
            m_look_step = LkRestYaw;
            return true;
        }

        if (m_look_step == LkRestYaw) {
            if (now - m_look_start < 130) return true;
            m_look_base_pitch = fwd_pitch_deg(fwd);
            m_look_start = now;
            m_push_look(0, (int)m_look_units);
            m_look_step = LkWaitPitch;
            return true;
        }

        if (m_look_step == LkWaitPitch) {
            const float d = fwd_pitch_deg(fwd) - m_look_base_pitch;
            if (fabsf(d) > fabsf(m_look_peak_y)) m_look_peak_y = d;
            if (now - m_look_start < 170) return true;
            m_push_look(0, -(int)m_look_units);
            m_look_start = now;
            m_look_step = LkRestPitch;
            return true;
        }

        // LkRestPitch
        if (now - m_look_start < 130) return true;
        const float apx = fabsf(m_look_peak_x);
        const float apy = fabsf(m_look_peak_y);
        if (apx >= 0.05f && apx <= 90.f) {
            // Seed the gain low and let the trim climb. Real sensitivity is
            // unknown because the game drops most of each oversized delta.
            m_look_dpc_x = 0.08f;
            m_look_sign_x = (m_look_peak_x >= 0.f) ? 1.f : -1.f;
            m_look_ready = true;
            m_look_pitch_ok = (apy >= 0.05f && apy <= 70.f);
            if (m_look_pitch_ok) {
                m_look_dpc_y = 0.08f;
                m_look_sign_y = (m_look_peak_y >= 0.f) ? 1.f : -1.f;
            }
            // Both axes start as guesses so the live trim owns the scale.
            m_fallback_x = true;
            m_fallback_y = m_look_pitch_ok;
            m_kx = 1.f;
            m_ky = 1.f;
            m_trim_x = 0;
            m_trim_y = 0;
            m_accum_x = m_accum_y = 0.f;
            // This path is the game's own tick, so the absolute model and the
            // off-screen channel hunt are done for the session.
            m_rot_cal_done = true;
            m_cal_done = true;
            m_cal_step = CalNone;
            m_rot_step = RotIdle;
            m_yaw_step = YawIdle;
            if (m_set_yaw_mode) m_set_yaw_mode(4);
        } else {
            m_look_retry_at = now + 900;
        }
        m_look_step = LkIdle;
        return true;
    }

    uint32_t rng() {
        m_rng ^= m_rng << 13;
        m_rng ^= m_rng >> 17;
        m_rng ^= m_rng << 5;
        return m_rng;
    }
    float rng_unit() { return (float)(rng() & 0xFFFFFFu) / 16777215.f; }

    void pick_lock(const Entity& e, const AimbotConfig& cfg, const Matrix4x4& view,
                   int w, int h, const Vec2& center) {
        m_use_bone = false;
        m_bone = -1;
        m_hot = true;

        Vec3 cand[40];
        const int n = bone_candidates(e, cand, 40);

        if (cfg.bone_random) {
            if (n > 0) {
                m_bone = (int)(rng() % (uint32_t)n);
                m_use_bone = true;
            }
        } else if (cfg.closest_bone) {
            float best = FLT_MAX;
            int bi = -1;
            for (int i = 0; i < n; ++i) {
                Vec2 s;
                if (!world_to_screen(cand[i], s, view, w, h)) continue;
                const float dx = s.x - center.x, dy = s.y - center.y;
                const float d2 = dx * dx + dy * dy;
                if (d2 < best) { best = d2; bi = i; }
            }
            if (bi >= 0) { m_bone = bi; m_use_bone = true; }
        }

        const int c = cfg.hit_chance;
        if (c <= 0) m_hot = false;
        else if (c < 100) m_hot = ((int)(rng() % 100u) < c);
    }

    // An axis whose Degrees-per-count had to be borrowed is only a guess. Watch
    // the real error over a short window and trim the guess: many flips means
    // the write overshoots, a flat window means it barely moves. Measured axes
    // never enter here, they are already exact.
    static void trim_gain(float end_err, float start_err, int flips, int& downs, float& k) {
        if (flips >= 4 && downs < 3) {
            k = fmaxf(0.08f, k * 0.55f);
            ++downs;
        } else if (start_err > 2.f && end_err > 5.f && end_err > start_err * 0.85f) {
            k = fminf(32.f, k * 1.6f);
        }
    }

    void adapt_step(const Vec2& err, uint64_t tid) {
        if (tid != m_adapt_target) {
            m_adapt_target = tid;
            m_adapt_frames = 0;
            m_adapt_flips_x = m_adapt_flips_y = 0;
            m_adapt_end_x = m_adapt_end_y = 0.f;
            m_adapt_last_x = m_adapt_last_y = 0.f;
            return;
        }
        if (!m_fallback_x && !m_fallback_y) {
            // A measured scale is normally exact, but a view that damps the
            // write still under-delivers; keep watching so a stalled hold can
            // never sit there forever.
        }

        const float ax = fabsf(err.x), ay = fabsf(err.y);
        if (m_adapt_frames == 0) {
            m_adapt_start_x = ax; m_adapt_start_y = ay;
            m_adapt_end_x = ax;   m_adapt_end_y = ay;
            m_adapt_last_x = err.x; m_adapt_last_y = err.y;
            m_adapt_flips_x = m_adapt_flips_y = 0;
            ++m_adapt_frames;
            return;
        }
        ++m_adapt_frames;
        if (ax > 4.f) {
            if (err.x * m_adapt_last_x < 0.f) ++m_adapt_flips_x;
            m_adapt_last_x = err.x;
            m_adapt_end_x = ax;
        }
        if (ay > 4.f) {
            if (err.y * m_adapt_last_y < 0.f) ++m_adapt_flips_y;
            m_adapt_last_y = err.y;
            m_adapt_end_y = ay;
        }
        if (m_adapt_frames < 24) return;

        // A measured scale is exact. Only guessed axes get trimmed; steering a
        // measured axis with gain drift is what turns a lock into a rattle.
        if (m_fallback_x) trim_gain(m_adapt_end_x, m_adapt_start_x, m_adapt_flips_x, m_trim_x, m_kx);
        else m_kx = 1.f;
        if (m_fallback_y) trim_gain(m_adapt_end_y, m_adapt_start_y, m_adapt_flips_y, m_trim_y, m_ky);
        else m_ky = 1.f;
        m_adapt_frames = 0;
    }

    HWND m_game = nullptr;

    std::function<bool(int, int)> m_push_look;
    std::function<bool(float, float)> m_push_rot;
    std::function<bool(float)> m_push_yaw_b;
    std::function<bool(float)> m_push_char_yaw;
    std::function<float()> m_get_yaw_scale;
    std::function<void(bool)> m_set_rot_units;
    std::function<void(int)> m_set_yaw_mode;
    bool m_look_enabled = true;
    bool m_look_ok = true;
    bool m_rot_ok = true;
    int  m_yaw_chan = -1;          // -1 undecided, 0 rotation, 1 desired yaw, 2 body yaw, 3 mouse
    int  m_yaw_probe_chan = 1;
    int  m_yaw_probe_mask = 0;
    YawStep m_yaw_step = YawIdle;
    float m_yaw_units = 0.5f;
    float m_yaw_dpc = 57.2958f;    // degrees per native unit on the chosen channel
    float m_yaw_sign = 1.f;
    float m_yaw_base = 0.f;
    float m_yaw_peak = 0.f;
    uint64_t m_yaw_start = 0;

    LookStep m_look_step = LkIdle;
    bool  m_look_ready = false;      // look-input path proved it turns the camera
    bool  m_look_pitch_ok = false;   // ...and that it owns the vertical axis
    bool  m_look_supported = true;
    int   m_look_tries = 0;
    float m_look_units = 40.f;       // probe size, same units the game's mouse makes
    float m_look_dpc_x = 0.05f;
    float m_look_dpc_y = 0.05f;
    float m_look_sign_x = 1.f;
    float m_look_sign_y = 1.f;
    float m_look_base_yaw = 0.f;
    float m_look_base_pitch = 0.f;
    float m_look_peak_x = 0.f;
    float m_look_peak_y = 0.f;
    uint64_t m_look_start = 0;
    uint64_t m_look_retry_at = 0;

    RotStep m_rot_step = RotIdle;
    bool  m_rot_cal_done = false;
    float m_rot_peak = 0.f;
    bool  m_rot_horizontal = true;
    float m_rot_delta_x = 0.f, m_rot_delta_y = 0.f;
    uint64_t m_rot_stable_at = 0;
    Vec3 m_rot_base_fwd{};

    uint64_t m_target = 0;
    State m_state = Released;
    float m_accum_x = 0.f, m_accum_y = 0.f;
    float m_sm_yaw = 0.f, m_sm_pitch = 0.f;
    float m_cmd_vy = 0.f, m_cmd_vp = 0.f;
    bool  m_in_zone = false;
    uint64_t m_engage_at = 0;
    Vec2 m_err{};
    Vec2 m_aim_screen{};
    int m_sent_x = 0, m_sent_y = 0;
    bool m_has_aim_dir = false;
    Vec3 m_aim_dir{};
    Vec3 m_aim_point{};
    Vec3 m_smooth_pt{};
    uint64_t m_smooth_pt_target = 0;

    bool m_use_bone = false;
    int  m_bone = -1;
    bool m_hot = true;
    uint32_t m_rng = 0x9E3779B9u;

    // Velocity lead state.
    bool m_vel_valid = false;
    uint64_t m_vel_target = 0;
    uint64_t m_vel_t = 0;
    Vec3 m_vel_point{};

    // Live sensitivity calibration.
    CalStep m_cal_step = CalNone;
    bool m_cal_done = false;
    bool m_cal_enabled_prev = true;
    bool m_cal_failed_x = false;
    bool m_cal_failed_y = false;
    uint64_t m_cal_start = 0;
    uint64_t m_cal_restore_at = 0;
    uint64_t m_cal_retry_at = 0;
    int m_cal_attempts = 0;
    int m_cal_counts = 400;
    float m_dpc_x = 0.0383f;
    float m_dpc_y = 0.0383f;
    float m_sign_x = 1.f;
    float m_sign_y = -1.f;
    Vec3 m_cal_base_right{}, m_cal_base_up{}, m_cal_base_fwd{};

    // Fallback-axis self-trim, only used when a probe could not measure.
    bool  m_fallback_x = false;
    bool  m_fallback_y = false;
    float m_kx = 1.f, m_ky = 1.f;
    int   m_trim_x = 0, m_trim_y = 0;
    uint64_t m_adapt_target = 0;
    int   m_adapt_frames = 0;
    int   m_adapt_flips_x = 0, m_adapt_flips_y = 0;
    float m_adapt_start_x = 0.f, m_adapt_start_y = 0.f;
    float m_adapt_end_x = 0.f, m_adapt_end_y = 0.f;
    float m_adapt_last_x = 0.f, m_adapt_last_y = 0.f;
};
