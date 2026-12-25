//! zzf-convert <models folder> <game nativeNX/arc folder> <output folder> <models.json>
//! Turns 3D models (.glb) into MHGU archives, as models.json says. It holds no game data: the material
//! templates and the hunter's skin are read from the player's own game.
mod glb;
mod gu;
mod pose;
mod skin;

use anyhow::{Context, Result, ensure};
use serde_json::Value;
use std::{fs, path::Path};

fn text<'a>(v: &'a Value, key: &str) -> Result<&'a str> {
    v[key]
        .as_str()
        .with_context(|| format!("models.json: \"{key}\" is missing"))
}

fn convert(entry: &Value, models: &Path, game: &gu::Game) -> Result<Vec<u8>> {
    let mut parts = Vec::new();
    for part in entry["parts"]
        .as_array()
        .context("models.json: \"parts\" is missing")?
    {
        let file = text(part, "file")?;
        let name = text(part, "name")?;
        let build = || -> Result<gu::Raw> {
            let data = fs::read(models.join(file))?;
            let model = glb::Glb::parse(&data)?;
            let mut raw = pose::build(&model, part)?;
            if name.starts_with(r"armor\body\") {
                raw.meshes.push(skin::bare(game, name.contains(r"\f_"))?);
            }
            Ok(raw)
        };
        let glow = pose::numbers(&part["glow"])?.unwrap_or_default();
        parts.push((
            name.to_owned(),
            build().with_context(|| file.to_owned())?,
            glow,
        ));
    }
    game.archive(parts)
}

fn main() -> Result<()> {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let [models, game, out, list] = args.as_slice() else {
        anyhow::bail!(
            "usage: zzf-convert <models folder> <game nativeNX/arc folder> <output folder> <models.json>"
        )
    };
    let (models, out) = (Path::new(models), Path::new(out));
    let list: Value =
        serde_json::from_slice(&fs::read(list).context("models.json")?).context("models.json")?;
    let game = gu::Game::open(Path::new(game))?;
    fs::create_dir_all(out)?;
    let (mut done, mut failed) = (0, 0);
    for entry in list.as_array().context("models.json is not a list")? {
        let archive = text(entry, "archive")?;
        ensure!(
            !archive.is_empty()
                && archive
                    .bytes()
                    .all(|b| b.is_ascii_alphanumeric() || b"_-".contains(&b)),
            "models.json: bad archive name {archive:?}"
        );
        let parts = entry["parts"]
            .as_array()
            .map(Vec::as_slice)
            .unwrap_or_default();
        let files = parts.iter().filter_map(|p| p["file"].as_str());
        let missing: Vec<_> = files.filter(|f| !models.join(f).is_file()).collect();
        if !missing.is_empty() {
            println!("--  {archive}: not here / no esta: {}", missing.join(", "));
            continue;
        }
        match convert(entry, models, &game)
            .and_then(|data| Ok(fs::write(out.join(format!("{archive}.arc")), data)?))
        {
            Ok(()) => {
                println!("OK  {archive}.arc");
                done += 1;
            }
            Err(e) => {
                println!("!!  {archive}: {e:#}");
                failed += 1;
            }
        }
    }
    println!("{done} converted / convertidos, {failed} failed / con error");
    ensure!(
        failed == 0,
        "some models failed / algunos modelos han fallado"
    );
    Ok(())
}
