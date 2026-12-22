"""Generate minimal FreeBuildTestMod container (.mod + RE_Kenshi.json + settings.ini).

Runtime logic lives in FreeBuildTest.dll so all vanilla + third-party mod buildings
and localization patches are patched dynamically in memory without static load-order conflicts.
Usage: python build/build_free_build_mod.py [--check]
"""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
MOD_DIR = ROOT / "mod" / "FreeBuildTestMod"
sys.path.insert(0, str(ROOT / "deps/kenshi-modkit"))
import kenshimod as km

SETTINGS_INI = """\ufeff# FreeBuildTestMod 运行时测试配置（改完重启游戏生效）
# 全部建筑自动解锁到初始科技（老存档可直接造，取消勾选本 Mod 不永久污染科技存档）
UnlockAllBuildings=1
# 自动解锁全部科技等级（默认解锁至 Tech Level 6 及以上，取消勾选本 Mod 不污染存档）
UnlockAllTechLevels=1
# 自动直接完成原版与全部第三方 Mod 的所有科研/蓝图/武器护甲/配方/升级解锁
UnlockAllResearch=1
# 全部科研项目所需科技等级/书本/金钱/时间归零
ZeroResearchCost=1
# 全部可建造建筑材料需求归零（仍保留人物走过去敲锤子的施工阶段，用于测试施工可达性）
ZeroBuildMaterials=1
# 无材料施工速度倍率（默认 5.0 约等效火把柱，1x 速度约 2~3 秒敲完，3x 约 1 秒；范围 0.1~50.0）
BuildSpeedMult=5.0
# 输出加载日志到 mods/FreeBuildTestMod/free-build-test.log
LogEnabled=1
""".replace("\r\n", "\n")

RE_KENSHI_JSON = '{\n  "Plugins": ["FreeBuildTest.dll"]\n}\n'


def build():
    MOD_DIR.mkdir(parents=True, exist_ok=True)
    mod = dict(
        filetype=16,
        mod_version=1,
        author=b"Floating Base project",
        description=(
            "测试辅助 Mod：自动将原版、所有已加载第三方 Mod 及本项目的全部科技、蓝图、武器护甲配方、建筑升级、建筑科技需求与建造材料全部解锁归零，"
            "同时保留约 2~3 秒人物敲锤建造过程（由 FreeBuildTest.dll 在数据合并后动态生效，兼容全部汉化与加载顺序）。"
        ).encode("utf-8"),
        dependencies=b"gamedata.base",
        references=b"",
        unknown=5007294,
        records=[],
        tail=b"",
    )
    mod_bytes = km.serializar(mod)
    assert km.serializar(km.desserializar(mod_bytes)) == mod_bytes

    outputs = {
        MOD_DIR / "FreeBuildTestMod.mod": mod_bytes,
        MOD_DIR / "RE_Kenshi.json": RE_KENSHI_JSON.encode("utf-8"),
        MOD_DIR / "settings.ini": SETTINGS_INI.encode("utf-8"),
    }
    for path, data in outputs.items():
        if "--check" in sys.argv:
            assert path.read_bytes() == data, f"Outdated generated file: {path}"
        else:
            path.write_bytes(data)
    print("PASS: FreeBuildTestMod container (.mod + RE_Kenshi.json + settings.ini) ready.")


if __name__ == "__main__":
    build()
