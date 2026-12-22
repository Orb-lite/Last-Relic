import bpy
import json
import math
from pathlib import Path
from mathutils import Vector

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "source" / "WarriorCommonReference.fbx"
OUT = ROOT / "output"
FBX = OUT / "FBX"
OUT.mkdir(parents=True, exist_ok=True)
FBX.mkdir(parents=True, exist_ok=True)
TIERS = {
    "Grey": ((0.075, 0.085, 0.09, 1), (0.42, 0.19, 0.045, 1), 0.0),
    "Green": ((0.045, 0.075, 0.07, 1), (0.025, 0.36, 0.14, 1), 0.15),
    "Blue": ((0.035, 0.055, 0.09, 1), (0.035, 0.24, 0.72, 1), 0.55),
    "Purple": ((0.035, 0.025, 0.045, 1), (0.36, 0.025, 0.58, 1), 0.72),
    "Gold": ((0.18, 0.095, 0.018, 1), (0.95, 0.38, 0.025, 1), 1.0),
}


def reset_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for data in (bpy.data.meshes, bpy.data.curves, bpy.data.materials, bpy.data.metaballs):
        for item in list(data):
            if item.users == 0:
                data.remove(item)


def make_material(name, base, accent, glow):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = base
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    links = mat.node_tree.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = base
    bsdf.inputs["Metallic"].default_value = 0.78
    bsdf.inputs["Roughness"].default_value = 0.34
    noise = nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = 24.0
    noise.inputs["Detail"].default_value = 3.2
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.12
    bump.inputs["Distance"].default_value = 0.012
    links.new(noise.outputs["Fac"], bump.inputs["Height"])
    links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    if glow > 0.0:
        em = nodes.new("ShaderNodeEmission")
        em.inputs["Color"].default_value = accent
        em.inputs["Strength"].default_value = 1.2 + 2.8 * glow
        mix = nodes.new("ShaderNodeMixShader")
        mix.inputs[0].default_value = 0.10 + glow * 0.10
        links.new(bsdf.outputs["BSDF"], mix.inputs[1])
        links.new(em.outputs["Emission"], mix.inputs[2])
        out = nodes.get("Material Output")
        for link in list(out.inputs["Surface"].links):
            links.remove(link)
        links.new(mix.outputs[0], out.inputs["Surface"])
    return mat


def classify(center):
    x, y, z = center
    side = "R" if x < 0 else "L"
    if z > 0.70 and abs(x) < 0.25:
        return "Helm"
    if y > 0.27 and -0.85 < z < 0.62:
        return "Cape"
    if x < -0.43 and y < -0.08 and z < 0.60:
        return "Sword"
    if x > 0.42 and y < -0.05 and z < 0.62:
        return "Shield"
    if z < -0.70 and abs(x) > 0.04:
        return "Boot_" + side
    if z < -0.08 and abs(x) < 0.31:
        return "Greave_" + side
    if z > 0.38 and abs(x) > 0.22 and abs(x) < 0.48:
        return "Shoulder_" + side
    if z > -0.02 and abs(x) > 0.25 and abs(x) < 0.48:
        return "Gauntlet_" + side
    return "Cuirass"


def build_parts(source_obj):
    world_vertices = [source_obj.matrix_world @ v.co for v in source_obj.data.vertices]
    groups = {}
    for poly in source_obj.data.polygons:
        center = sum((world_vertices[i] for i in poly.vertices), Vector()) / len(poly.vertices)
        groups.setdefault(classify(center), []).append(poly)
    parts = {}
    for name, faces in groups.items():
        used = sorted({index for face in faces for index in face.vertices})
        mapping = {old: new for new, old in enumerate(used)}
        mesh = bpy.data.meshes.new("Source_" + name)
        mesh.from_pydata([world_vertices[i] for i in used], [], [[mapping[i] for i in f.vertices] for f in faces])
        mesh.update()
        ob = bpy.data.objects.new("Source_" + name, mesh)
        bpy.context.collection.objects.link(ob)
        for p in mesh.polygons:
            p.use_smooth = True
        parts[name] = ob
        ob.hide_render = True
        ob.hide_viewport = True
    return parts


