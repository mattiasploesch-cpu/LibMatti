use std::collections::HashMap;
use std::path::{Path, PathBuf};
use std::sync::mpsc::{self, Receiver, Sender};
use std::time::Duration;

mod ui;

use eframe::egui;
use egui::{Color32, RichText};
use launcher_core::account::Account;
use launcher_core::catalog::{CatalogEntry, ModCatalog};
use launcher_core::game::{self, GameRelease};
use launcher_core::launch::{find_game_binary, preflight, LaunchPlan};
use launcher_core::logs;
use launcher_core::metadata::ModMetadata;
use launcher_core::mods::{self, ModValidation};
use launcher_core::platform;
use launcher_core::profile::{Profile, PRESETS};
use launcher_core::store::Store;
use launcher_core::studio;
use launcher_core::update::UpdateManifest;
use launcher_core::vanilla::{self, VanillaJar};
use launcher_core::{Error, Result};

use crate::launcher_c;
use crate::LauncherOptions;

// NoRiskClient-inspired palette: near-black chrome, cool grey cards and one
// strong blue accent. The vendored launcher is a design reference only; no
// GPL source is linked into this crate.
const ACCENT: Color32 = Color32::from_rgb(79, 142, 255);
const ACCENT_DARK: Color32 = Color32::from_rgb(30, 74, 138);
const MUTED: Color32 = Color32::from_rgb(171, 171, 171);
const BG: Color32 = Color32::from_rgb(18, 18, 18);
const PANEL: Color32 = Color32::from_rgb(23, 23, 23);
const CARD: Color32 = Color32::from_rgb(31, 31, 31);
const WARNING: Color32 = Color32::from_rgb(245, 158, 64);
const BORDER: Color32 = Color32::from_rgb(49, 49, 49);
const NAV_BG: Color32 = Color32::from_rgb(14, 14, 14);

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum Tab {
    Home,
    Library,
    Browse,
    Profiles,
    Mods,
    Studio,
    Accounts,
    Servers,
    Cosmetics,
    News,
    Downloads,
    Logs,
    Settings,
    About,
}

impl Tab {
    const ALL: [Tab; 14] = [
        Tab::Home,
        Tab::Library,
        Tab::Browse,
        Tab::Profiles,
        Tab::Mods,
        Tab::Studio,
        Tab::Accounts,
        Tab::Servers,
        Tab::Cosmetics,
        Tab::News,
        Tab::Downloads,
        Tab::Logs,
        Tab::Settings,
        Tab::About,
    ];

    fn label(self) -> &'static str {
        match self {
            Tab::Home => "HOME",
            Tab::Library => "LIBRARY",
            Tab::Browse => "BROWSE",
            Tab::Profiles => "PROFILES",
            Tab::Mods => "MODS",
            Tab::Studio => "STUDIO",
            Tab::Accounts => "ACCOUNTS",
            Tab::Servers => "SERVERS",
            Tab::Cosmetics => "COSMETICS",
            Tab::News => "NEWS",
            Tab::Downloads => "DOWNLOADS",
            Tab::Logs => "LOGS",
            Tab::Settings => "SETTINGS",
            Tab::About => "ABOUT",
        }
    }

    fn title(self) -> &'static str {
        match self {
            Tab::Home => "Your world starts here",
            Tab::Library => "Game library",
            Tab::Browse => "Resource browser",
            Tab::Profiles => "Profiles",
            Tab::Mods => "Mods",
            Tab::Studio => "Mod Studio",
            Tab::Accounts => "Accounts",
            Tab::Servers => "Servers",
            Tab::Cosmetics => "Cosmetics",
            Tab::News => "News & updates",
            Tab::Downloads => "Downloads",
            Tab::Logs => "Logs & crashes",
            Tab::Settings => "Settings",
            Tab::About => "About Matticraft",
        }
    }

    fn subtitle(self) -> &'static str {
        match self {
            Tab::Home => "One profile, one click, the next world",
            Tab::Library => "Install a build or apply a delta update",
            Tab::Browse => "Everything the pre-client baked, live from libmatti",
            Tab::Profiles => "Separate worlds, mods and renderer settings",
            Tab::Mods => "Installed files, manifests and the mod catalog",
            Tab::Studio => "Create, build and pack a mod with the MDK",
            Tab::Accounts => "Choose the identity used at launch",
            Tab::Servers => "Saved worlds, ping and direct connect",
            Tab::Cosmetics => "Hats, capes and emotes for your next session",
            Tab::News => "Release notes and development updates",
            Tab::Downloads => "Queue, install and keep builds up to date",
            Tab::Logs => "Read latest.log and inspect crash reports",
            Tab::Settings => "Appearance, game, network and privacy",
            Tab::About => "Build information, credits and licenses",
        }
    }

    fn glyph(self) -> &'static str {
        match self {
            Tab::Home => "⌂",
            Tab::Library => "▦",
            Tab::Browse => "▧",
            Tab::Profiles => "▶",
            Tab::Mods => "▤",
            Tab::Studio => "⚒",
            Tab::Accounts => "●",
            Tab::Servers => "◎",
            Tab::Cosmetics => "✦",
            Tab::News => "▥",
            Tab::Downloads => "↓",
            Tab::Logs => ">_",
            Tab::Settings => "⚙",
            Tab::About => "i",
        }
    }
}

pub fn run_native(options: LauncherOptions) -> eframe::Result<()> {
    let mut native = eframe::NativeOptions::default();
    native.viewport = egui::ViewportBuilder::default()
        .with_inner_size([1360.0, 860.0])
        .with_min_inner_size([1060.0, 700.0])
        .with_title("Matticraft Launcher");
    eframe::run_native(
        "Matticraft Launcher",
        native,
        Box::new(move |cc| Ok(Box::new(LauncherApp::new(cc, options)))),
    )
}

struct LoadedResources {
    vanilla_jar: Option<VanillaJar>,
    vanilla_status: String,
    resource_status: String,
    resources: launcher_c::ResourceSnapshot,
}

enum ResourceRequest {
    Initialize { root: PathBuf },
    Reload { jar: Option<PathBuf> },
    RebakeJson {
        jar: Option<PathBuf>,
        name: String,
        json: String,
    },
    RebakeTexture {
        jar: Option<PathBuf>,
        name: String,
        bytes: Option<Vec<u8>>,
    },
    UpdateJar { root: PathBuf },
    FetchSongs { root: PathBuf },
}

enum ResourceEvent {
    Progress(String, f32),
    Ready(Box<LoadedResources>),
    Failed(String),
    SongsProgress(usize, usize, u64),
    SongsReady(Vec<vanilla::SongAsset>, u64),
    SongsFailed(String),
}

fn resource_worker(requests: Receiver<ResourceRequest>, events: Sender<ResourceEvent>) {
    let mut current_jar: Option<VanillaJar> = None;
    let mut current_vanilla_status = String::new();
    while let Ok(request) = requests.recv() {
        match request {
            ResourceRequest::Initialize { root } => {
                let _ = events.send(ResourceEvent::Progress(
                    "Resolving the newest Mojang snapshot…".into(),
                    0.05,
                ));
                let (jar, vanilla_status) = match vanilla::ensure(&root) {
                    Ok(jar) => {
                        let status = format!("{} ({})", jar.version, jar.source.label());
                        (Some(jar), status)
                    }
                    Err(error) => (None, format!("vanilla jar unavailable: {error}")),
                };
                current_jar = jar.clone();
                current_vanilla_status = vanilla_status.clone();
                let _ = events.send(ResourceEvent::Progress(
                    "Inflating the jar and decoding every resource into RAM…".into(),
                    0.22,
                ));
                match crate::launcher_c::initialize(
                    jar.as_ref().map(|jar| jar.path.as_path()),
                ) {
                    Ok(resource_status) => {
                        let resources = crate::launcher_c::resources();
                        let _ = events.send(ResourceEvent::Ready(Box::new(LoadedResources {
                            vanilla_jar: jar,
                            vanilla_status,
                            resource_status,
                            resources,
                        })));
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::Failed(format!(
                            "pre-client: {error}"
                        )));
                    }
                }
            }
            ResourceRequest::Reload { jar } => {
                let _ = events.send(ResourceEvent::Progress(
                    "Rebaking atlas, models and JSON…".into(),
                    0.3,
                ));
                match crate::launcher_c::reload(jar.as_deref()) {
                    Ok(resource_status) => {
                        let resources = crate::launcher_c::resources();
                        let _ = events.send(ResourceEvent::Ready(Box::new(LoadedResources {
                            vanilla_jar: current_jar.clone(),
                            vanilla_status: current_vanilla_status.clone(),
                            resource_status,
                            resources,
                        })));
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::Failed(format!(
                            "pre-client: {error}"
                        )));
                    }
                }
            }
            ResourceRequest::RebakeJson { jar, name, json } => {
                let _ = events.send(ResourceEvent::Progress(
                    "Applying edited JSON and rebaking the full resource set…".into(),
                    0.3,
                ));
                let result = match jar.as_deref() {
                    Some(_) => crate::launcher_c::rebootstrap_json(&name, &json),
                    None => Err("no jar is loaded".to_string()),
                };
                match result {
                    Ok(resource_status) => {
                        let resources = crate::launcher_c::resources();
                        let _ = events.send(ResourceEvent::Ready(Box::new(LoadedResources {
                            vanilla_jar: current_jar.clone(),
                            vanilla_status: current_vanilla_status.clone(),
                            resource_status,
                            resources,
                        })));
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::Failed(format!(
                            "live JSON: {error}"
                        )));
                    }
                }
            }
            ResourceRequest::RebakeTexture { jar, name, bytes } => {
                let _ = events.send(ResourceEvent::Progress(
                    "Applying the replacement texture and rebaking the atlas…".into(),
                    0.3,
                ));
                let result = match jar.as_deref() {
                    Some(_) => crate::launcher_c::rebootstrap_texture(&name, bytes.as_deref()),
                    None => Err("no jar is loaded".to_string()),
                };
                match result {
                    Ok(resource_status) => {
                        let resources = crate::launcher_c::resources();
                        let _ = events.send(ResourceEvent::Ready(Box::new(LoadedResources {
                            vanilla_jar: current_jar.clone(),
                            vanilla_status: current_vanilla_status.clone(),
                            resource_status,
                            resources,
                        })));
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::Failed(format!(
                            "live texture: {error}"
                        )));
                    }
                }
            }
            ResourceRequest::FetchSongs { root } => {
                match vanilla::fetch_songs(&root, |done, total, bytes| {
                    let _ = events.send(ResourceEvent::SongsProgress(done, total, bytes));
                }) {
                    Ok(library) => {
                        let _ = events.send(ResourceEvent::SongsReady(
                            library.songs,
                            library.bytes,
                        ));
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::SongsFailed(error.to_string()));
                    }
                }
            }
            ResourceRequest::UpdateJar { root } => {
                let _ = events.send(ResourceEvent::Progress(
                    "Downloading the newest Mojang client jar…".into(),
                    0.08,
                ));
                match vanilla::update_latest(&root) {
                    Ok(jar) => {
                        let vanilla_status = format!(
                            "{} · SHA-1 verified · {}",
                            jar.version,
                            jar.path.display()
                        );
                        current_jar = Some(jar.clone());
                        current_vanilla_status = vanilla_status.clone();
                        let _ = events.send(ResourceEvent::Progress(
                            "Rebaking every resource from the new jar…".into(),
                            0.28,
                        ));
                        match crate::launcher_c::initialize(Some(jar.path.as_path())) {
                            Ok(resource_status) => {
                                let resources = crate::launcher_c::resources();
                                let _ = events.send(ResourceEvent::Ready(Box::new(
                                    LoadedResources {
                                        vanilla_jar: Some(jar),
                                        vanilla_status,
                                        resource_status,
                                        resources,
                                    },
                                )));
                            }
                            Err(error) => {
                                let _ = events.send(ResourceEvent::Failed(format!(
                                    "pre-client: {error}"
                                )));
                            }
                        }
                    }
                    Err(error) => {
                        let _ = events.send(ResourceEvent::Failed(format!(
                            "Vanilla update failed: {error}"
                        )));
                    }
                }
            }
        }
    }
}

