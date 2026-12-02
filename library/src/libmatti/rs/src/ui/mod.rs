//! Rust half of the client: the actual window.
//!
//! Every screen, the panorama, the widget sheet, the logo, the text and the
//! texturing are C (`libmatti/matti/ui/menu.h` and `texture.h`). Rust opens the
//! game window after the early window, pumps events, forwards input to the C
//! menu state and presents the frame.

pub mod ffi;

use std::time::{Duration, Instant};

/// The launch state the C main passes through `argv`/environment.
#[derive(Clone)]
pub struct LaunchOptions {
    /// Layer of the renderer selection (`native`, `sdl`); empty means auto.
    pub layer: String,
    /// API of the renderer selection (`opengl`, `vulkan`, ...); empty means auto.
    pub api: String,
    pub width: i32,
    pub height: i32,
    pub fullscreen: bool,
    /// Draw exactly one frame and return (verification/headless runs).
    pub once: bool,
    /// Stop after this many frames (0 = run until the window closes).
    pub frames: u32,
    /// Upper frame-rate bound. 0 leaves pacing to vsync. A bound above the
    /// display rate only prevents the loop from spinning on backends whose
    /// present does not block (Xvfb, software drivers, broken FIFO modes).
    pub max_fps: u32,
    /// Screen to start on: main, options, pause or world (QA runs).
    pub screen: String,
    pub server: String,
}

/// `auto` and empty both mean "let the platform decide".
fn normalize(value: &str) -> String {
    let value = value.trim();
    if value.is_empty() || value.eq_ignore_ascii_case("auto") {
        String::new()
    } else {
        value.to_ascii_lowercase()
    }
}

/// Split `layer:api` (or a single legacy backend name) from the environment.
fn environment_selection() -> (String, String) {
    let mut layer = normalize(&std::env::var("MATTI_LAYER").unwrap_or_default());
    let mut api = normalize(&std::env::var("MATTI_API").unwrap_or_default());

    if layer.is_empty() && api.is_empty() {
        if let Ok(selection) = std::env::var("MATTI_RENDERER") {
            match selection.split_once(':') {
                Some((value_layer, value_api)) => {
                    layer = normalize(value_layer);
                    api = normalize(value_api);
                }
                None => match selection.as_str() {
                    "native" | "sdl" => layer = normalize(&selection),
                    "" | "auto" => {}
                    _ => api = normalize(&selection),
                },
            }
        }
    }

    if api.is_empty() && std::env::var("LIBMATTI_VK").as_deref() == Ok("TRUE") {
        api = "vulkan".to_string();
    }
    (layer, api)
}

impl LaunchOptions {
    /// Accepts a full `layer:api` string or a legacy single backend name.
    fn set_selection(&mut self, selection: &str) {
        let selection = selection.trim();
        if selection.is_empty() || selection.eq_ignore_ascii_case("auto") {
            self.layer.clear();
            self.api.clear();
            return;
        }
        match selection.split_once(':') {
            Some((layer, api)) => {
                self.layer = normalize(layer);
                self.api = normalize(api);
            }
            None => match selection {
                "native" | "sdl" => {
                    self.layer = normalize(selection);
                    self.api.clear();
                }
                _ => {
                    self.layer.clear();
                    self.api = normalize(selection);
                }
            },
        }
    }

    /// The string handed to C. Empty leaves the choice to `MATTI_RENDERER`
    /// (set by the vulkanClient target) and then to the platform default.
    fn selection(&self) -> String {
        if self.layer.is_empty() && self.api.is_empty() {
            return String::new();
        }
        format!(
            "{}:{}",
            if self.layer.is_empty() {
                "auto"
            } else {
                &self.layer
            },
            if self.api.is_empty() {
                "auto"
            } else {
                &self.api
            }
        )
    }

    pub fn parse(args: &[String]) -> Self {
        let (layer, api) = environment_selection();

        let mut options = LaunchOptions {
            layer,
            api,
            width: 854,
            height: 480,
            fullscreen: false,
            once: false,
            frames: 0,
            max_fps: 240,
            screen: "main".to_string(),
            server: String::new(),
        };

        let mut index = 1;
        while index < args.len() {
            let argument = args[index].clone();
            let (name, inline) = match argument.split_once('=') {
                Some((name, value)) => (name.to_string(), Some(value.to_string())),
                None => (argument.clone(), None),
            };

            let take_value = |inline: Option<String>, index: &mut usize| -> Option<String> {
                inline.or_else(|| {
                    if *index + 1 < args.len() {
                        *index += 1;
                        Some(args[*index].clone())
                    } else {
                        None
                    }
                })
            };

            match name.as_str() {
                "--width" => {
                    if let Some(width) = take_value(inline, &mut index) {
                        options.width = width.parse().unwrap_or(options.width);
                    }
                }
                "--height" => {
                    if let Some(height) = take_value(inline, &mut index) {
                        options.height = height.parse().unwrap_or(options.height);
                    }
                }
                "--ui-screen" => {
                    if let Some(screen) = take_value(inline, &mut index) {
                        options.screen = screen;
                    }
                }
                "--server" => {
                    if let Some(server) = take_value(inline, &mut index) {
                        options.server = server;
                        options.screen = "world".to_string();
                    }
                }
                "--layer" => {
                    if let Some(value) = take_value(inline, &mut index) {
                        options.layer = normalize(&value);
                    }
                }
                "--api" => {
                    if let Some(value) = take_value(inline, &mut index) {
                        options.api = normalize(&value);
                    }
                }
                "--frames" => {
                    if let Some(frames) = take_value(inline, &mut index) {
                        options.frames = frames.parse().unwrap_or(options.frames);
                    }
                }
                "--max-fps" => {
                    if let Some(fps) = take_value(inline, &mut index) {
                        options.max_fps = fps.parse().unwrap_or(options.max_fps);
                    }
                }
                "--fullscreen" => options.fullscreen = true,
                "--ui-once" => options.once = true,
                _ => {}
            }

            index += 1;
        }

        options
    }
}

