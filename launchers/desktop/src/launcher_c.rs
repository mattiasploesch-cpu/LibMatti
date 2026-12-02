use std::ffi::{c_char, c_int, CStr, CString};
use std::path::PathBuf;
use std::sync::{Arc, OnceLock};

use libloading::Library;

#[repr(C)]
struct CTexture {
    width: c_int,
    height: c_int,
    pixels: *const u32,
}

type StartFn = unsafe extern "C" fn(*const c_char) -> c_int;
type StartJarFn = unsafe extern "C" fn(*const c_char, *const c_char) -> c_int;
type StopFn = unsafe extern "C" fn();
type StateFn = unsafe extern "C" fn() -> c_int;
type TextFn = unsafe extern "C" fn() -> *const c_char;
type IntFn = unsafe extern "C" fn() -> c_int;
type StrAtFn = unsafe extern "C" fn(c_int) -> *const c_char;
type IntAtFn = unsafe extern "C" fn(c_int) -> c_int;
type TextureAtFn = unsafe extern "C" fn(c_int) -> *const CTexture;
type TextureFn = unsafe extern "C" fn() -> *const CTexture;
type LoadMemoryFn =
    unsafe extern "C" fn(*const u8, usize, *const c_char) -> *const CTexture;
type RebootstrapJsonFn = unsafe extern "C" fn(*const c_char, *const c_char) -> c_int;
type RebootstrapTextureFn = unsafe extern "C" fn(*const c_char, *const u8, usize) -> c_int;

pub const PRECLIENT_STOPPED: i32 = 0;
pub const PRECLIENT_BAKING_TEXTURES: i32 = 1;
pub const PRECLIENT_BAKING_MODELS: i32 = 2;
pub const PRECLIENT_READY: i32 = 3;
pub const PRECLIENT_FAILED: i32 = 4;
pub const PRECLIENT_NOT_LOADED: i32 = -1;

struct Api {
    _library: Library,
    preclient_start: StartFn,
    preclient_start_jar: StartJarFn,
    preclient_stop: StopFn,
    preclient_state: StateFn,
    preclient_phase: TextFn,
    atlas_width: IntFn,
    atlas_height: IntFn,
    atlas_texture: TextureFn,
    sprite_count: IntFn,
    sprite_name: StrAtFn,
    sprite_x: IntAtFn,
    sprite_y: IntAtFn,
    sprite_width: IntAtFn,
    sprite_height: IntAtFn,
    model_count: IntFn,
    model_name: StrAtFn,
    model_quads: IntAtFn,
    texture_count: IntFn,
    texture_name: StrAtFn,
    texture_width: IntAtFn,
    texture_height: IntAtFn,
    texture_at: TextureAtFn,
    load_memory: LoadMemoryFn,
    jar_loaded: IntFn,
    jar_path: TextFn,
    jar_files: IntFn,
    jar_images: IntFn,
    jar_sounds: IntFn,
    jar_json: IntFn,
    jar_models: IntFn,
    jar_model_failures: IntFn,
    jar_entities: IntFn,
    jar_structures: IntFn,
    json_count: IntFn,
    json_name: StrAtFn,
    json_data: StrAtFn,
    rebootstrap_json: RebootstrapJsonFn,
    texture_file_count: IntFn,
    texture_file_name: StrAtFn,
    rebootstrap_texture: RebootstrapTextureFn,
    block_registry: IntFn,
    item_registry: IntFn,
    entity_registry: IntFn,
    sound_registry: IntFn,
}

static API: OnceLock<Option<Api>> = OnceLock::new();

#[derive(Clone, Debug)]
pub struct TextureData {
    pub width: u32,
    pub height: u32,
    pub rgba: Vec<u8>,
}

#[derive(Clone, Debug, Default)]
pub struct ResourceSnapshot {
    pub state: i32,
    pub phase: String,
    pub atlas: Option<AtlasResource>,
    pub sprites: Arc<Vec<SpriteResource>>,
    pub models: Arc<Vec<ModelResource>>,
    pub textures: Arc<Vec<TextureResource>>,
    pub texture_files: Arc<Vec<String>>,
    pub json_files: Arc<Vec<String>>,
    pub jar: Option<JarResource>,
}