struct LauncherApp {
    store: Store,
    open_error: Option<String>,
    selected: Option<String>,
    draft: Option<Profile>,
    dirty: bool,
    tab: Tab,
    account_name: String,
    status: String,
    log_lines: Vec<String>,
    crash_reports: Vec<PathBuf>,
    selected_crash: Option<PathBuf>,
    crash_text: String,
    mod_validation: Option<ModValidation>,
    game_binary_text: String,
    update_url_text: String,
    crash_url_text: String,
    update_status: String,
    update_manifest: Option<UpdateManifest>,
    game_versions: Vec<GameRelease>,
    game_status: String,
    child: Option<std::process::Child>,
    child_pid: Option<u32>,
    frames: u64,
    max_frames: Option<u64>,
    catalog: Option<ModCatalog>,
    catalog_status: String,
    resource_status: String,
    resources: launcher_c::ResourceSnapshot,
    vanilla_jar: Option<VanillaJar>,
    vanilla_status: String,
    resource_atlas: Option<egui::TextureHandle>,
    resource_previews: HashMap<String, egui::TextureHandle>,
    texture_swap_bytes: Vec<u8>,
    texture_swap_preview: Option<egui::TextureHandle>,
    texture_swap_preview_serial: u64,
    texture_swap_pending_name: Option<String>,
    songs: Vec<vanilla::SongAsset>,
    songs_bytes: u64,
    songs_status: String,
    songs_loading: bool,
    songs_progress: f32,
    loader_requests: Sender<ResourceRequest>,
    loader_events: Receiver<ResourceEvent>,
    loading: bool,
    loading_status: String,
    loading_progress: f32,
    loading_started: std::time::Instant,
    catalog_query: String,
    catalog_tag: String,
    studio: Option<studio::StudioProject>,
    studio_status: String,
    studio_package: Option<PathBuf>,
    studio_name: String,
    studio_id: String,
    studio_version: String,
    studio_author: String,
    studio_description: String,
    server_address: String,
    server_status: String,
    ui: ui::state::UiState,
    theme: ui::theme::Theme,
    background: Option<egui::TextureHandle>,
    skin: Option<egui::TextureHandle>,
}

impl LauncherApp {
    fn new(cc: &eframe::CreationContext<'_>, options: LauncherOptions) -> Self {
        install_style(&cc.egui_ctx);
        let max_frames = options
            .frames
            .or_else(|| options.one_frame.then_some(2));
        let (store, open_error) = match crate::open_store(&options) {
            Ok(store) => (store, None),
            Err(error) => {
                let root = options
                    .root
                    .clone()
                    .or_else(|| Store::default_root().ok())
                    .unwrap_or_else(|| PathBuf::from("."));
                (Store::empty(root), Some(error.to_string()))
            }
        };

        let selected = store
            .active
            .clone()
            .or_else(|| store.profiles.first().map(|profile| profile.id.clone()));
        let draft = selected
            .as_deref()
            .and_then(|id| store.profile(id))
            .cloned();
        let game_binary_text = store
            .settings
            .game_binary
            .as_ref()
            .map(|path| path.display().to_string())
            .unwrap_or_default();
        let update_url_text = store.settings.update_manifest_url.clone().unwrap_or_else(|| {
            format!(
                "https://github.com/{}/releases/latest/download/latest.json",
                game::github_repo()
            )
        });
        let crash_url_text = store.settings.crash_upload_url.clone().unwrap_or_default();
        // The jar download and the C resource bake can take seconds. Keep them
        // off the UI thread so the loading screen keeps animating.
        let (loader_requests, request_rx) = mpsc::channel();
        let (event_tx, loader_events) = mpsc::channel();
        let store_root = store.root().to_path_buf();
        std::thread::spawn(move || resource_worker(request_rx, event_tx));
        let _ = loader_requests.send(ResourceRequest::Initialize { root: store_root });
        let vanilla_jar = None;
        let vanilla_status = "Waiting for the vanilla jar…".to_string();
        let resource_status = "Pre-client starting in the background…".to_string();
        let resources = launcher_c::ResourceSnapshot {
            state: launcher_c::PRECLIENT_BAKING_TEXTURES,
            phase: "starting the resource pipeline".into(),
            ..launcher_c::ResourceSnapshot::default()
        };

        let crash_dir = store.root().join(logs::CRASH_DIR);
        if let Some(profile) = draft.as_ref() {
            logs::install_panic_hook(crash_dir, crate::crash_context(&store, Some(profile)));
        }

        let mut app = LauncherApp {
            store,
            open_error,
            selected,
            draft,
            dirty: false,
            tab: Tab::Home,
            account_name: String::new(),
            status: String::new(),
            log_lines: Vec::new(),
            crash_reports: Vec::new(),
            selected_crash: None,
            crash_text: String::new(),
            mod_validation: None,
            game_binary_text,
            update_url_text,
            crash_url_text,
            update_status: String::new(),
            update_manifest: None,
            game_versions: Vec::new(),
            game_status: String::new(),
            catalog: None,
            catalog_status: "Load the catalog to list modules from mods.json".into(),
            resource_status,
            resources,
            vanilla_jar,
            vanilla_status,
            resource_atlas: None,
            resource_previews: HashMap::new(),
            texture_swap_bytes: Vec::new(),
            texture_swap_preview: None,
            texture_swap_preview_serial: 0,
            texture_swap_pending_name: None,
            songs: Vec::new(),
            songs_bytes: 0,
            songs_status: "Asset-index songs are not loaded yet".into(),
            songs_loading: false,
            songs_progress: 0.0,
            loader_requests,
            loader_events,
            loading: true,
            loading_status: "Preparing the resource pipeline…".into(),
            loading_progress: 0.02,
            loading_started: std::time::Instant::now(),
            catalog_query: String::new(),
            catalog_tag: String::new(),
            studio: None,
            studio_status: String::new(),
            studio_package: None,
            studio_name: "My Mod".into(),
            studio_id: "mymod".into(),
            studio_version: "1.0.0".into(),
            studio_author: String::new(),
            studio_description: String::new(),
            server_address: String::new(),
            server_status: String::new(),
            child: None,
            child_pid: None,
            frames: 0,
            max_frames,
            ui: ui::state::UiState::default(),
            theme: ui::theme::Theme::matticraft(),
            background: None,
            skin: None,
        };
        app.refresh_profile_views();
        app.load_catalog_cache();
        app
    }

    fn ensure_textures(&mut self, ctx: &egui::Context) {
        if self.loading {
            return;
        }
        let mut loaded = false;
        if self.background.is_none() {
            self.background = ui::assets::background(ctx);
            loaded = true;
        }
        if self.skin.is_none() {
            self.skin = ui::assets::steve(ctx);
            loaded = true;
        }
        let _ = loaded;
    }

    fn ensure_browse_textures(&mut self, ctx: &egui::Context) {
        if self.loading {
            return;
        }
        if self.resource_atlas.is_none() {
            if let Some(texture) = crate::launcher_c::atlas_texture() {
                self.resource_atlas = Some(ui::assets::from_texture(
                    ctx,
                    "preclient-atlas",
                    texture,
                    egui::TextureOptions::NEAREST,
                ));
            }
        }
    }

