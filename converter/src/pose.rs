//! Moves a Frontier model to where GU expects it: centimetres, GU's joints and GU's rest pose.
use crate::glb::{Glb, index};
use crate::gu::{Mesh, Raw};
use anyhow::{Context, Result, ensure};
use glam::{DMat4, DQuat, DVec3, Vec3};
use mhgu_resource::model::Vertex;
use serde_json::Value;
use std::collections::HashMap;

/// Frontier's hunter joint (its number) as GU's logical joint: both skeletons rest in the same T pose.
const JOINT: [u8; 21] = [
    0, 0, 0, 14, 15, 16, 17, 18, 19, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 3, 4,
];
/// Where GU's joints from 5 on rest: one side, and how far the other side's number is.
const REST: [(u8, u8, [f64; 3]); 7] = [
    (5, 4, [4., 34., -2.]),
    (6, 4, [18.5, 36., -2.]),
    (7, 4, [46., 36., -2.]),
    (8, 4, [72., 36., -2.]),
    (14, 3, [10., -18.6, 0.]),
    (15, 3, [10., -58.6, 0.]),
    (16, 3, [10., -94.6, 0.]),
];
/// A cape gets GU's chain of joints 20 to 23 down its middle, from the hunter's upper body.
const CAPE: [[f32; 3]; 4] = [
    [0., 14.4, -22.],
    [0., -8., -30.],
    [0., -34., -36.],
    [0., -60., -39.],
];

/// A list of mesh numbers in models.json; `None` when it is not there.
pub fn numbers(v: &Value) -> Result<Option<Vec<usize>>> {
    v.as_array()
        .map(|a| a.iter().map(index).collect())
        .transpose()
}

struct Nodes<'a> {
    nodes: &'a [Value],
    parent: HashMap<usize, usize>,
}

impl<'a> Nodes<'a> {
    fn new(json: &'a Value) -> Result<Self> {
        let nodes = json["nodes"].as_array().context("no nodes")?;
        let mut parent = HashMap::new();
        for (i, n) in nodes.iter().enumerate() {
            for c in n["children"].as_array().into_iter().flatten() {
                let c = index(c)?;
                ensure!(
                    c < nodes.len() && parent.insert(c, i).is_none(),
                    "bad node tree"
                );
            }
        }
        let tree = Self { nodes, parent };
        for i in 0..nodes.len() {
            ensure!(
                tree.up(i).take(nodes.len() + 1).count() <= nodes.len(),
                "bad node tree"
            );
        }
        Ok(tree)
    }
    /// The node and its parents.
    fn up(&self, i: usize) -> impl Iterator<Item = usize> + '_ {
        std::iter::successors(Some(i), |i| self.parent.get(i).copied())
    }
    fn name(&self, i: usize) -> &str {
        self.nodes
            .get(i)
            .and_then(|n| n["name"].as_str())
            .unwrap_or("")
    }
    fn numbers<const N: usize>(&self, i: usize, key: &str) -> Option<[f64; N]> {
        let list = self.nodes[i][key].as_array()?;
        Some(std::array::from_fn(|k| {
            list.get(k).and_then(Value::as_f64).unwrap_or(0.)
        }))
    }
    fn offset(&self, i: usize) -> DVec3 {
        DVec3::from(self.numbers(i, "translation").unwrap_or_default()) * 100.
    }
    /// Rest matrix in centimetres.
    fn rest(&self, i: usize) -> DMat4 {
        self.up(i).fold(DMat4::IDENTITY, |m, i| {
            let turn = self
                .numbers(i, "rotation")
                .map_or(DQuat::IDENTITY, DQuat::from_array);
            DMat4::from_rotation_translation(turn, self.offset(i)) * m
        })
    }
    /// GU's joint for a bone. A piece's own bone is the hunter joint it rests on, or else moves with its parent.
    fn hunter(&self, i: usize) -> Result<u8> {
        for i in self.up(i) {
            if let Some(n) = self.name(i).strip_prefix("hunter") {
                return JOINT
                    .get(n.parse::<usize>()?)
                    .copied()
                    .context("unknown hunter joint");
            }
            if !self.parent.contains_key(&i) {
                break;
            }
            let at: DVec3 = self.up(i).map(|i| self.offset(i)).sum();
            let near = REST.iter().flat_map(|&(j, other, [x, y, z])| {
                [(j, DVec3::new(x, y, z)), (j + other, DVec3::new(-x, y, z))]
            });
            if let Some((j, _)) = near.into_iter().find(|(_, p)| p.distance(at) < 3.5) {
                return Ok(j);
            }
        }
        Ok(0)
    }
}