#[derive(Clone, Debug, Default)]
pub struct JarResource {
    pub path: String,
    pub files: usize,
    pub images: usize,
    pub sounds: usize,
    pub json: usize,
    pub model_json: usize,
    pub model_failures: usize,
    pub entity_textures: usize,
    pub structures: usize,
    pub block_registry: usize,
    pub item_registry: usize,
    pub entity_registry: usize,
    pub sound_registry: usize,
}

#[derive(Clone, Debug)]
pub struct AtlasResource {
    pub width: u32,
    pub height: u32,
}

#[derive(Clone, Debug)]
pub struct SpriteResource {
    pub name: String,
    pub x: u32,
    pub y: u32,
    pub width: u32,
    pub height: u32,
}

#[derive(Clone, Debug)]
pub struct ModelResource {
    pub name: String,
    pub quads: usize,
}

#[derive(Clone, Debug)]
pub struct TextureResource {
    pub index: usize,
    pub name: String,
    pub width: u32,
    pub height: u32,
}

impl ResourceSnapshot {
    pub fn ready(&self) -> bool {
        self.state == PRECLIENT_READY
    }

    pub fn state_label(&self) -> &'static str {
        match self.state {
            PRECLIENT_READY => "PRE-CLIENT READY",
            PRECLIENT_FAILED => "PRE-CLIENT FAILED",
            PRECLIENT_BAKING_TEXTURES => "BAKING TEXTURES",
            PRECLIENT_BAKING_MODELS => "BAKING MODELS",
            PRECLIENT_STOPPED => "PRE-CLIENT STOPPED",
            _ => "RESOURCE API MISSING",
        }
    }
}

fn library_name() -> &'static str {
    if cfg!(target_os = "windows") {
        "matti_launcher.dll"
    } else if cfg!(target_os = "macos") {
        "libmatti_launcher.dylib"
    } else {
        "libmatti_launcher.so"
    }
}

fn library_paths() -> Vec<PathBuf> {
    let mut paths = Vec::new();
    if let Some(path) = std::env::var_os("MATTI_LAUNCHER_API") {
        paths.push(PathBuf::from(path));
    }
    if let Ok(exe) = std::env::current_exe() {
        if let Some(dir) = exe.parent() {
            paths.push(dir.join(library_name()));
            paths.push(dir.join("lib").join(library_name()));
        }
    }
    if let Some(source) = std::env::var_os("MATTI_SOURCE_DIR") {
        paths.push(PathBuf::from(source).join("build/bin/lib").join(library_name()));
    }
    paths
}