    // Only the texture cell currently painted asks the C cache for pixels. The
    // virtualized browse grid therefore uploads exactly the visible window.
    fn texture_preview(
        &mut self,
        ctx: &egui::Context,
        texture: &launcher_c::TextureResource,
    ) -> Option<&egui::TextureHandle> {
        if self.loading {
            return None;
        }
        if !self.resource_previews.contains_key(&texture.name) {
            // Keep the GPU cache bounded while the user scrolls through the jar.
            if self.resource_previews.len() >= 192 {
                self.resource_previews.clear();
            }
            if let Some(data) = crate::launcher_c::texture_at(texture.index) {
                let handle = ui::assets::from_texture(
                    ctx,
                    &format!("preclient-texture-{}", texture.index),
                    data,
                    egui::TextureOptions::LINEAR,
                );
                self.resource_previews.insert(texture.name.clone(), handle);
            }
        }
        self.resource_previews.get(&texture.name)
    }

    fn refresh_resources(&mut self) {
        // During a bake/reload the worker owns the C-side arrays. Poll only the
        // phase until the Ready event has installed the finished snapshot.
        let snapshot = if self.loading {
            crate::launcher_c::progress()
        } else {
            crate::launcher_c::resources()
        };
        self.resources = snapshot;
        if self.loading {
            // The C pre-client runs on the worker thread but publishes its
            // current phase continuously. Poll it while the initialize call
            // blocks so the loading screen always says what is being done.
            if !self.resources.phase.is_empty() {
                self.loading_status = self.resources.phase.clone();
            }
            let elapsed = self.loading_started.elapsed().as_secs_f32();
            let creep = (0.04 + elapsed * 0.035).min(0.95);
            self.loading_progress = self.loading_progress.max(creep);
        }
    }

    fn start_loading(&mut self, status: impl Into<String>) {
        self.loading = true;
        self.loading_status = status.into();
        self.loading_progress = 0.03;
        self.loading_started = std::time::Instant::now();
        self.resource_atlas = None;
        self.resource_previews.clear();
        self.background = None;
        self.skin = None;
    }

    fn reload_resources(&mut self, _ctx: &egui::Context) {
        self.start_loading("Rebaking texture atlases and every model…");
        let _ = self.loader_requests.send(ResourceRequest::Reload {
            jar: self.vanilla_jar.as_ref().map(|jar| jar.path.clone()),
        });
    }

    fn rebake_json(&mut self, name: String, json: String) {
        self.start_loading(format!("Rebaking {name} and dependent resources…"));
        let _ = self.loader_requests.send(ResourceRequest::RebakeJson {
            jar: self.vanilla_jar.as_ref().map(|jar| jar.path.clone()),
            name,
            json,
        });
    }

    fn load_texture_swap_file(&mut self, ctx: &egui::Context, path: &Path) {
        let is_png = path
            .extension()
            .and_then(|extension| extension.to_str())
            .is_some_and(|extension| extension.eq_ignore_ascii_case("png"));
        if !is_png {
            self.ui.texture_swap_status = "The replacement must be a PNG file".into();
            return;
        }
        let bytes = match std::fs::read(path) {
            Ok(bytes) => bytes,
            Err(error) => {
                self.ui.texture_swap_status = format!("Could not read {}: {error}", path.display());
                return;
            }
        };
        if bytes.is_empty() || bytes.len() > 64 * 1024 * 1024 {
            self.ui.texture_swap_status =
                "The PNG is empty or larger than the 64 MiB texture limit".into();
            return;
        }
        let serial = self.texture_swap_preview_serial;
        self.texture_swap_preview_serial = serial.saturating_add(1);
        let cache_name = format!("texture-swap-preview-{serial}");
        let Some(texture) = crate::launcher_c::load_texture_memory(&cache_name, &bytes) else {
            self.ui.texture_swap_status = "The PNG could not be decoded".into();
            return;
        };
        self.texture_swap_preview = Some(ui::assets::from_texture(
            ctx,
            &cache_name,
            texture,
            egui::TextureOptions::NEAREST,
        ));
        self.texture_swap_bytes = bytes;
        self.ui.texture_swap_file_path = path.display().to_string();
        self.ui.texture_swap_status = format!(
            "Loaded {} · {} bytes · choose a jar texture and apply",
            path.file_name()
                .and_then(|name| name.to_str())
                .unwrap_or("texture.png"),
            self.texture_swap_bytes.len()
        );
    }

    fn rebake_texture(&mut self, name: String, bytes: Option<Vec<u8>>) {
        let action = if bytes.is_some() {
            "Replacing the texture"
        } else {
            "Restoring the jar texture"
        };
        self.start_loading(format!("{action} {name} and rebaking the atlas…"));
        self.texture_swap_preview = None;
        self.texture_swap_pending_name = Some(name.clone());
        let _ = self.loader_requests.send(ResourceRequest::RebakeTexture {
            jar: self.vanilla_jar.as_ref().map(|jar| jar.path.clone()),
            name,
            bytes,
        });
    }

    fn poll_resource_events(&mut self, ctx: &egui::Context) {
        while let Ok(event) = self.loader_events.try_recv() {
            match event {
                ResourceEvent::Progress(status, progress) => {
                    self.loading_status = status;
                    self.loading_progress = progress.clamp(0.0, 1.0);
                }
                ResourceEvent::Ready(loaded) => {
                    self.vanilla_jar = loaded.vanilla_jar;
                    if !loaded.vanilla_status.is_empty() {
                        self.vanilla_status = loaded.vanilla_status;
                    }
                    self.resource_status = loaded.resource_status;
                    self.resources = loaded.resources;
                    self.loading = false;
                    self.loading_progress = 1.0;
                    self.resource_atlas = None;
                    self.resource_previews.clear();
                    self.background = None;
                    self.skin = None;
                    if let Some(name) = self.texture_swap_pending_name.take() {
                        self.texture_swap_preview = None;
                        self.ui.texture_swap_status = format!(
                            "Rebaked {name} live · the atlas and every model use the new pixels"
                        );
                    }
                    self.ensure_textures(ctx);
                    ctx.request_repaint();
                }
                ResourceEvent::Failed(error) => {
                    self.loading = false;
                    self.resource_status = error.clone();
                    self.loading_status = error.clone();
                    if let Some(name) = self.texture_swap_pending_name.take() {
                        self.ui.texture_swap_status = format!("Texture swap for {name} failed: {error}");
                    }
                    self.status = error;
                    ctx.request_repaint();
                }
                ResourceEvent::SongsProgress(done, total, bytes) => {
                    self.songs_progress = if total == 0 {
                        0.0
                    } else {
                        done as f32 / total as f32
                    };
                    self.songs_status =
                        format!("Downloading songs {done}/{total} · {:.1} MiB", bytes as f64 / 1_048_576.0);
                    ctx.request_repaint();
                }
                ResourceEvent::SongsReady(songs, bytes) => {
                    self.songs_loading = false;
                    self.songs_progress = 1.0;
                    self.songs_bytes = bytes;
                    self.songs = songs;
                    self.songs_status = format!(
                        "{} songs · {:.1} MiB in RAM",
                        self.songs.len(),
                        bytes as f64 / 1_048_576.0
                    );
                    ctx.request_repaint();
                }
                ResourceEvent::SongsFailed(error) => {
                    self.songs_loading = false;
                    self.songs_status = format!("Songs unavailable: {error}");
                    ctx.request_repaint();
                }
            }
        }
    }

    fn fetch_songs(&mut self) {
        if self.songs_loading {
            return;
        }
        self.songs_loading = true;
        self.songs_progress = 0.0;
        self.songs_status = "Resolving Mojang's asset index…".into();
        let _ = self.loader_requests.send(ResourceRequest::FetchSongs {
            root: self.store.root().to_path_buf(),
        });
    }

    fn loading_screen(&self, ctx: &egui::Context) {
        egui::CentralPanel::default()
            .frame(egui::Frame::NONE.fill(BG))
            .show(ctx, |ui| {
                let rect = ui.max_rect();
                ui.painter().circle_filled(
                    rect.center() - egui::vec2(0.0, 150.0),
                    180.0,
                    egui::Color32::from_rgba_unmultiplied(79, 142, 255, 18),
                );
                ui.vertical_centered(|ui| {
                    ui.add_space((rect.height() * 0.28).max(80.0));
                    ui.label(
                        RichText::new("MATTICRAFT")
                            .size(12.0)
                            .strong()
                            .color(ACCENT),
                    );
                    ui.add_space(10.0);
                    ui.add(egui::Spinner::new().size(54.0).color(ACCENT));
                    ui.add_space(22.0);
                    ui.label(
                        RichText::new("Loading the complete game resources")
                            .size(26.0)
                            .strong()
                            .color(Color32::WHITE),
                    );
                    ui.add_space(6.0);
                    ui.label(RichText::new(&self.loading_status).size(13.0).color(MUTED));
                    ui.add_space(18.0);
                    ui.add_sized(
                        [420.0, 22.0],
                        egui::ProgressBar::new(self.loading_progress)
                            .fill(ACCENT)
                            .text(format!("{:.0}%", self.loading_progress * 100.0)),
                    );
                    ui.add_space(12.0);
                    ui.label(
                        RichText::new("Everything is inflated and decoded in RAM")
                            .size(11.0)
                            .color(MUTED),
                    );
                });
            });
    }

    fn select_profile(&mut self, id: &str) {
        if let Some(profile) = self.store.profile(id).cloned() {
            self.selected = Some(id.to_string());
            self.draft = Some(profile);
            self.dirty = false;
            self.update_status.clear();
            self.update_manifest = None;
            self.refresh_profile_views();
        }
    }

    fn installed_game_version(&self) -> Option<String> {
        let path = find_game_binary(&self.store.settings).ok()?;
        let relative = path.strip_prefix(self.store.root().join("games")).ok()?;
        relative
            .components()
            .next()
            .map(|component| component.as_os_str().to_string_lossy().to_string())
    }

