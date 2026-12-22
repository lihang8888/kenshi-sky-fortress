"""Build dedicated player vehicles from installed vanilla data; never write game data/saves.

Binary reader/writer: deps/kenshi-modkit (MIT; see UPSTREAM.json).
Usage: python build/build_vehicle_records.py [--check]
"""
from pathlib import Path
import copy
import hashlib
import json
import math
import sys

ROOT = Path(__file__).resolve().parents[1]
GAME = Path(r"E:\steam\steamapps\common\Kenshi")
sys.path.insert(0, str(ROOT / "deps/kenshi-modkit"))
import kenshimod as km

BUILD_CATEGORY = "浮空载具".encode("utf-8")

CATALOG = [
    ("100005-FloatingBaseMovementLab.mod", "巨型浮空基地", "sky_fortress"),
]
FACILITIES = [
    ("100007-FloatingBaseMovementLab.mod", "舷梯绞盘台", "gangway_winch"),
    ("100009-FloatingBaseMovementLab.mod", "舰载轮机动力舱", "power_core"),
    ("100012-FloatingBaseMovementLab.mod", "舰载主电容阵列", "battery_bay"),
    ("100014-FloatingBaseMovementLab.mod", "舰载储水抽水站", "water_pump"),
]
def mount_quat(dx, dz):
    """Compute Kenshi instance quaternion (w, x, y, z) facing world XZ vector (dx, dz).

    Vanilla Kenshi wall lights & turret nodes face local -X at identity (1, 0, 0, 0).
    """
    angle = math.atan2(dz, -dx)
    return (math.cos(angle * 0.5), 0.0, math.sin(angle * 0.5), 0.0)


def quat_mul(a, b):
    w1, x1, y1, z1 = a
    w2, x2, y2, z2 = b
    return (
        w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2,
        w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2,
        w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
        w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2,
    )


def mount_quat_pitched(dx, dz, pitch_down_deg=0.0):
    """Face world XZ (dx, dz) and tilt local -X downward by pitch_down_deg around local +Z."""
    q_yaw = mount_quat(dx, dz)
    if abs(pitch_down_deg) < 1e-6:
        return q_yaw
    p = math.radians(pitch_down_deg)
    q_pitch = (math.cos(p * 0.5), 0.0, 0.0, math.sin(p * 0.5))
    return quat_mul(q_yaw, q_pitch)


def rotate_vec_y(q, v):
    w, x, y, z = q
    vx, vy, vz = v
    tx = 2.0 * (y * vz - z * vy)
    ty = 2.0 * (z * vx - x * vz)
    tz = 2.0 * (x * vy - y * vx)
    return (vx + w * tx + y * tz - z * ty, vy + w * ty + z * tx - x * tz, vz + w * tz + x * ty - y * tx)


LIGHT_NODE_REF = b"5333-gamedata.base"
TURRET_NODE_REF = b"2998-gamedata.base"
# Hull Tier 1 belly bevel drops 24u vertically across 32u inward (53.13 deg down from horizontal)
BELLY_PITCH_DEG = math.degrees(math.atan2(32.0, 24.0))
LOWER_LIGHT_PITCH_DEG = 45.0

