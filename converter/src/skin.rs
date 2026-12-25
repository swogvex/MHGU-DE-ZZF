//! The hunter's bare arms (and waist, for men), taken from a body piece of the player's own game. GU's bodies
//! carry this skin; Frontier's leave it to the hunter's model.
use crate::gu::{Game, Mesh};
use anyhow::{Context, Result, ensure};
use glam::{DVec2, DVec3, Vec2, Vec3};
use mhgu_resource::{arc, model::Vertex};
use std::collections::{BTreeMap, BTreeSet, HashMap};
use std::f64::consts::FRAC_PI_8;

struct Point {
    at: DVec3,
    normal: DVec3,
    uv: DVec2,
    joints: [u8; 4],
    weights: [f64; 4],
}

fn word(b: &[u8], at: usize) -> Result<usize> {
    Ok(u32::from_le_bytes(b.get(at..at + 4).context("short model")?.try_into()?) as usize)
}
fn short(b: &[u8], at: usize) -> Result<u16> {
    Ok(u16::from_le_bytes(
        b.get(at..at + 2).context("short model")?.try_into()?,
    ))
}
fn float(b: &[u8], at: usize) -> Result<f64> {
    Ok(f64::from(f32::from_bits(word(b, at)? as u32)))
}
/// Half-precision number; GU's models hold no infinities.
fn half(b: &[u8], at: usize) -> Result<f64> {
    let h = short(b, at)?;
    let (sign, exp, frac) = (
        if h >> 15 == 0 { 1. } else { -1. },
        i32::from(h >> 10 & 31),
        f64::from(h & 1023),
    );
    Ok(sign
        * if exp == 0 {
            frac * 2f64.powi(-24)
        } else {
            (1024. + frac) * 2f64.powi(exp - 25)
        })
}

/// The mesh of a GU body that is the arms' skin.
fn arms_mesh(d: &[u8]) -> Result<(Vec<Point>, Vec<[usize; 3]>)> {
    const ROW: usize = 48;
    let (joints, meshes, materials) = (short(d, 6)?, short(d, 8)?, short(d, 10)?);
    let [bones, _, names, rows, vertices, indices] =
        [0, 4, 8, 12, 16, 20].map(|o| word(d, 0x24 + o));
    let (bones, names, rows, vertices, indices) = (bones?, names?, rows?, vertices?, indices?);
    let low = DVec3::new(float(d, 0x50)?, float(d, 0x54)?, float(d, 0x58)?);
    let size = float(d, bones + 88 * usize::from(joints))?;
    for row in (0..usize::from(meshes)).map(|i| rows + ROW * i) {
        let (count, flags, layout) = (
            usize::from(short(d, row + 2)?),
            word(d, row + 4)?,
            word(d, row + 20)?,
        );
        let material = flags >> 12 & 0xfff;
        ensure!(material < usize::from(materials), "bad model");
        let name = d
            .get(names + 128 * material..names + 128 * (material + 1))
            .context("short model")?;
        // 100: a mesh GU draws only for shadows. The two layouts are GU's skinned ones.
        if !name.windows(5).any(|w| w == b"_skin")
            || flags & 0xfff == 100
            || ![0x14d40022, 0xc31f201d].contains(&layout)
        {
            continue;
        }
        let stride = usize::from(d[row + 10]);
        let first = word(d, row + 12)?;
        let start = vertices + word(d, row + 16)? + stride * first;
        let mut points = Vec::with_capacity(count);
        for v in (0..count).map(|i| start + stride * i) {
            let signed = |at| -> Result<f64> { Ok(f64::from(short(d, at)? as i16) / 32767.) };
            let byte = |at: usize| -> Result<f64> {
                Ok(f64::from(*d.get(at).context("short model")? as i8) / 127.)
            };
            let main = f64::from(short(d, v + 6)?) / 32767.;
            let (uv, joints, weights) = if layout == 0x14d40022 {
                let ids: [u8; 4] = d.get(v + 16..v + 20).context("short model")?.try_into()?;
                (v + 20, ids, [main, half(d, v + 24)?, half(d, v + 26)?, 0.])
            } else {
                let [a, b] =
                    [half(d, v + 20)?, half(d, v + 22)?].map(|j| j.round_ties_even() as u8);
                (v + 16, [a, b, 0, 0], [main, 1. - main, 0., 0.])
            };
            let used = if layout == 0x14d40022 { 4 } else { 2 };
            let mut logical = [0; 4];
            for k in 0..used {
                logical[k] = *d
                    .get(bones + 24 * usize::from(joints[k]))
                    .context("short model")?;
            }
            points.push(Point {
                at: DVec3::new(signed(v)?, signed(v + 2)?, signed(v + 4)?) * size + low,
                normal: DVec3::new(byte(v + 8)?, byte(v + 9)?, byte(v + 10)?),
                uv: DVec2::new(half(d, uv)?, half(d, uv + 2)?),
                joints: logical,
                weights,
            });
        }
        // the skin also comes as a hand-only mesh of 92 vertices; the arms are the one that reaches past 60 cm
        if count == 92 || !points.iter().any(|p| p.at.x.abs() > 60.) {
            continue;
        }
        let (at, total) = (word(d, row + 24)?, word(d, row + 28)?);
        let strip = (0..total)
            .map(|i| short(d, indices + 2 * (at + i)))
            .collect::<Result<Vec<_>>>()?;
        let (mut triangles, mut run) = (Vec::new(), 0);
        for t in strip.windows(3) {
            let [a, b, c] = [t[0], t[1], t[2]].map(usize::from);
            if t.contains(&0xffff) {
                run = 0;
                continue;
            }
            if a != b && b != c && a != c {
                let t = if run % 2 == 0 { [a, b, c] } else { [b, a, c] };
                for i in t {
                    ensure!((first..first + count).contains(&i), "bad model");
                }
                triangles.push(t.map(|i| i - first));
            }
            run += 1;
        }
        return Ok((points, triangles));
    }
    anyhow::bail!("the body has no bare arms")
}

