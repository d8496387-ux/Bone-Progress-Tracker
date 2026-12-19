#!/usr/bin/env python3
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
manifest = json.loads((ROOT / "mod.json").read_text(encoding="utf-8"))
version = manifest.get("version", "")
if not re.fullmatch(r"v\d+\.\d+\.\d+(-(alpha|beta|prerelease)(\.\d+)?)?", version):
    raise SystemExit(f"Invalid Geode version: {version!r}")
if manifest.get("id") != "damian.render" or manifest.get("name") != "Render":
    raise SystemExit("Unexpected mod ID or display name")
if manifest.get("geode") != "6.1.0":
    raise SystemExit("Geode SDK version must be 6.1.0")
gd = manifest.get("gd", {})
if gd.get("android") != "2.2091" or gd.get("win") != "2.2091":
    raise SystemExit("Both Android and Windows must target Geometry Dash 2.2091")

cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
match = re.search(r"^project\(damian\.render VERSION (\d+\.\d+\.\d+)\)$", cmake, re.M)
base_version = version[1:].split("-", 1)[0]
if not match or match.group(1) != base_version:
    raise SystemExit(f"Version mismatch: mod.json={base_version}, CMake={match.group(1) if match else 'missing'}")
if not re.search(r"^[ \t]*target_link_libraries\(\$\{PROJECT_NAME\}[ \t]+user32\)[ \t]*$", cmake, re.M):
    raise SystemExit("Windows User32 link dependency is missing or has an unexpected CMake signature")

source_files = [p for p in (ROOT / "src").rglob("*") if p.suffix in {".cpp", ".hpp", ".h"}]
source = "\n".join(p.read_text(encoding="utf-8") for p in source_files)
code_keys = set(re.findall(r'getSettingValue<[^>]+>\(\s*"([^"]+)"', source))
settings = manifest.get("settings", {})
if set(settings) != code_keys:
    raise SystemExit(
        f"Setting key mismatch: manifest-only={sorted(set(settings)-code_keys)}, "
        f"code-only={sorted(code_keys-set(settings))}"
    )
draw_divide_setting = settings.get("draw-divide", {})
if draw_divide_setting.get("default") is not False:
    raise SystemExit("Draw Divide must remain disabled by default while suspended")
if "temporalmente suspendido" not in draw_divide_setting.get("description", "").lower():
    raise SystemExit("Geode setting must disclose that Draw Divide is temporarily suspended")
custom_hz_setting = settings.get("draw-divide-custom-hz", {})
if (custom_hz_setting.get("type") != "int" or custom_hz_setting.get("default") != 60
    or custom_hz_setting.get("min") != 20 or custom_hz_setting.get("max") != 1000):
    raise SystemExit("Custom sync target must be an integer in the 20-1000 FPS range")
if "Personalizado" not in settings.get("draw-divide-profile", {}).get("one-of", []):
    raise SystemExit("Custom profile is missing from sync options")

for key, item in settings.items():
    name, description = item.get("name"), item.get("description")
    if not isinstance(name, str) or not name.strip() or name != name.strip():
        raise SystemExit(f"Setting {key} has an invalid display name")
    if not isinstance(description, str) or not description.strip():
        raise SystemExit(f"Setting {key} has an empty description")
    name.encode("utf-8")
    description.encode("utf-8")
    kind, default = item.get("type"), item.get("default")
    if kind == "bool" and type(default) is not bool:
        raise SystemExit(f"Setting {key} default must be bool")
    if kind == "int" and type(default) is not int:
        raise SystemExit(f"Setting {key} default must be int")
    if kind == "float" and (isinstance(default, bool) or not isinstance(default, (int, float))):
        raise SystemExit(f"Setting {key} default must be numeric")
    if kind == "string" and not isinstance(default, str):
        raise SystemExit(f"Setting {key} default must be string")
    if "min" in item and default < item["min"]:
        raise SystemExit(f"Setting {key} default below min")
    if "max" in item and default > item["max"]:
        raise SystemExit(f"Setting {key} default above max")
    if "one-of" in item and default not in item["one-of"]:
        raise SystemExit(f"Setting {key} default is outside one-of")

capabilities_source = (ROOT / "src/renderer/RenderCapabilities.cpp").read_text(encoding="utf-8")
if not re.search(
    r"#if defined\(__ANDROID__\)\s+#include <GLES2/gl2\.h>",
    capabilities_source,
):
    raise SystemExit("GLES2 headers must be isolated to Android builds")
if "GlesCapabilities queryCurrentGlesCapabilities() {\n    return {};\n}" not in capabilities_source:
    raise SystemExit("Desktop builds must provide a GLES capability stub")
if "kGlesCapabilityProbeSupported" not in source or "kGlesCapabilityStatusText" not in source:
    raise SystemExit("Platform-specific GLES capability status is missing")
