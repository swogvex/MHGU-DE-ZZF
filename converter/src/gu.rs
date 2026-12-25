//! Writes GU's archives: model, material, textures and the chain of a hanging piece.
use crate::glb::Image;
use anyhow::{Context, Result, ensure};
use glam::{Mat4, Vec2, Vec3};
use mhgu_resource::{
    arc::{self, Asset},
    model::{Bone, MeshGroup, SkinLayers, Vertex, encode_layered_skin},
    mrl::{self, SkinBlend},
    tex,
};
use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
};

pub struct Mesh {
    pub vertices: Vec<Vertex>,
    /// Three for each triangle.
    pub indices: Vec<u16>,
    /// `None`: the hunter's bare skin, the game's own texture, which GU tints with the hunter's skin colour.
    pub image: Option<usize>,
    pub cutout: bool,
}

/// A model in GU's space, in centimetres.
pub struct Raw {
    /// Where the moving parts of a weapon rest, or the joints of a cape.
    pub parts: [Vec3; 4],
    pub meshes: Vec<Mesh>,
    pub images: Vec<Image>,
}

pub fn vertex(position: Vec3, normal: Vec3, uv: Vec2, bones: [u8; 4], weights: [f32; 4]) -> Vertex {
    let normal = normal.normalize_or_zero();
    Vertex {
        position,
        normal,
        uv,
        tangent: Vec3::ZERO,
        bitangent: Vec3::ZERO,
        bones,
        weights,
    }
}

/// The player's own game.
pub struct Game {
    root: PathBuf,
    skin: Vec<u8>,
    unlit: Vec<u8>,
}

impl Game {
    pub fn open(root: &Path) -> Result<Self> {
        let mut game = Self {
            root: root.to_owned(),
            skin: Vec::new(),
            unlit: Vec::new(),
        };
        game.skin = game.read(
            "weapon/w00/005.arc",
            Some(r"weapon\w00\two005\two005"),
            arc::MATERIAL,
        )?;
        game.unlit = game.read(
            "stage/m02d/a00.arc",
            Some(r"stage\m02d\m02a00d\m02a00d"),
            arc::MATERIAL,
        )?;
        Ok(game)
    }

    /// The file of one kind in an archive: the one called `name`, or the first.
    pub fn read(&self, archive: &str, name: Option<&str>, kind: u32) -> Result<Vec<u8>> {
        let path = self.root.join(archive);
        let data =
            fs::read(&path).with_context(|| format!("the game has no {}", path.display()))?;
        arc::entries(&data)?
            .iter()
            .find(|e| e.kind == kind && name.is_none_or(|n| e.name == n))
            .with_context(|| format!("{archive} is not the game's own"))?
            .unpack()
    }

    /// One archive with several models: name, model and the meshes that glow.
    pub fn archive(&self, models: Vec<(String, Raw, Vec<usize>)>) -> Result<Vec<u8>> {
        let mut assets = Vec::new();
        for (name, raw, glow) in models {
            assets.extend(convert(&name, raw, &glow, self).context(name.clone())?);
        }
        assets.sort_by_key(|a| match a.kind {
            arc::TEXTURE => 0,
            arc::MATERIAL => 1,
            _ => 2,
        });
        arc::encode(&assets)
    }
}

/// GU's hunter: logical joint, parent, GU's offset from it and where Frontier's model rests on it.
struct Joint(u8, Option<u8>, [f32; 3], [f32; 3]);
fn hunter(female: bool) -> Vec<Joint> {
    let (clavicle, shoulder) = if female { (3., 13.5) } else { (4., 14.5) };
    let mut joints = vec![
        Joint(0, None, [0., 0., 0.], [0., 0., 0.]),
        Joint(1, Some(0), [0., 0., 0.], [0., 0., 0.]),
        Joint(2, Some(1), [0., 15.4, 0.], [0., 14.4, 0.]),
        Joint(3, Some(2), [0., 22.7, -5.5], [0., 37.1, -5.5]),
        Joint(4, Some(3), [0., 12.8, 3.5], [0., 49.4, -2.]),
    ];
    for (first, s) in [(5, 1.), (9, -1.)] {
        joints.extend([
            Joint(
                first,
                Some(2),
                [s * clavicle, 19.6, -2.],
                [s * 4., 34., -2.],
            ),
            Joint(
                first + 1,
                Some(first),
                [s * shoulder, 2., 0.],
                [s * 18.5, 36., -2.],
            ),
            Joint(
                first + 2,
                Some(first + 1),
                [s * 27.5, 0., 0.],
                [s * 46., 36., -2.],
            ),
            Joint(
                first + 3,
                Some(first + 2),
                [s * 26., 0., 0.],
                [s * 72., 36., -2.],
            ),
        ]);
    }
    for (first, s) in [(14, 1.), (17, -1.)] {
        joints.extend([
            Joint(first, Some(0), [s * 10., -18.6, 0.], [s * 10., -18.6, 0.]),
            Joint(first + 1, Some(first), [0., -40., 0.], [s * 10., -58.6, 0.]),
            Joint(
                first + 2,
                Some(first + 1),
                [0., -36., 0.],
                [s * 10., -94.6, 0.],
            ),
        ]);
    }
    joints
}