# 20 lower-hull/sloped-belly downward searchlight mount nodes (unreachable by crew, within 10m engine navmesh reach)
# + 22 edge-flush walkable turret mount nodes (18 main deck + 4 lower stern platform, including corners)
SKY_FORTRESS_MOUNT_SPECS = [
    # --- Main Hull Sloped Belly Light Mounts (16 @ Y=-50, pitched 53.13 deg downward flush with Tier 1 belly) ---
    ("sky_light_corner_bow_port",   LIGHT_NODE_REF, (-505.0, -50.0,  605.0), (-1.0,  1.0), BELLY_PITCH_DEG),
    ("sky_light_corner_bow_stbd",   LIGHT_NODE_REF, ( 505.0, -50.0,  605.0), ( 1.0,  1.0), BELLY_PITCH_DEG),
    ("sky_light_corner_stern_port", LIGHT_NODE_REF, (-505.0, -50.0, -605.0), (-1.0, -1.0), BELLY_PITCH_DEG),
    ("sky_light_corner_stern_stbd", LIGHT_NODE_REF, ( 505.0, -50.0, -605.0), ( 1.0, -1.0), BELLY_PITCH_DEG),
    ("sky_light_bow_0",             LIGHT_NODE_REF, (-260.0, -50.0,  626.0), ( 0.0,  1.0), BELLY_PITCH_DEG),
    ("sky_light_bow_1",             LIGHT_NODE_REF, (   0.0, -50.0,  626.0), ( 0.0,  1.0), BELLY_PITCH_DEG),
    ("sky_light_bow_2",             LIGHT_NODE_REF, ( 260.0, -50.0,  626.0), ( 0.0,  1.0), BELLY_PITCH_DEG),
    ("sky_light_port_0",            LIGHT_NODE_REF, (-526.0, -50.0, -340.0), (-1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_port_1",            LIGHT_NODE_REF, (-526.0, -50.0,    0.0), (-1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_port_2",            LIGHT_NODE_REF, (-526.0, -50.0,  340.0), (-1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_stbd_0",            LIGHT_NODE_REF, ( 526.0, -50.0, -340.0), ( 1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_stbd_1",            LIGHT_NODE_REF, ( 526.0, -50.0,    0.0), ( 1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_stbd_2",            LIGHT_NODE_REF, ( 526.0, -50.0,  340.0), ( 1.0,  0.0), BELLY_PITCH_DEG),
    ("sky_light_stern_0",           LIGHT_NODE_REF, (-200.0, -50.0, -626.0), ( 0.0, -1.0), BELLY_PITCH_DEG),
    ("sky_light_stern_1",           LIGHT_NODE_REF, (   0.0, -50.0, -626.0), ( 0.0, -1.0), BELLY_PITCH_DEG),
    ("sky_light_stern_2",           LIGHT_NODE_REF, ( 200.0, -50.0, -626.0), ( 0.0, -1.0), BELLY_PITCH_DEG),
    # --- Lower Stern Platform Underside Light Mounts (4 @ Y=-58, pitched 45 deg downward) ---
    ("sky_light_lower_corner_port", LIGHT_NODE_REF, (-414.0, -58.0, -804.0), (-1.0, -1.0), LOWER_LIGHT_PITCH_DEG),
    ("sky_light_lower_corner_stbd", LIGHT_NODE_REF, ( 414.0, -58.0, -804.0), ( 1.0, -1.0), LOWER_LIGHT_PITCH_DEG),
    ("sky_light_lower_aft_port",    LIGHT_NODE_REF, (-160.0, -58.0, -806.0), ( 0.0, -1.0), LOWER_LIGHT_PITCH_DEG),
    ("sky_light_lower_aft_stbd",    LIGHT_NODE_REF, ( 160.0, -58.0, -806.0), ( 0.0, -1.0), LOWER_LIGHT_PITCH_DEG),
    # --- Main Deck Edge-Flush Turret Mounts (18: clear downward arc + walkable gunner space inside) ---
    ("sky_turret_corner_bow_port",  TURRET_NODE_REF, (-516.0,  14.5,  616.0), (-1.0,  1.0), 0.0),
    ("sky_turret_corner_bow_stbd",  TURRET_NODE_REF, ( 516.0,  14.5,  616.0), ( 1.0,  1.0), 0.0),
    ("sky_turret_corner_stern_port",TURRET_NODE_REF, (-532.0,  14.5, -594.0), (-1.0, -1.0), 0.0),
    ("sky_turret_corner_stern_stbd",TURRET_NODE_REF, ( 532.0,  14.5, -594.0), ( 1.0, -1.0), 0.0),
    ("sky_turret_bow_0",            TURRET_NODE_REF, (-240.0,  14.5,  637.0), ( 0.0,  1.0), 0.0),
    ("sky_turret_bow_1",            TURRET_NODE_REF, (   0.0,  14.5,  637.0), ( 0.0,  1.0), 0.0),
    ("sky_turret_bow_2",            TURRET_NODE_REF, ( 240.0,  14.5,  637.0), ( 0.0,  1.0), 0.0),
    ("sky_turret_port_0",           TURRET_NODE_REF, (-537.0,  14.5, -450.0), (-1.0,  0.0), 0.0),
    ("sky_turret_port_1",           TURRET_NODE_REF, (-537.0,  14.5, -150.0), (-1.0,  0.0), 0.0),
    ("sky_turret_port_2",           TURRET_NODE_REF, (-537.0,  14.5,  150.0), (-1.0,  0.0), 0.0),
    ("sky_turret_port_3",           TURRET_NODE_REF, (-537.0,  14.5,  450.0), (-1.0,  0.0), 0.0),
    ("sky_turret_stbd_0",           TURRET_NODE_REF, ( 537.0,  14.5, -450.0), ( 1.0,  0.0), 0.0),
    ("sky_turret_stbd_1",           TURRET_NODE_REF, ( 537.0,  14.5, -150.0), ( 1.0,  0.0), 0.0),
    ("sky_turret_stbd_2",           TURRET_NODE_REF, ( 537.0,  14.5,  150.0), ( 1.0,  0.0), 0.0),
    ("sky_turret_stbd_3",           TURRET_NODE_REF, ( 537.0,  14.5,  450.0), ( 1.0,  0.0), 0.0),
    ("sky_turret_stern_0",          TURRET_NODE_REF, (-180.0,  16.0, -598.0), ( 0.0, -1.0), 0.0),
    ("sky_turret_stern_1",          TURRET_NODE_REF, (   0.0,  16.0, -598.0), ( 0.0, -1.0), 0.0),
    ("sky_turret_stern_2",          TURRET_NODE_REF, ( 180.0,  16.0, -598.0), ( 0.0, -1.0), 0.0),
    # --- Lower Stern Platform Edge-Flush Turret Mounts (4: 2 aft corner vertices + 2 aft edge) ---
    ("sky_turret_lower_corner_port",TURRET_NODE_REF, (-414.0, -48.0, -804.0), (-1.0, -1.0), 0.0),
    ("sky_turret_lower_corner_stbd",TURRET_NODE_REF, ( 414.0, -48.0, -804.0), ( 1.0, -1.0), 0.0),
    ("sky_turret_lower_aft_port",   TURRET_NODE_REF, (-160.0, -48.0, -808.0), ( 0.0, -1.0), 0.0),
    ("sky_turret_lower_aft_stbd",   TURRET_NODE_REF, ( 160.0, -48.0, -808.0), ( 0.0, -1.0), 0.0),
]

SKY_FORTRESS_MOUNT_NODES = [
    (name.encode("ascii"), ref_sid, pos, mount_quat_pitched(dx, dz, pitch_deg), [])
    for name, ref_sid, pos, (dx, dz), pitch_deg in SKY_FORTRESS_MOUNT_SPECS
]

CUSTOM_SPECS = {
    "sky_fortress": {
        "part_id": "100006-FloatingBaseMovementLab.mod",
        "part_name": b"SkyFortress_Part",
        "mesh": b".\\data\\buildings\\SkyFortress\\SkyFortress.mesh",
        "col": b".\\data\\buildings\\SkyFortress\\SkyFortress_1000x1200_COL.xml",
        "rel_mesh": "buildings/SkyFortress/SkyFortress.mesh",
        "rel_col": "buildings/SkyFortress/SkyFortress_1000x1200_COL.xml",
        "extra_parts": [
            {
                "part_id": "100017-FloatingBaseMovementLab.mod",
                "part_name": b"SkyFortressLowerGallery_Part",
                "mesh": b".\\data\\buildings\\SkyFortress\\FBSkyLowerGallery.mesh",
                "col": b".\\data\\buildings\\SkyFortress\\FBSkyLowerGallery_COL.xml",
                "rel_mesh": "buildings/SkyFortress/FBSkyLowerGallery.mesh",
                "rel_col": "buildings/SkyFortress/FBSkyLowerGallery_COL.xml",
                "affects_footprint": 0,
                "above_ground": 1,
                "material_id": b"716-gamedata.base",
            }
        ],
        "affects_footprint": 0,
        "above_ground": 1,
        "creates_town": 1,
        "build_materials": 10,
        "has_interior": True,
        "height": 40.0,
        "max_slope": 85.0,
        "v_tol": 250.0,
        "usage_nodes": SKY_FORTRESS_MOUNT_NODES,
        "desc": "超大型纯平浮空基地（80m×96m，含船尾悬伸工程平台、双侧红框通道舷梯、20个外舷探照灯挂点与22个甲板炮台挂点，建造自动抬高至占地最高地形上方2米）。悬停空中后接管飞艇自由航行、系泊或收放舷梯。",
    },
    "gangway_winch": {
        "part_id": "100008-FloatingBaseMovementLab.mod",
        "part_name": b"GangwayWinch_Part",
        "mesh": b".\\data\\buildings\\SkyFortress\\FBSkyWinchPad.mesh",
        "col": b".\\data\\buildings\\SkyFortress\\FBSkyWinchPad_COL.xml",
        "rel_mesh": "buildings/SkyFortress/FBSkyWinchPad.mesh",
        "rel_col": "buildings/SkyFortress/FBSkyWinchPad_COL.xml",
        "material_id": b"716-gamedata.base",
        "affects_footprint": 0,
        "above_ground": 0,
        "creates_town": 0,
        "build_materials": 2,
        "has_interior": False,
        "height": 76.0,
        "max_slope": 85.0,
        "v_tol": 250.0,
        "usage_nodes": [],
        "desc": "浮空基地专用舷梯绞盘台（地上箭头朝外）。建在甲板边缘或气囊任意位置，选中此设施点击左下角【放下舷梯／收回舷梯】即可就地展开 54° 伸缩舷梯并自动桥接甲板通道。",
    },
    "power_core": {
        "base_template": b"1978-gamedata.base",
        "part_id": "100010-FloatingBaseMovementLab.mod",
        "part_name": b"SkyPowerCore_Part",
        "mesh": b".\\data\\buildings\\SkyFortress\\FBSkyPowerCore.mesh",
        "col": b".\\data\\buildings\\SkyFortress\\FBSkyPowerCore_COL.xml",
        "rel_mesh": "buildings/SkyFortress/FBSkyPowerCore.mesh",
        "rel_col": "buildings/SkyFortress/FBSkyPowerCore_COL.xml",
        "material_id": b"716-gamedata.base",
        "func_id": "100011-FloatingBaseMovementLab.mod",
        "func_base": b"1970-gamedata.base",
        "func_name": b"SkyPowerCore_Func",
        "consumes": [(b"1514-gamedata.base", 500, 100, 0)],
        "prod_mult": 0.0125,
        "affects_footprint": 0,
        "above_ground": 0,
        "creates_town": 0,
        "exterior_furniture": 1,
        "interior_furniture": 1,
        "build_materials": 6,
        "desirability": 0,
        "power_output": 5000,
        "power_capacity": 0,
        "storage_size": (40, 40),
        "has_interior": False,
        "height": 24.0,
        "max_slope": 85.0,
        "v_tol": 250.0,
        "usage_nodes": [
            (b"powercore_node0", b"1183-gamedata.base", (0.0, 0.5, 38.0), (0.0, 0.0, 1.0, 0.0), []),
            (b"powercore_node1", b"1183-gamedata.base", (-44.0, 0.5, 12.0), (0.7071067811865476, 0.0, 0.7071067811865475, 0.0), []),
        ],
        "desc": "浮空基地专用甲板嵌入式轮机动力舱段（500燃料大容量，持续输出5000电力）。前端为燃料加注操作台，周围为透视格栅动力井，运转时内部飞轮、活塞联动并升起热蒸汽。",
    },
    "battery_bay": {
        "base_template": b"1855-gamedata.base",
        "part_id": "100013-FloatingBaseMovementLab.mod",
        "part_name": b"SkyBatteryBay_Part",
        "mesh": b".\\data\\buildings\\SkyFortress\\FBSkyBatteryBay.mesh",
        "col": b".\\data\\buildings\\SkyFortress\\FBSkyBatteryBay_COL.xml",
        "rel_mesh": "buildings/SkyFortress/FBSkyBatteryBay.mesh",
        "rel_col": "buildings/SkyFortress/FBSkyBatteryBay_COL.xml",
        "material_id": b"716-gamedata.base",
        "reuse_func": b"43926-rebirth.mod",
        "affects_footprint": 0,
        "above_ground": 0,
        "creates_town": 0,
        "exterior_furniture": 1,
        "interior_furniture": 1,
        "build_materials": 6,
        "desirability": 0,
        "power_output": 4000,
        "power_capacity": 12000,
        "has_interior": False,
        "height": 18.0,
        "max_slope": 85.0,
        "v_tol": 250.0,
        "usage_nodes": [],
        "desc": "浮空基地专用甲板高密度电容舱段（储电12000、输出4000，无需人物操作）。配电控制柜与大面积格栅井面一体成型，透过格栅可见底部泛出幽蓝光芒的阵列电容器。",
    },
    "water_pump": {
        "base_template": b"97583-Newwworld.mod",
        "part_id": "100015-FloatingBaseMovementLab.mod",
        "part_name": b"SkyWaterPump_Part",
        "mesh": b".\\data\\buildings\\SkyFortress\\FBSkyWaterPump.mesh",
        "col": b".\\data\\buildings\\SkyFortress\\FBSkyWaterPump_COL.xml",
        "rel_mesh": "buildings/SkyFortress/FBSkyWaterPump.mesh",
        "rel_col": "buildings/SkyFortress/FBSkyWaterPump_COL.xml",
        "material_id": b"100018-FloatingBaseMovementLab.mod",
        "func_id": "100016-FloatingBaseMovementLab.mod",
        "func_base": b"97856-rebirth.mod",
        "func_name": b"SkyWaterPump_Func",
        "produces": [(b"1914-gamedata.base", 1000, 0, 0)],
        "prod_mult": 192.0,
        "affects_footprint": 0,
        "above_ground": 0,
        "creates_town": 0,
        "exterior_furniture": 1,
        "interior_furniture": 1,
        "build_materials": 6,
        "desirability": 0,
        "power_output": 0,
        "power_capacity": 0,
        "storage_size": (30, 30),
        "has_interior": False,
        "height": 22.0,
        "max_slope": 85.0,
        "v_tol": 250.0,
        "usage_nodes": [
            (b"waterpump_node0", b"1183-gamedata.base", (0.0, 0.5, 36.0), (0.0, 0.0, 1.0, 0.0), []),
            (b"waterpump_node1", b"1183-gamedata.base", (-42.0, 0.5, 10.0), (0.7071067811865476, 0.0, 0.7071067811865475, 0.0), []),
        ],
        "desc": "浮空基地专用全封闭重型储水抽水舱（1000储水量，带栓接圆方检修人孔盖板）。航行自动集雨，系泊停驻时自动放下抽水软管从地表或水域补满。",
    },
}


def overlay(base, patch):
    out = copy.deepcopy(base)
    for section, _, _ in km.SECOES:
        fields = dict(out[section])
        fields.update(patch[section])
        out[section] = list(fields.items())
    cats = {key: dict((row[0], row) for row in rows) for key, rows in out["extra"]}
    for key, rows in patch["extra"]:
        cats.setdefault(key, {}).update((row[0], row) for row in rows)
    out["extra"] = [(key, list(rows.values())) for key, rows in cats.items()]
    if patch["instances"]:
        instances = {row[0]: row for row in out["instances"]}
        instances.update((row[0], row) for row in patch["instances"])
        out["instances"] = list(instances.values())
    return out


def set_field(record, section, key, value):
    fields = dict(record[section]); fields[key.encode()] = value
    record[section] = list(fields.items())


def build():
    merged, sources = {}, {}
    for filename in ["gamedata.base", "Newwworld.mod", "rebirth.mod"]:
        path = GAME / "data" / filename
        raw = path.read_bytes(); data = km.desserializar(raw)
        assert km.serializar(data) == raw, filename
        sources[filename] = hashlib.sha256(raw).hexdigest()
        for record in data["records"]:
            sid = record["strid"]
            merged[sid] = overlay(merged[sid], record) if sid in merged else copy.deepcopy(record)

    def make_part(part_id, part_name, mesh, col, affects_footprint, above_ground, material_id=b"716-gamedata.base"):
        part = copy.deepcopy(merged[b"5218-TwoStorey.mod"])
        assert part["typecode"] == 29
        part.update(strid=part_id, name=part_name, id=0, instance_count=0, mod_data_type=16)
        for key in ["is door", "is for position marker", "is stairs", "is unwalkable roof", "passable"]:
            set_field(part, "bool", key, 0)
        set_field(part, "bool", "above ground", above_ground)
        set_field(part, "bool", "affects footprint", affects_footprint)
        for key in ["footprint vertical", "offset X", "offset Y", "offset Z"]:
            set_field(part, "float", key, 0.0)
        set_field(part, "filename", "phs or mesh", mesh)
        set_field(part, "filename", "xml collision", col)
        set_field(part, "filename", "destroyed mesh", b"")
        set_field(part, "filename", "destroyed collision", b"")
        part["extra"] = [(b"material", [(material_id, 0, 0, 0)])]
        return part

    # Custom FCS Material record (typecode=44): DirtPLates-RUSTY riveted tank steel for WaterPump
    plate_dif = GAME / "data/newland/Assets/Buildings/DirtPLates-RUSTY_DIF.dds"
    plate_nml = GAME / "data/newland/Assets/Buildings/DirtPLates-RUSTY_NML.dds"
    assert plate_dif.is_file() and plate_nml.is_file(), "Missing DirtPLates-RUSTY textures"
    plate_mat = copy.deepcopy(merged[b"716-gamedata.base"])
    assert plate_mat["typecode"] == 44
    plate_mat.update(
        strid=b"100018-FloatingBaseMovementLab.mod",
        name=b"SkyRustPlate_Mat",
        id=0,
        instance_count=0,
        mod_data_type=16,
    )
    set_field(plate_mat, "filename", "texture map", b".\\data\\newland\\Assets\\Buildings\\DirtPLates-RUSTY_DIF.dds")
    set_field(plate_mat, "filename", "normal map", b".\\data\\newland\\Assets\\Buildings\\DirtPLates-RUSTY_NML.dds")
    set_field(plate_mat, "float", "tile X", 0.35)
    set_field(plate_mat, "float", "tile Y", 0.35)
    set_field(plate_mat, "float", "specular mult", 0.4)

    records = [plate_mat]
    for sid, name, source in CATALOG + FACILITIES:
        spec = CUSTOM_SPECS[source]
        part_id = spec["part_id"].encode()
        records.append(make_part(part_id, spec["part_name"], spec["mesh"], spec["col"],
                                 spec["affects_footprint"], spec["above_ground"],
                                 spec.get("material_id", b"716-gamedata.base")))
        part_rows = [(part_id, 0, 100, 0)]
        for ep in spec.get("extra_parts", []):
            ep_id = ep["part_id"].encode()
            records.append(make_part(ep_id, ep["part_name"], ep["mesh"], ep["col"],
                                     ep["affects_footprint"], ep["above_ground"],
                                     ep.get("material_id", b"716-gamedata.base")))
            part_rows.append((ep_id, 0, 100, 0))

        base_id = spec.get("base_template", b"5229-TwoStorey.mod")
        rec = copy.deepcopy(merged[base_id])
        assert rec["typecode"] == 0
        rec.update(strid=sid.encode(), name=name.encode(), id=0, instance_count=0, mod_data_type=16)
        for key in ["is feature", "is gateway", "links together", "match slope"]:
            set_field(rec, "bool", key, 0)
        set_field(rec, "bool", "creates player town", spec.get("creates_town", 1))
        if "exterior_furniture" in spec:
            set_field(rec, "bool", "is exterior furniture", spec["exterior_furniture"])
        if "interior_furniture" in spec:
            set_field(rec, "bool", "is interior furniture", spec["interior_furniture"])
        if "desirability" in spec:
            set_field(rec, "long", "desirability", spec["desirability"])
        rec["instances"] = list(spec.get("usage_nodes", []))
        rec["instance_count"] = len(rec["instances"])
        set_field(rec, "float", "scale", 1.0)
        set_field(rec, "float", "building height", spec["height"])
        set_field(rec, "float", "max slope", spec["max_slope"])
        set_field(rec, "float", "vertical position tolerance", spec["v_tol"])
        set_field(rec, "long", "build materials", spec.get("build_materials", 10))
        set_field(rec, "long", "path mode", 3)
        if "power_output" in spec:
            set_field(rec, "long", "power output", spec["power_output"])
        if "power_capacity" in spec:
            set_field(rec, "long", "power capacity", spec["power_capacity"])
        if "storage_size" in spec:
            sw, sh = spec["storage_size"]
            set_field(rec, "long", "storage size width", sw)
            set_field(rec, "long", "storage size height", sh)
        set_field(rec, "string", "building category", BUILD_CATEGORY)
        set_field(rec, "string", "building group", b"")
        set_field(rec, "string", "Description", spec["desc"].encode())
        set_field(rec, "filename", "distant mesh", b"")

        extra_rows = [(b"parts", part_rows)]
        if "func_id" in spec:
            func_id = spec["func_id"].encode()
            func = copy.deepcopy(merged[spec["func_base"]])
            assert func["typecode"] == 62
            func.update(strid=func_id, name=spec["func_name"], id=0, instance_count=0, mod_data_type=16)
            if "prod_mult" in spec:
                set_field(func, "float", "production mult", spec["prod_mult"])
            func_extra = [(k, rows) for k, rows in func["extra"] if k not in (b"consumes", b"produces")]
            if "consumes" in spec:
                func_extra.append((b"consumes", spec["consumes"]))
            if "produces" in spec:
                func_extra.append((b"produces", spec["produces"]))
            func["extra"] = func_extra
            records.append(func)
            extra_rows.append((b"functionality", [(func_id, 0, 0, 0)]))
        elif "reuse_func" in spec:
            extra_rows.append((b"functionality", [(spec["reuse_func"], 0, 0, 0)]))
        if spec.get("has_interior", True):
            extra_rows.append((b"interior", [(b"1789-gamedata.base", 0, 100, 0)]))
        for k, rows in rec["extra"]:
            if k == b"sounds":
                extra_rows.append((k, rows))
        rec["extra"] = extra_rows
        records.append(rec)

    # Minimal additive patches to both vanilla starting research records.
    # Existing learned tech uses these enable-lists; no save or game-start edits.
    for sid in [b"5359-gamedata.base", b"46044-rebirth.mod"]:
        original = merged[sid]
        rec = {key: [] for key, _, _ in km.SECOES}
        rec.update(instance_count=0, typecode=21, id=0, name=original["name"],
                   strid=sid, mod_data_type=17, instances=[],
                   extra=[(b"enable buildings", [(row[0].encode(), 0, 0, 0) for row in CATALOG + FACILITIES])])
        records.append(rec)
    mod = dict(filetype=16, mod_version=1, author=b"Sky Fortress / Floating Base Project",
               description=b"Drivable Sky Fortress mobile base (80x96m deck, 42 light/turret mounts, ship facilities, live crew navigation). Requires RE_Kenshi 0.3.5 (Steam Kenshi 1.0.65 x64).",
               dependencies=b"gamedata.base,Newwworld.mod,rebirth.mod", references=b"",
               unknown=5007294, records=records, tail=b"")
    blob = km.serializar(mod)
    assert km.serializar(km.desserializar(blob)) == blob
    assert len({r["strid"] for r in records}) == len(records) == 16
    known = set(merged) | {r["strid"] for r in records}
    by_sid = {r["strid"]: r for r in records}
    for sid, _, source in CATALOG + FACILITIES:
        record = by_sid[sid.encode()]
        spec = CUSTOM_SPECS[source]
        expected_parts = [(spec["part_id"].encode(), 0, 100, 0)] + [
            (ep["part_id"].encode(), 0, 100, 0) for ep in spec.get("extra_parts", [])
        ]
        assert dict(record["extra"])[b"parts"] == expected_parts
        assert dict(record["float"])[b"scale"] == 1.0
        assert dict(record["string"])[b"building category"] == BUILD_CATEGORY
        assert (ROOT / "mod/FloatingBaseMovementLab" / spec["rel_mesh"]).is_file()
        assert (ROOT / "mod/FloatingBaseMovementLab" / spec["rel_col"]).is_file()
        for ep in spec.get("extra_parts", []):
            assert (ROOT / "mod/FloatingBaseMovementLab" / ep["rel_mesh"]).is_file()
            assert (ROOT / "mod/FloatingBaseMovementLab" / ep["rel_col"]).is_file()
    for record in records:
        for _, refs in record["extra"]:
            assert all(row[0] in known for row in refs), refs
        for inst in record["instances"]:
            assert inst[1] in known, inst

    # Self-verify all 42 SkyFortress mount nodes (20 light + 22 turret)
    assert len(SKY_FORTRESS_MOUNT_SPECS) == 42
    assert len({row[0] for row in SKY_FORTRESS_MOUNT_SPECS}) == 42
    light_count = sum(1 for row in SKY_FORTRESS_MOUNT_SPECS if row[1] == LIGHT_NODE_REF)
    turret_count = sum(1 for row in SKY_FORTRESS_MOUNT_SPECS if row[1] == TURRET_NODE_REF)
    assert light_count == 20 and turret_count == 22
    for name, ref_sid, pos, (dx, dz), pitch_deg in SKY_FORTRESS_MOUNT_SPECS:
        q = mount_quat_pitched(dx, dz, pitch_deg)
        assert abs(sum(c * c for c in q) - 1.0) < 1e-6, name
        dlen = math.hypot(dx, dz)
        ux, uz = dx / dlen, dz / dlen
        fx, fy, fz = rotate_vec_y(q, (-1.0, 0.0, 0.0))
        x, y, z = pos
        if ref_sid == TURRET_NODE_REF:
            assert abs(pitch_deg) < 1e-6
            assert abs(fy) < 1e-6 and (fx * ux + fz * uz) > 0.9999, (name, (fx, fy, fz), (dx, dz))
            # Gunner station sits ~12u behind the edge-flush turret strictly inside walkable navmesh
            gx = x - 12.0 * ux
            gz = z - 12.0 * uz
            if y < 0.0:
                assert abs(gx) <= 408.0 and -798.0 <= gz <= -660.0, (name, gx, gz)
            else:
                assert abs(gx) <= 526.0 and -588.0 <= gz <= 626.0 and (abs(gx) + gz) <= 1122.0, (name, gx, gz)
                # Keep clear of twin stern companionway portals (x=+-335) and mast (-518,-562)
                assert math.hypot(gx - (-518.0), gz - (-562.0)) >= 20.0, (name, gx, gz)
        else:
            cp, sp = math.cos(math.radians(pitch_deg)), math.sin(math.radians(pitch_deg))
            assert abs(fy - (-sp)) < 1e-5 and abs(fx - ux * cp) < 1e-5 and abs(fz - uz * cp) < 1e-5, (name, (fx, fy, fz))
            up = rotate_vec_y(q, (0.0, 1.0, 0.0))
            assert up[1] > 0.4, (name, up)
            # Searchlight internal beam cone (~20 deg below local -X) must aim strongly downward + outward
            bx, by, bz = rotate_vec_y(q, (-0.93969, -0.34202, 0.0))
            assert by < -0.85 and (bx * ux + bz * uz) > 0.10, (name, (bx, by, bz))
            # Verify 3D distance to nearest walkable deck edge is well within engine 100u (10m) navmesh reach
            if abs(y - (-58.0)) < 1e-3:
                dx_edge = max(0.0, abs(x) - 420.0)
                dz_edge = max(0.0, -810.0 - z, z - (-646.0))
                dy_edge = max(0.0, -48.0 - y)
                dist3d = math.sqrt(dx_edge * dx_edge + dz_edge * dz_edge + dy_edge * dy_edge)
            else:
                dx_edge = max(0.0, abs(x) - 538.0)
                dz_edge = max(0.0, -600.0 - z, z - 638.0)
                d_chamfer = max(0.0, (abs(x) + z - 1134.0) / math.sqrt(2.0))
                d_xz = max(math.hypot(dx_edge, dz_edge), d_chamfer)
                dy_edge = 13.0 - y
                dist3d = math.sqrt(d_xz * d_xz + dy_edge * dy_edge)
            assert dist3d < 75.0, (name, dist3d)
    header = '// Generated by build/build_vehicle_records.py; do not edit IDs independently.\n#pragma once\n#include <string>\nnamespace VehicleCatalog {\ninline bool Drivable(const std::string& id) { return '
    header += ' || '.join('id=="' + row[0] + '"' for row in CATALOG) + '; }\n'
    header += 'inline bool GangwayWinch(const std::string& id) { return id=="100007-FloatingBaseMovementLab.mod"; }\n'
    header += 'inline bool PowerCore(const std::string& id) { return id=="100009-FloatingBaseMovementLab.mod"; }\n'
    header += 'inline bool BatteryBay(const std::string& id) { return id=="100012-FloatingBaseMovementLab.mod"; }\n'
    header += 'inline bool WaterPump(const std::string& id) { return id=="100014-FloatingBaseMovementLab.mod"; }\n'
    header += 'inline bool ShipFacility(const std::string& id) { return '
    header += ' || '.join('id=="' + row[0] + '"' for row in FACILITIES) + '; }\n}\n'
    outputs = {
        ROOT / "mod/FloatingBaseMovementLab/FloatingBaseMovementLab.mod": blob,
        ROOT / "src/VehicleCatalog.h": header.encode(),
        ROOT / "build/vehicle-records.json": (json.dumps(dict(sources=sources, records=CATALOG + FACILITIES,
            sha256=hashlib.sha256(blob).hexdigest()), ensure_ascii=False, indent=2) + "\n").encode(),
    }
    for path, data in outputs.items():
        if "--check" in sys.argv:
            assert path.read_bytes() == data, f"Outdated generated file: {path}"
        else:
            path.write_bytes(data)
    for filename, digest in sources.items():
        assert hashlib.sha256((GAME / "data" / filename).read_bytes()).hexdigest() == digest
    print("PASS: SkyFortress + 4 ship facilities (category=浮空载具), test vehicles removed,")
    print("      resolved asset records, deterministic binary roundtrip, matching C++ ID catalog, immutable vanilla data.")


if __name__ == "__main__":
    build()
