//! The complete vanilla client jar.
//!
//! The launcher does not extract a jar into an asset tree. It keeps the file in
//! its cache and the C pre-client inflates every entry into RAM. The first run
//! prefers the jar shipped next to the launcher; the update action replaces the
//! cached jar with the newest Mojang snapshot and verifies Mojang's SHA-1.

use std::collections::HashMap;
use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};
use sha1::{Digest, Sha1};

use crate::{Error, Result};

pub const VERSION_MANIFEST: &str =
    "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";

#[derive(Clone, Debug, Serialize, Deserialize, PartialEq, Eq)]
pub struct VanillaJar {
    pub path: PathBuf,
    pub version: String,
    pub snapshot: bool,
    pub source: JarSource,
    #[serde(default)]
    pub sha1: String,
}

#[derive(Clone, Copy, Debug, Serialize, Deserialize, PartialEq, Eq)]
#[serde(rename_all = "snake_case")]
pub enum JarSource {
    Bundled,
    Cached,
    Downloaded,
}

impl JarSource {
    pub fn label(self) -> &'static str {
        match self {
            JarSource::Bundled => "bundled with the launcher",
            JarSource::Cached => "launcher cache",
            JarSource::Downloaded => "Mojang snapshot download",
        }
    }
}

#[derive(Deserialize)]
struct Manifest {
    latest: Latest,
    versions: Vec<VersionEntry>,
}

#[derive(Deserialize)]
struct Latest {
    snapshot: String,
}

#[derive(Deserialize)]
struct VersionEntry {
    id: String,
    url: String,
    #[serde(default)]
    r#type: String,
}

#[derive(Deserialize)]
struct VersionJson {
    downloads: Downloads,
    #[serde(rename = "assetIndex", default)]
    asset_index: Option<AssetIndex>,
}

#[derive(Clone, Debug, Deserialize)]
struct AssetIndex {
    id: String,
    url: String,
    sha1: String,
}

#[derive(Deserialize)]
struct AssetIndexFile {
    objects: HashMap<String, AssetObject>,
}

#[derive(Deserialize)]
struct AssetObject {
    hash: String,
    #[allow(dead_code)]
    #[serde(default)]
    size: u64,
}

#[derive(Clone, Debug)]
pub struct SongAsset {
    pub name: String,
    pub bytes: Vec<u8>,
}

#[derive(Clone, Debug)]
pub struct SongLibrary {
    pub songs: Vec<SongAsset>,
    pub bytes: u64,
}

#[derive(Deserialize)]
struct Downloads {
    client: ClientDownload,
}

#[derive(Deserialize)]
struct ClientDownload {
    sha1: String,
    #[serde(default)]
    size: u64,
    url: String,
}

#[derive(Default, Serialize, Deserialize)]
struct CacheInfo {
    version: String,
    snapshot: bool,
    sha1: String,
}

/// Where the launcher looks for the jar that is shipped with a release.
pub fn bundled_candidates() -> Vec<PathBuf> {
    let mut candidates = Vec::new();
    if let Some(explicit) = std::env::var_os("MATTI_VANILLA_JAR") {
        if !explicit.is_empty() {
            candidates.push(PathBuf::from(explicit));
        }
    }
    if let Ok(exe) = std::env::current_exe() {
        if let Some(dir) = exe.parent() {
            candidates.push(dir.join("assets").join("minecraft.jar"));
            candidates.push(dir.join("minecraft.jar"));
            candidates.push(dir.join("share").join("matticraft").join("minecraft.jar"));
            candidates.push(
                dir.join("..")
                    .join("share")
                    .join("matticraft")
                    .join("minecraft.jar"),
            );
        }
    }
    candidates
}

pub fn find_bundled() -> Option<PathBuf> {
    bundled_candidates().into_iter().find(|path| path.is_file())
}

/// The jar the launcher should hand to the pre-client. The first run uses the
/// bundled jar when one exists; otherwise it fetches the latest snapshot.
pub fn ensure(root: &Path) -> Result<VanillaJar> {
    if let Some(cached) = cached_jar(root)? {
        return Ok(cached);
    }
    if let Some(path) = find_bundled() {
        return Ok(VanillaJar {
            path,
            version: "bundled".into(),
            snapshot: false,
            source: JarSource::Bundled,
            sha1: String::new(),
        });
    }
    update_latest(root)
}

