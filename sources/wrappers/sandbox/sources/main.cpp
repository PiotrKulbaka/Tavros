#include "render_app_base.hpp"

#include "free_camera.hpp"
#include "level_inspector.hpp"
#include "ogf_animated_model.hpp"
#include "ogf_library.hpp"
#include "ogf_viewer_scene.hpp"

#include <tavros/assets/asset_manager.hpp>
#include <tavros/assets/providers/filesystem_provider.hpp>
#include <tavros/core/logger/logger.hpp>
#include <tavros/core/math.hpp>
#include <tavros/renderer/render_system.hpp>
#include <tavros/renderer/renderer/debug_renderer.hpp>
#include <tavros/system/application.hpp>
#include <tavros/tef/loader.hpp>
#include <tavros/input/input_manager.hpp>

#include <tavros/ui/all.hpp>

#include <tavros/core/debug/debug.hpp>

#include <tracy/Tracy.hpp>

#include <array>

static tavros::core::logger logger("main");

namespace ogf = tavros::sandbox::ogf;

namespace
{
    constexpr float k_fov_y = 70.0f * 3.14159265358979f / 180.0f;
    constexpr int   k_max_list_items = 1000; // every item of a dropdown is a widget
    constexpr float k_click_radius = 4.0f;  // px, a bigger movement is a camera drag
} // namespace

#define TAV_FATAL_IF(expr, msg)      \
    do {                             \
        if ((expr)) {                \
            logger.fatal("{}", msg); \
            ::std::abort();          \
        }                            \
    } while (0)

class main_window : public app::render_app_base
{
public:
    main_window(tavros::core::string_view name, tavros::core::shared_ptr<tavros::assets::asset_manager> am)
        : app::render_app_base(name)
        , m_am(am)
    {
        class tavros_engine_file_provider : public tavros::tef::source_provider
        {
        public:
            explicit tavros_engine_file_provider(tavros::core::shared_ptr<tavros::assets::asset_manager> am)
                : m_am(std::move(am))
            {
            }

            tavros::core::string load(tavros::core::string_view path) override
            {
                return m_am->read_text(path);
            }

        private:
            tavros::core::shared_ptr<tavros::assets::asset_manager> m_am;
        };

        // tavros::ui::text_input_view::set_clipboard(tavros::system::make_clipboard());

        auto loader = tavros::tef::loader(std::move(tavros::core::make_unique<tavros_engine_file_provider>(am)));
        auto config = loader.load("config.tef");
        m_ws = std::move(config);
        TAV_FATAL_IF(!m_ws, "falied to load config.tef");
    }

    ~main_window() override = default;

    // ------------------------------------------------------------------
    // Lifecycle
    // ------------------------------------------------------------------

    void init() override
    {
        ZoneScopedNC("AppInit", 0x607D8B);
        init_renderer();
        init_resources();
        init_ui();
        show();
    }

    void shutdown() override
    {
        ZoneScopedNC("AppShutdown", 0x607D8B);
        m_ui = nullptr;
        m_renderer = nullptr;
    }

    // ------------------------------------------------------------------
    // Render loop
    // ------------------------------------------------------------------

    void render(tavros::input::event_args_queue_view events, std::chrono::microseconds time_us) override
    {
        ZoneScopedNC("Frame", 0xFFFFFF);
        const float dt = static_cast<float>(time_us.count()) / 1'000'000.0f;

        m_input_manager.begin_frame(tavros::system::application::instance().highp_time_us());
        m_ui->process_input(events, scale());
        handle_window_resize();
        m_free_cam.update(m_input_manager, time_us);

        poll_filters();
        m_level.update();
        update_animation(dt);
        handle_picking();

        draw_scene();

        m_renderer->begin_frame(time_us.count());
        m_renderer->add_data(tavros::renderer::fd_camera{m_free_cam.camera()});
        m_renderer->add_data(tavros::renderer::fd_graphics_settings{m_msaa}); // MSAA
        m_renderer->add_data(tavros::renderer::fd_debug_draw_data{m_dbg_renderer.take()});

        update_hud(dt);
        update_info();

        const auto size = m_input_manager.window_size();
        m_ui->process_frame({0.0f, 0.0f, static_cast<float>(size.width), static_cast<float>(size.height)}, dt);

        m_renderer->end_frame();
        m_input_manager.end_frame();

        FrameMark;
    }

private:
    // ==================================================================
    // Scene
    // ==================================================================

