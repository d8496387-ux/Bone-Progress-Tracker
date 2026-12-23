"""Curated Geometry Dash 2.2 object and trigger ID reference.

This is a deliberately small, source-attributed subset, not a claim that every
object ID has been classified. Unknown IDs are always preserved. Gameplay
safety is determined primarily by the documented No Touch property (121), not
by guessing from an ID range.
"""

GAME_VERSION = "2.2091"

# IDs verified against the GD Info Explorer object catalogue.
# Common movement portals, pads and orbs that Potato must never remove.
GAMEPLAY_ESSENTIAL_IDS = frozenset({
    10, 11, 12, 13, 35, 36, 45, 46, 47, 67, 84, 99, 101, 111, 140, 141,
})

# Small, explicitly verified sample of common collision/gameplay objects.
# This is not an exhaustive hitbox database; the optimizer never assumes an
# unknown ID is decoration and still uses property 121 as the primary signal.
HITBOX_OBJECT_NAMES = {
    1: "Standard block family sample",
    8: "Black gradient spike",
    9: "Non-colorable spike hazard",
    10: "Blue gravity portal",
    11: "Yellow gravity portal",
    12: "Cube portal",
    13: "Ship portal",
    35: "Yellow jump pad",
    36: "Yellow jump orb",
    45: "Orange mirror portal",
    46: "Blue mirror portal",
    47: "Ball portal",
    67: "Blue gravity pad",
    84: "Blue gravity orb",
    99: "Green size portal",
    101: "Pink size portal",
    111: "UFO portal",
    140: "Pink jump pad",
    141: "Pink jump orb",
}
KNOWN_HITBOX_OBJECT_IDS = frozenset(HITBOX_OBJECT_NAMES)

# Trigger IDs whose records must be preserved as gameplay/level logic.
COLOR_TRIGGER_IDS = frozenset({899})
ALPHA_TRIGGER_IDS = frozenset({1007})
PULSE_TRIGGER_IDS = frozenset({1006})
MOVE_TRIGGER_IDS = frozenset({901})
ROTATE_TRIGGER_IDS = frozenset({1346})
PARTICLE_CREATOR_IDS = frozenset({2065})

# 2.2 shader/effect trigger IDs verified against the 2.2091 client switch and
# the GD Info Explorer catalogue. Note the corrected names/IDs: 2905 is Shock
# Wave; 2910 is Chromatic Aberration; 2911 is Chromatic Glitch; 2912 Pixelate;
# 2913 Lens Circle; 2914 Radial Blur; 2915 Motion Blur; 2916 Bulge; 2917 Pinch;
# 2919 Grayscale; 2920 Sepia; 2921 Invert; 2922 Hue; 2924 Split Screen.
SHADER_TRIGGER_NAMES = {
    2904: "Shader",
    2905: "Shock Wave",
    2907: "Shock Line",
    2909: "Glitch",
    2910: "Chromatic Aberration",
    2911: "Chromatic Glitch",
    2912: "Pixelate",
    2913: "Lens Circle",
    2914: "Radial Blur",
    2915: "Motion Blur",
    2916: "Bulge",
    2917: "Pinch",
    2919: "Grayscale",
    2920: "Sepia",
    2921: "Invert Color",
    2922: "Hue",
    2923: "Edit Color Shader",
    2924: "Split Screen",
}
SHADER_TRIGGER_IDS = frozenset(SHADER_TRIGGER_NAMES)

# The custom particle emitter object is ID 2065. Other IDs in the 2xxx range
# include ordinary decoration/animation frames and are not blanket-deleted.
PARTICLE_OBJECT_IDS = frozenset({2065})
PARTICLE_OBJECT_NAMES = {2065: "Custom Particles"}

# Properties documented by the 2.2 level-string reference.
PROP_OBJECT_ID = "1"
PROP_X = "2"
PROP_Y = "3"
PROP_DURATION = "10"
PROP_TOUCH_TRIGGERED = "11"
PROP_LEGACY_COLOR_CHANNEL = "19"
PROP_MAIN_COLOR_CHANNEL = "21"
PROP_SECONDARY_COLOR_CHANNEL = "22"
PROP_TARGET_COLOR_ID = "23"
PROP_OPACITY = "35"
PROP_PULSE_FADE_IN = "45"
PROP_PULSE_HOLD = "46"
PROP_PULSE_FADE_OUT = "47"
PROP_COPIED_COLOR_ID = "50"
PROP_TARGET_GROUP = "51"
PROP_PULSE_TARGET_TYPE = "52"
PROP_GROUPS = "57"
PROP_SPAWN_TRIGGERED = "62"
PROP_DONT_FADE = "64"
PROP_DONT_ENTER = "67"
PROP_DISABLE_GLOW = "96"
PROP_CUSTOM_ROTATION_SPEED = "97"
PROP_LINKED_GROUP = "108"
PROP_NO_EFFECTS = "116"
PROP_NO_TOUCH = "121"
PROP_SCALE = "32"
PROP_Z_LAYER = "24"
PROP_GROUP_PARENT = "34"

# Explicitly-known background-related triggers. These are not removed by the
# optimizer; keep_custom_backgrounds documents that background scenery is
# excluded from generic decoration density pruning where identified.
BACKGROUND_TRIGGER_IDS = frozenset({29, 30, 900, 915})

# Source notes used by README and future maintainers.
ID_CATALOGUE_SOURCE = "https://flowvix.github.io/gd-info-explorer/ids"
LEVEL_STRING_SOURCE = "https://github.com/gd-programming/gd.docs/blob/main/docs/resources/client/level-components/level-string.md"
CLIENT_22091_SOURCE = "https://gd.tcbot.pro/2.2091/win/GeometryDash.exe/broma/fn/SetupShaderEffectPopup%3A%3Ainit"