def create_weapon(name, tier_mat, kind):
    made = []
    grip_x, grip_z = -0.48, 0.14
    bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=0.025, depth=0.34, location=(grip_x, -0.03, grip_z))
    handle = bpy.context.object
    handle.name = name + "_Handle"
    made.append(handle)
    if kind == "Axe":
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(grip_x + 0.12, -0.02, grip_z + 0.18))
        head = bpy.context.object
        head.name = name + "_Head"
        head.scale = (0.16, 0.045, 0.13)
        made.append(head)
    else:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=0.10, location=(grip_x, -0.03, grip_z + 0.22))
        head = bpy.context.object
        head.name = name + "_Head"
        head.scale.y = 0.72
        made.append(head)
    bpy.ops.object.select_all(action="DESELECT")
    for ob in made:
        ob.select_set(True)
        ob.data.materials.clear()
        ob.data.materials.append(tier_mat)
    bpy.context.view_layer.objects.active = made[0]
    bpy.ops.object.join()
    joined = bpy.context.object
    joined.name = name
    joined.data.name = name + "_Mesh"
    return joined


def build_base(name, female=False):
    meta = bpy.data.metaballs.new(name + "_Sculpt")
    meta.resolution = 0.008
    meta.render_resolution = 0.006
    meta.threshold = 0.58
    obj = bpy.data.objects.new(name + "_Body", meta)
    bpy.context.collection.objects.link(obj)
    sx = 0.82 if female else 1.0
    sy = 0.90 if female else 1.0
    elements = [
        ((0, 0, 0.92), (0.19 * sx, 0.12 * sy, 0.20)),
        ((0, 0, 1.20), (0.22 * sx, 0.13 * sy, 0.30)),
        ((0, 0, 1.40), (0.23 * sx, 0.12 * sy, 0.16)),
        ((0, 0, 1.53), (0.075, 0.075, 0.10)),
        ((0, 0, 1.68), (0.105, 0.105, 0.17)),
    ]
    for side in (-1, 1):
        shoulder = side * 0.22 * sx
        elements += [
            ((shoulder, 0, 1.39), (0.14 * sx, 0.12, 0.14)),
            ((side * 0.42 * sx, 0, 1.38), (0.22, 0.075, 0.085)),
            ((side * 0.70 * sx, 0, 1.37), (0.20, 0.065, 0.070)),
            ((side * 0.91 * sx, -0.005, 1.36), (0.13, 0.065, 0.060)),
            ((side * 0.15 * sx, 0, 0.67), (0.14 * sx, 0.12, 0.30)),
            ((side * 0.15 * sx, 0, 0.34), (0.095 * sx, 0.09, 0.27)),
            ((side * 0.15 * sx, -0.025, 0.07), (0.10, 0.18, 0.07)),
        ]
        for finger in range(4):
            elements.append(((side * (0.98 + 0.035 * finger) * sx, -0.01, 1.33 - 0.022 * finger), (0.055, 0.028, 0.018)))
        elements.append(((side * 0.96 * sx, -0.055, 1.38), (0.045, 0.025, 0.025)))
    elements += [
        ((0, -0.105, 1.645), (0.027, 0.040, 0.060)),
        ((0, -0.055, 1.585), (0.075, 0.075, 0.072)),
    ]
    for side in (-1, 1):
        shoulder = side * 0.22 * sx
        elements += [
            ((side * 0.105 * sx, 0.010, 0.91), (0.10 * sx, 0.10, 0.13)),
            ((side * 0.105 * sx, 0.060, 0.84), (0.105 * sx, 0.105, 0.12)),
            ((side * 0.15 * sx, -0.045, 1.05), (0.055 * sx, 0.065, 0.10)),
            ((side * 0.15 * sx, -0.035, 1.17), (0.055 * sx, 0.070, 0.10)),
            ((side * 0.11 * sx, -0.085, 1.38), (0.12 * sx, 0.060, 0.105)),
            ((side * 0.13 * sx, 0.055, 1.43), (0.105 * sx, 0.090, 0.10)),
            ((shoulder, 0.035, 1.405), (0.135 * sx, 0.12, 0.14)),
            ((side * 0.40 * sx, -0.020, 1.38), (0.145, 0.068, 0.083)),
            ((side * 0.40 * sx, 0.055, 1.375), (0.14, 0.068, 0.075)),
            ((side * 0.68 * sx, -0.018, 1.37), (0.13, 0.058, 0.070)),
            ((side * 0.68 * sx, 0.045, 1.37), (0.115, 0.058, 0.064)),
            ((side * 0.15 * sx, -0.060, 0.69), (0.075 * sx, 0.070, 0.18)),
            ((side * 0.15 * sx, 0.065, 0.68), (0.074 * sx, 0.075, 0.18)),
            ((side * 0.15 * sx, -0.066, 0.47), (0.065 * sx, 0.042, 0.068)),
            ((side * 0.15 * sx, 0.030, 0.31), (0.090 * sx, 0.095, 0.18)),
            ((side * 0.15 * sx, -0.050, 0.31), (0.058 * sx, 0.066, 0.16)),
            ((side * 0.15 * sx, 0.005, 0.13), (0.062 * sx, 0.062, 0.085)),
        ]
        for toe in range(5):
            toe_x = side * (0.108 + toe * 0.021) * sx
            elements.append(((toe_x, -0.215 + toe * 0.012, 0.043), (0.034, 0.070 - toe * 0.008, 0.028)))
    for pos, scale in elements:
        e = meta.elements.new()
        e.type = "ELLIPSOID"
        e.co = pos
        e.radius = 1.0
        e.size_x, e.size_y, e.size_z = scale
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.convert(target="MESH")
    body = bpy.context.object
    body.name = name
    for poly in body.data.polygons:
        poly.use_smooth = True
    return body