    void draw_scene()
    {
        if (m_cb_grid.is_checked()) {
            using tavros::math::color32;
            using tavros::math::mat4;
            using tavros::math::vec4;

            const vec4    axes[3] = {vec4(1.0f, 0.0f, 0.0f, 0.0f), vec4(0.0f, 1.0f, 0.0f, 0.0f), vec4(0.0f, 0.0f, 1.0f, 0.0f)};
            const color32 colors[3] = {color32(167, 56, 83, 255), color32(107, 142, 35, 255), color32(59, 131, 189, 255)};

            mat4                                 transform(1.0f);
            tavros::renderer::debug_grid_style_t style;

            const int u = m_grid_plane; // XY, YZ, ZX
            const int v = (u + 1) % 3;
            transform[0] = axes[u];
            transform[1] = axes[v];
            transform[2] = axes[(u + 2) % 3];
            style.axis_u_color = colors[u];
            style.axis_v_color = colors[v];
            m_dbg_renderer.grid(transform, style);
        }

        if (m_cb_skybox.is_checked() && m_sky_textures[m_sky_index].is_ready()) {
            m_dbg_renderer.skybox(m_sky_textures[m_sky_index]->gpu_texture());
        }

        m_stats = m_scene.draw(m_dbg_renderer, m_model, m_view, m_free_cam.camera().position());
        m_stats.mesh_triangles += m_level.draw(m_dbg_renderer);
    }

    void update_animation(float dt)
    {
        const auto before = m_model.offset();
        m_model.update(dt);

        // The list follows the sequence
        if (m_model.current_index() != m_shown_motion) {
            sync_motion_list();
        }

        // The camera moves together with the root motion
        if (m_cb_follow.is_checked()) {
            const auto delta = m_model.offset() - before;
            if (delta.x != 0.0f || delta.y != 0.0f) {
                m_free_cam.set_pivot(m_free_cam.pivot() + delta);
            }
        }
    }

    // A click (not a drag) on a collision shape selects its bone. The UI does not pass its events here
    void handle_picking()
    {
        const bool down = m_input_manager.is_mouse_button_held(tavros::input::mouse_button::left);
        const auto mouse = m_input_manager.mouse_pos();

        if (down && !m_left_down) {
            m_press_x = static_cast<float>(mouse.x);
            m_press_y = static_cast<float>(mouse.y);
        }

        const float dx = static_cast<float>(mouse.x) - m_press_x;
        const float dy = static_cast<float>(mouse.y) - m_press_y;
        if (!down && m_left_down && m_view.show_collision && dx * dx + dy * dy <= k_click_radius * k_click_radius) {
            const auto size = m_input_manager.window_size();
            if (size.width > 0 && size.height > 0) {
                auto ray = ogf::make_mouse_ray(
                    m_free_cam.camera(), m_press_x, m_press_y,
                    static_cast<float>(size.width), static_cast<float>(size.height), k_fov_y
                );
                ray.origin = ray.origin - m_view.position;
                select_bone(ogf::pick_bone(m_model, ray));
            }
        }
        m_left_down = down;
    }

    // ==================================================================
    // Model library
    // ==================================================================

    static std::string text_of(const tavros::ui::text_field& field)
    {
        return ogf::trim(std::string(std::string_view(field.text())));
    }

    void scan_folder()
    {
        const auto root = ogf::to_path(text_of(m_in_folder));

        std::error_code ec;
        if (root.empty() || !std::filesystem::is_directory(root, ec)) {
            m_lb_library.set_text("Folder not found");
            return;
        }
        m_root_folder = root;
        m_files = ogf::scan_models(root);
        logger.info("Found {} .ogf models", m_files.size());
        fill_model_list();
    }

    void fill_model_list()
    {
        const auto filter = ogf::to_lower(text_of(m_in_model_filter));

        std::vector<std::string> names;
        m_file_map.clear();
        std::size_t matched = 0;
        for (std::size_t i = 0; i < m_files.size(); ++i) {
            if (!filter.empty() && ogf::to_lower(m_files[i]).find(filter) == std::string::npos) {
                continue;
            }
            ++matched;
            if (static_cast<int>(names.size()) < k_max_list_items) {
                names.push_back(m_files[i]);
                m_file_map.push_back(static_cast<int>(i));
            }
        }

        m_syncing = true;
        m_dd_model.set_items(names);
        m_syncing = false;

        tavros::core::long_string text;
        text.fprint("Models: {}, matched: {}, listed: {}", m_files.size(), matched, names.size());
        m_lb_library.set_text(text);
    }

    void load_model(const std::filesystem::path& path)
    {
        ZoneScopedNC("LoadModel", 0x607D8B);

        const auto data = ogf::read_file(path);
        if (data.empty()) {
            m_lb_status.set_text("Cannot read the file");
            return;
        }

        const auto read_omf = [&path](const std::string& ref) {
            std::vector<ogf::file_data> files;
            for (const auto& file : ogf::find_motion_files(ref, path)) {
                logger.info("Loading motions: {}", ogf::to_utf8(file));
                files.push_back(ogf::read_file(file));
            }
            if (files.empty()) {
                logger.warning("Motion file not found: {}", ref);
            }
            return files;
        };
        const auto warn = [](const std::string& ref, const char* error) {
            logger.warning("Motions '{}': {}", ref, error);
        };

        ogf::animated_model loaded;
        loaded.options.lods = m_cb_load_lods.is_checked();
        loaded.options.collision = m_cb_load_collision.is_checked();
        loaded.options.animations = m_cb_load_anims.is_checked();
        loaded.playing = m_cb_play.is_checked();
        loaded.loop = m_cb_loop.is_checked();
        loaded.speed = m_model.speed;
        loaded.set_root_motion(m_cb_root_motion.is_checked());

        const char* error = loaded.load_from_memory(data.data(), data.size(), read_omf, warn);
        if (error) {
            logger.error("Model '{}': {}", ogf::to_utf8(path), error);
        }
        if (loaded.source().meshes.empty()) {
            m_lb_status.set_text(error ? error : "No geometry"); // keep the current model
            return;
        }

        m_model = std::move(loaded);
        m_model_path = path;
        m_userdata = ogf::read_userdata(data.data(), data.size());
        m_motion_refs = ogf::motion_refs(data.data(), data.size());
        m_view.selected_bone = -1;
        m_view.selected_mesh = -1;

        refresh_model_ui();
        focus_model();
        m_lb_status.set_text(error ? error : "Loaded");
    }

