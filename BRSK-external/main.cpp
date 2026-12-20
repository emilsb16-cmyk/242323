// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================


#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <mutex>
#include <ctime>

#include "driver/shmdriver.hpp"
#include "driver/memory.hpp"
#include "game/sdk.hpp"
#include "game/offsets.hpp"
#include "features/esp.hpp"
#include "features/aimbot.hpp"
#include "render/overlay.hpp"
#include "util/proc.hpp"
#include "util/math.hpp"

struct DebugState {
    int entity_count = 0;
    int drawn_count = 0;
    bool menu_open = false;
    bool click_through = true;
    bool have_view = false;
    bool driver_connected = false;
    uint32_t driver_last_status = 0;
    uint64_t local_ptr = 0;
    const char* aim_state = "";
    int aim_target_id = 0;
    int aim_bone = -1;
    bool aim_hot = false;
    float aim_err_x = 0.f, aim_err_y = 0.f;
    int aim_sent_x = 0, aim_sent_y = 0;
    float aim_dpc_x = 0.f, aim_dpc_y = 0.f;
    bool aim_calibrated = false;
    bool aim_calibrating = false;
    bool aim_look_ready = false;
    bool aim_look_pitch = false;
    float aim_ldpc_x = 0.f, aim_ldpc_y = 0.f;
    int aim_look_tries = 0;
    float aim_look_peak_x = 0.f, aim_look_peak_y = 0.f;
    float aim_gain_x = 1.f, aim_gain_y = 1.f;
    const char* aim_act = "";
    uint64_t look_ptr = 0;
    uint64_t look_writes = 0;
    uint64_t rot_ptr = 0;
    uint64_t rot_writes = 0;
    uint64_t yaw_writes = 0;
    uint64_t char_yaw_writes = 0;
    float rot_yaw = 0.f, rot_pitch = 0.f, des_yaw = 0.f, body_yaw = 0.f;
    int yaw_chan = 0;
    float look_yaw = 0.f, look_pitch = 0.f;
    bool look_angles_ok = false;
    float frame_ms = 0.f;
    int overlay_w = 0, overlay_h = 0;
};

DebugState dbg{};

#include "render/menu.cpp"

static void consoleColor(WORD color) {
    static HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out && out != INVALID_HANDLE_VALUE) SetConsoleTextAttribute(out, color);
}

static void consoleRed() { consoleColor(FOREGROUND_RED | FOREGROUND_INTENSITY); }
static void consoleGreen() { consoleColor(FOREGROUND_GREEN | FOREGROUND_INTENSITY); }
static void consoleReset() { consoleColor(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE); }

static std::string narrow(const std::wstring& ws) {
    if (ws.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.size(), s.data(), n, nullptr, nullptr);
    return s;
}

struct Logger {
    std::mutex mtx;
    std::ofstream file;
    explicit Logger(const char* path) { file.open(path, std::ios::out | std::ios::trunc); }
    void log(const std::string& line) {
        std::lock_guard<std::mutex> lk(mtx);
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_s(&tm, &t);
        char ts[32];
        std::strftime(ts, sizeof(ts), "%H:%M:%S", &tm);
        std::string out = std::string("[") + ts + "] " + line;
        std::cout << out << std::endl;
        if (file.is_open()) { file << out << std::endl; file.flush(); }
    }
};