fn load_api() -> Option<Api> {
    for path in library_paths() {
        if !path.is_file() {
            continue;
        }
        let library = match unsafe { Library::new(&path) } {
            Ok(library) => library,
            Err(_) => continue,
        };
        macro_rules! symbol {
            ($name:literal, $type:ty) => {
                unsafe {
                    library
                        .get::<$type>(concat!($name, "\0").as_bytes())
                        .ok()
                        .map(|symbol| *symbol)?
                }
            };
        }
        let api = Api {
            preclient_start: symbol!("LIBMATTI_Launcher_PreClientStart", StartFn),
            preclient_start_jar: symbol!("LIBMATTI_Launcher_PreClientStartJar", StartJarFn),
            preclient_stop: symbol!("LIBMATTI_Launcher_PreClientStop", StopFn),
            preclient_state: symbol!("LIBMATTI_Launcher_PreClientStateValue", StateFn),
            preclient_phase: symbol!("LIBMATTI_Launcher_PreClientPhase", TextFn),
            atlas_width: symbol!("LIBMATTI_Launcher_AtlasWidth", IntFn),
            atlas_height: symbol!("LIBMATTI_Launcher_AtlasHeight", IntFn),
            atlas_texture: symbol!("LIBMATTI_Launcher_AtlasTexture", TextureFn),
            sprite_count: symbol!("LIBMATTI_Launcher_SpriteCount", IntFn),
            sprite_name: symbol!("LIBMATTI_Launcher_SpriteName", StrAtFn),
            sprite_x: symbol!("LIBMATTI_Launcher_SpriteX", IntAtFn),
            sprite_y: symbol!("LIBMATTI_Launcher_SpriteY", IntAtFn),
            sprite_width: symbol!("LIBMATTI_Launcher_SpriteWidth", IntAtFn),
            sprite_height: symbol!("LIBMATTI_Launcher_SpriteHeight", IntAtFn),
            model_count: symbol!("LIBMATTI_Launcher_ModelCount", IntFn),
            model_name: symbol!("LIBMATTI_Launcher_ModelName", StrAtFn),
            model_quads: symbol!("LIBMATTI_Launcher_ModelQuadCount", IntAtFn),
            texture_count: symbol!("LIBMATTI_Launcher_TextureCount", IntFn),
            texture_name: symbol!("LIBMATTI_Launcher_TextureName", StrAtFn),
            texture_width: symbol!("LIBMATTI_Launcher_TextureWidth", IntAtFn),
            texture_height: symbol!("LIBMATTI_Launcher_TextureHeight", IntAtFn),
            texture_at: symbol!("LIBMATTI_Launcher_TextureAt", TextureAtFn),
            load_memory: symbol!("LIBMATTI_Launcher_LoadTextureMemory", LoadMemoryFn),
            jar_loaded: symbol!("LIBMATTI_Launcher_JarLoaded", IntFn),
            jar_path: symbol!("LIBMATTI_Launcher_JarPath", TextFn),
            jar_files: symbol!("LIBMATTI_Launcher_JarFileCount", IntFn),
            jar_images: symbol!("LIBMATTI_Launcher_JarImageCount", IntFn),
            jar_sounds: symbol!("LIBMATTI_Launcher_JarSoundCount", IntFn),
            jar_json: symbol!("LIBMATTI_Launcher_JarJsonCount", IntFn),
            jar_models: symbol!("LIBMATTI_Launcher_JarModelJsonCount", IntFn),
            jar_model_failures: symbol!("LIBMATTI_Launcher_JarModelFailureCount", IntFn),
            jar_entities: symbol!("LIBMATTI_Launcher_JarEntityTextureCount", IntFn),
            jar_structures: symbol!("LIBMATTI_Launcher_JarStructureCount", IntFn),
            json_count: symbol!("LIBMATTI_Launcher_JsonCount", IntFn),
            json_name: symbol!("LIBMATTI_Launcher_JsonName", StrAtFn),
            json_data: symbol!("LIBMATTI_Launcher_JsonData", StrAtFn),
            rebootstrap_json: symbol!("LIBMATTI_Launcher_RebootstrapJson", RebootstrapJsonFn),
            texture_file_count: symbol!("LIBMATTI_Launcher_TextureFileCount", IntFn),
            texture_file_name: symbol!("LIBMATTI_Launcher_TextureFileName", StrAtFn),
            rebootstrap_texture: symbol!(
                "LIBMATTI_Launcher_RebootstrapTexture",
                RebootstrapTextureFn
            ),
            block_registry: symbol!("LIBMATTI_Launcher_BlockRegistryCount", IntFn),
            item_registry: symbol!("LIBMATTI_Launcher_ItemRegistryCount", IntFn),
            entity_registry: symbol!("LIBMATTI_Launcher_EntityTypeRegistryCount", IntFn),
            sound_registry: symbol!("LIBMATTI_Launcher_SoundEventRegistryCount", IntFn),
            _library: library,
        };
        return Some(api);
    }
    None
}

fn api() -> Option<&'static Api> {
    API.get_or_init(load_api).as_ref()
}

fn c_string(pointer: *const c_char) -> String {
    if pointer.is_null() {
        return String::new();
    }
    unsafe { CStr::from_ptr(pointer) }
        .to_string_lossy()
        .into_owned()
}

fn texture_from_ptr(texture: *const CTexture) -> Option<TextureData> {
    if texture.is_null() {
        return None;
    }
    let texture = unsafe { &*texture };
    if texture.width <= 0 || texture.height <= 0 || texture.pixels.is_null() {
        return None;
    }
    let width = texture.width as u32;
    let height = texture.height as u32;
    let count = (width as usize).checked_mul(height as usize)?;
    let pixels = unsafe { std::slice::from_raw_parts(texture.pixels, count) };
    let mut rgba = Vec::with_capacity(count * 4);
    for pixel in pixels {
        rgba.extend_from_slice(&[
            (pixel >> 16) as u8,
            (pixel >> 8) as u8,
            *pixel as u8,
            (pixel >> 24) as u8,
        ]);
    }
    Some(TextureData {
        width,
        height,
        rgba,
    })
}