    void dump_structure()
    {
        const auto data = ogf::read_file(m_model_path);
        if (data.empty()) {
            logger.warning("No model to dump");
            return;
        }
        logger.info("Structure of '{}', {} bytes", ogf::to_utf8(m_model_path), data.size());
        ogf::dump_chunks(data.data(), data.size(), [](const std::string& line) { logger.info("{}", line); });

        if (!m_userdata.empty()) {
            logger.info("Userdata:\n{}", m_userdata);
        }
        for (const auto& ref : m_motion_refs) {
            logger.info("Motion reference: {}", ref);
        }
        for (const auto& b : m_model.bones().bones) {
            logger.info("Bone '{}', parent {}, material '{}', mass {:.2f}", b.name, b.parent, b.material, b.mass);
        }
        for (const auto& m : m_model.motions()) {
            logger.info("Motion '{}': {} frames, {:.2f} s", m.name, m.frame_count, m.duration());
        }
    }

    void focus_model()
    {
        const auto  box = m_model.bounds();
        const auto  center = (box.min + box.max) * 0.5f;
        const auto  half = (box.max - box.min) * 0.5f;
        const float radius = std::sqrt(half.x * half.x + half.y * half.y + half.z * half.z);

        m_free_cam.set_pivot(center + m_view.position);
        m_free_cam.set_orbit_dist(std::max(radius * 3.0f, 0.5f));
    }

    // ==================================================================
    // Model UI
    // ==================================================================

    void refresh_model_ui()
    {
        m_syncing = true;

        std::vector<std::string> meshes{"All submeshes"};
        const auto&              source = m_model.source().meshes;
        for (std::size_t i = 0; i < source.size(); ++i) {
            const auto& texture = source[i].texture;
            const auto  slash = texture.find_last_of("\\/");
            const auto  name = slash == std::string::npos ? texture : texture.substr(slash + 1);
            meshes.push_back(std::to_string(i) + ": " + (name.empty() ? "no texture" : name));
        }
        m_dd_mesh.set_items(meshes);
        m_dd_mesh.set_selected_index(0);

        std::vector<std::string> lods;
        for (int i = 0; i < m_model.lod_level_count(); ++i) {
            lods.push_back("LOD " + std::to_string(i) + ": " + std::to_string(m_model.triangle_count(i)) + " tris");
        }
        m_dd_lod.set_items(lods);
        m_dd_lod.set_selected_index(0);

        // The indentation shows the hierarchy
        const auto&              bones = m_model.bones().bones;
        std::vector<std::string> names{"No bone"};
        for (std::size_t i = 0; i < bones.size(); ++i) {
            int depth = 0;
            for (int p = bones[i].parent; p >= 0; p = bones[p].parent) {
                ++depth;
            }
            names.push_back(std::string(static_cast<std::size_t>(depth), ' ') + bones[i].name);
        }
        m_dd_bone.set_items(names);
        m_dd_bone.set_selected_index(0);
        m_syncing = false;

        fill_motion_list();

        // Start with the first "idle" motion, or just the first one
        const auto& motions = m_model.motions();
        int         start = motions.empty() ? -1 : 0;
        for (std::size_t i = 0; i < motions.size(); ++i) {
            if (motions[i].name.find("idle") != std::string::npos) {
                start = static_cast<int>(i);
                break;
            }
        }
        m_model.select_motion(start);
        sync_motion_list();
    }

    void fill_motion_list()
    {
        const auto filter = ogf::to_lower(text_of(m_in_anim_filter));

        std::vector<std::string> names{"bind pose"};
        m_motion_map.assign(1, -1);
        const auto& motions = m_model.motions();
        for (std::size_t i = 0; i < motions.size() && static_cast<int>(names.size()) < k_max_list_items; ++i) {
            if (filter.empty() || motions[i].name.find(filter) != std::string::npos) {
                names.push_back(motions[i].name);
                m_motion_map.push_back(static_cast<int>(i));
            }
        }

        m_syncing = true;
        m_dd_anim.set_items(names);
        m_syncing = false;
        sync_motion_list();
    }

    void sync_motion_list()
    {
        m_shown_motion = m_model.current_index();
        const auto it = std::find(m_motion_map.begin(), m_motion_map.end(), m_shown_motion);

        m_syncing = true;
        m_dd_anim.set_selected_index(it == m_motion_map.end() ? -1 : static_cast<int32>(it - m_motion_map.begin()));
        m_syncing = false;
    }