/// Replace the cached jar with Mojang's newest snapshot. This is the action
/// behind the update button.
#[cfg(feature = "upload")]
pub fn update_latest(root: &Path) -> Result<VanillaJar> {
    let manifest_bytes = crate::update::fetch_bytes(VERSION_MANIFEST)?;
    let manifest: Manifest = serde_json::from_slice(&manifest_bytes)?;
    let version_id = manifest.latest.snapshot;
    let entry = manifest
        .versions
        .iter()
        .find(|entry| entry.id == version_id)
        .ok_or_else(|| Error::NotFound(format!("Mojang version {version_id}")))?;

    let version_bytes = crate::update::fetch_bytes(&entry.url)?;
    let version: VersionJson = serde_json::from_slice(&version_bytes)?;
    let vanilla_dir = root.join("vanilla");
    std::fs::create_dir_all(&vanilla_dir)?;
    let _ = std::fs::write(vanilla_dir.join("version.json"), &version_bytes);
    let download = version.downloads.client;
    if download.url.trim().is_empty() || download.sha1.len() != 40 {
        return Err(Error::Invalid(
            "Mojang's version metadata has no complete client jar".into(),
        ));
    }

    let target = vanilla_dir.join("client.jar");
    if !target.is_file() || !sha1_matches(&target, &download.sha1) {
        let temp = vanilla_dir.join("client.jar.part");
        let _ = std::fs::remove_file(&temp);
        crate::update::download_to_file(&download.url, &temp)?;
        if download.size != 0 && std::fs::metadata(&temp)?.len() != download.size {
            let _ = std::fs::remove_file(&temp);
            return Err(Error::Invalid(
                "Mojang client jar has an unexpected size".into(),
            ));
        }
        if !sha1_matches(&temp, &download.sha1) {
            let _ = std::fs::remove_file(&temp);
            return Err(Error::Invalid(
                "Mojang client jar SHA-1 mismatch".into(),
            ));
        }
        std::fs::rename(&temp, &target)?;
    }

    let info = CacheInfo {
        version: version_id.clone(),
        snapshot: entry.r#type == "snapshot",
        sha1: download.sha1.clone(),
    };
    write_cache_info(&vanilla_dir, &info)?;
    Ok(VanillaJar {
        path: target,
        version: version_id,
        snapshot: info.snapshot,
        source: JarSource::Downloaded,
        sha1: download.sha1,
    })
}

#[cfg(not(feature = "upload"))]
pub fn update_latest(_root: &Path) -> Result<VanillaJar> {
    Err(Error::Unsupported(
        "this launcher was built without network support".into(),
    ))
}

fn cached_jar(root: &Path) -> Result<Option<VanillaJar>> {
    let vanilla_dir = root.join("vanilla");
    let jar = vanilla_dir.join("client.jar");
    if !jar.is_file() {
        return Ok(None);
    }
    let info_path = vanilla_dir.join("client.json");
    let info = std::fs::read(&info_path)
        .ok()
        .and_then(|bytes| serde_json::from_slice::<CacheInfo>(&bytes).ok())
        .unwrap_or_default();
    if !info.sha1.is_empty() && !sha1_matches(&jar, &info.sha1) {
        return Ok(None);
    }
    Ok(Some(VanillaJar {
        path: jar,
        version: if info.version.is_empty() {
            "cached".into()
        } else {
            info.version
        },
        snapshot: info.snapshot,
        source: JarSource::Cached,
        sha1: info.sha1,
    }))
}

fn write_cache_info(dir: &Path, info: &CacheInfo) -> Result<()> {
    let path = dir.join("client.json");
    let tmp = dir.join("client.json.tmp");
    std::fs::write(&tmp, serde_json::to_vec_pretty(info)?)?;
    std::fs::rename(tmp, path)?;
    Ok(())
}

