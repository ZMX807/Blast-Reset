"""Build the editable campus from the per-group Three.js buffers in work/mesh.
Blender 5.3: blender --factory-startup --python src/blend.py [-- --test --proof]
"""
from pathlib import Path
import json
import math
import struct
import sys

import bpy
import numpy as np
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
FLAGS = set(sys.argv[sys.argv.index('--') + 1:]) if '--' in sys.argv else set()
TEST = '--test' in FLAGS
WORK = ROOT / ('work/testblend' if TEST else 'work')
OUT = WORK if TEST else ROOT / 'delivery'
OUT.mkdir(exist_ok=True)
BASE = 'preview' if TEST else 'Blast-Reset'
MODEL = OUT / (BASE + '.blend')
GLB = OUT / (BASE + '.glb')
INPUT = WORK / 'mesh'
COLOR = 'Col'
removed_faces = {}

LABELS = {
    'base': '沙盘基座', 'main': '主教学楼', 'stadium': '田径场与足球场',
    'stands': '西看台与主席台', 'courts': '球类场地与健身区', 'gym': '双体育馆',
    'roads': '校园道路', 'garden': '绿地与花坛', 'north': '北侧建筑群',
    'west': '西侧宿舍', 'east': '东侧宿舍', 'hall': '食堂', 'helm': '胜利舰 · 黑色舵轮', 'library': '图书馆',
    'art': '艺术馆', 'rear': '北教学楼', 'middle': '中教学楼', 'bridge': '连廊',
    'plaza': '中心广场', 'gate': '正门', 'woods': '行道树', 'grove': '庭院林木',
    'parking': '停车场', 'canopy': '蓝色天幕', 'annex': '附楼',
}
LABELS.update({
 'westB':'西侧宿舍 · 二','westC':'西侧宿舍 · 三','westLink':'西侧宿舍连廊',
 'eastB':'东侧宿舍 · 二','eastC':'东侧宿舍 · 三','eastLink':'东侧宿舍连廊',
 'northB':'北区建筑 · 二','northC':'北区建筑 · 三','northLink':'北侧连廊',
 'middleB':'中教学楼 · 东','link331N':'西连廊 · 北','link331S':'西连廊 · 南',
 'link515.5N':'东连廊 · 北','link515.5S':'东连廊 · 南','linkL':'左侧天桥','linkR':'右侧天桥',
 'gymCourt':'体育场地','gymB':'体育馆 · 二','gymLink':'体育馆连廊'
})
PARTS = [
    ('01  地形与道路', 'COLOR_04', ['base', 'roads', 'parking']),
    ('02  教学楼与连廊', 'COLOR_02', ['main', 'middle', 'rear', 'bridge', 'middleB', 'link331N', 'link331S', 'link515.5N', 'link515.5S', 'linkL', 'linkR']),
    ('03  体育中心', 'COLOR_05', ['stadium', 'stands', 'courts', 'gym', 'gymCourt', 'gymB', 'gymLink']),
    ('04  生活与配套建筑', 'COLOR_03', ['north', 'west', 'east', 'hall', 'library', 'art', 'annex', 'eastB', 'eastC', 'eastLink','westB', 'westC', 'westLink', 'northB', 'northC', 'northLink']),
    ('05  广场与景观', 'COLOR_06', ['garden', 'plaza', 'gate', 'helm', 'woods', 'grove', 'canopy']),
]


def pos(x, y, z):
    """World conversion is a rotation, preserving winding and actual dimensions."""
    return Vector((x - 325.0, 225.0 - z, y))


def collection(label, color, parent):
    c = bpy.data.collections.new(label)
    parent.children.link(c)
    c.color_tag = color
    return c


def material(name, roughness=.71, metal=0, glow=None):
    m = bpy.data.materials.new(name)
    if not m.node_tree:
        m.use_nodes = True
    tree = m.node_tree
    nodes = tree.nodes
    shader = next(n for n in nodes if n.type == 'BSDF_PRINCIPLED')
    shader.label = '建筑模型色彩'
    shader.inputs['Roughness'].default_value = roughness
    shader.inputs['Metallic'].default_value = metal
    if glow:
        shader.inputs['Emission Color'].default_value = (*glow, 1)
        shader.inputs['Emission Strength'].default_value = 1
    col = nodes.new('ShaderNodeVertexColor')
    col.layer_name = COLOR
    col.label = '顶点原色'
    col.location = (shader.location.x - 350, shader.location.y)
    tree.links.new(col.outputs['Color'], shader.inputs['Base Color'])
    return m


