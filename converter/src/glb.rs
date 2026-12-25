//! The parts of a binary glTF file the converter needs. The files come from the internet: every read is checked.
use anyhow::{Context, Result, ensure};
use serde_json::Value;

pub struct Glb<'a> {
    pub json: Value,
    bin: &'a [u8],
}

pub struct Image {
    pub width: u32,
    pub height: u32,
    pub rgba: Vec<u8>,
}

pub fn index(v: &Value) -> Result<usize> {
    usize::try_from(v.as_u64().context("number expected")?).context("number too big")
}

impl<'a> Glb<'a> {
    pub fn parse(b: &'a [u8]) -> Result<Self> {
        let word = |at: usize| -> Result<usize> {
            let w = b.get(at..at + 4).context("short file")?;
            Ok(u32::from_le_bytes(w.try_into()?) as usize)
        };
        ensure!(
            b.starts_with(b"glTF") && b.get(16..20) == Some(b"JSON"),
            "not a .glb file"
        );
        let end = 20 + word(12)?;
        let json: Value = serde_json::from_slice(b.get(20..end).context("short file")?)?;
        ensure!(
            json["extensionsRequired"]
                .as_array()
                .is_none_or(Vec::is_empty),
            "compressed model: download the uncompressed .glb"
        );
        ensure!(b.get(end + 4..end + 8) == Some(b"BIN\0"), "no binary part");
        let bin = b.get(end + 8..end + 8 + word(end)?).context("short file")?;
        Ok(Self { json, bin })
    }

    fn view(&self, i: usize) -> Result<&'a [u8]> {
        let v = &self.json["bufferViews"][i];
        let at = v["byteOffset"].as_u64().unwrap_or(0) as usize;
        let end = at
            .checked_add(index(&v["byteLength"])?)
            .context("bad view")?;
        self.bin.get(at..end).context("bad view")
    }

    /// Accessor `i` as rows of `N` numbers.
    pub fn rows<const N: usize>(&self, i: &Value) -> Result<Vec<[f32; N]>> {
        let a = &self.json["accessors"][index(i)?];
        let kind = ["", "SCALAR", "VEC2", "VEC3", "VEC4"][N];
        ensure!(a["type"] == kind, "accessor is not {kind}");
        let size = match a["componentType"].as_u64() {
            Some(5121) => 1,
            Some(5123) => 2,
            Some(5125 | 5126) => 4,
            other => anyhow::bail!("component type {other:?}"),
        };
        let float = a["componentType"] == 5126;
        let view = index(&a["bufferView"])?;
        let stride = self.json["bufferViews"][view]["byteStride"]
            .as_u64()
            .unwrap_or((size * N) as u64) as usize;
        ensure!(stride >= size * N, "bad accessor");
        let data = self.view(view)?;
        let start = a["byteOffset"].as_u64().unwrap_or(0) as usize;
        (0..index(&a["count"])?)
            .map(|row| {
                let at = row
                    .checked_mul(stride)
                    .and_then(|x| x.checked_add(start))
                    .context("bad accessor")?;
                let bytes = data
                    .get(at..)
                    .and_then(|d| d.get(..size * N))
                    .context("bad accessor")?;
                Ok(std::array::from_fn(|k| {
                    let mut w = [0; 4];
                    w[..size].copy_from_slice(&bytes[k * size..(k + 1) * size]);
                    if float {
                        f32::from_le_bytes(w)
                    } else {
                        u32::from_le_bytes(w) as f32
                    }
                }))
            })
            .collect()
    }

    pub fn images(&self) -> Result<Vec<Image>> {
        let list = self.json["images"].as_array().context("no textures")?;
        list.iter()
            .map(|i| {
                ensure!(i["mimeType"] == "image/png", "the textures must be PNG");
                let mut decoder =
                    png::Decoder::new(std::io::Cursor::new(self.view(index(&i["bufferView"])?)?));
                decoder.set_transformations(
                    png::Transformations::normalize_to_color8() | png::Transformations::ALPHA,
                );
                let mut reader = decoder.read_info()?;
                let (w, h) = reader.info().size();
                ensure!(w.max(h) <= 8192, "a texture is bigger than 8192");
                let mut px = vec![0; reader.output_buffer_size().context("texture too big")?];
                let info = reader.next_frame(&mut px)?;
                px.truncate(info.buffer_size());
                let rgba = match info.color_type {
                    png::ColorType::Rgba => px,
                    png::ColorType::GrayscaleAlpha => px
                        .as_chunks::<2>()
                        .0
                        .iter()
                        .flat_map(|p| [p[0], p[0], p[0], p[1]])
                        .collect(),
                    other => anyhow::bail!("texture format {other:?}"),
                };
                Ok(Image {
                    width: info.width,
                    height: info.height,
                    rgba,
                })
            })
            .collect()
    }
}
