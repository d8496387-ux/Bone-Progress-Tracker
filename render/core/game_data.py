"""Curated Geometry Dash 2.2 object and trigger ID reference.

This is a source-attributed subset, not a claim that every object ID or 2.2
property has been mapped. Unknown IDs and unknown properties are preserved.
"""

GAME_VERSION = "2.2091"

# Common movement portals, pads and orbs that optimization must never remove.
GAMEPLAY_ESSENTIAL_IDS = frozenset({
    10, 11, 12, 13, 35, 36, 45, 46, 47, 67, 84, 99, 101, 111, 140, 141,
})

# Explicitly verified sample of collision/gameplay objects. This is not an
# exhaustive hitbox catalogue; property 121 (No Touch) remains the primary
# safety gate and unknown IDs are never inferred to be decoration.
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

# Standard trigger IDs.
COLOR_TRIGGER_IDS = frozenset({899})
ALPHA_TRIGGER_IDS = frozenset({1007})
PULSE_TRIGGER_IDS = frozenset({1006})
MOVE_TRIGGER_IDS = frozenset({901})
ROTATE_TRIGGER_IDS = frozenset({1346})
SPAWN_TRIGGER_IDS = frozenset({1268})
PARTICLE_CREATOR_IDS = frozenset({2065})

# Geometry Dash 2.2 Area trigger IDs. 3006-3010 are the five live effects.
# 3011 is Edit Area Move (an editor/configuration trigger), not Area Tint.
# The other Edit Area triggers are retained here for classification only.
AREA_TRIGGER_NAMES = {
    3006: "Area Move",
    3007: "Area Rotate",
    3008: "Area Scale",
    3009: "Area Fade",
    3010: "Area Tint",
}
AREA_TRIGGER_IDS = frozenset(AREA_TRIGGER_NAMES)
EDIT_AREA_TRIGGER_NAMES = {
    3011: "Edit Area Move",
    3012: "Edit Area Rotate",
    3013: "Edit Area Scale",
    3014: "Edit Area Fade",
    3015: "Edit Area Tint",
}
EDIT_AREA_TRIGGER_IDS = frozenset(EDIT_AREA_TRIGGER_NAMES)

# Text is object 914, with its content stored as Base64 in property 31.
TEXT_OBJECT_IDS = frozenset({914})

# 2.2 shader/effect trigger IDs verified against the client switch and the
# community object catalogue. This catalogue is curated, not exhaustive.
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

# The custom particle emitter is ID 2065. Other 2xxx IDs are not blanket-deleted.
PARTICLE_OBJECT_IDS = frozenset({2065})
PARTICLE_OBJECT_NAMES = {2065: "Custom Particles"}

# Properties documented by the 2.2 level-string reference.
PROP_OBJECT_ID = "1"
PROP_X = "2"
PROP_Y = "3"
PROP_DURATION = "10"
PROP_TOUCH_TRIGGERED = "11"
PROP_BLENDING = "17"              # Color Trigger's Blending checkbox
PROP_LEGACY_COLOR_CHANNEL = "19"
PROP_MAIN_COLOR_CHANNEL = "21"
PROP_SECONDARY_COLOR_CHANNEL = "22"
PROP_TARGET_COLOR_ID = "23"
PROP_Z_LAYER = "24"
PROP_TEXT = "31"                   # Base64 text payload for object 914
PROP_SCALE = "32"
PROP_SINGLE_GROUP_ID = "33"
PROP_GROUP_PARENT = "34"
PROP_OPACITY = "35"
PROP_COPIED_COLOR_ID = "50"
PROP_TARGET_GROUP = "51"
PROP_GROUPS = "57"
PROP_SPAWN_TRIGGERED = "62"
PROP_SPAWN_DELAY = "63"
PROP_DONT_FADE = "64"
PROP_DONT_ENTER = "67"
PROP_SECONDARY_GROUP_ID = "71"
PROP_MULTI_TRIGGER = "87"
PROP_DISABLE_GLOW = "96"
PROP_CUSTOM_ROTATION_SPEED = "97"
PROP_LINKED_GROUP = "108"
PROP_NO_EFFECTS = "116"
PROP_NO_TOUCH = "121"

# Area triggers use a target group and a center reference. The docs list a
# Length/radius control but the raw level-string key is not sufficiently
# documented to safely edit it here; this optimizer only removes provably
# identical redundant Area trigger records and never rewrites unknown fields.
AREA_TARGET_GROUP_PROPERTY = PROP_TARGET_GROUP
AREA_CENTER_GROUP_PROPERTY = PROP_SECONDARY_GROUP_ID

# Only these trigger classes are accepted inside a spawn loop that is being
# treated as decorative. Unknown/logic triggers cause the whole chain to stay.
DECORATIVE_TRIGGER_IDS = frozenset({
    *COLOR_TRIGGER_IDS,
    *ALPHA_TRIGGER_IDS,
    *PULSE_TRIGGER_IDS,
    *MOVE_TRIGGER_IDS,
    *ROTATE_TRIGGER_IDS,
    *SPAWN_TRIGGER_IDS,
    *AREA_TRIGGER_IDS,
})

BACKGROUND_TRIGGER_IDS = frozenset({29, 30, 900, 915})

# Source notes for maintainers/documentation.
ID_CATALOGUE_SOURCE = "https://flowvix.github.io/gd-info-explorer/ids"
LEVEL_STRING_SOURCE = "https://github.com/Wyliemaster/gddocs/blob/master/docs/resources/client/level-components/level-string.md"
AREA_TRIGGER_SOURCE = "https://uhdanke.github.io/gd_docs/triggers/area/area_triggers"
SPAWN_TRIGGER_SOURCE = "https://uhdanke.github.io/gd_docs/triggers/spawn/spawn_trigger"