def finishes(mesh, data, tris, key):
    if key not in {'west', 'east', 'north', 'main', 'middle', 'rear', 'hall', 'art',
                   'library', 'gym', 'annex', 'gate', 'bridge', 'stands'}:
        return
    # The geometry writer preserves the linear palette and varies only value
    # across each primitive. Split architectural finishes without changing hues.
    point = data[tris[:, 0]]
    x, y, z, r, g, b = point.T
    slots = np.zeros(len(tris), dtype=np.int32)
    def assign(mask, label, *args):
        if np.any(mask):
            slots[mask] = len(mesh.materials)
            mesh.materials.append(material(mesh.name + '  ·  ' + label, *args))
    assign((b > r * 1.45) & (g > r * 1.24) & (r < .17), '蓝灰玻璃', .285, .19)
    if key == 'main':
        display = (np.abs(x - 423.5) < 11) & (z > 271.81) & (y > 14) & (y < 23.3)
        assign(display & (r > .45) & (g < .1), '电子屏', .66, 0, (.46, .016, .006))
        assign(display & (r > .66) & (g > .55), '屏幕文字', .58, 0, (1.45, 1.18, .55))
        assign((y > 23.6) & (r > .65) & (g > .33) & (b < .11), '屋顶金字', .38, .32)
    mesh.polygons.foreach_set('material_index', slots)


def build(file, dest):
    data = np.fromfile(file, dtype='<f4').reshape(-1, 6)
    tris = np.fromfile(file.with_suffix('.i'), dtype='<u4').reshape(-1, 3)
    n, m = len(data), len(tris)
    if not n or not m or not np.isfinite(data).all() or tris.max() >= n:
        raise ValueError(f'Bad buffer {file.name}, vertices {n}, faces {m}')
    # The turned brass shapes contain coincident points on the lathe axis.
    # Keep every positive-area triangle, however small (including engraved text).
    # Calculate before welding and do not use a proximity or area threshold.
    a, b, c = data[tris, :3].astype(np.float64).transpose(1, 0, 2)
    degenerate = (np.cross(b - a, c - a) == 0).all(axis=1)
    if degenerate.any():
        removed_faces[file.stem] = int(degenerate.sum())
        tris = tris[~degenerate]
        used, packed = np.unique(tris.ravel(), return_inverse=True)
        tris = packed.reshape(-1, 3)
        data = data[used]
        m = len(tris)
        print(f'{file.stem}: filtered {removed_faces[file.stem]} exact zero-area triangles', flush=True)
    del a, b, c, degenerate
    # Join only strictly identical vertex+colour records. This makes box faces
    # editable as connected solids while leaving intentional colour seams alone.
    _, used, index = np.unique(data.view('V24').ravel(), return_index=True, return_inverse=True)
    data = data[used]
    tris = np.ascontiguousarray(index[tris], dtype=np.uint32)
    n = len(data)
    del index, used, _
    xyz = np.empty((n, 3), dtype=np.float32)
    xyz[:, 0], xyz[:, 1], xyz[:, 2] = data[:, 0] - 325, 225 - data[:, 2], data[:, 1]
    lo, hi = xyz.min(axis=0), xyz.max(axis=0)
    # Put the edit pivot of each component at the centre of its own footprint.
    pivot = (lo + hi) * .5
    pivot[2] = lo[2]
    xyz -= pivot
    key = file.stem
    name = LABELS.get(key, key)
    mesh = bpy.data.meshes.new(name)
    mesh.vertices.add(n)
    mesh.vertices.foreach_set('co', xyz.ravel())
    mesh.loops.add(3 * m)
    mesh.loops.foreach_set('vertex_index', tris.view(np.int32).ravel())
    mesh.polygons.add(m)
    mesh.polygons.foreach_set('loop_start', np.arange(0, 3 * m, 3, dtype=np.int32))
    mesh.update(calc_edges=True)
    mesh.shade_flat()
    col = mesh.color_attributes.new(name=COLOR, type='FLOAT_COLOR', domain='POINT')
    rgba = np.ones((n, 4), dtype=np.float32)
    rgba[:, :3] = data[:, 3:6].clip(0, 1)
    col.data.foreach_set('color', rgba.ravel())
    mesh.color_attributes.active_color_index = 0
    mesh.color_attributes.render_color_index = 0
    mesh.materials.append(material('原色  ·  ' + name))
    finishes(mesh, data, tris, key)
    obj = bpy.data.objects.new(name, mesh)
    obj.location = pivot.tolist()
    obj['source_group'] = key
    dest.objects.link(obj)
    print(f'{key:20s}  {n:8d} verts  {m:8d} faces  bounds {lo.round(1)}..{hi.round(1)}', flush=True)
    return obj, n, m, lo, hi