    void poll_filters()
    {
        if (auto text = text_of(m_in_model_filter); text != m_model_filter) {
            m_model_filter = std::move(text);
            fill_model_list();
        }
        if (auto text = text_of(m_in_anim_filter); text != m_anim_filter) {
            m_anim_filter = std::move(text);
            fill_motion_list();
        }
    }

    void select_bone(int bone)
    {
        m_view.selected_bone = bone;
        m_dd_bone.set_selected_index(bone + 1);
    }

    void apply_position()
    {
        m_view.position = tavros::math::vec3(
            static_cast<float>(m_in_position[0].value()),
            static_cast<float>(m_in_position[1].value()),
            static_cast<float>(m_in_position[2].value())
        );
    }

    void reset_position()
    {
        for (auto& in : m_in_position) {
            in.set_value(10.0);
        }
        apply_position(); // set_value() does not call on_changed
    }

    void step_motion(int step)
    {
        // -1 is the bind pose
        const int count = static_cast<int>(m_model.motions().size()) + 1;
        m_model.select_motion((m_model.current_index() + 1 + step + count) % count - 1);
        sync_motion_list();
    }

    // "name; name; name"
    void play_sequence()
    {
        const auto text = ogf::to_lower(text_of(m_in_sequence));

        std::vector<int> queue;
        std::string      missing;
        for (std::size_t begin = 0; begin <= text.size();) {
            auto end = text.find(';', begin);
            end = end == std::string::npos ? text.size() : end;

            const auto name = ogf::trim(std::string_view(text).substr(begin, end - begin));
            if (!name.empty()) {
                const int index = m_model.find_motion(name);
                if (index >= 0) {
                    queue.push_back(index);
                } else {
                    missing += missing.empty() ? name : ", " + name;
                }
            }
            begin = end + 1;
        }

        // Nothing is played if a name is wrong
        if (!missing.empty()) {
            logger.warning("Unknown motions: {}", missing);
            m_lb_sequence.set_text("Unknown: " + missing);
            return;
        }
        if (queue.empty()) {
            m_lb_sequence.set_text("The sequence is empty");
            return;
        }
        m_model.play_sequence(std::move(queue));
        m_cb_play.set_checked(true);
        m_lb_sequence.set_text("Playing");
        sync_motion_list();
    }

    // ==================================================================
    // Init helpers
    // ==================================================================

    void init_renderer()
    {
        m_renderer = tavros::core::make_shared<tavros::renderer::render_system>(m_am, m_ws, native_handle());
        TAV_FATAL_IF(!m_renderer, "Failed to create render system.");
        reset_camera();
    }

    void init_resources()
    {
        auto* rm = m_renderer->resource_manager();

        m_sky_textures.push_back(rm->load_texture("tex.cloudy_sky"));
        m_sky_textures.push_back(rm->load_texture("tex.cloudy_sunset_sky"));
        m_sky_textures.push_back(rm->load_texture("tex.pure_sunset_sky"));
    }

    void reset_camera()
    {
        m_free_cam.set_orientation(tavros::math::quat::look_rotation(tavros::math::vec3(-1.0f, -1.0f, -0.5f), tavros::math::vec3(0.0f, 0.0f, 1.0f)));
        m_free_cam.set_pivot(tavros::math::vec3(0.0f));
        m_free_cam.set_orbit_dist(5.0f);
    }

    void init_ui()
    {
        using namespace tavros::ui;

        m_ui = tavros::core::make_unique<ui_root>(m_renderer);
        m_ui->set_unprocessed_event_listener([this](const tavros::input::event_args& e) {
            m_input_manager.process_event(e);
        });

        // The menu on the left, the statistics and the information on the right
        m_ui->root().add_child(&m_menu, &m_right);

        init_menu();
        init_right_column();

        scan_folder();
    }

    static void setup_button(tavros::ui::button& b, const char* text, std::function<void()> action)
    {
        b.label().set_text(text);
        b.set_on_click([action = std::move(action)](tavros::ui::button&) { action(); });
    }

    static void setup_checkbox(tavros::ui::checkbox& cb, const char* text, bool checked, std::function<void(bool)> changed = {})
    {
        cb.set_text(text);
        cb.set_checked(checked);
        if (changed) {
            cb.set_on_toggled([changed = std::move(changed)](tavros::ui::checkbox& c) { changed(c.is_checked()); });
        }
    }

    static void setup_ssaa(tavros::ui::radio_button& rb, const char* text, bool checked, std::function<void(bool)> changed = {})
    {
        rb.set_text(text);
        rb.set_checked(checked);
        if (changed) {
            rb.set_on_checked([changed = std::move(changed)](tavros::ui::radio_button& c) { changed(c.is_checked()); });
        }
    }

    static void setup_field(tavros::ui::text_field& field, const char* text)
    {
        field.set_columns(40);
        field.set_text(text);
        field.set_horizontal_alignment(tavros::ui::alignment::stretch);
    }