/// A moving part: Frontier's bone, GU's joint, where GU rests it (`None`: where Frontier does) and its turn.
type Moving = (&'static str, u8, Option<[f64; 3]>, f64);
fn moving(kind: &str) -> Result<&'static [Moving]> {
    Ok(match kind {
        "weapon" | "armour" => &[],
        "switch-axe" => &[
            ("03", 2, Some([0., 0., 133.]), 1.),
            ("04", 3, Some([0., 0., 133.]), 1.),
        ],
        // GU's barrel rests open and Frontier's folded: half a turn round x
        "heavy-bowgun" => &[("02", 1, Some([0., -40., 12.]), -1.)],
        "hunting-horn" => &[("02", 1, None, 1.)],
        _ => anyhow::bail!("models.json: unknown kind {kind:?}"),
    })
}

/// Straight lines between the points of a curve, flat past its ends.
fn curve(points: &[(f64, f64)], x: f64) -> f64 {
    let after = points.iter().position(|p| p.0 > x);
    match after {
        Some(0) => points[0].1,
        None => points[points.len() - 1].1,
        Some(i) => {
            let ((x0, y0), (x1, y1)) = (points[i - 1], points[i]);
            y0 + (y1 - y0) / (x1 - x0) * (x - x0)
        }
    }
}

/// Lifts the back edge of a sheath over its blade: curves along the blade, in centimetres.
struct Raise([Vec<(f64, f64)>; 4]);
impl Raise {
    fn read(v: &Value) -> Result<Option<Self>> {
        if v.is_null() {
            return Ok(None);
        }
        let mut curves = [const { Vec::new() }; 4];
        for (curve, key) in curves
            .iter_mut()
            .zip(["top", "bottom", "lift", "bottom_lift"])
        {
            for p in v[key]
                .as_array()
                .with_context(|| format!("models.json: raise.{key} is missing"))?
            {
                curve.push((
                    p[0].as_f64().context("bad curve")?,
                    p[1].as_f64().context("bad curve")?,
                ));
            }
            ensure!(
                !curve.is_empty() && curve.is_sorted_by(|a, b| a.0 < b.0),
                "bad curve"
            );
        }
        Ok(Some(Self(curves)))
    }
    fn apply(&self, p: &mut Vec3) {
        let [top, low, up, floor] = self.0.each_ref().map(|c| curve(c, f64::from(p.z)));
        let along = ((f64::from(p.x) - low) / (top - low)).clamp(0., 1.);
        p.x += (up * (floor + (1. - floor) * along)) as f32;
    }
}

/// For each vertex, the lowest vertex it is joined to by triangles or by standing on the same spot.
fn pieces(vertices: &[Vertex], indices: &[u16]) -> Vec<usize> {
    fn root(up: &mut [usize], mut i: usize) -> usize {
        while up[i] != i {
            up[i] = up[up[i]];
            i = up[i];
        }
        i
    }
    let mut up: Vec<usize> = (0..vertices.len()).collect();
    let mut join = |a: usize, b: usize| {
        let (a, b) = (root(&mut up, a), root(&mut up, b));
        up[a.max(b)] = a.min(b);
    };
    let mut spots = HashMap::new();
    for (i, v) in vertices.iter().enumerate() {
        let spot = (v.position * 100.)
            .to_array()
            .map(|x| x.round_ties_even() as i32);
        join(i, *spots.entry(spot).or_insert(i));
    }
    for t in indices.as_chunks::<3>().0 {
        join(t[0].into(), t[1].into());
        join(t[0].into(), t[2].into());
    }
    (0..vertices.len()).map(|i| root(&mut up, i)).collect()
}