def stage():
    # A faint vignette and shadow receiver, confined to the Blender studio.
    vertices, quads, rgba = [], [], []
    sections = 64
    rings = [(1, (.10, .20, .24)), (250, (.095, .18, .22)), (370, (.075, .145, .18)),
             (510, (.048, .095, .13)), (750, (.032, .066, .098)), (4800, (.03, .064, .09))]
    for j, (radius, rgb) in enumerate(rings):
        for i in range(sections):
            angle = math.tau * i / sections
            vertices.append((radius * math.cos(angle), radius * math.sin(angle), -9))
            rgba.extend([*rgb, 1])
            a = j * sections + i
            b = j * sections + ((i + 1) % sections)
            if j:
                quads.append((a - sections, a, b, b - sections))
    quads.append(tuple(range(sections)))
    mesh = bpy.data.meshes.new('蓝灰色衬底')
    mesh.from_pydata(vertices, [], quads)
    attr = mesh.color_attributes.new(name=COLOR, type='FLOAT_COLOR', domain='POINT')
    attr.data.foreach_set('color', np.asarray(rgba, dtype=np.float32))
    mesh.materials.append(material('衬底  ·  蓝灰', .95))
    obj = bpy.data.objects.new('摄影棚衬底', mesh)
    obj.hide_select = True
    lights.objects.link(obj)


def camera(name, eye, center, lens, ortho=0):
    data = bpy.data.cameras.new(name)
    data.lens = lens
    data.sensor_width = 36
    data.sensor_fit = 'HORIZONTAL'
    data.clip_start, data.clip_end = .35, 4000
    data.display_size = 5
    data.passepartout_alpha = 1
    if ortho:
        data.type = 'ORTHO'
        data.ortho_scale = ortho
    obj = bpy.data.objects.new(name, data)
    obj.location = pos(*eye)
    obj.rotation_euler = (pos(*center) - obj.location).to_track_quat('-Z', 'Y').to_euler()
    cams.objects.link(obj)
    return obj


def sun(name, source, strength, size, rgb, shadows=True):
    lamp = bpy.data.lights.new(name, 'SUN')
    lamp.energy = strength
    lamp.angle = math.radians(size)
    lamp.color = rgb
    lamp.use_shadow = shadows
    obj = bpy.data.objects.new(name, lamp)
    obj.location = Vector(source)
    obj.rotation_euler = (-obj.location).to_track_quat('-Z', 'Y').to_euler()
    lights.objects.link(obj)
    return obj


def style(shading):
    shading.type = 'SOLID'
    shading.light = 'STUDIO'
    shading.studio_light = 'paint.sl'
    shading.color_type = 'VERTEX'
    shading.show_specular_highlight = False
    shading.show_object_outline = False
    shading.show_backface_culling = False
    shading.show_shadows = True
    shading.shadow_intensity = .49
    shading.show_cavity = True
    shading.cavity_type = 'BOTH'
    shading.cavity_valley_factor = 1.32
    shading.cavity_ridge_factor = .18
    shading.curvature_valley_factor = .85
    shading.curvature_ridge_factor = .39
    shading.background_type = 'VIEWPORT'
    shading.background_color = (.105, .162, .196)