pub fn sha1_file(path: &Path) -> Result<String> {
    let mut file = std::fs::File::open(path)?;
    let mut hasher = Sha1::new();
    std::io::copy(&mut file, &mut hasher)?;
    Ok(hex::encode(hasher.finalize()))
}

pub fn sha1_matches(path: &Path, expected: &str) -> bool {
    sha1_file(path).is_ok_and(|actual| actual.eq_ignore_ascii_case(expected))
}

#[cfg(feature = "upload")]
fn load_version_json(root: &Path) -> Result<VersionJson> {
    let vanilla_dir = root.join("vanilla");
    let path = vanilla_dir.join("version.json");
    if let Ok(bytes) = std::fs::read(&path) {
        if let Ok(version) = serde_json::from_slice(&bytes) {
            return Ok(version);
        }
    }

    let manifest_bytes = crate::update::fetch_bytes(VERSION_MANIFEST)?;
    let manifest: Manifest = serde_json::from_slice(&manifest_bytes)?;
    let version_id = manifest.latest.snapshot;
    let entry = manifest
        .versions
        .iter()
        .find(|entry| entry.id == version_id)
        .ok_or_else(|| Error::NotFound(format!("Mojang version {version_id}")))?;
    let bytes = crate::update::fetch_bytes(&entry.url)?;
    std::fs::create_dir_all(&vanilla_dir)?;
    let _ = std::fs::write(path, &bytes);
    Ok(serde_json::from_slice(&bytes)?)
}

/// Fetch every music/record object named by the current Mojang asset index.
/// Objects are cached below `vanilla/assets/objects` and returned in RAM.
#[cfg(feature = "upload")]
pub fn fetch_songs(
    root: &Path,
    mut progress: impl FnMut(usize, usize, u64),
) -> Result<SongLibrary> {
    let version = load_version_json(root)?;
    let asset_index = version.asset_index.ok_or_else(|| {
        Error::Invalid("the Mojang version has no asset index".into())
    })?;
    if asset_index.url.trim().is_empty() || asset_index.sha1.len() != 40 {
        return Err(Error::Invalid("the asset index is incomplete".into()));
    }

    let assets_dir = root.join("vanilla").join("assets");
    std::fs::create_dir_all(&assets_dir)?;
    let index_path = assets_dir.join(format!("index-{}.json", asset_index.id));
    let index_bytes = if index_path.is_file() && sha1_matches(&index_path, &asset_index.sha1) {
        std::fs::read(&index_path)?
    } else {
        let bytes = crate::update::fetch_bytes(&asset_index.url)?;
        if hex::encode(Sha1::digest(&bytes)) != asset_index.sha1.to_ascii_lowercase() {
            return Err(Error::Invalid("asset index SHA-1 mismatch".into()));
        }
        std::fs::write(&index_path, &bytes)?;
        bytes
    };
    let index: AssetIndexFile = serde_json::from_slice(&index_bytes)?;

    let mut entries = index
        .objects
        .into_iter()
        .filter(|(name, _)| {
            name.starts_with("minecraft/sounds/")
                && name.ends_with(".ogg")
                && (name.contains("/music/") || name.contains("/records/"))
        })
        .collect::<Vec<_>>();
    entries.sort_by(|a, b| a.0.cmp(&b.0));

    let total = entries.len();
    let mut total_bytes = 0u64;
    let mut songs: Vec<SongAsset> = Vec::with_capacity(total);
    let mut loaded: HashMap<String, usize> = HashMap::new();
    for (index, (name, object)) in entries.into_iter().enumerate() {
        if object.hash.len() < 2 {
            continue;
        }
        if let Some(&existing) = loaded.get(&object.hash) {
            let bytes = songs[existing].bytes.clone();
            total_bytes += bytes.len() as u64;
            songs.push(SongAsset { name, bytes });
            progress(index + 1, total, total_bytes);
            continue;
        }

        let prefix = &object.hash[..2];
        let object_path = assets_dir.join("objects").join(prefix).join(&object.hash);
        let bytes = if object_path.is_file() && sha1_matches(&object_path, &object.hash) {
            std::fs::read(&object_path)?
        } else {
            let url = format!(
                "https://resources.download.minecraft.net/{prefix}/{}",
                object.hash
            );
            let bytes = crate::update::fetch_bytes(&url)?;
            if hex::encode(Sha1::digest(&bytes)) != object.hash.to_ascii_lowercase() {
                return Err(Error::Invalid(format!(
                    "sound object {name} has a bad SHA-1"
                )));
            }
            if let Some(parent) = object_path.parent() {
                std::fs::create_dir_all(parent)?;
            }
            std::fs::write(&object_path, &bytes)?;
            bytes
        };
        total_bytes += bytes.len() as u64;
        loaded.insert(object.hash.clone(), songs.len());
        songs.push(SongAsset { name, bytes });
        progress(index + 1, total, total_bytes);
    }

    Ok(SongLibrary {
        songs,
        bytes: total_bytes,
    })
}