/// Hangs the loose piece that Frontier ties to `bone` from GU's chain: rigid above it, then two joints a height.
fn cape(vertices: &mut [Vertex], indices: &[u16], own: &[bool]) -> bool {
    let piece = pieces(vertices, indices);
    let mut hangs = vec![false; vertices.len()];
    for (i, &tied) in own.iter().enumerate() {
        hangs[piece[i]] |= tied;
    }
    let height = |i: usize| -f64::from(CAPE[i][1]);
    let middle: Vec<(f64, f64)> = (0..4)
        .map(|i| {
            (
                if i == 0 {
                    -23.
                } else {
                    (height(i - 1) + height(i)) / 2.
                },
                i as f64,
            )
        })
        .collect();
    for (v, piece) in vertices.iter_mut().zip(&piece) {
        if hangs[*piece] {
            let at = curve(&middle, -f64::from(v.position.y));
            let k = at.min(2.) as usize;
            let low = (at - k as f64) as f32;
            v.bones = [[2, 20, 21, 22][k], 20 + k as u8, 0, 0];
            v.weights = [1. - low, low, 0., 0.];
        }
    }
    hangs.contains(&true)
}

pub fn build(glb: &Glb, part: &Value) -> Result<Raw> {
    let json = &glb.json;
    let kind = part["kind"]
        .as_str()
        .context("models.json: \"kind\" is missing")?;
    let (armour, moving) = (kind == "armour", moving(kind)?);
    let scale = part["scale"].as_f64().unwrap_or(1.);
    ensure!(scale > 0., "models.json: bad scale");
    let raise = Raise::read(&part["raise"])?;
    let pick = numbers(&part["meshes"])?;
    let nodes = Nodes::new(json)?;
    let mut parts = [Vec3::ZERO; 4];
    let mut meshes = Vec::new();
    let images = glb.images()?;
    for (k, m) in json["meshes"]
        .as_array()
        .context("no meshes")?
        .iter()
        .enumerate()
    {
        if pick.as_ref().is_some_and(|p| !p.contains(&k)) {
            continue;
        }
        let p = &m["primitives"][0];
        ensure!(
            m["primitives"][1].is_null(),
            "mesh {k} has more than one part"
        );
        let a = &p["attributes"];
        let (mut pos, mut nor) = (glb.rows::<3>(&a["POSITION"])?, glb.rows::<3>(&a["NORMAL"])?);
        let (uv, tied, weight) = (
            glb.rows::<2>(&a["TEXCOORD_0"])?,
            glb.rows::<4>(&a["JOINTS_0"])?,
            glb.rows::<4>(&a["WEIGHTS_0"])?,
        );
        let n = pos.len();
        ensure!(
            [nor.len(), uv.len(), tied.len(), weight.len()] == [n; 4],
            "mesh {k}: uneven vertices"
        );
        let rows = glb.rows::<1>(&p["indices"])?;
        ensure!(
            rows.len() % 3 == 0 && rows.iter().all(|i| (i[0] as usize) < n.min(0xffff)),
            "mesh {k}: bad triangles"
        );
        let indices: Vec<u16> = rows.iter().map(|i| i[0] as u16).collect();
        let holder = nodes
            .nodes
            .iter()
            .find(|x| x["mesh"] == k)
            .context("mesh without a node")?;
        let skin = json["skins"][index(&holder["skin"])?]["joints"]
            .as_array()
            .context("mesh without a skeleton")?;
        let bones = skin.iter().map(index).collect::<Result<Vec<_>>>()?;
        ensure!(bones.iter().all(|&b| b < nodes.nodes.len()), "bad skeleton");
        ensure!(
            tied.iter().flatten().all(|&b| (b as usize) < bones.len()),
            "mesh {k}: bad joints"
        );
        pos.iter_mut().flatten().for_each(|x| *x *= 100.);
        let mut joint = vec![0; n];
        for (c, &bone) in bones.iter().enumerate() {
            let Some(&(_, to, rest, turn)) =
                moving.iter().find(|x| nodes.name(bone).ends_with(x.0))
            else {
                continue;
            };
            let from = nodes.rest(bone);
            let rest = rest.map_or(from.w_axis.truncate() * scale, DVec3::from);
            let back = from.inverse();
            let flip = DVec3::new(1., turn, turn);
            for i in (0..n).filter(|&i| tied[i][0] as usize == c) {
                let p = back.transform_point3(Vec3::from(pos[i]).as_dvec3()) * flip + rest / scale;
                pos[i] = p.as_vec3().into();
                nor[i] = (back.transform_vector3(Vec3::from(nor[i]).as_dvec3()) * flip)
                    .as_vec3()
                    .into();
                joint[i] = to;
            }
            parts[usize::from(to)] = rest.as_vec3();
        }
        let hunter = if armour {
            bones
                .iter()
                .map(|&b| nodes.hunter(b))
                .collect::<Result<Vec<_>>>()?
        } else {
            Vec::new()
        };
        let mut vertices: Vec<Vertex> = (0..n)
            .map(|i| {
                let mut position = Vec3::from(pos[i]) * scale as f32;
                if let Some(raise) = &raise {
                    raise.apply(&mut position);
                }
                let (mut ids, mut weights) = ([joint[i], 0, 0, 0], [1., 0., 0., 0.]);
                if armour {
                    let total: f32 = weight[i].iter().sum();
                    weights = weight[i].map(|w| if total > 0. { w / total } else { 0. });
                    ids = std::array::from_fn(|k| {
                        if weights[k] > 0. {
                            hunter[tied[i][k] as usize]
                        } else {
                            0
                        }
                    });
                }
                crate::gu::vertex(position, nor[i].into(), uv[i].into(), ids, weights)
            })
            .collect();
        if let Some(bone) = part["cape"].as_str() {
            let own: Vec<bool> = (0..n)
                .map(|i| {
                    (0..4).any(|k| {
                        weight[i][k] > 0. && nodes.name(bones[tied[i][k] as usize]).ends_with(bone)
                    })
                })
                .collect();
            if cape(&mut vertices, &indices, &own) {
                parts = CAPE.map(Vec3::from);
            }
        }
        let material = &json["materials"][index(&p["material"])?];
        let texture = index(&material["pbrMetallicRoughness"]["baseColorTexture"]["index"])?;
        let image = index(&json["textures"][texture]["source"])?;
        ensure!(image < images.len(), "mesh {k}: missing texture");
        let cutout = material["alphaMode"].as_str().unwrap_or("OPAQUE") != "OPAQUE";
        meshes.push(Mesh {
            vertices,
            indices,
            image: Some(image),
            cutout,
        });
    }
    ensure!(!meshes.is_empty(), "no mesh was picked");
    Ok(Raw {
        parts,
        meshes,
        images,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn curve_is_flat_past_its_ends() {
        let c = [(0., 1.), (10., 3.)];
        assert_eq!(
            [-5., 0., 5., 10., 99.].map(|x| curve(&c, x)),
            [1., 1., 2., 3., 3.]
        );
    }

    #[test]
    fn pieces_join_by_triangle_and_by_spot() {
        let at = |x: f32| {
            crate::gu::vertex(
                Vec3::new(x, 0., 0.),
                Vec3::Y,
                glam::Vec2::ZERO,
                [0; 4],
                [1., 0., 0., 0.],
            )
        };
        let v = [at(0.), at(1.), at(2.), at(2.), at(3.), at(4.), at(9.)];
        assert_eq!(pieces(&v, &[0, 1, 2, 3, 4, 5]), [0, 0, 0, 0, 0, 0, 6]);
    }
}