def viewport():
    scene.display.light_direction = Vector((.86, .66, .79)).normalized()
    scene.display.matcap_ssao_distance = 6.6
    scene.display.matcap_ssao_samples = 20
    scene.display.viewport_aa = '8'
    scene.display.render_aa = '16'
    style(scene.display.shading)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type != 'VIEW_3D':
                continue
            view = area.spaces.active
            view.lens = 49
            view.clip_start, view.clip_end = .25, 4000
            view.overlay.show_overlays = False
            view.show_gizmo_navigate = True
            style(view.shading)
            rv = view.region_3d
            rv.view_location = (0, 0, 6)
            rv.view_distance = 485
            rv.view_rotation = scene.camera.rotation_euler.to_quaternion()
            rv.view_perspective = 'CAMERA'
            rv.view_camera_zoom = 23
            rv.view_camera_offset = (0, 0)


if not list(INPUT.glob('*.v')):
    raise FileNotFoundError(INPUT)
scene = bpy.context.scene
scene.name = '爆裂重构  ·  校园模型'
for obj in list(bpy.data.objects):
    bpy.data.objects.remove(obj, do_unlink=True)
for c in list(bpy.data.collections):
    bpy.data.collections.remove(c)
for lib in [bpy.data.meshes, bpy.data.materials, bpy.data.cameras, bpy.data.lights]:
    for item in list(lib):
        if item.users == 0:
            lib.remove(item)
scene.unit_settings.system = 'METRIC'
scene.unit_settings.length_unit = 'METERS'
components = {}
created = []
for label, color, items in PARTS:
    folder = collection(label, color, scene.collection)
    created.append(folder)
    for key in items:
        components[key] = folder
cams = collection('06  取景机位', 'COLOR_01', scene.collection)
lights = collection('07  晨光', 'COLOR_03', scene.collection)
groups = {}
for file in sorted(INPUT.glob('*.v')):
    groups[file.stem] = build(file, components.get(file.stem, created[-1]))
for c in created:
    if not c.objects:
        bpy.data.collections.remove(c)
minima = np.min([g[3] for g in groups.values()], axis=0)
maxima = np.max([g[4] for g in groups.values()], axis=0)
vertex_count = sum(g[1] for g in groups.values())
face_count = sum(g[2] for g in groups.values())

scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x, scene.render.resolution_y = 3840, 2160
scene.render.resolution_percentage = 100
scene.render.fps = 60
scene.render.filepath = '//渲染/校园_'
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGB'
scene.render.use_file_extension = True
scene.eevee.taa_render_samples = 48
scene.eevee.taa_samples = 16
scene.eevee.use_shadows = True
scene.eevee.shadow_ray_count = 3
scene.eevee.shadow_step_count = 8
scene.eevee.use_fast_gi = True
scene.eevee.fast_gi_method = 'AMBIENT_OCCLUSION_ONLY'
scene.eevee.fast_gi_distance = 9
scene.eevee.fast_gi_ray_count = 4
scene.eevee.fast_gi_step_count = 12
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.view_settings.exposure = .08
world = scene.world
world.name = '清晨天光'
world.color = (.105, .162, .196)
background = next(n for n in world.node_tree.nodes if n.type == 'BACKGROUND')
background.inputs[0].default_value = (.59, .76, 1, 1)
background.inputs[1].default_value = .36
sun('东南日光', (246, -158, 196), 4.33, 2.15, (1, .84, .66))
sun('北向补光', (-158, 116, 245), .49, 34, (.72, .85, 1), False)
stage()
shots = [
    ('01  晨光全景', (615, 564, 982), (328, 4, 232), 45, 815),
    ('02  校园总平面', (328, 1010, 232.05), (328, 0, 232), 45, 795),
    ('03  从校门望向主楼', (423, 83, 485), (423, 9, 302), 31),
    ('04  主楼门廊', (438, 12, 329), (423.5, 19, 272), 59),
    ('05  教学楼中轴', (490, 98, 399), (421, 11, 216), 28),
    ('06  长廊尽头 · 胜利舰', (423.28, 2.13, 151.2), (423.5, 2.02, 145), 26),
    ('07  田径场', (263, 127, 142), (124, 3, 265), 32),
    ('08  双体育馆', (238, 64, 267), (123, 7, 171), 43),
    ('09  篮球场', (225, 13, 201), (201, 1.9, 218.3), 42),
    ('10  从北向南', (142, 365, -371), (325, 3, 217), 30),
]
scene.timeline_markers.clear()
for i, shot in enumerate(shots):
    cam = camera(*shot)
    marker = scene.timeline_markers.new(cam.name, frame=1 + i * scene.render.fps)
    marker.camera = cam
    if i == 0:
        scene.camera = cam