    fn refresh_profile_views(&mut self) {
        let Some(profile) = self.draft.clone() else {
            self.mod_validation = None;
            self.log_lines.clear();
            self.crash_reports.clear();
            return;
        };
        self.mod_validation = mods::validate(&profile.mods_dir).ok();
        self.log_lines = logs::tail(
            &profile.logs_dir.join(logs::LOG_FILE),
            250,
        )
        .unwrap_or_default();
        let crash_dir = logs::crash_reports_dir(&profile.instance_dir);
        self.crash_reports = logs::list_crash_reports(&crash_dir).unwrap_or_default();
        if self.selected_crash.is_none() {
            if let Some(first) = self.crash_reports.first() {
                self.show_crash(first.clone());
            }
        }
    }

    fn show_crash(&mut self, path: PathBuf) {
        self.crash_text = std::fs::read_to_string(&path).unwrap_or_else(|error| error.to_string());
        self.selected_crash = Some(path);
    }

    fn save_draft(&mut self) -> Result<()> {
        let Some(draft) = self.draft.clone() else {
            return Err(Error::Invalid("no profile is selected".into()));
        };
        draft.validate()?;
        preflight(&draft)?;
        draft.save()?;
        if let Some(existing) = self
            .store
            .profiles
            .iter_mut()
            .find(|profile| profile.id == draft.id)
        {
            *existing = draft.clone();
        } else {
            self.store.profiles.push(draft.clone());
        }
        self.store.save()?;
        self.selected = Some(draft.id.clone());
        self.draft = Some(draft);
        self.dirty = false;
        self.status = "Profile saved".into();
        self.refresh_profile_views();
        Ok(())
    }

    fn save_settings(&mut self) -> Result<()> {
        self.store.settings.game_binary = non_empty_path(&self.game_binary_text);
        self.store.settings.update_manifest_url =
            non_empty(&self.update_url_text).map(ToString::to_string);
        self.store.settings.crash_upload_url =
            non_empty(&self.crash_url_text).map(ToString::to_string);
        self.store.save()?;
        self.status = "Settings saved".into();
        Ok(())
    }

    fn play(&mut self) {
        self.play_with_args(&[]);
    }

    fn play_with_args(&mut self, extra: &[String]) {
        // A second game process fights the first for the GPU and the fullscreen
        // surface: both drop to single-digit frame rates and the presentations
        // flicker over each other. Enter on Home (the page shortcut) and a
        // focused Play button both fire, so the running child is authoritative.
        self.poll_child();
        if self.child.is_some() {
            self.status = "The game is already running".into();
            self.ui
                .info("Already running", "A game process from this launcher is still open.");
            return;
        }
        if self.draft.is_none() {
            self.status = "Create a profile before launching".into();
            self.ui.warn("No profile", "Create a profile before launching the game.");
            return;
        }
        if let Err(error) = self.save_draft().and_then(|_| self.save_settings()) {
            self.status = format!("Cannot start: {error}");
            return;
        }
        let Some(profile) = self.draft.clone() else {
            return;
        };
        if let Err(error) = preflight(&profile) {
            self.status = error.to_string();
            return;
        }
        let account = self.store.active_account().cloned();
        match LaunchPlan::prepare(&profile, &self.store.settings, account.as_ref(), extra) {
            Ok(mut plan) => {
                // The game process loads the real block atlas/models from the
                // same verified Mojang jar the launcher pre-client used.
                if let Some(jar) = &self.vanilla_jar {
                    plan.env.push((
                        "MATTI_VANILLA_JAR".to_string(),
                        jar.path.display().to_string(),
                    ));
                }
                match plan.spawn() {
                Ok(child) => {
                    self.child_pid = Some(child.id());
                    self.status = format!("Running {} (pid {})", profile.name, child.id());
                    self.child = Some(child);
                    if self.store.settings.close_on_launch {
                        self.max_frames = Some(self.frames + 1);
                    }
                }
                    Err(error) => self.status = error.to_string(),
                }
            }
            Err(error) => self.status = error.to_string(),
        }
    }

    fn poll_child(&mut self) {
        let Some(child) = &mut self.child else {
            return;
        };
        match child.try_wait() {
            Ok(Some(status)) => {
                self.status = format!(
                    "Game exited with {}",
                    status
                        .code()
                        .map(|code| code.to_string())
                        .unwrap_or_else(|| "signal".into())
                );
                self.child = None;
                self.child_pid = None;
                self.refresh_profile_views();
            }
            Ok(None) => {}
            Err(error) => {
                self.status = format!("Could not poll the game process: {error}");
                self.child = None;
                self.child_pid = None;
            }
        }
    }

    fn create_profile(&mut self) {
        let selection = platform::default_selection();
        match self
            .store
            .add_profile("New Profile", "1.21.11", &selection)
        {
            Ok(id) => {
                if let Err(error) = self.store.save() {
                    self.status = error.to_string();
                    return;
                }
                self.select_profile(&id);
                self.status = "Profile created".into();
            }
            Err(error) => self.status = error.to_string(),
        }
    }

    fn duplicate_profile(&mut self) {
        let Some(id) = self.selected.clone() else {
            return;
        };
        match self.store.duplicate_profile(&id) {
            Ok(new_id) => {
                let _ = self.store.save();
                self.select_profile(&new_id);
                self.status = "Profile duplicated".into();
            }
            Err(error) => self.status = error.to_string(),
        }
    }

    fn remove_profile(&mut self) {
        let Some(id) = self.selected.clone() else {
            return;
        };
        match self.store.remove_profile(&id) {
            Ok(()) => {
                let _ = self.store.save();
                let next = self.store.active.clone();
                if let Some(next) = next {
                    self.select_profile(&next);
                }
                self.status = "Profile removed".into();
            }
            Err(error) => self.status = error.to_string(),
        }
    }

    fn add_account(&mut self) {
        let name = self.account_name.trim();
        if name.is_empty() {
            self.status = "Enter a player name first".into();
            return;
        }
        match Account::offline(name) {
            Ok(account) => match self.store.add_account(account) {
                Ok(id) => {
                    let _ = self.store.set_active_account(&id);
                    let _ = self.store.save();
                    self.account_name.clear();
                    self.status = "Offline account added".into();
                }
                Err(error) => self.status = error.to_string(),
            },
            Err(error) => self.status = error.to_string(),
        }
    }

    fn check_updates(&mut self) {
        if self.update_url_text.trim().is_empty() {
            self.update_status = "Set an update manifest URL first".into();
            return;
        }
        #[cfg(feature = "upload")]
        let fetched = launcher_core::update::fetch_manifest(self.update_url_text.trim())
            .and_then(|bytes| UpdateManifest::from_json(&bytes));
        #[cfg(not(feature = "upload"))]
        let fetched: Result<UpdateManifest> = Err(Error::Unsupported(
            "this launcher was built without network support".into(),
        ));
        match fetched {
            Ok(manifest) => match manifest.verify_release() {
                Ok(()) => {
                    let platform = platform::Platform::current().name();
                    let arch = platform::arch();
                    let artifacts = manifest.artifacts_for(platform, arch).len();
                    self.update_status = format!(
                        "{} ({}) signed; {} artifact(s) for {} {}",
                        manifest.version, manifest.channel, artifacts, platform, arch
                    );
                    self.update_manifest = Some(manifest);
                }
                Err(error) => {
                    self.update_status = format!("Signature rejected: {error}");
                    self.update_manifest = None;
                }
            },
            Err(error) => {
                self.update_status = format!("Update check failed: {error}");
                self.update_manifest = None;
            }
        }
    }

    fn update_vanilla_jar(&mut self, _ctx: &egui::Context) {
        self.start_loading("Fetching Mojang's newest snapshot…");
        self.vanilla_status = "Fetching Mojang's newest snapshot…".into();
        let _ = self.loader_requests.send(ResourceRequest::UpdateJar {
            root: self.store.root().to_path_buf(),
        });
    }

    fn refresh_game_versions(&mut self) {
        self.game_status = "Loading game versions…".into();
        match game::available(
            &game::github_repo(),
            platform::Platform::current().name(),
            platform::arch(),
        ) {
            Ok(releases) => {
                self.game_status = if releases.is_empty() {
                    "No downloadable game builds found".into()
                } else {
                    format!("{} game version(s) available", releases.len())
                };
                self.game_versions = releases;
            }
            Err(error) => {
                self.game_status = format!("Could not load game versions: {error}");
            }
        }
    }

    fn install_game(&mut self, release: &GameRelease) {
        self.game_status = format!("Downloading Matticraft {}…", release.version);
        match game::install(release, self.store.root()) {
            Ok(path) => {
                self.game_binary_text = path.display().to_string();
                self.store.settings.game_binary = Some(path.clone());
                if let Err(error) = self.store.save() {
                    self.game_status = format!("Game installed, but settings were not saved: {error}");
                } else {
                    self.game_status = format!("Matticraft {} installed", release.version);
                }
                self.status = format!("Game ready: {}", path.display());
            }
            Err(error) => self.game_status = format!("Game install failed: {error}"),
        }
    }

    fn load_catalog_cache(&mut self) {
        let path = self.store.root().join("catalog/mods.json");
        if let Ok(catalog) = ModCatalog::load(&path, &self.store.settings.catalog_repo) {
            self.catalog_status = format!("{} mod(s) from the local catalog", catalog.mods.len());
            self.catalog = Some(catalog);
        }
    }

    fn refresh_catalog(&mut self) {
        let repo = self.store.settings.catalog_repo.clone();
        self.catalog_status = format!("Loading mods.json from {repo}…");
        let local = std::env::current_dir()
            .ok()
            .map(|root| root.join("mods/mods.json"))
            .filter(|path| path.is_file());
        if let Some(path) = local {
            if let Ok(catalog) = ModCatalog::load(&path, &repo) {
                self.catalog_status = format!("{} mod(s) from the repository catalog", catalog.mods.len());
                self.catalog = Some(catalog);
                return;
            }
        }
        match ModCatalog::fetch(&repo) {
            Ok(catalog) => {
                self.catalog_status = format!("{} mod(s) in {}", catalog.mods.len(), catalog.updated);
                self.catalog = Some(catalog);
            }
            Err(error) => {
                self.catalog_status = format!("Catalog unavailable: {error}");
            }
        }
    }