    void setup_dropdown(tavros::ui::dropdown& dd, const char* placeholder, std::function<void(int)> selected)
    {
        dd.set_placeholder(placeholder);
        dd.set_on_selected([this, selected = std::move(selected)](tavros::ui::dropdown&, int32 index) {
            if (!m_syncing && index >= 0) {
                selected(index);
            }
        });
    }

    void init_menu()
    {
        using namespace tavros::ui;

        m_menu.set_horizontal_alignment(alignment::start);
        m_menu.set_vertical_alignment(alignment::start);
        m_menu.set_margin(16.0f);
        m_menu.set_padding({12.0f, 12.0f, 6.0f, 12.0f});

        m_lb_title.set_text("OGF Inspector");
        m_lb_title.set_font_size(22.0f);
        for (auto* sep : {&m_sep_view, &m_sep_anim, &m_sep_scene}) {
            sep->set_thickness(1.0f);
            sep->set_spacing(10.0f);
        }

        // ---- library
        setup_field(m_in_folder, "C:/Users/Piotr/Desktop/assets/meshes");
        setup_field(m_in_model_filter, "");
        setup_button(m_btn_scan, "Scan folder", [this] { scan_folder(); });
        setup_dropdown(m_dd_model, "Model", [this](int i) {
            load_model(m_root_folder / ogf::to_path(m_files[m_file_map[i]]));
        });
        m_lb_filter_model.set_text("Model filter:");
        setup_checkbox(m_cb_load_lods, "Load all LODs", true);
        setup_checkbox(m_cb_load_collision, "Load collision", true);
        setup_checkbox(m_cb_load_anims, "Load animations", true);
        setup_button(m_btn_reload, "Reload model", [this] {
            if (!m_model_path.empty()) {
                load_model(m_model_path);
            }
        });

        // ---- view
        setup_checkbox(m_cb_mesh, "Show mesh", true, [this](bool v) { m_view.show_mesh = v; });
        setup_checkbox(m_cb_bones, "Show bones", false, [this](bool v) { m_view.show_bones = v; });
        setup_checkbox(m_cb_collision, "Show collision (click to select)", false, [this](bool v) { m_view.show_collision = v; });
        setup_checkbox(m_cb_aabb, "Show AABB", false, [this](bool v) { m_view.show_aabb = v; });
        setup_dropdown(m_dd_mesh, "Submesh", [this](int i) { m_view.selected_mesh = i - 1; });
        setup_checkbox(m_cb_only_mesh, "Only the selected submesh", false, [this](bool v) { m_view.only_selected_mesh = v; });
        setup_dropdown(m_dd_lod, "LOD", [this](int i) { m_model.set_lod(i); });
        setup_dropdown(m_dd_bone, "Bone", [this](int i) { m_view.selected_bone = i - 1; });

        // ---- animation
        m_lb_filter_anim.set_text("Animation filter:");
        setup_field(m_in_anim_filter, "");
        setup_dropdown(m_dd_anim, "Animation", [this](int i) {
            if (m_motion_map[i] != m_model.current_index()) {
                m_model.select_motion(m_motion_map[i]);
                m_shown_motion = m_motion_map[i];
            }
        });
        setup_checkbox(m_cb_play, "Play", true, [this](bool v) { m_model.playing = v; });
        setup_checkbox(m_cb_loop, "Loop", true, [this](bool v) { m_model.loop = v; });
        setup_checkbox(m_cb_root_motion, "Continue from the end position", false, [this](bool v) { m_model.set_root_motion(v); });
        setup_checkbox(m_cb_follow, "Camera follows the model", false);
        setup_dropdown(m_dd_speed, "Speed", [this](int i) { m_model.speed = k_speeds[static_cast<std::size_t>(i)]; });
        m_dd_speed.add_items({"Speed 0.1x", "Speed 0.25x", "Speed 0.5x", "Speed 1x", "Speed 2x"});
        m_dd_speed.set_selected_index(3);
        setup_button(m_btn_prev, "Previous animation", [this] { step_motion(-1); });
        setup_button(m_btn_next, "Next animation", [this] { step_motion(1); });
        m_lb_sequence_title.set_text("Sequence, names separated by ';':");
        setup_field(m_in_sequence, "");
        setup_button(m_btn_sequence, "Play sequence", [this] { play_sequence(); });

        setup_ssaa(m_rb_ssaa1, "MSAAx1", true, [&](bool b) {if (b) {m_msaa = 1;} });
        setup_ssaa(m_rb_ssaa2, "MSAAx2", false, [&](bool b) {if (b) {m_msaa = 2;} });
        setup_ssaa(m_rb_ssaa4, "MSAAx4", false, [&](bool b) {if (b) {m_msaa = 4;} });
        setup_ssaa(m_rb_ssaa8, "MSAAx8", false, [&](bool b) {if (b) {m_msaa = 8;} });
        setup_ssaa(m_rb_ssaa16, "MSAAx16", false, [&](bool b) {if (b) {m_msaa = 16;} });
        setup_ssaa(m_rb_ssaa32, "MSAAx32", false, [&](bool b) {if (b) {m_msaa = 32;} });
        m_ssaa_panel.add_child(&m_rb_ssaa1, &m_rb_ssaa2, &m_rb_ssaa4, &m_rb_ssaa8, &m_rb_ssaa16, &m_rb_ssaa32);
        m_ssaa_panel.set_layouter(tavros::core::make_unique<tavros::ui::linear_layouter>());

        m_lb_position.set_text("Model position X / Y / Z:");
        m_pos_row.set_layouter(tavros::core::make_unique<linear_layouter>(content_flow::left_to_right, 4.0f));
        for (auto& in : m_in_position) {
            in.set_range(-1000.0, 1000.0);
            in.set_step(0.1);
            in.set_precision(2);
            in.set_columns(10);
            in.set_on_changed([this](numeric_input&) { apply_position(); });
            m_pos_row.add_child(&in);
        }
        setup_button(m_btn_reset_pos, "Reset position", [this] { reset_position(); });

        // ---- scene
        setup_checkbox(m_cb_grid, "Show grid", true);
        setup_checkbox(m_cb_skybox, "Show skybox", true);
        setup_dropdown(m_dd_grid, "Grid plane", [this](int i) { m_grid_plane = i; });
        m_dd_grid.add_items({"Grid XY", "Grid YZ", "Grid ZX"});
        m_dd_grid.set_selected_index(0);
        setup_button(m_btn_sky, "Next skybox", [this] {
            m_sky_index = (m_sky_index + 1) % static_cast<int32>(m_sky_textures.size());
        });
        setup_button(m_btn_camera, "Focus model", [this] { focus_model(); });
        setup_button(m_btn_dump, "Dump structure to log", [this] { dump_structure(); });

        m_menu.content().set_layouter(tavros::core::make_unique<linear_layouter>(content_flow::top_to_bottom, 4.0f));
        m_menu.content().add_child(
            &m_lb_title, &m_in_folder, &m_btn_scan, &m_lb_library, &m_lb_filter_model, &m_in_model_filter, &m_dd_model,
            &m_cb_load_lods, &m_cb_load_collision, &m_cb_load_anims, &m_btn_reload, &m_lb_status,
            &m_sep_view,
            &m_cb_mesh, &m_cb_bones, &m_cb_collision, &m_cb_aabb, &m_dd_mesh, &m_cb_only_mesh, &m_dd_lod, &m_dd_bone,
            &m_lb_position, &m_pos_row, &m_btn_reset_pos,
            &m_sep_anim,
            &m_lb_filter_anim, &m_in_anim_filter, &m_dd_anim, &m_cb_play, &m_cb_loop, &m_cb_root_motion, &m_cb_follow,
            &m_dd_speed, &m_btn_prev, &m_btn_next, &m_lb_sequence_title, &m_in_sequence, &m_btn_sequence, &m_lb_sequence,
            &m_sep_scene,
            &m_cb_grid, &m_dd_grid, &m_cb_skybox, &m_btn_sky, &m_btn_camera, &m_btn_dump,
            &m_ssaa_panel
        );

        m_level.attach(m_menu.content(), [this](const tavros::math::vec3& center, float radius) {
            m_free_cam.set_pivot(center);
            m_free_cam.set_orbit_dist(std::max(radius * 1.5f, 1.0f));
        });
    }