scene.frame_start, scene.frame_end = 1, scene.render.fps * len(shots)
scene.frame_set(1)
assert len(shots) == len(cams.objects) == len(scene.timeline_markers) == 10
assert scene.camera.name == shots[0][0]
assert all(shot[0].startswith(f'{i:02d}  ') for i, shot in enumerate(shots, 1))
scene['机位说明'] = '十个机位，每隔 60 帧切换。数字键盘 0 切换相机视图。'
scene['模型依据'] = '依据 DJI 校园影像重建，比例和立面细节为视觉估算。'
scene['source_groups'] = len(groups)
scene['triangles'] = face_count
viewport()
bpy.context.view_layer.update()
print(f'Model: {len(groups)} groups, {face_count:,} triangles', flush=True)
backups = bpy.context.preferences.filepaths.save_version
try:
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(MODEL), compress=True)
finally:
    bpy.context.preferences.filepaths.save_version = backups
for obj, *_rest in groups.values():
    obj.select_set(True)
result = bpy.ops.export_scene.gltf(
    filepath=str(GLB), check_existing=False, export_format='GLB',
    use_selection=True,
    export_vertex_color='ACTIVE', export_materials='EXPORT',
    export_animations=False, export_cameras=False, export_lights=False,
    export_extras=True, export_texcoords=False, export_normals=True, export_yup=True,
)
for obj, *_rest in groups.values():
    obj.select_set(False)
if result != {'FINISHED'}:
    raise RuntimeError(result)
with GLB.open('rb') as f:
    magic, version, size, length, chunk = struct.unpack('<4sIII4s', f.read(20))
    assert magic == b'glTF' and version == 2 and size == GLB.stat().st_size and chunk == b'JSON'
    manifest = json.loads(f.read(length))
    primitives = [p for mesh in manifest['meshes'] for p in mesh['primitives']]
    assert len(manifest['meshes']) == len(groups)
    assert all('COLOR_0' in p['attributes'] and 'NORMAL' in p['attributes'] for p in primitives)
    exported = sum(manifest['accessors'][p['indices']]['count'] for p in primitives) // 3
    assert exported == face_count, (exported, face_count)
    counts = {node['extras']['source_group']: sum(
        manifest['accessors'][p['indices']]['count'] // 3
        for p in manifest['meshes'][node['mesh']]['primitives'])
        for node in manifest['nodes'] if 'mesh' in node}
    assert counts == {key: group[2] for key, group in groups.items()}
summary = dict(groups=list(groups), vertices=vertex_count, faces=face_count,
               source_triangles=face_count + sum(removed_faces.values()),
               removed_zero_area=removed_faces, glb_faces_by_group=counts,
               camera_names=[s[0] for s in shots], opening_camera=scene.camera.name,
               bounds=[minima.tolist(), maxima.tolist()], cameras=len(shots),
               blend_bytes=MODEL.stat().st_size, glb_bytes=GLB.stat().st_size)
(WORK / 'blend-check.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding='utf8')
print('Verified', summary, flush=True)
if '--proof' in FLAGS:
    scene.render.resolution_percentage = 33
    scene.eevee.taa_render_samples = 8
    for engine, name, frame in [('BLENDER_WORKBENCH', 'viewport', 1), ('BLENDER_EEVEE', 'morning', 1), ('BLENDER_EEVEE', 'sports', 361)]:
        scene.frame_set(frame)
        scene.render.engine = engine
        scene.render.filepath = str(WORK / (name + '.png'))
        bpy.ops.render.render(write_still=True)