main_source = (ROOT / "src/main.cpp").read_text(encoding="utf-8")
if not re.search(
    r"#if defined\(__ANDROID__\)\s+if \(!g_glesCapabilities\.ready && now >= g_nextGlesProbe\)",
    main_source,
):
    raise SystemExit("GLES capability probing must be Android-only")

if "Mod::get()->getVersion().toVString()" not in source:
    raise SystemExit("HUD must read the loaded mod version from Geode metadata")

if "class $modify(RenderMenuItem, CCMenuItem)" in source:
    raise SystemExit("Unsafe global CCMenuItem hook detected")

director_start = main_source.find("class $modify(RenderDirector, CCDirector)")
director_end = main_source.find("class $modify(RenderPauseLayer, PauseLayer)")
if director_start < 0 or director_end <= director_start:
    raise SystemExit("RenderDirector Draw Divide hook is missing")
director_source = main_source[director_start:director_end]
if "void noteInput()" not in director_source or "CCDirector::noteInput();" not in director_source:
    raise SystemExit("Draw Divide must force a full draw for general Director input")
if "g_drawDividePacer.shouldRender(" in director_source:
    raise SystemExit("Suspended Draw Divide must not pace or omit native renders")
mobile_optimizations = (ROOT / "src/renderer/MobileRenderOptimizations.hpp").read_text(encoding="utf-8")
gate_start = mobile_optimizations.find("inline bool drawDivideMaySkip(")
gate_end = mobile_optimizations.find("\n}", gate_start)
if gate_start < 0 or gate_end < 0:
    raise SystemExit("Draw Divide safety gate is missing")
gate_source = mobile_optimizations[gate_start:gate_end]
if "return false;" not in gate_source:
    raise SystemExit("Draw Divide must remain fail-closed until its visual regression is fixed")
if "g_cachedDrawDivideEnabled = false;" not in main_source:
    raise SystemExit("Saved Draw Divide settings must be ignored while the feature is suspended")
if "listenForSettingChanges<std::string>" not in main_source or "listenForSettingChanges<std::int64_t>" not in main_source or "createQuickPopup(" not in main_source:
    raise SystemExit("Manual sync profiles and custom FPS must require confirmation")
if "refreshRate > 1000.f" not in main_source or "detected > 1000.0" not in main_source:
    raise SystemExit("Display refresh range must be 30-1000 Hz")
if any(token in source for token in ("ChangeDisplaySettingsEx", "ANativeWindow_setFrameRate", "setPreferredDisplayModeId")):
    raise SystemExit("Render must not change the physical display refresh mode")
planner_source = (ROOT / "src/renderer/DisplaySyncPlanner.hpp").read_text(encoding="utf-8")
if "class DisplaySyncPlanner" not in planner_source or "refreshAligned" not in planner_source or "g_displaySyncPlanner.update(" not in main_source:
    raise SystemExit("Pure display sync planning is missing")
if "scheduler->CCScheduler::update" in director_source or "this->calculateDeltaTime();" in director_source:
    raise SystemExit("Suspended Draw Divide must not manually advance the scheduler or Director clock")
if "if (!shouldRender)" in director_source or "shouldRender =" in director_source:
    raise SystemExit("Suspended Draw Divide must not contain a skipped-frame branch")
if "CCDirector::drawScene();" not in director_source:
    raise SystemExit("Suspended Draw Divide must use the native complete draw path")
interaction_start = main_source.find("void noteDrawDivideInteraction(")
interaction_end = main_source.find("#if defined(__ANDROID__)", interaction_start)
interaction_source = main_source[interaction_start:interaction_end]
if "g_forceFullDrawNext = true;" not in interaction_source:
    raise SystemExit("Draw Divide input must force the next complete frame")
if "#if defined(__ANDROID__)\n#include <Geode/cocos/platform/android/jni/JniHelper.h>" not in source:
    raise SystemExit("JNI headers must remain isolated to Android builds")
if "#elif defined(_WIN32)" not in source or "EnumDisplaySettingsW" not in source:
    raise SystemExit("Windows display adapter is missing")
if "GlobalMemoryStatusEx" not in source or "GetSystemInfo" not in source:
    raise SystemExit("Windows hardware detection is missing")
for doc in ("about.md", "changelog.md"):
    content = (ROOT / doc).read_text(encoding="utf-8")
    if version not in content:
        raise SystemExit(f"{doc} does not mention current version {version}")
    headings = re.findall(
        r"^##\s+(v\d+\.\d+\.\d+(?:-(?:alpha|beta|prerelease)(?:\.\d+)?)?)\b",
        content,
        re.M,
    )
    if not headings or headings[0] != version:
        first = headings[0] if headings else "none"
        raise SystemExit(f"{doc} latest version heading is {first}; expected {version}")

print(f"{version}")
print(f"Validated {len(settings)} settings; Android ARM64 + Windows x64 metadata and platform guards are consistent.", file=sys.stderr)