def make_curve_detail(name, material, paths, bevel_depth):
    curve_data = bpy.data.curves.new(name + "Curves", "CURVE")
    curve_data.dimensions = "3D"
    curve_data.resolution_u = 12
    curve_data.bevel_depth = bevel_depth
    curve_data.bevel_resolution = 3
    curve_data.materials.append(material)
    for coordinates in paths:
        spline = curve_data.splines.new("BEZIER")
        spline.bezier_points.add(len(coordinates) - 1)
        for index, coordinate in enumerate(coordinates):
            point = spline.bezier_points[index]
            point.co = coordinate
            point.handle_left_type = "AUTO"
            point.handle_right_type = "AUTO"
            point.radius = max(0.12, 1.0 - index * 0.18)
    detail = bpy.data.objects.new(name, curve_data)
    bpy.context.collection.objects.link(detail)
    bpy.ops.object.select_all(action="DESELECT")
    detail.select_set(True)
    bpy.context.view_layer.objects.active = detail
    bpy.ops.object.convert(target="MESH")
    return bpy.context.object


def add_base_details(body, female=False):
    hair_material = bpy.data.materials["M_Base_DarkHair"]
    eye_material = bpy.data.materials["M_Base_Eyes"]
    iris_material = bpy.data.materials["M_Base_Iris"]
    hair_paths = []
    for side in (-1, 1):
        for strand in range(18):
            t = strand / 17.0
            x = side * (0.018 + 0.090 * t)
            y = -0.065 + 0.155 * t
            length = 0.38 + 0.15 * ((strand * 7) % 9) / 8.0
            hair_paths.append([
                (x * 0.55, y * 0.45, 1.805),
                (x, y, 1.785),
                (side * (0.12 + 0.045 * math.sin(strand)), y + 0.055, 1.68 - length * 0.45),
                (side * (0.15 + 0.045 * math.sin(strand * 1.7)), y + 0.085, max(1.18, 1.68 - length)),
            ])
    if not female:
        for strand in range(13):
            x = -0.070 + strand * 0.0117
            hair_paths.append([
                (x, -0.085, 1.625),
                (x * 0.90, -0.118, 1.565),
                (x * 0.75, -0.120, 1.485),
                (x * 0.65, -0.105, 1.435 + 0.018 * (strand % 3)),
            ])
    hair = make_curve_detail("BaseHairAndBeard", hair_material, hair_paths, 0.0085)

    details = [hair]
    for side in (-1, 1):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=1.0, location=(side * 0.038, -0.092, 1.696))
        eye = bpy.context.object
        eye.name = "BaseEye"
        eye.scale = (0.022, 0.013, 0.012)
        eye.data.materials.append(eye_material)
        for poly in eye.data.polygons:
            poly.use_smooth = True
        details.append(eye)

        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=1.0, location=(side * 0.038, -0.105, 1.696))
        iris = bpy.context.object
        iris.name = "BaseIris"
        iris.scale = (0.008, 0.005, 0.008)
        iris.data.materials.append(iris_material)
        for poly in iris.data.polygons:
            poly.use_smooth = True
        details.append(iris)

    brow_paths = [
        [(-0.075, -0.094, 1.722), (-0.042, -0.115, 1.726), (-0.018, -0.108, 1.720)],
        [(0.018, -0.108, 1.720), (0.042, -0.115, 1.726), (0.075, -0.094, 1.722)],
    ]
    details.append(make_curve_detail("BaseEyebrows", hair_material, brow_paths, 0.006))

    bpy.ops.object.select_all(action="DESELECT")
    body.select_set(True)
    for detail in details:
        detail.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.join()
    return body