    fn install_catalog_mod(&mut self, entry: CatalogEntry) {
        let Some(profile) = self.draft.clone() else {
            self.catalog_status = "Select a profile first".into();
            return;
        };
        let Some(catalog) = self.catalog.clone() else {
            return;
        };
        match catalog.install(
            &entry,
            &profile.mods_dir,
            platform::Platform::current().name(),
            platform::arch(),
        ) {
            Ok(path) => {
                self.catalog_status = format!("Installed {}", entry.name);
                self.status = format!("Installed mod: {}", path.display());
                self.refresh_profile_views();
            }
            Err(error) => self.catalog_status = format!("Install failed: {error}"),
        }
    }

    fn create_studio_project(&mut self) {
        let id = launcher_core::slugify(&self.studio_id);
        if id.is_empty() {
            self.studio_status = "Set a mod id first".into();
            return;
        }
        let mut metadata = match ModMetadata::new(&id, &self.studio_name, &self.studio_version) {
            Ok(metadata) => metadata,
            Err(error) => {
                self.studio_status = error.to_string();
                return;
            }
        };
        metadata.author = self.studio_author.clone();
        metadata.description = self.studio_description.clone();
        let root = self.store.root().join("studio").join(&id);
        let mdk_source = std::env::var_os("MATTI_MDK_DIR").map(PathBuf::from);
        match studio::create_project(&root, metadata, &self.store.settings.mdk_repo, mdk_source.as_deref()) {
            Ok(project) => {
                self.studio_status = if project.notes.is_empty() {
                    format!("Project ready at {}", project.root.display())
                } else {
                    project.notes.join(" · ")
                };
                self.studio = Some(project);
            }
            Err(error) => self.studio_status = format!("Project failed: {error}"),
        }
    }

    fn open_studio_project(&mut self, root: PathBuf) {
        match ModMetadata::load(&root) {
            Ok(metadata) => {
                self.studio_id = metadata.id.clone();
                self.studio_name = metadata.name.clone();
                self.studio_version = metadata.version.clone();
                self.studio_author = metadata.author.clone();
                self.studio_description = metadata.description.clone();
                self.studio_status = format!("Opened {}", root.display());
                self.studio = Some(studio::StudioProject {
                    root,
                    metadata,
                    mdk: None,
                    notes: Vec::new(),
                });
            }
            Err(error) => self.studio_status = error.to_string(),
        }
    }

    fn build_studio(&mut self) {
        let Some(project) = self.studio.clone() else {
            self.studio_status = "Create or open a project first".into();
            return;
        };
        let repo = std::env::var_os("MATTI_SOURCE_DIR")
            .map(PathBuf::from)
            .or_else(|| std::env::current_dir().ok())
            .unwrap_or_else(|| PathBuf::from("."));
        let out = project.root.join("out");
        self.studio_status = "Building the mod…".into();
        match studio::build_project(&project, &repo, &out) {
            Ok(output) => {
                self.studio_package = Some(output.package.clone());
                self.studio_status = format!("Built {} and {}", output.library.display(), output.package.display());
            }
            Err(error) => self.studio_status = format!("Build failed: {error}"),
        }
    }

    fn stage_studio(&mut self) {
        let Some(package) = self.studio_package.clone() else {
            self.studio_status = "Build the package first".into();
            return;
        };
        let repo = std::env::var_os("MATTI_SOURCE_DIR")
            .map(PathBuf::from)
            .or_else(|| std::env::current_dir().ok())
            .unwrap_or_else(|| PathBuf::from("."));
        match studio::stage_import(&repo, &package) {
            Ok(path) => self.studio_status = format!("Staged {} for the import workflow", path.display()),
            Err(error) => self.studio_status = format!("Import staging failed: {error}"),
        }
    }

    fn join_server(&mut self, address: &str) {
        let parsed = match launcher_core::server::ServerAddress::parse(address) {
            Ok(parsed) => parsed,
            Err(error) => {
                self.server_status = error.to_string();
                return;
            }
        };
        self.server_status = format!("Pinging {}…", parsed.display());
        match launcher_core::server::ping(&parsed, std::time::Duration::from_secs(4)) {
            Ok(status) => {
                self.server_status = format!(
                    "{} · {}/{} online · {} ms · {}",
                    parsed.display(),
                    status.players_online,
                    status.players_max,
                    status.latency_ms,
                    status.version_name
                );
            }
            Err(error) => {
                self.server_status = format!("Ping failed, starting anyway: {error}");
            }
        }
        self.store.settings.last_server = parsed.display();
        let _ = self.store.save();
        self.play_with_args(&["--server".into(), parsed.display()]);
    }

    #[cfg(feature = "upload")]
    fn apply_update_and_play(&mut self) {
        if self.update_manifest.is_none() {
            self.check_updates();
        }
        let Some(manifest) = self.update_manifest.clone() else {
            return;
        };
        let Some(patch) = manifest
            .patch_for(
                platform::Platform::current().name(),
                platform::arch(),
            )
            .cloned()
        else {
            self.update_status = "This release has no delta for this platform".into();
            return;
        };
        let game = match find_game_binary(&self.store.settings) {
            Ok(path) => path,
            Err(error) => {
                self.update_status = format!("Install a game version first: {error}");
                return;
            }
        };
        let updates = self.store.root().join("updates");
        let _ = std::fs::create_dir_all(&updates);
        let patch_path = updates.join(format!(
            "{}-to-{}.patch",
            launcher_core::slugify(&patch.from_version),
            launcher_core::slugify(&patch.to_version)
        ));
        let result = launcher_core::update::fetch_bytes(&patch.url).and_then(|bytes| {
            std::fs::write(&patch_path, bytes)?;
            manifest.verify_patch(&patch_path, &patch)?;
            launcher_core::update::apply_patch_to_file(&game, &patch_path)
        });
        match result {
            Ok(()) => {
                self.update_status = format!(
                    "Updated {} → {}; starting the game",
                    patch.from_version, patch.to_version
                );
                self.play();
            }
            Err(error) => {
                self.update_status = format!("Patch update failed: {error}");
            }
        }
    }

    #[cfg(not(feature = "upload"))]
    fn apply_update_and_play(&mut self) {
        self.update_status = "This build has no download support".into();
    }

    fn upload_crash(&mut self) {
        let Some(report) = self.selected_crash.clone() else {
            return;
        };
        #[cfg(not(feature = "upload"))]
        let _ = &report;
        let Some(endpoint) = non_empty(&self.crash_url_text) else {
            self.status = "Set the crash upload endpoint first".into();
            return;
        };
        #[cfg(feature = "upload")]
        {
            match logs::upload_crash_report(
                &report,
                endpoint,
                self.store.settings.upload_crash_reports,
            ) {
                Ok(logs::UploadOutcome::Disabled) => {
                    self.status = "Crash upload is disabled (opt-in unchecked)".into()
                }
                Ok(logs::UploadOutcome::Uploaded(status)) => {
                    self.status = format!("Crash report uploaded (HTTP {status})")
                }
                Err(error) => self.status = error.to_string(),
            }
        }
        #[cfg(not(feature = "upload"))]
        {
            let _ = endpoint;
            self.status = "This build was compiled without upload support".into();
        }
    }