    void init_right_column()
    {
        using namespace tavros::ui;

        m_right.set_horizontal_alignment(alignment::end);
        m_right.set_vertical_alignment(alignment::start);
        m_right.set_margin(12.0f);
        m_right.set_layouter(tavros::core::make_unique<linear_layouter>(content_flow::top_to_bottom));
        m_right.add_child(&m_hud, &m_info);

        for (auto* panel : {&m_hud, &m_info}) {
            panel->set_padding(14.0f);
            panel->set_layouter(tavros::core::make_unique<linear_layouter>(content_flow::top_to_bottom));
        }

        const auto setup = [](label& l) {
            l.set_columns(44);
            l.set_font_size(13.0f);
        };
        for (auto& l : m_hud_lines) {
            setup(l);
            m_hud.add_child(&l);
        }
        for (auto& l : m_info_lines) {
            setup(l);
            m_info.add_child(&l);
        }
    }

    // ==================================================================
    // Statistics and information
    // ==================================================================

    static void print(tavros::ui::label& l, std::string_view text)
    {
        tavros::core::long_string s;
        s.fprint("{}", text);
        l.set_text(s);
    }

    void update_hud(float dt)
    {
        m_fps_timer += dt;
        ++m_fps_frames;
        if (m_fps_timer >= 0.5f) {
            m_fps = static_cast<float>(m_fps_frames) / m_fps_timer;
            m_frame_ms = 1000.0f * m_fps_timer / static_cast<float>(m_fps_frames);
            m_fps_frames = 0;
            m_fps_timer = 0.0f;
        }

        const auto pos = m_free_cam.camera().position();

        tavros::core::long_string t;
        t.fprint("FPS: {:.0f}  Frame: {:.2f} ms", m_fps, m_frame_ms);
        m_hud_lines[0].set_text(t);

        t.clear();
        t.fprint("Camera: {:.2f} {:.2f} {:.2f}", pos.x, pos.y, pos.z);
        m_hud_lines[1].set_text(t);

        t.clear();
        t.fprint("Triangles: {} (mesh {}, overlays {})", m_stats.mesh_triangles + m_stats.overlay_triangles, m_stats.mesh_triangles, m_stats.overlay_triangles);
        m_hud_lines[2].set_text(t);
    }