pub fn initialize(jar: Option<&std::path::Path>) -> Result<String, String> {
    let api =
        api().ok_or_else(|| "libmatti_launcher was not found next to the launcher".to_string())?;
    let asset_root = std::env::var("MATTI_ASSETS_DIR").unwrap_or_default();
    let asset_root = CString::new(asset_root).map_err(|_| "invalid asset root".to_string())?;
    let jar = jar
        .map(|path| {
            CString::new(path.to_string_lossy().as_bytes())
                .map_err(|_| "invalid jar path".to_string())
        })
        .transpose()?;
    let ready = unsafe {
        (api.preclient_start_jar)(
            asset_root.as_ptr(),
            jar.as_ref().map_or(std::ptr::null(), |path| path.as_ptr()),
        )
    };
    if ready == 0 {
        let error = c_string(unsafe { (api.preclient_phase)() });
        return Err(if error.is_empty() {
            "the pre-client could not bake the game resources".to_string()
        } else {
            error
        });
    }
    Ok(c_string(unsafe { (api.preclient_phase)() }))
}

pub fn reload(jar: Option<&std::path::Path>) -> Result<String, String> {
    let api =
        api().ok_or_else(|| "libmatti_launcher was not found next to the launcher".to_string())?;
    unsafe { (api.preclient_stop)() };
    initialize(jar)
}

pub fn shutdown() {
    if let Some(api) = api() {
        unsafe { (api.preclient_stop)() };
    }
}

/// Progress-only snapshot. Safe while the pre-client worker is mutating the
/// atlas/model/cache arrays; the list getters are only valid in READY.
pub fn progress() -> ResourceSnapshot {
    let Some(api) = api() else {
        return ResourceSnapshot {
            state: PRECLIENT_NOT_LOADED,
            phase: "libmatti_launcher is not loaded".into(),
            ..ResourceSnapshot::default()
        };
    };

    ResourceSnapshot {
        state: unsafe { (api.preclient_state)() },
        phase: c_string(unsafe { (api.preclient_phase)() }),
        ..ResourceSnapshot::default()
    }
}

pub fn resources() -> ResourceSnapshot {
    let Some(api) = api() else {
        return ResourceSnapshot {
            state: PRECLIENT_NOT_LOADED,
            phase: "libmatti_launcher is not loaded".into(),
            ..ResourceSnapshot::default()
        };
    };

    let state = unsafe { (api.preclient_state)() };
    let phase = c_string(unsafe { (api.preclient_phase)() });
    // The worker owns these containers until it publishes READY. Reading them
    // from the UI thread while modelIds/sprites/cache arrays are still being
    // reallocated can hand Rust a garbage pointer.
    if state != PRECLIENT_READY {
        return ResourceSnapshot {
            state,
            phase,
            ..ResourceSnapshot::default()
        };
    }
    let atlas_width = unsafe { (api.atlas_width)() }.max(0) as u32;
    let atlas_height = unsafe { (api.atlas_height)() }.max(0) as u32;
    let atlas = (atlas_width > 0 && atlas_height > 0).then_some(AtlasResource {
        width: atlas_width,
        height: atlas_height,
    });

    let mut sprites = Vec::new();
    for index in 0..unsafe { (api.sprite_count)() }.max(0) {
        let name = c_string(unsafe { (api.sprite_name)(index) });
        let width = unsafe { (api.sprite_width)(index) }.max(0) as u32;
        let height = unsafe { (api.sprite_height)(index) }.max(0) as u32;
        if name.is_empty() || width == 0 || height == 0 {
            continue;
        }
        sprites.push(SpriteResource {
            name,
            x: unsafe { (api.sprite_x)(index) }.max(0) as u32,
            y: unsafe { (api.sprite_y)(index) }.max(0) as u32,
            width,
            height,
        });
    }

    let mut models = Vec::new();
    for index in 0..unsafe { (api.model_count)() }.max(0) {
        let name = c_string(unsafe { (api.model_name)(index) });
        if name.is_empty() {
            continue;
        }
        models.push(ModelResource {
            name,
            quads: unsafe { (api.model_quads)(index) }.max(0) as usize,
        });
    }

    let mut textures = Vec::new();
    for index in 0..unsafe { (api.texture_count)() }.max(0) {
        let width = unsafe { (api.texture_width)(index) };
        let height = unsafe { (api.texture_height)(index) };
        if width <= 0 || height <= 0 {
            continue;
        }
        let name = c_string(unsafe { (api.texture_name)(index) });
        if name.is_empty() {
            continue;
        }
        textures.push(TextureResource {
            index: index as usize,
            name,
            width: width as u32,
            height: height as u32,
        });
    }

    let texture_files = (0..unsafe { (api.texture_file_count)() }.max(0))
        .map(|index| c_string(unsafe { (api.texture_file_name)(index) }))
        .filter(|name| !name.is_empty())
        .collect();

    let json_files = (0..unsafe { (api.json_count)() }.max(0))
        .map(|index| c_string(unsafe { (api.json_name)(index) }))
        .filter(|name| !name.is_empty())
        .collect();

    let jar_loaded = unsafe { (api.jar_loaded)() } != 0;
    let jar = jar_loaded.then(|| JarResource {
        path: c_string(unsafe { (api.jar_path)() }),
        files: unsafe { (api.jar_files)() }.max(0) as usize,
        images: unsafe { (api.jar_images)() }.max(0) as usize,
        sounds: unsafe { (api.jar_sounds)() }.max(0) as usize,
        json: unsafe { (api.jar_json)() }.max(0) as usize,
        model_json: unsafe { (api.jar_models)() }.max(0) as usize,
        model_failures: unsafe { (api.jar_model_failures)() }.max(0) as usize,
        entity_textures: unsafe { (api.jar_entities)() }.max(0) as usize,
        structures: unsafe { (api.jar_structures)() }.max(0) as usize,
        block_registry: unsafe { (api.block_registry)() }.max(0) as usize,
        item_registry: unsafe { (api.item_registry)() }.max(0) as usize,
        entity_registry: unsafe { (api.entity_registry)() }.max(0) as usize,
        sound_registry: unsafe { (api.sound_registry)() }.max(0) as usize,
    });

    ResourceSnapshot {
        state,
        phase,
        atlas,
        sprites: Arc::new(sprites),
        models: Arc::new(models),
        textures: Arc::new(textures),
        texture_files: Arc::new(texture_files),
        json_files: Arc::new(json_files),
        jar,
    }
}