    fn header(&mut self, ctx: &egui::Context) {
        egui::TopBottomPanel::top("header")
            .frame(
                egui::Frame::NONE
                    .fill(BG)
                    .inner_margin(egui::Margin::symmetric(24, 12)),
            )
            .show(ctx, |ui| {
                let rect = ui.max_rect();
                ui.painter().line_segment(
                    [rect.left_top(), rect.right_top()],
                    egui::Stroke::new(2.0_f32, ACCENT),
                );
                ui.horizontal(|ui| {
                    ui.vertical(|ui| {
                        ui.label(
                            RichText::new("MATTICRAFT  /  LAUNCHER")
                                .size(10.0)
                                .strong()
                                .color(ACCENT),
                        );
                        ui.label(RichText::new(self.tab.title()).size(26.0).strong());
                        ui.label(
                            RichText::new(self.tab.subtitle())
                                .size(12.0)
                                .color(MUTED),
                        );
                    });
                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                        if ui.button("Check updates").clicked() {
                            self.check_updates();
                        }
                        let account = self
                            .store
                            .active_account()
                            .map(|account| account.username.clone())
                            .unwrap_or_else(|| "Guest".to_string());
                        ui.label(
                            RichText::new(format!("●  {account}"))
                                .size(12.0)
                                .color(MUTED),
                        );
                        ui.label(
                            RichText::new(format!("v{}", env!("CARGO_PKG_VERSION")))
                                .size(11.0)
                                .color(MUTED),
                        );
                        ui.label(
                            RichText::new(format!(
                                "{} {}",
                                platform::Platform::current().name(),
                                platform::arch()
                            ))
                            .size(11.0)
                            .color(MUTED),
                        );
                    });
                });
            });
    }

    fn nav_rail(&mut self, ctx: &egui::Context) {
        egui::SidePanel::left("nav-rail")
            .resizable(false)
            .exact_width(176.0)
            .frame(
                egui::Frame::NONE
                    .fill(NAV_BG)
                    .inner_margin(egui::Margin::symmetric(12, 16))
                    .stroke(egui::Stroke::new(1.0_f32, BORDER)),
            )
            .show(ctx, |ui| {
                ui.horizontal(|ui| {
                    ui.add_sized(
                        [38.0, 38.0],
                        egui::Button::new(RichText::new("M").size(21.0).strong())
                            .fill(ACCENT)
                            .stroke(egui::Stroke::NONE),
                    );
                    ui.vertical(|ui| {
                        ui.label(RichText::new("MATTICRAFT").size(14.0).strong());
                        ui.label(RichText::new("LAUNCHER").size(9.0).color(MUTED));
                    });
                });
                ui.add_space(26.0);
                ui.label(RichText::new("NAVIGATION").size(9.0).color(MUTED));
                ui.add_space(6.0);
                for tab in Tab::ALL {
                    let active = self.tab == tab;
                    let button = egui::Button::new(
                        RichText::new(format!("{}   {}", tab.glyph(), tab.label()))
                            .size(12.0)
                            .strong(),
                    )
                    .fill(if active { ACCENT_DARK } else { Color32::TRANSPARENT })
                    .stroke(if active {
                        egui::Stroke::new(1.0_f32, ACCENT)
                    } else {
                        egui::Stroke::NONE
                    });
                    if ui.add_sized([ui.available_width(), 38.0], button).clicked() {
                        self.tab = tab;
                    }
                    ui.add_space(4.0);
                }

                ui.with_layout(egui::Layout::bottom_up(egui::Align::LEFT), |ui| {
                    ui.vertical(|ui| {
                        let account = self
                            .store
                            .active_account()
                            .map(|account| account.username.clone())
                            .unwrap_or_else(|| "Guest".to_string());
                        let initial = account
                            .chars()
                            .next()
                            .map(|ch| ch.to_uppercase().to_string())
                            .unwrap_or_else(|| "G".into());
                        ui.horizontal(|ui| {
                            ui.add_sized(
                                [34.0, 34.0],
                                egui::Button::new(RichText::new(initial).size(15.0).strong())
                                    .fill(ACCENT_DARK)
                                    .stroke(egui::Stroke::new(1.0_f32, ACCENT)),
                            );
                            ui.vertical(|ui| {
                                ui.label(RichText::new(&account).size(12.0).strong());
                                ui.label(
                                    RichText::new("ACTIVE ACCOUNT").size(9.0).color(MUTED),
                                );
                            });
                        });
                        ui.add_space(10.0);
                        ui.separator();
                        ui.add_space(8.0);
                        ui.label(
                            RichText::new(format!(
                                "{} {}",
                                platform::Platform::current().name(),
                                platform::arch()
                            ))
                            .size(10.0)
                            .color(MUTED),
                        );
                        ui.label(
                            RichText::new(format!("launcher {}", env!("CARGO_PKG_VERSION")))
                                .size(10.0)
                                .color(MUTED),
                        );
                    });
                });
            });
    }

    fn sidebar(&mut self, ctx: &egui::Context) {
        egui::SidePanel::left("profiles")
            .resizable(false)
            .default_width(286.0)
            .frame(egui::Frame::NONE.fill(PANEL).inner_margin(egui::Margin::same(14)))
            .show(ctx, |ui| {
                ui.label(RichText::new("PROFILE LIBRARY").size(11.0).color(MUTED));
                ui.label(
                    RichText::new(format!("{} local profile(s)", self.store.profiles.len()))
                        .size(10.0)
                        .color(MUTED),
                );
                ui.add_space(6.0);

                let mut select = None;
                egui::ScrollArea::vertical()
                    .id_salt("profile-list")
                    .max_height(220.0)
                    .auto_shrink([false, false])
                    .show(ui, |ui| {
                        for profile in &self.store.profiles {
                            let active = self.selected.as_deref() == Some(profile.id.as_str());
                            let label = format!(
                                "{}  ·  {}",
                                profile.name,
                                profile.display_selection()
                            );
                            if ui
                                .add_sized(
                                    [ui.available_width(), 34.0],
                                    egui::SelectableLabel::new(active, label),
                                )
                                .clicked()
                            {
                                select = Some(profile.id.clone());
                            }
                        }
                    });
                if let Some(id) = select {
                    self.select_profile(&id);
                }

                ui.add_space(6.0);
                ui.horizontal(|ui| {
                    if ui.button("New").clicked() {
                        self.create_profile();
                    }
                    if ui.button("Copy").clicked() {
                        self.duplicate_profile();
                    }
                    if ui
                        .add_enabled(self.store.profiles.len() > 1, egui::Button::new("Remove"))
                        .clicked()
                    {
                        self.remove_profile();
                    }
                });

                ui.add_space(14.0);
                ui.separator();
                ui.add_space(8.0);
                ui.label(RichText::new("ACCOUNT").size(11.0).color(MUTED));
                let mut activate = None;
                let mut remove = None;
                for account in &self.store.accounts {
                    let active = self.store.active_account.as_deref() == Some(account.id.as_str());
                    ui.horizontal(|ui| {
                        if ui
                            .selectable_label(
                                active,
                                format!("{}  ({:?})", account.username, account.kind),
                            )
                            .clicked()
                        {
                            activate = Some(account.id.clone());
                        }
                        if ui.small_button("×").clicked() {
                            remove = Some(account.id.clone());
                        }
                    });
                }
                if let Some(id) = activate {
                    let _ = self.store.set_active_account(&id);
                    let _ = self.store.save();
                }
                if let Some(id) = remove {
                    let _ = self.store.remove_account(&id);
                    let _ = self.store.save();
                }
                ui.horizontal(|ui| {
                    ui.add(
                        egui::TextEdit::singleline(&mut self.account_name)
                            .hint_text("Player name")
                            .desired_width(150.0),
                    );
                    if ui.button("Add").clicked() {
                        self.add_account();
                    }
                });

                ui.add_space(18.0);
                let play = ui.add_sized(
                    [ui.available_width(), 46.0],
                    egui::Button::new(RichText::new("▶  PLAY").size(18.0).strong())
                        .fill(ACCENT_DARK),
                );
                if play.clicked() {
                    self.play();
                }
                if self.dirty {
                    ui.label(
                        RichText::new("Unsaved changes")
                            .size(11.0)
                            .color(Color32::from_rgb(240, 190, 90)),
                    );
                }
                ui.add_space(6.0);
                match find_game_binary(&self.store.settings) {
                    Ok(path) => {
                        ui.label(
                            RichText::new(format!("game: {}", path.display()))
                                .size(10.0)
                                .color(MUTED),
                        );
                    }
                    Err(_) => {
                        ui.label(
                            RichText::new("game binary not found - set it in Settings")
                                .size(10.0)
                                .color(Color32::from_rgb(240, 120, 100)),
                        );
                    }
                }
            });
    }

    fn play_hero(&mut self, ui: &mut egui::Ui, profile: Profile) {
        let account = self
            .store
            .active_account()
            .map(|account| account.username.clone())
            .unwrap_or_else(|| "Guest".to_string());
        let game = find_game_binary(&self.store.settings)
            .map(|path| path.display().to_string())
            .unwrap_or_else(|_| "Game not installed yet".to_string());
        egui::Frame::NONE
            .fill(CARD)
            .stroke(egui::Stroke::new(1.0_f32, BORDER))
            .inner_margin(egui::Margin::same(20))
            .show(ui, |ui| {
                ui.horizontal(|ui| {
                    ui.vertical(|ui| {
                        ui.label(RichText::new("READY TO PLAY").size(10.0).color(ACCENT));
                        ui.label(RichText::new(&profile.name).size(30.0).strong());
                        ui.label(
                            RichText::new(format!(
                                "{}  ·  {}  ·  {} × {}",
                                profile.game_version,
                                profile.display_selection(),
                                profile.width,
                                profile.height
                            ))
                            .size(12.0)
                            .color(MUTED),
                        );
                        ui.add_space(14.0);
                        ui.horizontal(|ui| {
                            if ui
                                .add_sized(
                                    [170.0, 48.0],
                                    egui::Button::new(
                                        RichText::new("▶  PLAY").size(20.0).strong(),
                                    )
                                    .fill(ACCENT),
                                )
                                .clicked()
                            {
                                self.play();
                            }
                            if ui.button("GAME LIBRARY").clicked() {
                                self.tab = Tab::Library;
                            }
                        });
                    });
                    ui.with_layout(
                        egui::Layout::right_to_left(egui::Align::Min),
                        |ui| {
                            ui.vertical(|ui| {
                                ui.label(RichText::new("ACCOUNT").size(9.0).color(MUTED));
                                ui.label(RichText::new(&account).size(14.0).strong());
                                ui.add_space(8.0);
                                ui.label(RichText::new("GAME").size(9.0).color(MUTED));
                                ui.label(
                                    RichText::new(&game)
                                        .size(11.0)
                                        .color(if game.starts_with("Game not") {
                                            WARNING
                                        } else {
                                            MUTED
                                        }),
                                );
                                ui.add_space(8.0);
                                ui.label(
                                    RichText::new(format!("{} MiB memory", profile.memory_mb))
                                        .size(11.0)
                                        .color(MUTED),
                                );
                            });
                        },
                    );
                });
            });
    }

    fn profile_tab(&mut self, ui: &mut egui::Ui) {
        if let Some(error) = &self.open_error {
            ui.label(
                RichText::new(format!("Could not open the launcher store: {error}"))
                    .color(Color32::from_rgb(240, 120, 100)),
            );
            ui.add_space(8.0);
        }
        if let Some(profile) = self.draft.clone() {
            self.play_hero(ui, profile);
            ui.add_space(18.0);
        }
        ui.label(RichText::new("PROFILE SETTINGS").size(12.0).color(MUTED));
        ui.add_space(4.0);
        let Some(draft) = &mut self.draft else {
            ui.label("No profile selected.");
            return;
        };

        let mut changed = false;
        let mut save = false;
        let mut reload = false;
        let mut open_instance = false;

        egui::Grid::new("profile-grid")
            .num_columns(2)
            .spacing([18.0, 10.0])
            .show(ui, |ui| {
                ui.label("Name");
                changed |= ui
                    .add(egui::TextEdit::singleline(&mut draft.name).desired_width(320.0))
                    .changed();
                ui.end_row();

                ui.label("Game version");
                changed |= ui
                    .add(egui::TextEdit::singleline(&mut draft.game_version).desired_width(180.0))
                    .changed();
                ui.end_row();

                ui.label("Renderer");
                egui::ComboBox::from_id_salt("profile-selection")
                    .width(240.0)
                    .selected_text(draft.selection.clone())
                    .show_ui(ui, |ui| {
                        for preset in PRESETS {
                            if ui
                                .selectable_value(
                                    &mut draft.selection,
                                    (*preset).to_string(),
                                    *preset,
                                )
                                .changed()
                            {
                                changed = true;
                            }
                        }
                    });
                ui.end_row();

                ui.label("Window");
                ui.horizontal(|ui| {
                    changed |= ui
                        .add(egui::DragValue::new(&mut draft.width).range(320..=7680))
                        .changed();
                    ui.label("×");
                    changed |= ui
                        .add(egui::DragValue::new(&mut draft.height).range(240..=4320))
                        .changed();
                    changed |= ui.checkbox(&mut draft.fullscreen, "fullscreen").changed();
                });
                ui.end_row();

                ui.label("Memory");
                ui.horizontal(|ui| {
                    changed |= ui
                        .add(
                            egui::DragValue::new(&mut draft.memory_mb)
                                .range(512..=65536)
                                .suffix(" MiB"),
                        )
                        .changed();
                });
                ui.end_row();

                ui.label("Instance");
                ui.monospace(draft.instance_dir.display().to_string());
                ui.end_row();

                ui.label("Mods");
                ui.monospace(draft.mods_dir.display().to_string());
                ui.end_row();

                ui.label("Logs");
                ui.monospace(draft.logs_dir.display().to_string());
                ui.end_row();
            });

        if changed {
            self.dirty = true;
        }
        ui.add_space(10.0);
        ui.horizontal(|ui| {
            if ui.button("Save profile").clicked() {
                save = true;
            }
            if ui.button("Reload").clicked() {
                reload = true;
            }
            if ui.button("Open instance folder").clicked() {
                open_instance = true;
            }
        });
        if open_instance {
            if let Some(draft) = &self.draft {
                self.open_path(draft.instance_dir.clone());
            }
        }
        if save {
            if let Err(error) = self.save_draft() {
                self.status = format!("Profile is not valid: {error}");
            }
        }
        if reload {
            if let Some(id) = self.selected.clone() {
                self.select_profile(&id);
            }
        }

        ui.add_space(18.0);
        ui.separator();
        ui.add_space(10.0);
        ui.label(RichText::new("LAUNCH ARGUMENTS").size(11.0).color(MUTED));
        if let Some(profile) = &self.draft {
            if let Ok(plan) = LaunchPlan::prepare(
                profile,
                &self.store.settings,
                self.store.active_account(),
                &[],
            ) {
                ui.monospace(plan.display_command());
            } else {
                ui.label(
                    RichText::new("Set a game binary to preview the command.")
                        .size(11.0)
                        .color(MUTED),
                );
            }
        }
    }

    fn mods_tab(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("MODS").size(12.0).color(MUTED));
        let Some(profile) = self.draft.clone() else {
            ui.label("No profile selected.");
            return;
        };
        ui.horizontal(|ui| {
            ui.monospace(profile.mods_dir.display().to_string());
            if ui.button("Rescan").clicked() {
                self.refresh_profile_views();
            }
            if ui.button("Open folder").clicked() {
                self.open_path(profile.mods_dir.clone());
            }
        });

        let Some(validation) = self.mod_validation.clone() else {
            return;
        };
        ui.add_space(8.0);
        let color = if validation.ok() { ACCENT } else { Color32::from_rgb(240, 120, 100) };
        ui.label(RichText::new(validation.summary()).strong().color(color));

        ui.horizontal(|ui| {
            if ui.button("Write manifest for current files").clicked() {
                match mods::build_manifest(&profile.mods_dir)
                    .and_then(|manifest| mods::write_manifest(&profile.mods_dir, &manifest))
                {
                    Ok(()) => {
                        self.status = "mods.json written".into();
                        self.refresh_profile_views();
                    }
                    Err(error) => self.status = error.to_string(),
                }
            }
        });

        ui.add_space(8.0);
        egui::ScrollArea::vertical()
            .max_height(340.0)
            .show(ui, |ui| {
                egui::Grid::new("mods-grid")
                    .striped(true)
                    .num_columns(3)
                    .spacing([16.0, 6.0])
                    .show(ui, |ui| {
                        ui.label(RichText::new("file").strong());
                        ui.label(RichText::new("size").strong());
                        ui.label(RichText::new("sha256").strong());
                        ui.end_row();
                        for file in &validation.installed {
                            ui.monospace(&file.file);
                            ui.monospace(format!("{} B", file.size));
                            ui.monospace(&file.sha256[..file.sha256.len().min(16)]);
                            ui.end_row();
                        }
                    });
            });

        if !validation.missing.is_empty() || !validation.mismatched.is_empty() {
            ui.add_space(8.0);
            ui.label(RichText::new("PROBLEMS").size(11.0).color(Color32::from_rgb(240, 120, 100)));
            for missing in &validation.missing {
                ui.monospace(format!("missing: {missing}"));
            }
            for changed in &validation.mismatched {
                ui.monospace(format!("changed: {}", changed.file));
            }
        }
        if !validation.unlisted.is_empty() {
            ui.add_space(6.0);
            ui.label(
                RichText::new(format!(
                    "{} file(s) are not listed in mods.json (allowed, but not verified).",
                    validation.unlisted.len()
                ))
                .size(11.0)
                .color(MUTED),
            );
        }
    }

    fn logs_tab(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("LOGS & CRASH REPORTS").size(12.0).color(MUTED));
        ui.horizontal(|ui| {
            if ui.button("Refresh").clicked() {
                self.refresh_profile_views();
            }
            if ui.button("Open logs folder").clicked() {
                if let Some(profile) = &self.draft {
                    self.open_path(profile.logs_dir.clone());
                }
            }
            if ui.button("Open crash folder").clicked() {
                if let Some(profile) = &self.draft {
                    self.open_path(logs::crash_reports_dir(&profile.instance_dir));
                }
            }
        });

        ui.add_space(8.0);
        ui.columns(2, |columns| {
            columns[0].label(RichText::new("latest.log").strong());
            egui::ScrollArea::vertical()
                .id_salt("log-tail")
                .max_height(420.0)
                .auto_shrink([false, false])
                .show(&mut columns[0], |ui| {
                    if self.log_lines.is_empty() {
                        ui.label(RichText::new("(no log yet)").color(MUTED));
                    }
                    for line in &self.log_lines {
                        ui.label(RichText::new(line).monospace().size(10.0));
                    }
                });

            columns[1].label(RichText::new("crash reports").strong());
            let mut show = None;
            for report in &self.crash_reports {
                let name = report
                    .file_name()
                    .map(|name| name.to_string_lossy().to_string())
                    .unwrap_or_default();
                let active = self.selected_crash.as_ref() == Some(report);
                if columns[1].selectable_label(active, name).clicked() {
                    show = Some(report.clone());
                }
            }
            if let Some(path) = show {
                self.show_crash(path);
            }
            if self.crash_reports.is_empty() {
                columns[1].label(RichText::new("(none)").color(MUTED));
            }
            columns[1].add_space(8.0);
            let mut consent = self.store.settings.upload_crash_reports;
            if columns[1]
                .checkbox(&mut consent, "Allow crash report upload (opt-in)")
                .changed()
            {
                self.store.settings.upload_crash_reports = consent;
                let _ = self.store.save();
            }
            if columns[1]
                .add_enabled(
                    self.selected_crash.is_some() && consent,
                    egui::Button::new("Upload selected report"),
                )
                .clicked()
            {
                self.upload_crash();
            }
        });

        if !self.crash_text.is_empty() {
            ui.add_space(10.0);
            ui.label(RichText::new("REPORT").size(11.0).color(MUTED));
            egui::ScrollArea::vertical()
                .id_salt("crash-text")
                .max_height(220.0)
                .show(ui, |ui| {
                    ui.monospace(&self.crash_text);
                });
        }
    }

    fn updates_tab(&mut self, ui: &mut egui::Ui) {
        ui.horizontal(|ui| {
            ui.vertical(|ui| {
                ui.label(RichText::new("GAME LIBRARY").size(12.0).color(MUTED));
                ui.label(
                    RichText::new("The launcher ships without the game. Pick a version to download it here.")
                        .size(13.0),
                );
            });
            ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                if ui.button("Refresh versions").clicked() {
                    self.refresh_game_versions();
                }
                if ui.button("Check updates").clicked() {
                    self.check_updates();
                }
            });
        });

        if !self.game_status.is_empty() {
            ui.add_space(8.0);
            ui.label(RichText::new(&self.game_status).size(12.0).color(MUTED));
        }
        ui.add_space(10.0);

        let releases = self.game_versions.clone();
        let mut install = None;
        if releases.is_empty() {
            egui::Frame::NONE
                .fill(CARD)
                .stroke(egui::Stroke::new(1.0_f32, BORDER))
                .inner_margin(egui::Margin::same(16))
                .show(ui, |ui| {
                    ui.label(RichText::new("No game versions loaded yet.").strong());
                    ui.label(
                        RichText::new("Use Refresh versions to list the available Matticraft builds.")
                            .size(12.0)
                            .color(MUTED),
                    );
                });
        } else {
            egui::ScrollArea::vertical()
                .id_salt("game-versions")
                .max_height(250.0)
                .show(ui, |ui| {
                    for release in releases.iter().take(20) {
                        egui::Frame::NONE
                            .fill(CARD)
                            .stroke(egui::Stroke::new(1.0_f32, BORDER))
                            .inner_margin(egui::Margin::symmetric(14, 10))
                            .show(ui, |ui| {
                                ui.horizontal(|ui| {
                                    ui.vertical(|ui| {
                                        ui.label(
                                            RichText::new(format!("Matticraft {}", release.version))
                                                .strong()
                                                .size(15.0),
                                        );
                                        ui.label(
                                            RichText::new(&release.name).size(11.0).color(MUTED),
                                        );
                                    });
                                    ui.with_layout(
                                        egui::Layout::right_to_left(egui::Align::Center),
                                        |ui| {
                                            if ui.button("Download & use").clicked() {
                                                install = Some(release.clone());
                                            }
                                            if let Some(digest) = &release.digest {
                                                ui.label(
                                                    RichText::new(format!(
                                                        "sha256 {}",
                                                        &digest[..digest.len().min(12)]
                                                    ))
                                                    .size(10.0)
                                                    .color(MUTED),
                                                );
                                            }
                                        },
                                    );
                                });
                            });
                        ui.add_space(6.0);
                    }
                });
        }
        if let Some(release) = install {
            self.install_game(&release);
        }

        ui.add_space(16.0);
        ui.separator();
        ui.add_space(10.0);
        ui.label(RichText::new("DELTA UPDATE").size(12.0).color(MUTED));
        let manifest = self.update_manifest.clone();
        if let Some(manifest) = manifest {
            ui.label(
                RichText::new(format!(
                    "Release {} · {} · {}",
                    manifest.version, manifest.channel, manifest.released_at
                ))
                .strong(),
            );
            if let Some(patch) = manifest
                .patch_for(
                    platform::Platform::current().name(),
                    platform::arch(),
                )
                .cloned()
            {
                ui.label(
                    RichText::new(format!(
                        "Small patch {} → {} · {} bytes",
                        patch.from_version, patch.to_version, patch.size
                    ))
                    .size(12.0)
                    .color(MUTED),
                );
                if ui.button("Apply patch & play").clicked() {
                    self.apply_update_and_play();
                }
            } else {
                ui.label(
                    RichText::new("No delta patch is published for this platform yet.")
                        .size(12.0)
                        .color(WARNING),
                );
            }
        } else {
            ui.label(
                RichText::new("Check updates to load the signed release manifest.")
                    .size(12.0)
                    .color(MUTED),
            );
        }
        if !self.update_status.is_empty() {
            ui.add_space(6.0);
            ui.label(RichText::new(&self.update_status).size(12.0));
        }
    }

    fn settings_tab(&mut self, ui: &mut egui::Ui) {
        ui.label(RichText::new("SETTINGS").size(12.0).color(MUTED));
        ui.monospace(self.store.root().display().to_string());
        ui.add_space(10.0);

        egui::Grid::new("settings-grid")
            .num_columns(2)
            .spacing([18.0, 10.0])
            .show(ui, |ui| {
                ui.label("Game binary");
                ui.horizontal(|ui| {
                    ui.add(
                        egui::TextEdit::singleline(&mut self.game_binary_text)
                            .hint_text("auto-detect matticraft/runClient")
                            .desired_width(420.0),
                    );
                    if ui.button("Clear").clicked() {
                        self.game_binary_text.clear();
                    }
                });
                ui.end_row();

                ui.label("Update manifest");
                ui.add(
                    egui::TextEdit::singleline(&mut self.update_url_text)
                        .hint_text("https://…/update.json or a local path")
                        .desired_width(420.0),
                );
                ui.end_row();

                ui.label("Crash upload endpoint");
                ui.add(
                    egui::TextEdit::singleline(&mut self.crash_url_text)
                        .hint_text("https://…/crash (only with opt-in)")
                        .desired_width(420.0),
                );
                ui.end_row();

                ui.label("Channel");
                ui.text_edit_singleline(&mut self.store.settings.channel);
                ui.end_row();

                ui.label("After launch");
                ui.checkbox(&mut self.store.settings.close_on_launch, "close the launcher");
                ui.end_row();
            });

        ui.add_space(10.0);
        ui.horizontal(|ui| {
            if ui.button("Save settings").clicked() {
                if let Err(error) = self.save_settings() {
                    self.status = error.to_string();
                }
            }
            if ui.button("Check updates").clicked() {
                self.check_updates();
            }
            if ui.button("Open data folder").clicked() {
                self.open_path(self.store.root().to_path_buf());
            }
        });
        if !self.update_status.is_empty() {
            ui.add_space(8.0);
            ui.label(&self.update_status);
        }
        if let Some(manifest) = &self.update_manifest {
            ui.add_space(10.0);
            ui.label(
                RichText::new(format!(
                    "{} · {} · {}",
                    manifest.version, manifest.channel, manifest.released_at
                ))
                .strong(),
            );
            for artifact in manifest.artifacts_for(
                platform::Platform::current().name(),
                platform::arch(),
            ) {
                ui.monospace(format!(
                    "{}  {}  {}  {}",
                    artifact.kind, artifact.name, artifact.sha256, artifact.url
                ));
            }
        }

        ui.add_space(18.0);
        ui.separator();
        ui.add_space(10.0);
        ui.label(RichText::new("DETECTION").size(11.0).color(MUTED));
        ui.monospace(format!(
            "platform: {} {} ({} bit)",
            platform::Platform::current().name(),
            platform::arch(),
            platform::bits()
        ));
        ui.monospace(format!(
            "default selection: {} (from {})",
            platform::default_selection(),
            platform::default_selection_source()
        ));
        ui.monospace(format!(
            "profiles: {}   accounts: {}",
            self.store.profiles.len(),
            self.store.accounts.len()
        ));
        if let Some(profile) = &self.draft {
            let crash_dir = logs::crash_reports_dir(&profile.instance_dir);
            let last = logs::list_crash_reports(&crash_dir)
                .ok()
                .and_then(|reports| reports.first().cloned());
            ui.monospace(format!(
                "crash reports: {}{}",
                logs::list_crash_reports(&crash_dir)
                    .map(|reports| reports.len())
                    .unwrap_or(0),
                last.map(|path| format!(" (latest {})", path.display()))
                    .unwrap_or_default()
            ));
        }
    }

    fn open_path(&mut self, path: PathBuf) {
        let _ = std::fs::create_dir_all(&path);
        #[cfg(target_os = "windows")]
        let mut command = std::process::Command::new("explorer");
        #[cfg(target_os = "macos")]
        let mut command = std::process::Command::new("open");
        #[cfg(all(unix, not(target_os = "macos")))]
        let mut command = std::process::Command::new("xdg-open");
        match command.arg(&path).spawn() {
            Ok(_) => self.status = format!("Opened {}", path.display()),
            Err(error) => self.status = format!("Could not open {}: {error}", path.display()),
        }
    }

    fn status_bar(&mut self, ctx: &egui::Context) {
        egui::TopBottomPanel::bottom("status")
            .frame(egui::Frame::NONE.fill(BG).inner_margin(egui::Margin::symmetric(18, 8)))
            .show(ctx, |ui| {
                let rect = ui.max_rect();
                ui.painter().line_segment(
                    [rect.left_top(), rect.right_top()],
                    egui::Stroke::new(
                        1.0_f32,
                        Color32::from_rgba_unmultiplied(79, 142, 255, 48),
                    ),
                );
                ui.horizontal(|ui| {
                    if self.status.is_empty() {
                        ui.label(RichText::new("Ready").size(11.0).color(MUTED));
                    } else {
                        ui.label(RichText::new(&self.status).size(11.0));
                    }
                    ui.with_layout(egui::Layout::right_to_left(egui::Align::Center), |ui| {
                        if let Some(pid) = self.child_pid {
                            ui.label(RichText::new(format!("pid {pid}")).size(11.0).color(ACCENT));
                        }
                        if !self.store.settings.update_manifest_url.as_deref().unwrap_or("").is_empty()
                        {
                            ui.label(
                                RichText::new(format!(
                                    "updates: {}",
                                    self.store.settings.channel
                                ))
                                .size(11.0)
                                .color(MUTED),
                            );
                        }
                    });
                });
            });
    }
}