    void update_info()
    {
        std::array<std::string, k_info_lines> lines;
        std::size_t                           n = 0;

        const auto add = [&](std::string s) {
            if (n < lines.size()) {
                lines[n++] = std::move(s);
            }
        };
        const auto num = [](float v) {
            tavros::core::long_string s;
            s.fprint("{:.3f}", v);
            return std::string(s.data());
        };

        const auto& meshes = m_model.source().meshes;
        if (meshes.empty()) {
            add("No model loaded");
        } else {
            std::size_t vertices = 0;
            for (const auto& m : meshes) {
                vertices += m.vertices.size();
            }
            const auto box = m_model.bounds();
            const auto size = box.max - box.min;

            add(ogf::to_utf8(m_model_path.filename()));
            add("Submeshes: " + std::to_string(meshes.size()) + ", vertices: " + std::to_string(vertices));
            add("Bones: " + std::to_string(m_model.bones().bones.size()) + ", motions: " + std::to_string(m_model.motions().size()));
            add("AABB: " + num(size.x) + " x " + num(size.y) + " x " + num(size.z));

            if (const auto* motion = m_model.current()) {
                add("Motion: " + motion->name);
                add("Time: " + num(m_model.time()) + " / " + num(motion->duration()) + " s, frames " + std::to_string(motion->frame_count));
                add("Speed: " + num(motion->speed) + (motion->stop_at_end ? ", stop at end" : "") + (motion->fx ? ", fx" : ""));
                if (m_model.sequence_size() > 0) {
                    add("Sequence: " + std::to_string(m_model.sequence_position() + 1) + " / " + std::to_string(m_model.sequence_size()));
                }
            } else {
                add("Motion: bind pose");
            }

            if (const int i = m_view.selected_mesh; i >= 0 && i < static_cast<int>(meshes.size())) {
                const auto& m = meshes[static_cast<std::size_t>(i)];
                add("Texture: " + m.texture);
                add("Shader: " + m.shader);
                add("Vertices: " + std::to_string(m.vertices.size()) + ", bones per vertex: " + std::to_string(m.bone_links));
                add("LODs: " + std::to_string(m.lods.size()) + ", triangles: " + std::to_string(m_model.indices(static_cast<std::size_t>(i)).size() / 3));
            }

            const auto& bones = m_model.bones().bones;
            if (const int i = m_view.selected_bone; i >= 0 && i < static_cast<int>(bones.size())) {
                const auto& b = bones[static_cast<std::size_t>(i)];
                add("Bone " + std::to_string(i) + ": " + b.name);
                add("Parent: " + (b.parent < 0 ? std::string("-") : bones[static_cast<std::size_t>(b.parent)].name));
                add("Material: " + b.material);
                add("Mass: " + num(b.mass) + ", joint type: " + std::to_string(b.joint_type));
                switch (b.shape.type) {
                case ogf::bone_shape::kind::box:
                    add("Box: " + num(b.shape.half_size.x * 2.0f) + " x " + num(b.shape.half_size.y * 2.0f) + " x " + num(b.shape.half_size.z * 2.0f));
                    break;
                case ogf::bone_shape::kind::sphere:
                    add("Sphere: radius " + num(b.shape.radius));
                    break;
                case ogf::bone_shape::kind::cylinder:
                    add("Cylinder: radius " + num(b.shape.radius) + ", height " + num(b.shape.height));
                    break;
                default:
                    add("No collision shape");
                    break;
                }
                const auto& pose = m_model.current_pose();
                if (pose.global.size() == bones.size()) {
                    const auto p = ogf::joint_position(pose, static_cast<std::size_t>(i));
                    add("Position: " + num(p.x) + " " + num(p.y) + " " + num(p.z));
                }
            }
        }

        for (std::size_t i = 0; i < lines.size(); ++i) {
            print(m_info_lines[i], lines[i]);
            m_info_lines[i].set_visible(i < n);
        }
    }

    void handle_window_resize()
    {
        if (!m_input_manager.is_window_resized()) {
            return;
        }
        const auto sz = m_input_manager.window_size();
        if (sz.width == 0 || sz.height == 0) {
            return;
        }
        TracyMessageL("WindowResize");

        m_renderer->resize_backbuffer(sz.width, sz.height);
        m_free_cam.set_perspective(k_fov_y, static_cast<float>(sz.width) / static_cast<float>(sz.height), 0.05f, 5000.0f);
    }

    // ==================================================================
    // Members
    // ==================================================================

    static constexpr std::array<float, 5> k_speeds{0.1f, 0.25f, 0.5f, 1.0f, 2.0f};
    static constexpr std::size_t          k_info_lines = 18;

    tavros::core::shared_ptr<tavros::tef::workspace>          m_ws;
    tavros::core::shared_ptr<tavros::assets::asset_manager>   m_am;
    tavros::core::shared_ptr<tavros::renderer::render_system> m_renderer;