#[cfg(not(feature = "upload"))]
pub fn fetch_songs(
    _root: &Path,
    _progress: impl FnMut(usize, usize, u64),
) -> Result<SongLibrary> {
    Err(Error::Unsupported(
        "this launcher was built without network support".into(),
    ))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sha1_verification_matches_known_bytes() {
        let dir = crate::temp_dir("vanilla-sha1");
        let path = dir.join("abc.bin");
        std::fs::write(&path, b"abc").unwrap();
        assert!(sha1_matches(
            &path,
            "a9993e364706816aba3e25717850c26c9cd0d89d"
        ));
        assert!(!sha1_matches(&path, "0000000000000000000000000000000000000000"));
        let _ = std::fs::remove_dir_all(dir);
    }

    #[cfg(feature = "upload")]
    #[test]
    fn songs_use_the_asset_index_and_only_include_music_objects() {
        let root = crate::temp_dir("vanilla-songs");
        let vanilla = root.join("vanilla");
        let assets = vanilla.join("assets");
        let bytes = b"OggS-test-song";
        let hash = hex::encode(Sha1::digest(bytes));
        let object = assets.join("objects").join(&hash[..2]).join(&hash);
        std::fs::create_dir_all(object.parent().unwrap()).unwrap();
        std::fs::write(&object, bytes).unwrap();

        let index = serde_json::json!({
            "objects": {
                "minecraft/sounds/music/game/test.ogg": {"hash": hash, "size": bytes.len()},
                "minecraft/sounds/random/click.ogg": {"hash": hash, "size": bytes.len()}
            }
        });
        let index_path = assets.join("index-test.json");
        let index_bytes = serde_json::to_vec(&index).unwrap();
        std::fs::write(&index_path, &index_bytes).unwrap();
        let index_sha = hex::encode(Sha1::digest(&index_bytes));
        let version = serde_json::json!({
            "downloads": {"client": {"sha1": "", "url": ""}},
            "assetIndex": {
                "id": "test",
                "url": format!("file://{}", index_path.display()),
                "sha1": index_sha
            }
        });
        std::fs::write(vanilla.join("version.json"), version.to_string()).unwrap();

        let library = fetch_songs(&root, |_, _, _| {}).unwrap();
        assert_eq!(library.songs.len(), 1);
        assert_eq!(library.songs[0].name, "minecraft/sounds/music/game/test.ogg");
        assert_eq!(library.songs[0].bytes, bytes);
        let _ = std::fs::remove_dir_all(root);
    }

    #[test]
    fn cache_uses_the_sidecar_and_ignores_a_corrupt_jar() {
        let root = crate::temp_dir("vanilla-cache");
        let dir = root.join("vanilla");
        std::fs::create_dir_all(&dir).unwrap();
        std::fs::write(dir.join("client.jar"), b"jar").unwrap();
        let info = CacheInfo {
            version: "26w01a".into(),
            snapshot: true,
            sha1: sha1_file(&dir.join("client.jar")).unwrap(),
        };
        write_cache_info(&dir, &info).unwrap();
        let found = cached_jar(&root).unwrap().unwrap();
        assert_eq!(found.version, "26w01a");
        assert!(found.snapshot);
        std::fs::write(dir.join("client.jar"), b"tampered").unwrap();
        assert!(cached_jar(&root).unwrap().is_none());
        let _ = std::fs::remove_dir_all(root);
    }
}