impl Drop for LauncherApp {
    fn drop(&mut self) {
        if !self.loading {
            crate::launcher_c::shutdown();
        }
    }
}

impl eframe::App for LauncherApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        self.poll_child();
        self.frames += 1;
        if let Some(max) = self.max_frames {
            if self.frames >= max {
                ctx.send_viewport_cmd(egui::ViewportCommand::Close);
            }
            ctx.request_repaint();
        }
        self.poll_resource_events(ctx);
        self.refresh_resources();
        if self.loading {
            self.loading_screen(ctx);
            ctx.request_repaint_after(Duration::from_millis(50));
            return;
        }
        ui::shell::show(self, ctx);
    }
}

fn install_style(ctx: &egui::Context) {
    install_fonts(ctx);
    ui::theme::Theme::matticraft().apply(ctx);
}

fn install_fonts(ctx: &egui::Context) {
    let mut fonts = egui::FontDefinitions::default();
    fonts.font_data.insert(
        ui::theme::SMALL_CAPS.to_owned(),
        std::sync::Arc::new(egui::FontData::from_static(include_bytes!(
            "../assets/smallcaps.ttf"
        ))),
    );
    fonts.families.insert(
        egui::FontFamily::Name(ui::theme::SMALL_CAPS.into()),
        vec![ui::theme::SMALL_CAPS.to_owned()],
    );
    ctx.set_fonts(fonts);
}

fn non_empty(value: &str) -> Option<&str> {
    let value = value.trim();
    (!value.is_empty()).then_some(value)
}

fn non_empty_path(value: &str) -> Option<PathBuf> {
    non_empty(value).map(PathBuf::from)
}

#[allow(dead_code)]
fn _assert_path(_: &Path) {}