pub fn run(args: &[String]) -> i32 {
    let mut options = LaunchOptions::parse(args);

    // The world screen is the native C game loop, not a menu screen. QA and
    // the select-world/create-world launch sentinel both enter it here.
    if options.screen == "world" || !options.server.is_empty() {
        let world = ffi::take_world_launch().unwrap_or_default();
        return ffi::run_world(
            options.width,
            options.height,
            options.fullscreen,
            "Player",
            &world,
        );
    }

    'screens: loop {
        let selection = options.selection();
        if !ffi::window_open(
            options.width,
            options.height,
            options.fullscreen,
            &selection,
            "Minecraft 1.21.11",
        ) {
            eprintln!(
                "matti-rs: could not open the game window: {}",
                ffi::last_error()
            );
            return 1;
        }

        ffi::main_window_reset();
        ffi::main_window_set_screen(&options.screen);

        let benchmark = std::env::var("MATTI_UI_BENCH").is_ok();
        let frame_budget = if options.max_fps > 0 {
            Some(Duration::from_secs_f64(1.0 / f64::from(options.max_fps)))
        } else {
            None
        };
        let mut frame_count: u32 = 0;
        let mut total_draw = Duration::ZERO;
        let mut total_present = Duration::ZERO;
        let mut total_frame = Duration::ZERO;
        let mut slowest = Duration::ZERO;

        loop {
            if ffi::should_close() {
                break;
            }
            let frame_start = Instant::now();
            ffi::poll_events();
            ffi::main_window_update();
            if ffi::main_window_current_screen() == 3 {
                let world = ffi::take_world_launch().unwrap_or_default();
                ffi::window_close();
                let status = ffi::run_world(
                    options.width,
                    options.height,
                    options.fullscreen,
                    "Player",
                    &world,
                );
                // "Save and Quit to Title" returns the world loop with status
                // 2; reopen the title screen instead of ending the process.
                if status == 2 {
                    options.screen = "title".to_string();
                    continue 'screens;
                }
                return status;
            }
            if ffi::main_window_should_close() {
                break;
            }

            let draw_start = Instant::now();
            ffi::main_window_draw(ffi::time());
            let draw_time = draw_start.elapsed();
            let present_start = Instant::now();
            ffi::present();
            let present_time = present_start.elapsed();
            let frame_time = frame_start.elapsed();
            total_draw += draw_time;
            total_present += present_time;
            total_frame += frame_time;
            if frame_time > slowest {
                slowest = frame_time;
            }
            frame_count += 1;

            if options.once {
                if let Ok(path) = std::env::var("MATTI_UI_SCREENSHOT") {
                    if !path.is_empty() && !ffi::save_screenshot(&path) {
                        eprintln!("matti-rs: could not write the screenshot to {path}");
                    }
                }
                break;
            }
            if options.frames > 0 && frame_count >= options.frames {
                break;
            }

            // Only sleep when the frame is far below the budget. On a vsynced
            // backend present already blocks for the display refresh, so this
            // costs nothing; on Xvfb/software drivers it stops the loop from
            // burning a core at several hundred frames per second.
            if let Some(budget) = frame_budget {
                let elapsed = frame_start.elapsed();
                if elapsed < budget {
                    std::thread::sleep(budget - elapsed);
                }
            }
        }

        if benchmark && frame_count > 0 {
            let count = f64::from(frame_count);
            let avg = total_frame.as_secs_f64() * 1000.0 / count;
            let draw = total_draw.as_secs_f64() * 1000.0 / count;
            let present = total_present.as_secs_f64() * 1000.0 / count;
            println!(
                "[bench] frames={frame_count} avg={avg:.3}ms draw={draw:.3}ms present={present:.3}ms max={:.3}ms fps={:.1}",
                slowest.as_secs_f64() * 1000.0,
                1000.0 / avg.max(0.000001)
            );
        }

        ffi::window_close();

        match ffi::main_window_take_restart() {
            Some((selection, fullscreen)) => {
                options.set_selection(&selection);
                options.fullscreen = fullscreen;
            }
            None => return 0,
        }
    }
}