pub fn atlas_texture() -> Option<TextureData> {
    let api = api()?;
    texture_from_ptr(unsafe { (api.atlas_texture)() })
}

pub fn json_text(name: &str) -> Option<String> {
    let api = api()?;
    let index = (0..unsafe { (api.json_count)() }.max(0)).find(|index| {
        c_string(unsafe { (api.json_name)(*index) }) == name
    })?;
    Some(c_string(unsafe { (api.json_data)(index) }))
}

pub fn rebootstrap_json(name: &str, json: &str) -> Result<String, String> {
    let api =
        api().ok_or_else(|| "libmatti_launcher was not found next to the launcher".to_string())?;
    let name = CString::new(name).map_err(|_| "invalid resource name".to_string())?;
    let json = CString::new(json).map_err(|_| "JSON contains a NUL byte".to_string())?;
    let ready = unsafe { (api.rebootstrap_json)(name.as_ptr(), json.as_ptr()) };
    if ready == 0 {
        let error = c_string(unsafe { (api.preclient_phase)() });
        return Err(if error.is_empty() {
            "the edited JSON could not be rebaked".to_string()
        } else {
            error
        });
    }
    Ok(c_string(unsafe { (api.preclient_phase)() }))
}

pub fn rebootstrap_texture(name: &str, bytes: Option<&[u8]>) -> Result<String, String> {
    let api =
        api().ok_or_else(|| "libmatti_launcher was not found next to the launcher".to_string())?;
    let name = CString::new(name).map_err(|_| "invalid resource name".to_string())?;
    let (pointer, length) = bytes.map_or((std::ptr::null(), 0), |bytes| {
        (bytes.as_ptr(), bytes.len())
    });
    let ready = unsafe { (api.rebootstrap_texture)(name.as_ptr(), pointer, length) };
    if ready == 0 {
        let error = c_string(unsafe { (api.preclient_phase)() });
        return Err(if error.is_empty() {
            "the replacement texture could not be rebaked".to_string()
        } else {
            error
        });
    }
    Ok(c_string(unsafe { (api.preclient_phase)() }))
}

pub fn texture_at(index: usize) -> Option<TextureData> {
    let api = api()?;
    texture_from_ptr(unsafe { (api.texture_at)(index as c_int) })
}

pub fn load_texture_memory(name: &str, bytes: &[u8]) -> Option<TextureData> {
    let api = api()?;
    let name = CString::new(name).ok()?;
    texture_from_ptr(unsafe { (api.load_memory)(bytes.as_ptr(), bytes.len(), name.as_ptr()) })
}