int main() {
    HWND console = GetConsoleWindow();
    if (!console) {
        AllocConsole();
        console = GetConsoleWindow();
    }
    if (console) ShowWindow(console, SW_SHOW);

    SetConsoleTitleA("BRSK");
    Logger logger("logs.txt");
    logger.log("=== BRSK-external start ===");

    HANDLE single = CreateMutexW(nullptr, TRUE, L"Global\\BRSK-external_singleton");
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) {
        logger.log("another BRSK-external instance is already running, exiting");
        return 0;
    }

    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* ep) -> LONG {
        FILE* f = nullptr;
        if (fopen_s(&f, "logs.txt", "a") == 0 && f) {
            fprintf(f, "[crash] code=0x%08lX addr=%p\n",
                    (unsigned long)ep->ExceptionRecord->ExceptionCode,
                    (void*)ep->ExceptionRecord->ExceptionAddress);
            fclose(f);
        }
        return EXCEPTION_EXECUTE_HANDLER;
    });

    const wchar_t* kProcessName = L"ROB RUN.exe";

    consoleRed();
    {
        std::ostringstream oss; oss << "waiting for driver, expected build 0x" << std::hex << (unsigned)shm::buildId; logger.log(oss.str());
    }
    drv::ShmDriver driver;
    std::string lastDetail;
    unsigned waitTick = 0;
    while (!driver.connect()) {
        uint32_t st = driver.lastError();
        std::string detail = driver.detail() ? driver.detail() : "";
        if (detail != lastDetail) {
            logger.log(std::string("driver connect: ") + detail);
            lastDetail = detail;
        }
        if ((waitTick++ % 5) == 0) {
            std::ostringstream oss;
            oss << "still waiting for driver: st=0x" << std::hex << st
                << " caps=0x" << driver.remoteCaps() << std::dec
                << " detail=" << (detail.empty() ? "-" : detail);
            logger.log(oss.str());
        }
        uint32_t caps = driver.remoteCaps();
        if (st == 0xC00000BB && caps != 0) {
            std::cout << "\r[-] driver build mismatch (remote 0x" << std::hex << caps
                      << ", expected 0x" << (unsigned)shm::buildId << std::dec << "). rebuild/re-map to match. retrying...   " << std::flush;
        } else if (st == 0xC00000B5) {
            std::cout << "\r[-] driver mapped but no response (timeout). retrying...                        " << std::flush;
        } else if (st == 0xC0000022) {
            std::cout << "\r[-] STALE driver answered (0xc0000022 magic mismatch). An old mapped driver is still subscribed. Reboot to clear it, then re-map.   " << std::flush;
        } else {
            std::cout << "\r[-] driver not detected (st=0x" << std::hex << st << std::dec << "). retrying...                     " << std::flush;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    consoleGreen();
    {
        std::ostringstream oss; oss << "driver connected, build 0x" << std::hex << (unsigned)shm::buildId
                                    << " caps 0x" << driver.remoteCaps()
                                    << std::dec << " eng=" << driver.engineRevision()
                                    << " diag=0x" << std::hex << driver.engineDiag() << std::dec
                                    << " (" << driver.detail() << ")";
        logger.log(oss.str());
    }
    if (!driver.pteReady()) {
        uint64_t pr[16] = { 0 };
        if (driver.pteProbe(pr)) {
            std::ostringstream oss;
            oss << std::hex
                << "pte probe: ok=" << pr[0]
                << " pte=0x" << pr[1] << " pte_e=0x" << pr[2]
                << " pde=0x" << pr[3] << " pde_e=0x" << pr[4]
                << " ppe=0x" << pr[5] << " ppe_e=0x" << pr[6]
                << " pxe=0x" << pr[7] << " pxe_e=0x" << pr[8]
                << " pool_ptr=0x" << pr[12]
                << " alt/img/pool=" << std::dec << pr[9] << "/" << pr[10] << "/" << pr[11]
                << " slots=" << pr[13] << " stage=" << pr[14] << " why=" << pr[15];
            logger.log(oss.str());
        }
    }
    std::cout << "\r[+] driver detected and verified (build 0x" << std::hex << (unsigned)shm::buildId << std::dec << ").        " << std::endl;

    consoleRed();
    logger.log(std::string("waiting for game process: ") + narrow(kProcessName));
    std::cout << "[*] waiting for game process: " << narrow(kProcessName) << " ..." << std::endl;
    uint32_t pid = 0;
    while (!pid) {
        pid = findProcessId(kProcessName);
        if (!pid) {
            std::cout << "\r[-] game not found, waiting...          " << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
    consoleGreen();
    { std::ostringstream oss; oss << "game found pid " << pid; logger.log(oss.str()); }
    std::cout << "\r[+] game process found (pid " << pid << ").        " << std::endl;
    consoleReset();

    Memory mem;
    logger.log("attaching / resolving base...");
    std::cout << "[*] attaching / resolving base..." << std::endl;
    while (!mem.init(&driver, pid)) {
        std::cout << "\r[-] memory init failed (get_base), retrying..." << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    { std::ostringstream oss; oss << "attached, base 0x" << std::hex << mem.base(); logger.log(oss.str()); }
    std::cout << "\r[+] attached, base: 0x" << std::hex << mem.base() << std::dec << "        " << std::endl;

    logger.log("waiting for game window...");
    std::cout << "[*] waiting for game window..." << std::endl;
    HWND target_hwnd = nullptr;
    while (!target_hwnd) {
        target_hwnd = findWindowByPid(pid);
        if (!target_hwnd) {
            std::cout << "\r[-] window not found, waiting...        " << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
    logger.log("window found, starting overlay");
    std::cout << "\r[+] window found. starting overlay (INSERT/F2 menu, drag title bar)." << std::endl;

    Overlay overlay;
    if (!overlay.init(target_hwnd)) {
        MessageBoxW(nullptr, L"Overlay/DX11 init failed. Ensure target uses a compatible window and ImGui backends are linked.",
                    L"overlay", MB_ICONERROR);
        return 5;
    }

    GameSDK sdk;
    sdk.bind(&mem);

    Esp esp;
    Aimbot aimbot;
    aimbot.set_game_window(target_hwnd);
    aimbot.set_look_pusher([&sdk](int dx, int dy) { return sdk.push_look(dx, dy); });
    aimbot.set_rotation_pusher([&sdk](float dx, float dy) { return sdk.push_rotation_f(dx, dy); });
    aimbot.set_yaw_pusher([&sdk](float dx) { return sdk.push_desired_yaw_f(dx); });
    aimbot.set_char_yaw_pusher([&sdk](float dx) { return sdk.push_char_yaw_f(dx); });
    aimbot.set_yaw_scale_getter([&sdk]() { return sdk.yaw_scale(); });
    aimbot.set_rotation_units([&sdk](bool deg) { sdk.set_rotation_degrees(deg); });
    aimbot.set_yaw_mode([&sdk](int mode) { sdk.set_yaw_mode(mode); });

    EspConfig esp_cfg;
    AimbotConfig aim_cfg;
    bool unload = false;

    auto last_console = std::chrono::steady_clock::now();
    auto last_frame = std::chrono::steady_clock::now();
    int frames = 0;

    std::cout << "[+] overlay running. INSERT/F2 toggles menu, drag its title bar." << std::endl;

    bool resolved = sdk.resolve();
    {
        const auto& r = sdk.resolved();
        std::ostringstream oss; oss << "resolve: game_assembly=0x" << std::hex << r.game_assembly_base
                                    << " game=0x" << r.game
                                    << " game_model=0x" << r.game_model
                                    << " battle_model=0x" << sdk.display_battle_model()
                                    << " world_entities=0x" << sdk.display_world_entities()
                                    << " battle_camera=0x" << r.battle_camera
                                    << " local=0x" << sdk.display_local_character() << std::dec
                                    << " fov=" << r.fov
                                    << " ranges=" << sdk.heap_range_count()
                                    << " heapMB=" << (sdk.heap_bytes() / (1024 * 1024)) << std::dec
                                    << " (ok=" << (resolved ? "yes" : "no") << ")";
        if (!sdk.class_diag().empty()) oss << " [" << sdk.class_diag() << "]";
        if (!sdk.code_diag().empty()) oss << " [" << sdk.code_diag() << "]";
        logger.log(oss.str());
        std::cout << oss.str() << std::endl;
        if (!resolved) logger.log("resolve error: " + sdk.last_error());
    }

    int resolve_backoff_s = 4;
    auto next_resolve = std::chrono::steady_clock::now() + std::chrono::seconds(resolve_backoff_s);
    auto last_soft_revalidate = std::chrono::steady_clock::now();

    EspDraw ed;

    int frame_index = 0;
    auto prev_frame = std::chrono::steady_clock::now();
    auto last_ent_log = std::chrono::steady_clock::now();
    auto last_view_log = std::chrono::steady_clock::now();
    int fps_log_tenths = 0;
    while (overlay.state().running && !unload) {
        auto frame_start = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(frame_start - prev_frame).count();
        prev_frame = frame_start;
        if (dt <= 0.f || dt > 0.5f) dt = 0.016f;

        if (!overlay.begin_frame()) break;

        sdk.set_skeleton_enabled(esp_cfg.skeleton);
        bool chain_ok = sdk.refresh();
        if (!chain_ok) {
            auto now = std::chrono::steady_clock::now();
            if (now - last_soft_revalidate >= std::chrono::milliseconds(250)) {
                last_soft_revalidate = now;
                if (sdk.revalidate_game()) chain_ok = true;
            }
            if (!chain_ok && now >= next_resolve) {
                bool r = sdk.resolve();
                if (r) {
                    std::ostringstream oss; oss << "re-resolved: game=0x" << std::hex << sdk.resolved().game
                                                << " battle_model=0x" << sdk.display_battle_model() << std::dec;
                    if (!sdk.class_diag().empty()) oss << " [" << sdk.class_diag() << "]";
                    logger.log(oss.str());
                } else {
                    logger.log("re-resolve failed: " + sdk.last_error());
                }
                if (r) resolve_backoff_s = 4;
                else resolve_backoff_s = std::min(resolve_backoff_s * 2, 12);
                next_resolve = std::chrono::steady_clock::now() + std::chrono::seconds(resolve_backoff_s);
            }
        }

        const bool world_ready = sdk.world_ready();

        const int w = overlay.state().width;
        const int h = overlay.state().height;

        Matrix4x4 view{};
        bool have_view = sdk.read_view_matrix(view, w, h);

        const std::vector<Entity>& entities = sdk.entities();
        Vec3 local_pos = sdk.local_position();

        Vec3 cam_pos{}, cam_right{}, cam_up{}, cam_fwd{};
        if (have_view && world_ready) {
            cam_pos = sdk.aim_camera_position();
            sdk.camera_basis(cam_right, cam_up, cam_fwd);
            aimbot.run(entities, cam_pos, cam_right, cam_up, cam_fwd,
                       view, w, h, aim_cfg, dt);
        } else {
            static const std::vector<Entity> no_entities;
            aimbot.run(no_entities, local_pos, Vec3{ 1, 0, 0 }, Vec3{ 0, 1, 0 }, Vec3{ 0, 0, 1 },
                       view, w, h, aim_cfg, dt);
        }

        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        const bool esp_ready = have_view && world_ready;
        if (esp_ready) {
            esp.build(ed, entities, local_pos, view, w, h, esp_cfg);
            build_arrows(ed, entities, cam_pos, cam_right, cam_up, cam_fwd,
                         view, w, h, esp_cfg);
            draw_esp(bg, ed);
            draw_fov_circle(bg, w, h, aim_cfg);

            if (aimbot.target() && aimbot.state() != Aimbot::Released) {
                Vec2 sp = aimbot.aim_screen();
                if (sp.x != 0.f || sp.y != 0.f) {
                    bg->AddCircle(ImVec2(sp.x, sp.y), 5.f, IM_COL32(225, 228, 236, 220), 16, 1.6f);
                    bg->AddCircle(ImVec2(sp.x, sp.y), 2.f, IM_COL32(246, 248, 252, 230), 12, 1.0f);
                }
            }

            static bool logged_w2s = false;
            if (!logged_w2s && !entities.empty()) {
                const auto& e = entities[0];
                Vec2 feet_s{}, head_s{};
                bool w2s_ok = world_to_screen(e.position, feet_s, view, w, h);
                {
                    std::ostringstream oss;
                    oss << "[w2s_dbg] ent0 id=" << e.id
                        << " pos=(" << e.position.x << "," << e.position.y << "," << e.position.z << ")"
                        << " w2s=" << (w2s_ok ? "ok" : "fail")
                        << " cam=(" << sdk.resolved().battle_camera << ")"
                        << " fov=" << sdk.resolved().fov
                        << " screen=" << w << "x" << h
                        << " dist=" << local_pos.distance(e.position);
                    logger.log(oss.str());
                }
                logged_w2s = true;
            }
        } else {
            ed.boxes.clear();
            ed.texts.clear();
            ed.lines.clear();
            ed.circles.clear();
            ed.imgs.clear();
            bg->AddText(ImVec2(20, 20), IM_COL32(255, 200, 80, 220),
                        !chain_ok ? "resolving game world (see console)..."
                                  : (world_ready ? "waiting for camera..."
                                                 : "waiting for world..."));
        }

        overlay.begin_menu_frame();
        render_menu(overlay.state().menu_open, esp_cfg, aim_cfg, unload);
        overlay.end_frame();
        auto tp4 = std::chrono::steady_clock::now();

        auto now = std::chrono::steady_clock::now();

        dbg.frame_ms = std::chrono::duration<float, std::milli>(now - frame_start).count();
        dbg.entity_count = (int)entities.size();
        dbg.drawn_count = (int)(ed.boxes.size() + ed.texts.size() + ed.lines.size());
        dbg.have_view = have_view;
        dbg.menu_open = overlay.state().menu_open;
        dbg.click_through = overlay.state().click_through;
        dbg.aim_state = aimbot.state_name();
        dbg.aim_bone = aimbot.locked_bone();
        dbg.aim_hot = aimbot.locked_hot();
        dbg.aim_err_x = aimbot.screen_error().x;
        dbg.aim_err_y = aimbot.screen_error().y;
        dbg.aim_sent_x = aimbot.sent_x();
        dbg.aim_sent_y = aimbot.sent_y();
        dbg.aim_dpc_x = aimbot.deg_per_count_x();
        dbg.aim_dpc_y = aimbot.deg_per_count_y();
        dbg.aim_calibrated = aimbot.calibrated();
        dbg.aim_calibrating = aimbot.calibrating();
        dbg.aim_look_ready = aimbot.look_ready();
        dbg.aim_look_pitch = aimbot.look_pitch_ready();
        dbg.aim_ldpc_x = aimbot.look_dpc_x();
        dbg.aim_ldpc_y = aimbot.look_dpc_y();
        dbg.aim_look_tries = aimbot.look_tries();
        dbg.aim_look_peak_x = aimbot.look_probe_peak_x();
        dbg.aim_look_peak_y = aimbot.look_probe_peak_y();
        dbg.aim_gain_x = aimbot.gain_x();
        dbg.aim_gain_y = aimbot.gain_y();
        dbg.aim_act = aimbot.actuator_name();
        dbg.look_ptr = sdk.look_input_model();
        dbg.look_writes = sdk.look_writes();
        dbg.look_angles_ok = sdk.read_look_angles(dbg.look_yaw, dbg.look_pitch);
        dbg.rot_ptr = sdk.rotation_model();
        dbg.rot_writes = sdk.rotation_writes();
        dbg.yaw_writes = sdk.yaw_writes();
        dbg.char_yaw_writes = sdk.char_yaw_writes();
        dbg.yaw_chan = sdk.yaw_mode();
        sdk.read_rotation(dbg.rot_yaw, dbg.rot_pitch);
        sdk.read_desired_yaw(dbg.des_yaw);
        sdk.read_char_yaw(dbg.body_yaw);
        dbg.aim_target_id = 0;
        if (uint64_t t = aimbot.target()) {
            for (const auto& e : entities) if (e.ptr == t) { dbg.aim_target_id = e.id; break; }
        }
        dbg.local_ptr = sdk.display_local_character();
        dbg.overlay_w = w;
        dbg.overlay_h = h;
        dbg.driver_connected = driver.isConnected();
        dbg.driver_last_status = driver.lastError();

        if (now - last_view_log >= std::chrono::seconds(30)) {
            logger.log("view: " + sdk.view_diag() + " [" + sdk.chain_diag() +
                       "] entities=" + std::to_string(entities.size()));
            if (!sdk.names_diag().empty())
                logger.log("names:" + sdk.names_diag());
            if (!sdk.view_dump().empty())
                logger.log("view_dump: " + sdk.view_dump());
            last_view_log = now;
        }

        // Aim probe: how far the camera actually turned versus how many counts
        // left this process in the same second, and why the selector skipped
        // everyone. Only logged while the aim key is held.
        {
            static Vec3 prev_fwd{};
            static bool prev_ok = false;
            static int sent_acc = 0;
            static auto last_probe = std::chrono::steady_clock::now();
            sent_acc += std::abs(dbg.aim_sent_x) + std::abs(dbg.aim_sent_y);

            const bool have_cam = have_view && world_ready;
            const auto tnow = std::chrono::steady_clock::now();
            const float probe_dt = std::chrono::duration<float>(tnow - last_probe).count();
            const bool held = aimbot.state() != Aimbot::Released &&
                              aimbot.state() != Aimbot::Off;

            if (have_cam && prev_ok && held && probe_dt >= 1.0f) {
                const float dp = prev_fwd.x * cam_fwd.x + prev_fwd.y * cam_fwd.y +
                                 prev_fwd.z * cam_fwd.z;
                const float turn = std::acos(std::max(-1.f, std::min(1.f, dp))) * 57.2957795f;

                float near_px = -1.f;
                int nloc = 0, ndead = 0, nrange = 0, nw2s = 0;
                for (const auto& e : entities) {
                    if (e.local) { ++nloc; continue; }
                    if (e.dead) { ++ndead; continue; }
                    if (cam_pos.distance(e.position) > aim_cfg.max_range) { ++nrange; continue; }
                    Vec2 sp;
                    if (!world_to_screen(Aimbot::aim_point(e, aim_cfg.region), sp, view, w, h)) { ++nw2s; continue; }
                    const float ddx = sp.x - w * 0.5f, ddy = sp.y - h * 0.5f;
                    const float px = std::sqrt(ddx * ddx + ddy * ddy);
                    if (near_px < 0.f || px < near_px) near_px = px;
                }

                std::ostringstream oss;
                oss << "aimdbg turn=" << std::fixed << std::setprecision(2) << turn
                    << "deg sent=" << sent_acc
                    << " act=" << dbg.aim_act
                    << " rot=0x" << std::hex << dbg.rot_ptr << std::dec
                    << " rw=" << dbg.rot_writes
                    << " yw=" << dbg.yaw_writes
                    << " yc=" << dbg.yaw_chan
                    << " ry=" << std::setprecision(1) << dbg.rot_yaw << "/" << dbg.rot_pitch
                    << " dy=" << dbg.des_yaw
                    << " cw=" << dbg.char_yaw_writes
                    << " ty=" << std::setprecision(2) << dbg.body_yaw
                    << " lip=0x" << std::hex << dbg.look_ptr << std::dec
                    << " lw=" << dbg.look_writes
                    << " look=" << std::setprecision(1) << dbg.look_yaw << "/" << dbg.look_pitch
                    << " ldpc=" << std::setprecision(3) << dbg.aim_ldpc_x << "/" << dbg.aim_ldpc_y
                    << " lp=" << (dbg.aim_look_ready ? (dbg.aim_look_pitch ? "1/1" : "1/0") : "0/0")
                    << " lt=" << dbg.aim_look_tries
                    << " lpk=" << std::setprecision(2) << dbg.aim_look_peak_x << "/" << dbg.aim_look_peak_y
                    << " k=" << std::setprecision(2) << dbg.aim_gain_x << "/" << dbg.aim_gain_y
                    << " err=" << std::setprecision(0) << dbg.aim_err_x << "/" << dbg.aim_err_y
                    << " fov=" << std::setprecision(0) << aim_cfg.fov
                    << " near=" << std::setprecision(0) << near_px
                    << " px skip[local=" << nloc << " dead=" << ndead
                    << " range=" << nrange << " w2s=" << nw2s << "]";
                logger.log(oss.str());
                sent_acc = 0;
                last_probe = tnow;
            }
            if (have_cam) { prev_fwd = cam_fwd; prev_ok = true; }
        }

        frames++;
        float sec = std::chrono::duration<float>(now - last_console).count();
        if (sec >= 1.0f) {
            std::ostringstream oss;
            oss << "fps=" << std::fixed << std::setprecision(1) << (frames / sec)
                << " frame=" << std::setprecision(2) << dbg.frame_ms << "ms"
                << " view=" << (dbg.have_view ? "ok" : "no")
                << " ents=" << dbg.entity_count
                << " drawn=" << dbg.drawn_count
                << " local=0x" << std::hex << dbg.local_ptr << std::dec
                << " battle_model=0x" << std::hex << sdk.display_battle_model()
                << " world=0x" << std::hex << sdk.display_world_entities() << std::dec
                << " overlay=" << dbg.overlay_w << "x" << dbg.overlay_h
                << " drv_st=0x" << std::hex << dbg.driver_last_status << std::dec
                << " menu=" << (dbg.menu_open ? "open" : "closed")
                << " aim=" << dbg.aim_state
                << " tgt=" << dbg.aim_target_id
                << " err=" << std::setprecision(1) << dbg.aim_err_x << "/" << dbg.aim_err_y
                << " sent=" << dbg.aim_sent_x << "/" << dbg.aim_sent_y
                << " dpc=" << std::setprecision(4) << dbg.aim_dpc_x << "/" << dbg.aim_dpc_y
                << " act=" << dbg.aim_act
                << " rot=0x" << std::hex << dbg.rot_ptr << std::dec
                << " rw=" << dbg.rot_writes
                << " yw=" << dbg.yaw_writes
                << " yc=" << dbg.yaw_chan
                << " ry=" << std::setprecision(1) << dbg.rot_yaw << "/" << dbg.rot_pitch
                << " dy=" << dbg.des_yaw
                << " cw=" << dbg.char_yaw_writes
                << " ty=" << std::setprecision(2) << dbg.body_yaw
                << " lip=0x" << std::hex << dbg.look_ptr << std::dec
                << " lw=" << dbg.look_writes
                << " look=" << std::setprecision(1) << dbg.look_yaw << "/" << dbg.look_pitch
                << (dbg.look_angles_ok ? "" : "(bad)")
                << (dbg.aim_calibrating ? " (cal)" : (dbg.aim_calibrated ? " (ok)" : ""));
            std::string line = oss.str();
            std::cout << "[dbg] " << line << "          \r" << std::flush;
            if (++fps_log_tenths >= 10) {
                fps_log_tenths = 0;
                logger.log(line);
            }
        }

        frame_index++;

        {
            const auto target = frame_start +
                std::chrono::milliseconds(overlay.state().menu_open ? 4 : 8);
            const auto t2 = std::chrono::steady_clock::now();
            if (target > t2) std::this_thread::sleep_until(target);
        }
    }

    overlay.shutdown();
    driver.shutdown();
    logger.log("exit");
    return 0;
}