    // -- Scene --
    tavros::sandbox::free_camera                        m_free_cam;
    tavros::core::vector<tavros::renderer::texture_ref> m_sky_textures;
    int32                                               m_sky_index = 0;
    int                                                 m_grid_plane = 0;
    tavros::renderer::debug_renderer                    m_dbg_renderer;
    uint32                                              m_msaa = 1;

    // -- Model --
    ogf::animated_model      m_model;
    ogf::viewer_scene        m_scene;
    ogf::view_settings       m_view;
    ogf::draw_stats          m_stats;
    std::filesystem::path    m_root_folder;
    std::filesystem::path    m_model_path;
    std::vector<std::string> m_files;
    std::vector<std::string> m_motion_refs;
    std::string              m_userdata;
    std::string              m_model_filter;
    std::string              m_anim_filter;
    std::vector<int>         m_file_map;        // dropdown item -> m_files
    std::vector<int>         m_motion_map;      // dropdown item -> motion, -1 is the bind pose
    int                      m_shown_motion = -1;
    bool                     m_syncing = false; // the dropdowns are filled by the code

    // -- Level --
    tavros::sandbox::level::inspector m_level;

    // -- Input --
    tavros::input::input_manager m_input_manager;
    float                        m_press_x = 0.0f;
    float                        m_press_y = 0.0f;
    bool                         m_left_down = false;

    // -- Statistics --
    float  m_fps_timer = 0.0f;
    uint32 m_fps_frames = 0;
    float  m_fps = 0.0f;
    float  m_frame_ms = 0.0f;

    // -- UI. Declared before m_ui, so the root is destroyed before its children --
    tavros::ui::scroll_view m_menu;
    tavros::ui::widget      m_right;
    tavros::ui::widget      m_ssaa_panel;
    tavros::ui::panel       m_hud;
    tavros::ui::panel       m_info;

    std::array<tavros::ui::label, 3>            m_hud_lines;
    std::array<tavros::ui::label, k_info_lines> m_info_lines;

    tavros::ui::label     m_lb_title, m_lb_library, m_lb_filter_model, m_lb_status, m_lb_filter_anim, m_lb_sequence_title, m_lb_sequence;
    tavros::ui::separator m_sep_view, m_sep_anim, m_sep_scene;

    tavros::ui::text_field m_in_folder, m_in_model_filter, m_in_anim_filter, m_in_sequence;

    tavros::ui::button m_btn_scan, m_btn_reload, m_btn_prev, m_btn_next, m_btn_sequence, m_btn_sky, m_btn_camera, m_btn_dump;

    tavros::ui::checkbox     m_cb_load_lods, m_cb_load_collision, m_cb_load_anims;
    tavros::ui::checkbox     m_cb_mesh, m_cb_bones, m_cb_collision, m_cb_aabb, m_cb_only_mesh;
    tavros::ui::checkbox     m_cb_play, m_cb_loop, m_cb_root_motion, m_cb_follow, m_cb_grid, m_cb_skybox;
    tavros::ui::radio_button m_rb_ssaa1, m_rb_ssaa2, m_rb_ssaa4, m_rb_ssaa8, m_rb_ssaa16, m_rb_ssaa32;

    tavros::ui::dropdown m_dd_model, m_dd_mesh, m_dd_lod, m_dd_bone, m_dd_anim, m_dd_speed, m_dd_grid;

    tavros::ui::label                        m_lb_position;
    tavros::ui::widget                       m_pos_row;
    std::array<tavros::ui::numeric_input, 3> m_in_position; // X, Y, Z
    tavros::ui::button                       m_btn_reset_pos;

    tavros::core::unique_ptr<tavros::ui::ui_root> m_ui;
};

// -------------------------------------------------------------------------
// Entry point
// -------------------------------------------------------------------------

#include <iostream>

int main()
{
    tavros::core::logger::add_consumer(
        [](auto, auto, auto msg) { std::printf("%s\n", msg.data()); }
    );

    tavros::debug::set_debug_path(TAV_OUTPUT_PATH);

    auto am = tavros::core::make_shared<tavros::assets::asset_manager>();
    am->mount<tavros::assets::filesystem_provider>(TAV_ASSETS_PATH, "");
    am->mount<tavros::assets::filesystem_provider>(TAV_ASSETS_PATH, "file");
    am->mount<tavros::assets::filesystem_provider>(TAV_ASSETS_PATH "/fonts", "");
    am->mount<tavros::assets::filesystem_provider>(TAV_ASSETS_PATH "/shaders", "");
    am->mount<tavros::assets::filesystem_provider>(TAV_ASSETS_PATH "/shaders", "file");
    am->mount<tavros::assets::filesystem_provider>("C:/Users/Piotr/Desktop/assets", "");
    am->mount<tavros::assets::filesystem_provider>(TAV_OUTPUT_PATH, "output", false, true);

    auto wnd = tavros::core::make_unique<main_window>("TavrosEngine", am);
    wnd->run_render_loop();

    return tavros::system::application::instance().run();
}