def add_base_cloth(body, cloth_material):
    vertices = []
    faces = []
    count = 64
    rings = ((0.170, 0.112, 0.935), (0.202, 0.132, 0.865), (0.238, 0.154, 0.605))
    for ring, (radius_x, radius_y, base_z) in enumerate(rings):
        for i in range(count):
            angle = (i / count) * math.tau
            fold = 0.006 * math.sin(i * 0.67) + 0.003 * math.sin(i * 1.71)
            hem = 0.042 * math.sin(i * 0.47) + 0.018 * math.sin(i * 1.23) if ring == 2 else 0.0
            vertices.append((math.cos(angle) * (radius_x + fold), math.sin(angle) * (radius_y + fold), base_z + hem))
    for ring in range(len(rings) - 1):
        for i in range(count):
            nxt = (i + 1) % count
            a = ring * count + i
            b = ring * count + nxt
            c = (ring + 1) * count + nxt
            d = (ring + 1) * count + i
            faces.append((a, b, c, d))
    mesh = bpy.data.meshes.new("RaggedLoinclothMesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(cloth_material)
    cloth = bpy.data.objects.new("RaggedLoincloth", mesh)
    bpy.context.collection.objects.link(cloth)
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = body
    body.select_set(True)
    cloth.select_set(True)
    bpy.ops.object.join()
    return body


def rig_body(body, name, female=False):
    arm_data = bpy.data.armatures.new(name + "_Skeleton")
    arm = bpy.data.objects.new(name + "_Armature", arm_data)
    bpy.context.collection.objects.link(arm)
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bones = {
        "root": ((0, 0, 0.02), (0, 0, 0.90), None),
        "pelvis": ((0, 0, 0.86), (0, 0, 1.00), "root"),
        "spine_01": ((0, 0, 0.98), (0, 0, 1.12), "pelvis"),
        "spine_02": ((0, 0, 1.10), (0, 0, 1.27), "spine_01"),
        "spine_03": ((0, 0, 1.25), (0, 0, 1.43), "spine_02"),
        "neck_01": ((0, 0, 1.42), (0, 0, 1.59), "spine_03"),
        "head": ((0, 0, 1.55), (0, 0, 1.82), "neck_01"),
    }
    for suffix, side in (("l", 1), ("r", -1)):
        sx = side * (0.20 if female else 0.23)
        bones["clavicle_" + suffix] = ((0, 0, 1.40), (sx, 0, 1.40), "spine_03")
        bones["upperarm_" + suffix] = ((sx, 0, 1.40), (side * 0.52, 0, 1.38), "clavicle_" + suffix)
        bones["lowerarm_" + suffix] = ((side * 0.52, 0, 1.38), (side * 0.82, 0, 1.37), "upperarm_" + suffix)
        bones["hand_" + suffix] = ((side * 0.82, 0, 1.37), (side * 1.00, 0, 1.36), "lowerarm_" + suffix)
        bones["thigh_" + suffix] = ((side * 0.13, 0, 0.92), (side * 0.15, 0, 0.62), "pelvis")
        bones["calf_" + suffix] = ((side * 0.15, 0, 0.62), (side * 0.15, 0, 0.24), "thigh_" + suffix)
        bones["foot_" + suffix] = ((side * 0.15, 0, 0.24), (side * 0.15, -0.16, 0.07), "calf_" + suffix)
    edit_bones = {}
    for bone_name, (head, tail, parent_name) in bones.items():
        b = arm_data.edit_bones.new(bone_name)
        b.head, b.tail = head, tail
        edit_bones[bone_name] = b
    for bone_name, (_, _, parent_name) in bones.items():
        if parent_name:
            edit_bones[bone_name].parent = edit_bones[parent_name]
    bpy.ops.object.mode_set(mode="OBJECT")
    body_groups = {bone_name: body.vertex_groups.new(name=bone_name) for bone_name in bones}
    hair_material_index = body.data.materials.find("M_Base_DarkHair")
    hair_vertices = set()
    if hair_material_index >= 0:
        for polygon in body.data.polygons:
            if polygon.material_index == hair_material_index:
                hair_vertices.update(polygon.vertices)
    for vertex in body.data.vertices:
        x, y, z = vertex.co
        suffix = "l" if x > 0 else "r"
        if vertex.index in hair_vertices or z > 1.56:
            bone_name = "head"
        elif z > 1.43:
            bone_name = "neck_01"
        elif abs(x) > 0.84 and z > 1.18:
            bone_name = "hand_" + suffix
        elif abs(x) > 0.50 and z > 1.18:
            bone_name = "lowerarm_" + suffix
        elif abs(x) > 0.24 and z > 1.18:
            bone_name = "upperarm_" + suffix
        elif z < 0.25 and abs(x) > 0.04:
            bone_name = "foot_" + suffix
        elif z < 0.62 and abs(x) > 0.04:
            bone_name = "calf_" + suffix
        elif z < 0.92 and abs(x) > 0.04:
            bone_name = "thigh_" + suffix
        elif z > 1.25:
            bone_name = "spine_03"
        elif z > 1.10:
            bone_name = "spine_02"
        elif z > 0.98:
            bone_name = "spine_01"
        else:
            bone_name = "pelvis"
        body_groups[bone_name].add([vertex.index], 1.0, "REPLACE")
    body.parent = arm
    modifier = body.modifiers.new("BaseCharacterArmature", "ARMATURE")
    modifier.object = arm
    return arm


def export_object(ob, filename, armature=None):
    bpy.ops.object.select_all(action="DESELECT")
    ob.select_set(True)
    if armature:
        armature.select_set(True)
    bpy.context.view_layer.objects.active = armature or ob
    object_types = {"MESH", "ARMATURE"} if armature else {"MESH"}
    bpy.ops.export_scene.fbx(filepath=str(filename), use_selection=True, object_types=object_types, add_leaf_bones=False, bake_anim=False, path_mode="COPY", apply_scale_options="FBX_SCALE_ALL")
    bpy.ops.object.select_all(action="DESELECT")


def main():
    reset_scene()
    bpy.ops.import_scene.fbx(filepath=str(SOURCE), use_anim=False)
    source_obj = max((o for o in bpy.context.scene.objects if o.type == "MESH"), key=lambda item: len(item.data.vertices))
    source_obj.name = "Set_Common_Reference"
    parts = build_parts(source_obj)
    materials = {tier: make_material("M_Warrior_" + tier, base, accent, glow) for tier, (base, accent, glow) in TIERS.items()}
    for source_part in parts.values():
        source_part.data.materials.append(materials["Grey"])

    for tier, mat in materials.items():
        for name, source_part in parts.items():
            ob = source_part.copy()
            ob.data = source_part.data
            ob.name = "SM_Warrior_" + tier + "_" + name
            ob.hide_render = False
            ob.hide_viewport = False
            bpy.context.collection.objects.link(ob)
            ob.material_slots[0].link = "OBJECT"
            ob.material_slots[0].material = mat
            export_object(ob, FBX / (ob.name + ".fbx"))
            ob.hide_render = True
            ob.hide_viewport = True
        for kind in ("Axe", "Mace"):
            weapon = create_weapon("SM_Warrior_" + tier + "_" + kind, mat, kind)
            export_object(weapon, FBX / (weapon.name + ".fbx"))
            weapon.hide_render = True
            weapon.hide_viewport = True

    body_material = bpy.data.materials.new("M_Base_ScarredSkin")
    body_material.diffuse_color = (0.34, 0.20, 0.16, 1)
    body_material.use_nodes = True
    skin = body_material.node_tree.nodes.get("Principled BSDF")
    skin.inputs["Base Color"].default_value = (0.28, 0.15, 0.12, 1)
    skin.inputs["Metallic"].default_value = 0.0
    skin.inputs["Roughness"].default_value = 0.56
    skin.inputs["Subsurface Weight"].default_value = 0.12
    skin_noise = body_material.node_tree.nodes.new("ShaderNodeTexNoise")
    skin_noise.inputs["Scale"].default_value = 5.0
    skin_noise.inputs["Detail"].default_value = 3.0
    skin_ramp = body_material.node_tree.nodes.new("ShaderNodeValToRGB")
    skin_ramp.color_ramp.elements[0].color = (0.16, 0.075, 0.055, 1)
    skin_ramp.color_ramp.elements[1].color = (0.40, 0.23, 0.18, 1)
    body_material.node_tree.links.new(skin_noise.outputs["Fac"], skin_ramp.inputs["Fac"])
    body_material.node_tree.links.new(skin_ramp.outputs["Color"], skin.inputs["Base Color"])
    pore_noise = body_material.node_tree.nodes.new("ShaderNodeTexNoise")
    pore_noise.inputs["Scale"].default_value = 92.0
    pore_noise.inputs["Detail"].default_value = 2.0
    skin_bump = body_material.node_tree.nodes.new("ShaderNodeBump")
    skin_bump.inputs["Strength"].default_value = 0.10
    skin_bump.inputs["Distance"].default_value = 0.006
    body_material.node_tree.links.new(pore_noise.outputs["Fac"], skin_bump.inputs["Height"])
    body_material.node_tree.links.new(skin_bump.outputs["Normal"], skin.inputs["Normal"])

    hair_material = bpy.data.materials.new("M_Base_DarkHair")
    hair_material.diffuse_color = (0.018, 0.012, 0.010, 1)
    hair_material.use_nodes = True
    hair_bsdf = hair_material.node_tree.nodes.get("Principled BSDF")
    hair_bsdf.inputs["Base Color"].default_value = hair_material.diffuse_color
    hair_bsdf.inputs["Roughness"].default_value = 0.38
    hair_bsdf.inputs["Metallic"].default_value = 0.02

    eye_material = bpy.data.materials.new("M_Base_Eyes")
    eye_material.diffuse_color = (0.30, 0.20, 0.15, 1)
    eye_material.use_nodes = True
    eye_material.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = eye_material.diffuse_color
    eye_material.node_tree.nodes.get("Principled BSDF").inputs["Roughness"].default_value = 0.22

    iris_material = bpy.data.materials.new("M_Base_Iris")
    iris_material.diffuse_color = (0.035, 0.014, 0.008, 1)
    iris_material.use_nodes = True
    iris_material.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = iris_material.diffuse_color
    iris_material.node_tree.nodes.get("Principled BSDF").inputs["Roughness"].default_value = 0.24

    base_objects = []
    for name, female in (("SK_BaseWarrior_Male", False), ("SK_BaseWarrior_Female", True)):
        body = build_base(name, female)
        body.data.materials.append(body_material)
        add_base_details(body, female)
        cloth_mat = bpy.data.materials.new("M_Base_RaggedLinen")
        cloth_mat.diffuse_color = (0.10, 0.075, 0.055, 1)
        cloth_mat.use_nodes = True
        cloth_mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = cloth_mat.diffuse_color
        cloth_mat.node_tree.nodes.get("Principled BSDF").inputs["Roughness"].default_value = 0.84
        add_base_cloth(body, cloth_mat)
        armature = rig_body(body, name, "Female" in name)
        export_object(body, FBX / (name + ".fbx"), armature)
        base_objects.append(body)

    source_obj.data.materials.clear()
    source_obj.data.materials.append(materials["Grey"])
    source_obj.hide_render = True
    source_obj.hide_viewport = True
    showcase = source_obj.copy()
    showcase.hide_render = False
    showcase.hide_viewport = False
    showcase.data = source_obj.data.copy()
    showcase.name = "Common_Set_Complete_Showcase"
    bpy.context.collection.objects.link(showcase)
    for index, tier in enumerate(TIERS):
        clone = showcase.copy()
        clone.data = showcase.data
        clone.name = "Preview_Set_" + tier
        clone.hide_render = False
        clone.hide_viewport = False
        bpy.context.collection.objects.link(clone)
        clone.location.x = (index + 1) * 240.0
        clone.material_slots[0].link = "OBJECT"
        clone.material_slots[0].material = materials[tier]
    base_objects[0].location.x = -2.4
    base_objects[1].location.x = -4.8

    manifest = {
        "skeleton_attachment_names": {"helm": "head", "chest": "spine_03", "cape": "spine_03", "weapon": "hand_r", "shield": "hand_l", "shoulders": ["clavicle_l", "clavicle_r"], "gauntlets": ["hand_l", "hand_r"], "greaves": ["calf_l", "calf_r"], "boots": ["foot_l", "foot_r"]},
        "vfx_anchors": {
            "Blue_Frost": [{"bone": "head", "offset_cm": [0, 0, 18]}, {"bone": "clavicle_l", "offset_cm": [0, 0, 8]}, {"bone": "clavicle_r", "offset_cm": [0, 0, 8]}, {"bone": "hand_r", "offset_cm": [0, 0, 12]}],
            "Purple_BlackSmoke": [{"bone": "spine_03", "offset_cm": [0, -12, 0]}, {"bone": "clavicle_l", "offset_cm": [0, 0, 10]}, {"bone": "clavicle_r", "offset_cm": [0, 0, 10]}],
            "Gold_Fire": [{"bone": "spine_03", "offset_cm": [0, 0, 14]}, {"bone": "hand_r", "offset_cm": [0, 0, 20]}, {"bone": "clavicle_l", "offset_cm": [0, 0, 12]}, {"bone": "clavicle_r", "offset_cm": [0, 0, 12]}]
        }
    }
    (OUT / "VFX_Anchors.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")

    bpy.context.scene.render.engine = "BLENDER_WORKBENCH"
    bpy.context.scene.display.shading.light = "STUDIO"
    bpy.context.scene.display.shading.color_type = "MATERIAL"
    bpy.context.scene.render.resolution_x = 1600
    bpy.context.scene.render.resolution_y = 900
    bpy.context.scene.render.resolution_percentage = 100
    bpy.context.scene.render.image_settings.file_format = "PNG"
    bpy.context.scene.world.color = (0.02, 0.025, 0.03)
    cam_data = bpy.data.cameras.new("ShowcaseCamera")
    cam = bpy.data.objects.new("ShowcaseCamera", cam_data)
    bpy.context.collection.objects.link(cam)
    cam.location = (3.6, -17.0, 4.2)
    cam.rotation_euler = (Vector((3.6, 0, 0.8)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = 22.0
    bpy.context.scene.camera = cam
    bpy.context.scene.render.filepath = str(OUT / "ModularWarrior_Showcase.png")
    bpy.ops.render.render(write_still=True)
    closeup_hidden = []
    for ob in bpy.context.scene.objects:
        if ob.name == "Common_Set_Complete_Showcase" or ob.name.startswith("Preview_Set_"):
            closeup_hidden.append((ob, ob.hide_render))
            ob.hide_render = True
    closeup_data = bpy.data.cameras.new("BaseWarriorsCloseupCamera")
    closeup_camera = bpy.data.objects.new("BaseWarriorsCloseupCamera", closeup_data)
    bpy.context.collection.objects.link(closeup_camera)
    closeup_camera.location = (-3.6, -5.0, 2.15)
    closeup_camera.rotation_euler = (Vector((-3.6, 0, 0.90)) - closeup_camera.location).to_track_quat("-Z", "Y").to_euler()
    closeup_data.type = "ORTHO"
    closeup_data.ortho_scale = 5.2
    bpy.context.scene.camera = closeup_camera
    bpy.context.scene.render.filepath = str(OUT / "BaseWarriors_Closeup.png")
    bpy.ops.render.render(write_still=True)
    for ob, was_hidden in closeup_hidden:
        ob.hide_render = was_hidden
    bpy.context.scene.camera = cam
    bpy.context.scene.render.filepath = str(OUT / "ModularWarrior_Showcase.png")
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "ModularWarrior_Showcase.blend"), compress=True)


if __name__ == "__main__":
    main()