const CHAIN: u32 = 0x535d969f;
/// GU's chain resource for one hanging piece: joints 20.. at `at` (GU space); the last is only the tip.
fn chain(at: &[Vec3]) -> Vec<u8> {
    let mut out = b"CTC\0".to_vec();
    let mut put = |v: &[u32]| v.iter().for_each(|x| out.extend(x.to_le_bytes()));
    let n = at.len() as u32;
    let f = f32::to_bits;
    put(&[
        0x16,
        0,
        1000,
        1,
        n,
        0,
        f(1. / 60.),
        f(1.),
        0,
        f(1.),
        f(1.),
        f(1.),
        0x0101_0101,
        0x101,
    ]);
    // gravity, then damping, spring and limits inside the range GU's own capes use
    put(&[n, 0x2304, !0, 1, 1, 0, 0, 0, 0, f(-1500.), 0, 0]);
    put(&[f(0.1), f(1.), f(0.015), f(1.), f(80.), 0, f(0.1), 0]);
    for (i, p) in at.iter().enumerate() {
        let x = at.get(i + 1).map_or(Vec3::X, |q| (*q - *p).normalize());
        let z = if i + 1 < at.len() { Vec3::X } else { Vec3::Z };
        let y = z.cross(x);
        put(&[
            (20 + i as u32) | (u32::from(i == 0) << 16),
            0x0101_0001,
            f(5.),
            0,
        ]);
        put(&[x, y, z].map(|v| [f(v.x), f(v.y), f(v.z), 0]).concat());
        put(&[f(p.x), f(p.y), f(p.z), f(1.)]);
        put(&[f([0.5, 0.4, 0.4, 0.79][i.min(3)]), f(1.), f(1.), 0]);
    }
    out
}