/// From under the sleeve to the glove, moved to the rest pose of Frontier's pieces.
fn arms(points: &mut [Point], triangles: &mut Vec<[usize; 3]>, female: bool) {
    triangles.retain(|t| t.iter().all(|&i| points[i].at.x.abs() > 26.));
    let spots: Vec<_> = points
        .iter()
        .map(|p| (p.at * 10.).to_array().map(|x| x.round_ties_even() as i32))
        .collect();
    let mut edges: BTreeMap<_, u32> = BTreeMap::new();
    for t in triangles.iter() {
        for (a, b) in [(t[0], t[1]), (t[1], t[2]), (t[2], t[0])] {
            let (a, b) = (spots[a], spots[b]);
            *edges.entry((a.min(b), a.max(b))).or_default() += 1;
        }
    }
    let open: BTreeSet<_> = edges
        .iter()
        .filter(|e| *e.1 == 1)
        .flat_map(|(&(a, b), _)| [a, b])
        .collect();
    let end: Vec<bool> = points
        .iter()
        .zip(&spots)
        .map(|(p, s)| open.contains(s) && p.at.x.abs() > 54.)
        .collect();
    let axis = DVec2::new(37., -2.2); // the open end reaches into the glove
    let wide = points
        .iter()
        .zip(&end)
        .filter(|e| *e.1)
        .map(|(p, _)| (p.at.y - axis.x).abs())
        .fold(0., f64::max);
    let thin = (2.7f64 / wide).min(1.);
    for (p, end) in points.iter_mut().zip(end) {
        if end {
            let side = axis + (DVec2::new(p.at.y, p.at.z) - axis) * thin;
            p.at = DVec3::new(p.at.x.signum() * 70., side.x, side.y);
        }
        p.at.y -= 1.;
        if female {
            p.at.x += p.at.x.signum() * if p.at.x.abs() < 69. { 2. } else { 1. };
        }
    }
}

/// The bare waist: the men's pieces end where Frontier's trousers begin, and GU's trousers are a little lower.
fn waist(uv: DVec2) -> (Vec<Point>, Vec<[usize; 3]>) {
    let mut points = Vec::new();
    for (y, x, back, front) in [
        (4., 14.8, -7., 12.2),
        (-1.5, 15.6, -9.4, 12.),
        (-7., 16.8, -10.8, 11.),
    ] {
        for i in 0..16 {
            let (s, c) = (f64::from(i) * FRAC_PI_8).sin_cos();
            points.push(Point {
                at: DVec3::new(x * c, y, (front + back) / 2. + (front - back) / 2. * s),
                normal: DVec3::new(c, 0., s),
                uv,
                joints: [0; 4],
                weights: [1., 0., 0., 0.],
            });
        }
    }
    let faces = |r: usize| {
        (0..16).flat_map(move |i| {
            let k = (i + 1) % 16;
            [[r + i, r + k, r + 16 + i], [r + k, r + 16 + k, r + 16 + i]]
        })
    };
    (points, faces(0).chain(faces(16)).collect())
}

fn median(mut v: Vec<f64>) -> f64 {
    v.sort_by(f64::total_cmp);
    (v[(v.len() - 1) / 2] + v[v.len() / 2]) / 2.
}

pub fn bare(game: &Game, female: bool) -> Result<Mesh> {
    let body = if female {
        "player/com/f/107/body.arc"
    } else {
        "player/com/m/717/body.arc"
    };
    let (mut points, mut triangles) =
        arms_mesh(&game.read(body, None, arc::MODEL)?).context(body)?;
    arms(&mut points, &mut triangles, female);
    let used: BTreeSet<_> = triangles.iter().flatten().copied().collect();
    let place: HashMap<_, _> = used
        .iter()
        .enumerate()
        .map(|(new, &old)| (old, new))
        .collect();
    let mut index = 0;
    points.retain(|_| {
        index += 1;
        used.contains(&(index - 1))
    });
    ensure!(!points.is_empty(), "the body has no bare arms");
    let mut triangles: Vec<_> = triangles.iter().map(|t| t.map(|i| place[&i])).collect();
    if !female {
        let uv = DVec2::new(
            median(points.iter().map(|p| p.uv.x).collect()),
            median(points.iter().map(|p| p.uv.y).collect()),
        );
        let (ring, faces) = waist(uv);
        let at = points.len();
        points.extend(ring);
        triangles.extend(faces.iter().map(|t| t.map(|i| i + at)));
    }
    let vertices: Vec<Vertex> = points
        .iter()
        .map(|p| {
            let (at, normal): (Vec3, Vec3) = (p.at.as_vec3(), p.normal.as_vec3());
            crate::gu::vertex(
                at,
                normal,
                Vec2::new(p.uv.x as f32, p.uv.y as f32),
                p.joints,
                p.weights.map(|w| w as f32),
            )
        })
        .collect();
    let indices = triangles.into_iter().flatten().map(|i| i as u16).collect();
    Ok(Mesh {
        vertices,
        indices,
        image: None,
        cutout: false,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn reads_half_precision() {
        let read = |h: u16| half(&h.to_le_bytes(), 0).unwrap();
        assert_eq!(
            [0, 0x3c00, 0xc000, 0x3555, 1].map(read),
            [0., 1., -2., 0.333_251_953_125, 2f64.powi(-24)]
        );
    }

    #[test]
    fn middle_of_an_even_list() {
        assert_eq!(median(vec![4., 1., 3., 2.]), 2.5);
    }
}