fn convert(name: &str, raw: Raw, glow: &[usize], game: &Game) -> Result<Vec<Asset>> {
    let Raw {
        parts,
        meshes,
        images,
    } = raw;
    let mut objects = Vec::new();
    let mut rows = Vec::new();
    let mut layers = SkinLayers {
        colors: BTreeMap::new(),
        secondary_uv: BTreeMap::new(),
        sort_keys: BTreeMap::new(),
    };
    let mut blends = BTreeMap::new();
    let mut maps = mrl::SkinMaps::new(&game.skin);
    let armour = name.starts_with("armor");
    let female = name.contains(r"\f_");
    let mut joints = hunter(female);
    let hanging = armour && parts[0] != Vec3::ZERO;
    if hanging {
        for (i, p) in parts.iter().enumerate() {
            let (parent, from) = if i == 0 {
                (2, Vec3::new(0., 14.4, 0.))
            } else {
                (19 + i as u8, parts[i - 1])
            };
            joints.push(Joint(
                20 + i as u8,
                Some(parent),
                (*p - from).into(),
                (*p).into(),
            ));
        }
    }
    let black = images.len(); // the texture after the model's own
    let skin = black + 1;
    for (mesh, mut m) in meshes.into_iter().enumerate() {
        if armour {
            for v in &mut m.vertices {
                v.bones = v
                    .bones
                    .map(|id| joints.iter().position(|b| b.0 == id).unwrap_or(0) as u8);
            }
        }
        let strip = m
            .indices
            .as_chunks::<3>()
            .0
            .iter()
            .flat_map(|t| [t[0], t[1], t[2], u16::MAX])
            .collect();
        let row = mesh as u32;
        if glow.contains(&mesh) {
            layers.colors.insert(mesh, vec![[255; 4]; m.vertices.len()]);
            layers.sort_keys.insert(row, 1);
            blends.insert(row, SkinBlend::AddAlpha);
            maps.unlit.insert(
                row,
                mrl::UnlitSkin {
                    uv_anim: mrl::StageUvAnim::None,
                    color: [1.; 4],
                    double_sided: true,
                    depth_bias: 0,
                },
            );
        }
        rows.push(mrl::Material {
            name: format!("fz_mat_{mesh:03}"),
            albedo: m.image.unwrap_or(skin),
            cutout: m.cutout,
        });
        objects.push(MeshGroup {
            vertices: m.vertices,
            strips: BTreeMap::from([(row, strip)]),
        });
    }
    ensure!(
        glow.iter().all(|&g| g < rows.len()),
        "models.json: glow names a mesh that is not there"
    );
    let mut assets = Vec::new();
    for (i, image) in images.iter().enumerate() {
        let data = tex::rgba8(image.width, image.height, &image.rgba)?;
        assets.push(Asset {
            name: format!("{name}_t{i}"),
            kind: arc::TEXTURE,
            data,
        });
    }
    let data = tex::rgba8(1, 1, &[0, 0, 0, 255])?;
    assets.push(Asset {
        name: format!("{name}_t{black}"),
        kind: arc::TEXTURE,
        data,
    });
    let arms = rows.iter().position(|m| m.albedo == skin);
    if arms.is_some() {
        let sex = if female { "f" } else { "m" };
        let texture = format!(r"player\mod\common\{sex}_skin_BM");
        let body = if female {
            "player/com/f/107/body.arc"
        } else {
            "player/com/m/717/body.arc"
        };
        let data = game.read(body, Some(&texture), arc::TEXTURE)?;
        assets.push(Asset {
            name: texture,
            kind: arc::TEXTURE,
            data,
        });
    }
    let paths: Vec<_> = assets.iter().map(|a| a.name.clone()).collect();
    let mut data = mrl::encode_skin_with_maps(
        &game.skin,
        &paths,
        &rows,
        black,
        &blends,
        Some(&game.unlit),
        Some(&maps),
    )?;
    for &g in glow {
        mrl::animate_opacity(&mut data, g as u32, &[(0, 0.25), (60, 0.9), (120, 0.25)])?;
    }
    mrl::show_backfaces(&mut data)?;
    if let Some(i) = arms {
        // Row word 6, bits 21-22: 0 plain, 2 skin, 3 armour pigment.
        let at = u32::from_le_bytes(data[24..28].try_into()?) as usize + 60 * i + 26;
        data[at] = data[at] & !0x60 | 0x40;
    }
    assets.push(Asset {
        name: name.to_owned(),
        kind: arc::MATERIAL,
        data,
    });
    let (bones, ids): (Vec<_>, Vec<_>) = if armour {
        joints
            .iter()
            .map(|&Joint(id, parent, local, rest)| {
                let bone = Bone {
                    parent: parent
                        .and_then(|p| joints.iter().position(|b| b.0 == p).map(|i| i as u8)),
                    local: Mat4::from_translation(local.into()),
                    world: Mat4::from_translation(rest.into()),
                };
                (bone, id)
            })
            .unzip()
    } else {
        (0..4u8)
            .map(|i| {
                let at = Mat4::from_translation(parts[i as usize]);
                let bone = Bone {
                    parent: (i != 0).then_some(0),
                    local: at,
                    world: at,
                };
                (bone, i)
            })
            .unzip()
    };
    if hanging {
        let data = chain(&parts.map(|p| p + Vec3::Y));
        assets.push(Asset {
            name: name.to_owned(),
            kind: CHAIN,
            data,
        });
    }
    let names: Vec<_> = rows.into_iter().map(|m| m.name).collect();
    let mut data = encode_layered_skin(&bones, &objects, &names, &ids, &BTreeMap::new(), &layers)?;
    // Draw group 0 is always shown; GU switches others (a bowgun's long barrel is 1, its shield 2).
    let at = u32::from_le_bytes(data[0x30..0x34].try_into()?) as usize;
    for i in 0..usize::from(u16::from_le_bytes([data[8], data[9]])) {
        data[at + 48 * i + 4] = 0;
    }
    assets.push(Asset {
        name: name.to_owned(),
        kind: arc::MODEL,
        data,
    });
    Ok(assets)
}
