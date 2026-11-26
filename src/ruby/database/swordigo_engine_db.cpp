// ============================================================================
// swordigo_engine_db.cpp — Comprehensive Swordigo Engine Knowledge Base
// ============================================================================

#include "swordigo_engine_db.h"
#include <algorithm>
#include <sstream>

namespace ruby::database {

SwordigoEngineDB& SwordigoEngineDB::instance() {
    static SwordigoEngineDB s_instance;
    return s_instance;
}

SwordigoEngineDB::SwordigoEngineDB() {
    init_enums();
    init_components();
    init_lua_apis();
}

void SwordigoEngineDB::init_enums() {
    // 1. DamageType
    {
        EnumMeta e;
        e.name = "DamageType";
        e.description = "Primary damage classification evaluated by entity armor and resistance attributes.";
        e.values = {
            { 0, "PHYSICAL", "Standard melee and projectile impacts (reduced by PhysicalResistance)." },
            { 1, "MAGIC", "Spell effects like Magic Bolt and dimensional magic (reduced by MagicResistance)." },
            { 2, "FIRE", "Fire breath, lava pools, and burning hazards." },
            { 3, "COLD", "Ice cavern hazards and chilling monster attacks." },
            { 4, "PURE", "True damage ignoring armor and defense barriers." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 2. SpecialDamageType
    {
        EnumMeta e;
        e.name = "SpecialDamageType";
        e.description = "Secondary status ailments and kinetic impulses applied alongside damage.";
        e.values = {
            { 0, "NONE", "Standard damage without extra status conditions." },
            { 1, "KNOCKBACK", "Applies high velocity impulse away from damage center." },
            { 2, "STUN", "Briefly disables monster AI and movement cycles." },
            { 3, "FREEZE", "Freezes target solid in a block of ice." },
            { 4, "BURN", "Damage-over-time burning effect." },
            { 5, "INSTANT_KILL", "Bypasses health pool to trigger immediate death animation." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 3. HEALTHTYPE
    {
        EnumMeta e;
        e.name = "HEALTHTYPE";
        e.description = "Faction and visual style of the entity's health bar overlay.";
        e.values = {
            { 0, "HEALTH_TYPE_ENEMY", "Hostile enemy (displays red health bar above entity when damaged)." },
            { 1, "HEALTH_TYPE_FRIENDLY", "Friendly NPC or pet (no aggressive target lock)." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 4. SpecialType (CollisionShapeComponent)
    {
        EnumMeta e;
        e.name = "SpecialType";
        e.description = "Special collision interaction behavior in Caver's collision pipeline.";
        e.values = {
            { 0, "SPECIAL_TYPE_NONE", "Normal solid collision geometry." },
            { 1, "SPECIAL_TYPE_PICKUP", "Item/powerup pickup trigger (auto-collected on overlap)." },
            { 2, "SPECIAL_TYPE_PORTAL", "Level portal warp transition trigger." },
            { 3, "SPECIAL_TYPE_COLLECTABLE", "Soul shard or coin collectible." },
            { 4, "SPECIAL_TYPE_USE", "Interactive object triggered via the Use action button." },
            { 5, "SPECIAL_TYPE_BLOCKS_DAMAGE", "Shield or obstacle that absorbs incoming damage rays." },
            { 6, "SPECIAL_TYPE_GRABBABLE", "Object that hero can grab, carry, or throw (e.g. pots, vases)." },
            { 7, "SPECIAL_TYPE_PUSHABLE", "Physics block that can be pushed across the floor." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 5. MeshType (GroundMeshGeneratorComponent)
    {
        EnumMeta e;
        e.name = "MeshType";
        e.description = "Surface topology generator mode for procedural ground terrain.";
        e.values = {
            { 0, "MESH_TYPE_PLAIN", "Flat angular polygonal terrain extrusion." },
            { 1, "MESH_TYPE_ROUNDED_HAT", "Organic curved terrain cap with smooth rounded corners." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 6. PassDirection
    {
        EnumMeta e;
        e.name = "PassDirection";
        e.description = "Allowed transit direction through a world portal.";
        e.values = {
            { 0, "FORWARDS_AND_BACKWARDS", "Bidirectional travel between connected maps." },
            { 1, "FORWARDS_ONLY", "One-way drop or passage forward." },
            { 2, "BACKWARDS_ONLY", "One-way return path." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 7. ItemType
    {
        EnumMeta e;
        e.name = "ItemType";
        e.description = "Category of inventory item in GameData.";
        e.values = {
            { 1, "CONSUMABLE", "Potions and temporary health restoratives." },
            { 2, "WEAPON", "Equippable swords and daggers (modifies damage stats)." },
            { 3, "ARMOR", "Equippable protective armor and cloaks." },
            { 4, "TRINKET", "Magic amulets and passive stat gems." },
            { 5, "QUEST", "Plot keys, dimensional emblems, and story artifacts." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }

    // 8. MapNodeType
    {
        EnumMeta e;
        e.name = "MapNodeType";
        e.description = "World map fast-travel and milestone node type.";
        e.values = {
            { 0, "TYPE_DEFAULT", "Standard level region on map." },
            { 1, "TYPE_TOWN", "Safe village or settlement hub with merchants." },
            { 2, "TYPE_WAYPOINT", "Fast-travel portal waypoint." },
            { 3, "TYPE_BOSS", "Boss battle arena milestone." }
        };
        m_enums.push_back(e);
        m_enum_map[e.name] = m_enums.size() - 1;
    }
}

void SwordigoEngineDB::init_components() {
    auto add_comp = [this](ComponentMeta c) {
        m_components.push_back(c);
        size_t idx = m_components.size() - 1;
        m_class_map[c.class_name] = idx;
        m_tag_map[c.tag_name] = idx;
    };

    // ── Model ──────────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "Model";
        c.tag_name = "ModelComponent";
        c.category = "Rendering";
        c.summary = "Binds and renders a 3D PowerVR POD mesh model with transforms, lighting, and materials.";
        c.description =
            "The ModelComponent attaches 3D geometry from resources/ (or level assets) to a SceneObject. "
            "It controls spatial orientation (X/Y rotation), origin offset, diffuse modulation, and shatter colors "
            "used when monsters disintegrate on death.";
        c.fields = {
            { "Name", "string", "bat_red", "Base filename of the 3D model asset (without .pod extension).", "" },
            { "YRotation", "float", "0.0", "Yaw rotation angle in radians around the Y axis.", "" },
            { "XRotation", "float", "0.0", "Pitch rotation angle in radians around the X axis.", "" },
            { "EmissionFactor", "float", "0.0", "Self-illumination factor (0.0 = unlit, 1.0 = fully emissive).", "" },
            { "Origin", "Vector3", "{0, 0, 0}", "Pivot point offset relative to object root.", "" },
            { "DiffuseColor", "FloatColor", "{1, 1, 1, 1}", "RGBA diffuse color tint multiplied with texture.", "" },
            { "ShatterColor", "FloatColor", "{0, 0, 0, 1}", "Color tint applied to shard fragments upon death.", "" },
            { "Transparent", "bool", "0", "Enables alpha blending mode for translucent materials.", "" }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'Model'\n"
            "    Identifier : 101\n"
            "    ModelComponent{\n"
            "        Name : 'bat_red'\n"
            "        YRotation : 1.57079637\n"
            "        EmissionFactor : 0.7\n"
            "        DiffuseColor{ R : 1, G : 1, B : 1, A : 1 }\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── Damage ─────────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "Damage";
        c.tag_name = "DamageComponent";
        c.category = "Combat";
        c.summary = "Defines damage output, scaling factors, and blockability for attacks and hazards.";
        c.description =
            "DamageComponent specifies how an attack, monster contact hitbox, or projectile affects targets. "
            "It configures min/max damage rolls, physical vs. magical scaling, and whether shields can block it.";
        c.fields = {
            { "MinDamage", "int", "1", "Minimum base damage inflicted per hit.", "" },
            { "MaxDamage", "int", "1", "Maximum base damage inflicted per hit.", "" },
            { "DamageType", "enum:DamageType", "0", "Primary damage type (Physical, Magic, Fire, Cold, Pure).", "DamageType" },
            { "SpecialDamageType", "enum:SpecialDamageType", "0", "Status effect (None, Knockback, Stun, Freeze, Burn).", "SpecialDamageType" },
            { "PhysicalDamageFactor", "float", "1.0", "Multiplier applied to physical character attack stat.", "" },
            { "MagicDamageFactor", "float", "0.0", "Multiplier applied to spell power / magic stat.", "" },
            { "IgnoreTargetImmunity", "bool", "0", "When enabled, pierces invincible frames or shields.", "" },
            { "CanBeBlocked", "bool", "1", "Whether a hero's raised shield can negate this attack.", "" },
            { "StandAlone", "bool", "0", "Damage entity operates independently of parent object lifecycle.", "" }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'Damage'\n"
            "    Identifier : 111\n"
            "    DamageComponent{\n"
            "        MinDamage : 12\n"
            "        MaxDamage : 18\n"
            "        DamageType : 0\n"
            "        CanBeBlocked : 1\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── Health ─────────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "Health";
        c.tag_name = "HealthComponent";
        c.category = "Combat";
        c.summary = "Manages hit points, damage mitigation, and health bar HUD positioning.";
        c.description =
            "HealthComponent tracks an entity's current and maximum hit points. When HP reaches zero, "
            "it notifies the entity controller to trigger death animation, item drops, and Lua callbacks.";
        c.fields = {
            { "MaxHealth", "int", "10", "Total hit points for this entity.", "" },
            { "HEALTHTYPE", "enum:HEALTHTYPE", "0", "Faction type: 0 = Enemy (red bar), 1 = Friendly.", "HEALTHTYPE" },
            { "BarOffset", "Vector3", "{0, 50, 0}", "3D offset in world units to anchor the overhead health bar.", "" }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'Health'\n"
            "    Identifier : 113\n"
            "    HealthComponent{\n"
            "        MaxHealth : 45\n"
            "        HEALTHTYPE : 0\n"
            "        BarOffset{ X : 0, Y : 60, Z : 0 }\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── MonsterEntity ──────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "MonsterEntity";
        c.tag_name = "MonsterEntityComponent";
        c.category = "AI";
        c.summary = "Core monster AI controller with experience awards and lifecycle event hooks.";
        c.description =
            "MonsterEntityComponent provides base behavior for enemies: facing direction, physics state, "
            "experience points upon defeat, and Lua event hooks invoked on hurt or death.";
        c.fields = {
            { "GivesExperience", "bool", "1", "Awards player XP when defeated.", "" },
            { "DefaultDeathAnimation", "bool", "1", "Plays standard dissolve/shatter death sequence.", "" },
            { "OnKill", "Program", "$ $end", "Lua script executed when the monster is defeated.", "" },
            { "OnHurt", "Program", "$ $end", "Lua script executed whenever the monster receives damage.", "" }
        };
        c.lua_hooks = {
            { "OnKill", "local self, killer = ...;", "Invoked when HP reaches 0." },
            { "OnHurt", "local self, damage, attacker = ...;", "Invoked whenever damage is taken." }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'MonsterEntity'\n"
            "    Identifier : 107\n"
            "    MonsterEntityComponent{\n"
            "        GivesExperience : 1\n"
            "        OnKill{\n"
            "            String : $\n"
            "                local self = ...;\n"
            "                Game.SpawnItem('coin_gold', self:position());\n"
            "            $end\n"
            "        }\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── CollisionShape ─────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "CollisionShape";
        c.tag_name = "CollisionShapeComponent";
        c.category = "Physics";
        c.summary = "Defines 2D/3D collision volumes (boxes, circles, polygons) and overlap triggers.";
        c.description =
            "CollisionShapeComponent provides spatial bounds for collision detection, attack hitboxes, "
            "and interactive trigger zones. It executes Lua scripts on overlap enter and exit.";
        c.fields = {
            { "Enabled", "bool", "1", "Whether collision checks are active.", "" },
            { "IsGround", "bool", "0", "Treat shape as walkable solid floor surface.", "" },
            { "Collides", "bool", "1", "Blocks other physics entities.", "" },
            { "ReceivesDamage", "bool", "0", "Can be struck by weapon and spell attacks.", "" },
            { "InflictsDamage", "bool", "0", "Deals damage on contact to opposing entities.", "" },
            { "MinDepth", "float", "-15.0", "Minimum Z depth boundary for collision testing.", "" },
            { "MaxDepth", "float", "15.0", "Maximum Z depth boundary for collision testing.", "" },
            { "SpecialType", "enum:SpecialType", "0", "Interaction role (Pickup, Portal, Collectable, Use, etc.).", "SpecialType" },
            { "Friction", "float", "0.5", "Surface friction coefficient for sliding physics.", "" },
            { "OnCollide", "Program", "$ $end", "Lua script executed on collision entry.", "" },
            { "OnCollisionEnd", "Program", "$ $end", "Lua script executed when collision ends.", "" },
            { "OnReceiveDamage", "Program", "$ $end", "Lua script executed when struck by damage.", "" }
        };
        c.lua_hooks = {
            { "OnCollide", "local self, target = ...;", "Fired on first touch." },
            { "OnCollisionEnd", "local self, target = ...;", "Fired on separation." },
            { "OnReceiveDamage", "local self, damage, attacker = ...;", "Fired when damaged." }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'CollisionShape'\n"
            "    Identifier : 101\n"
            "    ShapeComponent{\n"
            "        Rectangle{ X : -50, Y : -300, Width : 100, Height : 650 }\n"
            "    }\n"
            "    CollisionShapeComponent{\n"
            "        OnCollide{\n"
            "            String : $\n"
            "                local self, target = ...;\n"
            "                if target:identifier() == 'hero' then Camera.ResetFocus(); end\n"
            "            $end\n"
            "        }\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── DoorController ─────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "DoorController";
        c.tag_name = "DoorControllerComponent";
        c.category = "Logic";
        c.summary = "Controls animated dungeon doors, lock states, keys, and room transitions.";
        c.description =
            "DoorControllerComponent manages door mechanisms. It handles open/close animations, "
            "locking logic, key requirements, and triggers connected level transitions.";
        c.fields = {
            { "Open", "bool", "0", "Initial state of the door (open or shut).", "" },
            { "KeyName", "string", "", "Required inventory key item to unlock.", "" },
            { "AutoClose", "bool", "0", "Closes automatically after player passes through.", "" },
            { "RequiresUpdate", "bool", "1", "Runs per-frame state machine update.", "" }
        };
        c.example_scl =
            "Component{\n"
            "    ClassName : 'DoorController'\n"
            "    Identifier : 105\n"
            "    DoorControllerComponent{\n"
            "        Open : 0\n"
            "        KeyName : 'brass_key'\n"
            "    }\n"
            "}";
        add_comp(c);
    }

    // ── ElevatorController ─────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "ElevatorController";
        c.tag_name = "ElevatorControllerComponent";
        c.category = "Logic";
        c.summary = "Moves platforms and elevators along waypoint paths or linear oscillations.";
        c.description =
            "ElevatorControllerComponent drives moving platforms, lifts, and swinging obstacles. "
            "It updates position along predefined waypoints and carries player physics seamlessly.";
        c.fields = {
            { "Speed", "float", "2.0", "Platform traversal speed in world units per second.", "" },
            { "WaitTime", "float", "1.0", "Pause time in seconds at each end of the movement path.", "" },
            { "Activated", "bool", "1", "Starts moving immediately on level load.", "" }
        };
        add_comp(c);
    }

    // ── KeyframeAnimation ──────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "KeyframeAnimation";
        c.tag_name = "KeyframeAnimationComponent";
        c.category = "Animation";
        c.summary = "Plays skeletal bone animations on an attached 3D ModelComponent.";
        c.description =
            "Controls animation clip playback from the POD model file, including speed scaling, "
            "looping modes, and frame synchronization.";
        c.fields = {
            { "ModelId", "int", "101", "Identifier of the target ModelComponent.", "" },
            { "Name", "string", "bat_fly", "Name of the animation track.", "" },
            { "Repeating", "bool", "1", "Loops animation continuously.", "" },
            { "SpeedMultiplier", "float", "1.0", "Playback speed multiplier.", "" },
            { "Running", "bool", "1", "Active state upon level load.", "" }
        };
        add_comp(c);
    }

    // ── CharController ─────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "CharController";
        c.tag_name = "CharControllerComponent";
        c.category = "Physics";
        c.summary = "2.5D character movement physics, jumping, ground raycasting, and velocities.";
        c.description =
            "CharControllerComponent implements the platforming physics for the hero and humanoid monsters, "
            "handling acceleration, maximum speed, jump impulse, wall friction, and gravity curves.";
        c.fields = {
            { "MaxSpeed", "float", "8.0", "Maximum horizontal run velocity.", "" },
            { "JumpVelocity", "float", "14.0", "Initial upward velocity impulse on jump.", "" },
            { "AirAcceleration", "float", "20.0", "Horizontal control responsive factor while in mid-air.", "" }
        };
        add_comp(c);
    }

    // ── Light ──────────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "Light";
        c.tag_name = "LightComponent";
        c.category = "Rendering";
        c.summary = "Dynamic point light source with attenuation radius and color pulsing.";
        c.description =
            "LightComponent creates dynamic point lights that illuminate nearby meshes and characters in real time.";
        c.fields = {
            { "Radius", "float", "150.0", "Effective light reach radius.", "" },
            { "Color", "FloatColor", "{1, 0.9, 0.7, 1}", "Light emission tint.", "" },
            { "Intensity", "float", "1.0", "Brightness multiplier.", "" }
        };
        add_comp(c);
    }

    // ── ParticleEmitter ────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "ParticleEmitter";
        c.tag_name = "ParticleEmitterComponent";
        c.category = "FX";
        c.summary = "Configures particle bursts, fountains, smoke, and magical sparkle effects.";
        c.description =
            "ParticleEmitterComponent spawns animated particle sprites with randomized velocities, "
            "color gradients, lifetimes, and gravity scaling.";
        c.fields = {
            { "ParticleType", "string", "fire_sparks", "Particle preset configuration name.", "" },
            { "Rate", "float", "30.0", "Particles emitted per second.", "" },
            { "Active", "bool", "1", "Emits particles continuously.", "" }
        };
        add_comp(c);
    }

    // ── Portal ─────────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "Portal";
        c.tag_name = "PortalComponent";
        c.category = "World";
        c.summary = "Level warp threshold connecting different level scenes.";
        c.description =
            "PortalComponent links this trigger zone to a destination scene file and target spawn point identifier.";
        c.fields = {
            { "DestinationLevel", "string", "caves_01", "Target .scene file to load.", "" },
            { "DestinationSpawnPoint", "string", "spawn_entrance", "Target SpawnPointComponent identifier.", "" }
        };
        add_comp(c);
    }

    // ── SoundEffect ────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "SoundEffect";
        c.tag_name = "SoundEffectComponent";
        c.category = "Audio";
        c.summary = "Spatial audio emitter triggered by events or proximity.";
        c.description =
            "SoundEffectComponent plays localized audio with distance falloff based on player camera position.";
        c.fields = {
            { "SoundName", "string", "door_open", "Audio asset filename in sounds/ library.", "" },
            { "Volume", "float", "1.0", "Playback volume (0.0 to 1.0).", "" },
            { "MinInterval", "float", "0.2", "Cooldown between re-triggers.", "" }
        };
        add_comp(c);
    }

    // ── GroundMeshGenerator ────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "GroundMeshGenerator";
        c.tag_name = "GroundMeshGeneratorComponent";
        c.category = "World";
        c.summary = "Generates 3D ground geometry from a 2D GroundPolygon boundary.";
        c.description =
            "GroundMeshGeneratorComponent converts a 2D contour polygon into a textured 3D ground block "
            "with front faces, surface caps, and bevels.";
        c.fields = {
            { "GroundPolygonId", "int", "101", "Identifier of the source GroundPolygonComponent.", "" },
            { "TargetMeshId", "int", "102", "Identifier of the output GroundMeshComponent.", "" },
            { "MeshType", "enum:MeshType", "0", "Extrusion style (0: Plain, 1: Rounded Hat).", "MeshType" },
            { "SurfaceWidth", "float", "12.0", "Thickness of the top walkable surface cap.", "" },
            { "HatHeight", "float", "8.0", "Height curve for rounded hat corners.", "" }
        };
        add_comp(c);
    }

    // ── ItemDrop ───────────────────────────────────────────────────────────
    {
        ComponentMeta c;
        c.class_name = "ItemDrop";
        c.tag_name = "ItemDropComponent";
        c.category = "Combat";
        c.summary = "Controls loot dropped when this entity or breakable container is destroyed.";
        c.description =
            "ItemDropComponent rolls against drop probability tables to spawn soul shards, heart restoratives, "
            "or inventory items upon death.";
        c.fields = {
            { "DropChance", "float", "0.75", "Probability (0.0 to 1.0) of spawning an item.", "" },
            { "ItemTemplate", "string", "pickup_heart", "Template identifier of item to spawn.", "" }
        };
        add_comp(c);
    }
}

void SwordigoEngineDB::init_lua_apis() {
    auto add_mod = [this](LuaModuleMeta m) {
        m_lua_modules.push_back(m);
        m_module_map[m.module_name] = m_lua_modules.size() - 1;
    };

    // ── AnimationController ──
    {
        LuaModuleMeta m;
        m.module_name = "AnimationController";
        m.description = "Controls skeletal animation playback, blend transitions, and completion timings.";
        m.functions = {
            { "BlendToAnimation", "AnimationController.BlendToAnimation(obj, animation, time)", "Blend `obj` smoothly from the current animation to `animation` over `time` seconds", "void", { {"obj", "SceneObject"}, {"animation", "number"}, {"time?", "number"} } }
        };
        add_mod(m);
    }

    // ── Camera ──
    {
        LuaModuleMeta m;
        m.module_name = "Camera";
        m.description = "Controls 2.5D camera focus, tracking Hiro/shapes, and screen rumble.";
        m.functions = {
            { "Rumble", "Camera.Rumble()", "Make the screen shake", "void", {  } },
            { "FocusAtShape", "Camera.FocusAtShape(obj, rect)", "Focus the camera at `obj`'s position, making sure `rect` is visible on the screen", "void", { {"obj", "SceneObject"}, {"rect?", "Rectangle"} } },
            { "FocusAtPoint", "Camera.FocusAtPoint(point, rect)", "Focus the camera at `point`, making sure `rect` is visible on the screen", "void", { {"point", "Vector3"}, {"rect?", "Rectangle"} } },
            { "JumpToFocus", "Camera.JumpToFocus()", "Make the camera immediately move to the currently focused position, without any smoothing", "void", {  } },
            { "ResetFocus", "Camera.ResetFocus()", "Make the camera go back to following Hiro", "void", {  } },
            { "IsPointVisible", "Camera.IsPointVisible(point)", "Test if `point` is visible on the screen", "boolean", { {"point", "Vector3"} } },
            { "FollowShape", "Camera.FollowShape(obj, rect)", "Make the camera keep focusing on `obj` as it moves, making sure `rect` is visible on the screen", "void", { {"obj", "SceneObject"}, {"rect?", "Rectangle"} } }
        };
        add_mod(m);
    }

    // ── CharController ──
    {
        LuaModuleMeta m;
        m.module_name = "CharController";
        m.description = "Controls Hiro character actions, weapon visibility, and carrying/dropping objects.";
        m.functions = {
            { "SetWeaponsHidden", "CharController.SetWeaponsHidden(char, hidden)", "Hide Hiro's weapon", "void", { {"char", "SceneObject"}, {"hidden", "boolean"} } },
            { "PickupObject", "CharController.PickupObject(char, obj, x)", "Make Hiro pick up `obj`. The purpose of `x` is currently unknown", "void", { {"char", "SceneObject"}, {"obj", "SceneObject"}, {"x", "boolean"} } },
            { "DropObject", "CharController.DropObject(char, x)", "Make Hiro drop `obj`. The purpose of `x` is currently unknown", "void", { {"char", "SceneObject"}, {"x", "boolean"} } },
            { "CarriedObject", "CharController.CarriedObject(char)", "Get the SceneObject that Hiro is carrying", "SceneObject", { {"char", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Character ──
    {
        LuaModuleMeta m;
        m.module_name = "Character";
        m.description = "Player progression, quest state, story flags, coin balances, and inventory items.";
        m.functions = {
            { "AddItem", "Character.AddItem(itemname)", "Add an item from the inventory, unless it is a unique item", "void", { {"itemname", "string"} } },
            { "RemoveItem", "Character.RemoveItem(itemname)", "Remove an item, if it is in the inventory", "void", { {"itemname", "string"} } },
            { "HasItem", "Character.HasItem(itemname)", "Test if an item is in the inventory", "boolean", { {"itemname", "string"} } },
            { "ItemCount", "Character.ItemCount(itemname)", "Get the number of items in the inventory", "number", { {"itemname", "string"} } },
            { "AddSkill", "Character.AddSkill(skillname)", "Add a magic spell", "void", { {"skillname", "string"} } },
            { "HasSkill", "Character.HasSkill(skillname)", "Test if Hiro has a magic spell", "boolean", { {"skillname", "string"} } },
            { "SetNumCoins", "Character.SetNumCoins(count)", "Set the number of coins Hiro has to `count`", "void", { {"count", "number"} } },
            { "NumCoins", "Character.NumCoins()", "Get the number of coins Hiro has", "number", {  } },
            { "HasQuest", "Character.HasQuest(questname)", "Test if a quest has been given", "boolean", { {"questname", "string"} } },
            { "IsQuestInProgress", "Character.IsQuestInProgress(questname)", "Test if a quest has been given, but has not been completed", "boolean", { {"questname", "string"} } },
            { "IsQuestCompleted", "Character.IsQuestCompleted(questname)", "Test if a quest has been completed", "boolean", { {"questname", "string"} } },
            { "AddQuest", "Character.AddQuest(questname)", "Give a quest", "void", { {"questname", "string"} } },
            { "SetQuestCompleted", "Character.SetQuestCompleted(questname)", "Mark that a quest has been completed", "void", { {"questname", "string"} } },
            { "AddFlag", "Character.AddFlag(flagname)", "Add a flag to the save", "void", { {"flagname", "string"} } },
            { "HasFlag", "Character.HasFlag(flagname)", "Test if a flag has been set in this save", "boolean", { {"flagname", "string"} } },
            { "AddSceneFlag", "Character.AddSceneFlag(sceneflagname)", "Add a flag that applies only to the current level", "void", { {"sceneflagname", "string"} } },
            { "SetSceneFlag", "Character.SetSceneFlag(sceneflagname)", "Add a flag that applies only to the current level", "void", { {"sceneflagname", "string"} } },
            { "HasSceneFlag", "Character.HasSceneFlag(sceneflagname)", "Test if a flag has been set in this scene", "boolean", { {"sceneflagname", "string"} } },
            { "RegisterTreasure", "Character.RegisterTreasure(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "RegisterTreasureCollection", "Character.RegisterTreasureCollection(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "AddQuestText", "Character.AddQuestText(questname, text)", "Add `text` to the quest log for quest `questname`", "void", { {"questname", "string"}, {"text", "string"} } }
        };
        add_mod(m);
    }

    // ── CollectableItem ──
    {
        LuaModuleMeta m;
        m.module_name = "CollectableItem";
        m.description = "Handles collectible items, pickup requirements, and persistent collection flags.";
        m.functions = {
            { "ItemName", "CollectableItem.ItemName(obj)", "Get the Name for a CollectableItem", "string", { {"obj", "SceneObject"} } },
            { "ItemTitle", "CollectableItem.ItemTitle(obj)", "Get the Title for a CollectableItem", "string", { {"obj", "SceneObject"} } },
            { "RequiresPickup", "CollectableItem.RequiresPickup(obj)", "Test if a CollectableItem should trigger a cutscene when picked up", "boolean", { {"obj", "SceneObject"} } },
            { "IsItemCollected", "CollectableItem.IsItemCollected(obj)", "Test if a CollectableItem has been picked up", "boolean", { {"obj", "SceneObject"} } },
            { "SetItemIdentifier", "CollectableItem.SetItemIdentifier(obj, ident)", "Set the identifier of a CollectableItem", "void", { {"obj", "SceneObject"}, {"ident", "string"} } }
        };
        add_mod(m);
    }

    // ── CollisionShape ──
    {
        LuaModuleMeta m;
        m.module_name = "CollisionShape";
        m.description = "Enables or disables individual collision shapes and triggers on SceneObjects.";
        m.functions = {
            { "SetEnabled", "CollisionShape.SetEnabled(obj, collision_shape_identifier, enabled)", "Set `collision_shape_identifier` to `enabled` for `obj`", "void", { {"obj", "SceneObject"}, {"collision_shape_identifier", "number"}, {"enabled?", "boolean"} } },
            { "DisableAll", "CollisionShape.DisableAll(obj)", "Disable all CollisionShapes for `obj`", "void", { {"obj", "SceneObject"} } },
            { "IsEnabled", "CollisionShape.IsEnabled(obj, collision_shape_identifier)", "Test if `collision_shape_identifier` is enabled for `obj`", "boolean", { {"obj", "SceneObject"}, {"collision_shape_identifier", "number"} } }
        };
        add_mod(m);
    }

    // ── Damage ──
    {
        LuaModuleMeta m;
        m.module_name = "Damage";
        m.description = "Damage calculation, hurt events, and combat impact triggers.";
        m.functions = {
            { "SetActive", "Damage.SetActive(obj, active)", "Enable or disable damage for obj", "void", { {"obj", "SceneObject"}, {"active", "boolean"} } }
        };
        add_mod(m);
    }

    // ── DoorController ──
    {
        LuaModuleMeta m;
        m.module_name = "DoorController";
        m.description = "Controls door open/close animation states and locked status.";
        m.functions = {
            { "Open", "DoorController.Open(obj)", "Open a door", "void", { {"obj", "SceneObject"} } },
            { "Close", "DoorController.Close(obj)", "Close a door", "void", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── ElevatorController ──
    {
        LuaModuleMeta m;
        m.module_name = "ElevatorController";
        m.description = "Controls elevator platforms and vertical transit mechanics.";
        m.functions = {
            { "SetMode", "ElevatorController.SetMode(elevator, mode)", "", "void", { {"elevator", "SceneObject"}, {"mode", "string"} } }
        };
        add_mod(m);
    }

    // ── Entity ──
    {
        LuaModuleMeta m;
        m.module_name = "Entity";
        m.description = "Entity state, dimensions, active flags, and physics activation.";
        m.functions = {
            { "IsOnGround", "Entity.IsOnGround(obj)", "Test if `obj` is touching a GroundMesh", "boolean", { {"obj", "SceneObject"} } },
            { "SetFacingDirection", "Entity.SetFacingDirection(obj, direction)", "Make an entity face left of right: -1 for left, 1 for right", "void", { {"obj", "SceneObject"}, {"direction", "number"} } },
            { "GetFacingDirection", "Entity.GetFacingDirection(obj)", "Get the facing direction of `obj`", "number", { {"obj", "SceneObject"} } },
            { "SetPhysicsEnabled", "Entity.SetPhysicsEnabled(obj, enabled)", "Enable or disable gravity and physics for `obj`", "void", { {"obj", "SceneObject"}, {"enabled", "boolean"} } }
        };
        add_mod(m);
    }

    // ── EntityController ──
    {
        LuaModuleMeta m;
        m.module_name = "EntityController";
        m.description = "Controls AI entity behaviors, patrols, and movement targets.";
        m.functions = {
            { "Target", "EntityController.Target(obj)", "Get the SceneObject that `obj` is targeting", "SceneObject", { {"obj", "SceneObject"} } },
            { "Acceleration", "EntityController.Acceleration(obj)", "Get the acceleration (how fast an entity speeds up when beginning to move) for `obj`", "number", { {"obj", "SceneObject"} } },
            { "IsIdle", "EntityController.IsIdle(obj)", "Test if `obj` is idle (not walking or attacking)", "boolean", { {"obj", "SceneObject"} } },
            { "PerformAction", "EntityController.PerformAction(obj, action)", "Make `obj` perform `action` (an EntityAction)", "void", { {"obj", "SceneObject"}, {"action", "number"} } },
            { "IsActionCancelled", "EntityController.IsActionCancelled(obj)", "", "boolean", { {"obj", "SceneObject"} } },
            { "SetFacingDirection", "EntityController.SetFacingDirection(obj, direction, time)", "Make an entity face left of right: -1 for left, 1 for right", "void", { {"obj", "SceneObject"}, {"direction", "number"}, {"time?", "number"} } },
            { "SetAcceleration", "EntityController.SetAcceleration(obj, acceleration, x)", "Set the acceleration (how fast an entity speeds up when beginning to move) for `obj`", "void", { {"obj", "SceneObject"}, {"acceleration", "number"}, {"x?", "boolean"} } },
            { "SetMoveSpeed", "EntityController.SetMoveSpeed(obj, move_speed, x)", "Set the max speed for `obj` to `move_speed`", "void", { {"obj", "SceneObject"}, {"move_speed", "number"}, {"x?", "boolean"} } },
            { "SetMoveAnimation", "EntityController.SetMoveAnimation(obj, animation_identifier)", "Set the animation that should play when `obj` moves to `animation_identifier`", "void", { {"obj", "SceneObject"}, {"animation_identifier", "number"} } },
            { "SetMovementBehavior", "EntityController.SetMovementBehavior(obj, behaviour)", "Set MovementBehavior for `obj` to `behaviour`. Options:(\"none\"|\"follow\"|\"fight\")", "void", { {"obj", "SceneObject"}, {"behaviour", "string"} } },
            { "StartSwing", "EntityController.StartSwing(obj, animation_identifier, time)", "Run animation `animation_identifier` for `obj` over `time` seconds", "void", { {"obj", "SceneObject"}, {"animation_identifier", "number"}, {"time", "number"} } }
        };
        add_mod(m);
    }

    // ── Game ──
    {
        LuaModuleMeta m;
        m.module_name = "Game";
        m.description = "Core game loop, pausing, level transitions, save slots, and cutscene mode.";
        m.functions = {
            { "ShowNotification", "Game.ShowNotification(notification)", "Show a notification on the screen", "void", { {"notification", "string|number"} } },
            { "Flash", "Game.Flash()", "Flash the screen", "void", {  } },
            { "FadeOut", "Game.FadeOut(time)", "Fade the screen to black over `time` seconds", "void", { {"time?", "number"} } },
            { "FadeIn", "Game.FadeIn(time)", "Fade the screen from black to colour over `time` seconds", "void", { {"time?", "number"} } },
            { "SetCinematicMode", "Game.SetCinematicMode(enabled, animate)", "Turn cinematic mode on or off. If `animate` is true, the black borders will slide smoothly on or off the screen", "void", { {"enabled", "boolean"}, {"animate", "boolean"} } },
            { "EnterPortal", "Game.EnterPortal(scenename, portalname)", "Teleport to a `scenename` and spawn in at `portalname`", "void", { {"scenename", "string"}, {"portalname", "string"} } },
            { "IncCounter", "Game.IncCounter(counter)", "Add one to the value of a counter. Counters are used to stort achievement status", "void", { {"counter", "string"} } },
            { "SetDefaultMusicName", "Game.SetDefaultMusicName(musicname)", "", "void", { {"musicname", "string"} } },
            { "TitleForItem", "Game.TitleForItem(itemname)", "Get the Title for the item that matches `itemname`", "string", { {"itemname", "string"} } },
            { "CurrentLevelName", "Game.CurrentLevelName()", "Get the name for the current level", "string", {  } }
        };
        add_mod(m);
    }

    // ── Health ──
    {
        LuaModuleMeta m;
        m.module_name = "Health";
        m.description = "Health points, maximum health, damage processing, and death checks.";
        m.functions = {
            { "CurrentHealth", "Health.CurrentHealth(obj)", "Get the current health (in half-hearts) for `obj`", "number", { {"obj", "SceneObject"} } },
            { "CurrentPercent", "Health.CurrentPercent(obj)", "Get the current health (in percentage) for `obj`", "number", { {"obj", "SceneObject"} } },
            { "SetImmunityTime", "Health.SetImmunityTime(obj, time)", "Make `obj` immune for `time` seconds", "void", { {"obj", "SceneObject"}, {"time", "number"} } }
        };
        add_mod(m);
    }

    // ── ItemDrop ──
    {
        LuaModuleMeta m;
        m.module_name = "ItemDrop";
        m.description = "Chest item drops, dropped loot tracking, and item collection status.";
        m.functions = {
            { "Trigger", "ItemDrop.Trigger(obj)", "Make a chest drop all its items", "void", { {"obj", "SceneObject"} } },
            { "NumItems", "ItemDrop.NumItems(obj)", "Get the number of items in a chest", "number", { {"obj", "SceneObject"} } },
            { "SetItemIdentifier", "ItemDrop.SetItemIdentifier(obj, itemnum, identifier)", "Set the identifier of a chest drop item", "void", { {"obj", "SceneObject"}, {"itemnum", "number"}, {"identifier", "string"} } },
            { "ItemIdentifier", "ItemDrop.ItemIdentifier(obj, itemnum)", "Get the identifier of a chest drop item", "string", { {"obj", "SceneObject"}, {"itemnum", "number"} } },
            { "AllItemsCollected", "ItemDrop.AllItemsCollected(obj)", "Test if all the items dropped from a chest have been picked up", "boolean", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── KeyFrameAnimation ──
    {
        LuaModuleMeta m;
        m.module_name = "KeyFrameAnimation";
        m.description = "Keyframe skeletal animation playback, time scrubbing, and completion querying.";
        m.functions = {
            { "SetRunning", "KeyFrameAnimation.SetRunning(obj, animation_identifier, running)", "Start or stop an animation for `obj`", "void", { {"obj", "SceneObject"}, {"animation_identifier", "number"}, {"running", "boolean"} } },
            { "SetCurrentTime", "KeyFrameAnimation.SetCurrentTime(obj, animation_identifier, time)", "Jump to a point in an animation", "void", { {"obj", "SceneObject"}, {"animation_identifier", "number"}, {"time", "number"} } },
            { "TimeToCompletion", "KeyFrameAnimation.TimeToCompletion(obj, animation_identifier)", "Get the number of seconds until an animation finishes", "number", { {"obj", "SceneObject"}, {"animation_identifier", "number"} } },
            { "TimeToFrame", "KeyFrameAnimation.TimeToFrame(obj, animation_identifier, framenum)", "Get the number of seconds from `framenum` to the end of `animation_identifier` for `obj`", "number", { {"obj", "SceneObject"}, {"animation_identifier", "number"}, {"framenum", "number"} } }
        };
        add_mod(m);
    }

    // ── Light ──
    {
        LuaModuleMeta m;
        m.module_name = "Light";
        m.description = "Dynamic scene light overlays and brightness controls.";
        m.functions = {
            { "SetOverlayIntensity", "Light.SetOverlayIntensity(obj, intensity)", "Set the brightness of all lights for `obj`", "void", { {"obj", "SceneObject"}, {"intensity", "number"} } },
            { "OverlayIntensity", "Light.OverlayIntensity(obj)", "Get the brightness of all lights for `obj`", "number", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Math ──
    {
        LuaModuleMeta m;
        m.module_name = "Math";
        m.description = "Swordigo math functions: random numbers and trigonometry.";
        m.functions = {
            { "RandomInt", "Math.RandomInt(min, max)", "Get a random whole number between `min` and `max`", "number", { {"min", "number"}, {"max", "number"} } },
            { "RandomFloat", "Math.RandomFloat(min, max)", "Get a random float between `min` and `max`", "number", { {"min", "number"}, {"max", "number"} } },
            { "Abs", "Math.Abs(x)", "Get the absolute of `x`", "number", { {"x", "number"} } }
        };
        add_mod(m);
    }

    // ── Mini ──
    {
        LuaModuleMeta m;
        m.module_name = "Mini";
        m.description = "Minigame and profile save identifier querying.";
        m.functions = {
            { "GetProfileID", "Mini.GetProfileID()", "Get the ID of the current save", "string", {  } }
        };
        add_mod(m);
    }

    // ── ModelTransformController ──
    {
        LuaModuleMeta m;
        m.module_name = "ModelTransformController";
        m.description = "Procedural bone/model rotation and positioning.";
        m.functions = {
            { "SetRotationSpeed", "ModelTransformController.SetRotationSpeed(obj, speed)", "Rotate `obj` at `speed` degrees per second", "void", { {"obj", "SceneObject"}, {"speed", "number"} } },
            { "SetRotationAngle", "ModelTransformController.SetRotationAngle(obj, angle)", "Rotate `obj` to `angle` degrees", "void", { {"obj", "SceneObject"}, {"angle", "number"} } }
        };
        add_mod(m);
    }

    // ── MusicPlayer ──
    {
        LuaModuleMeta m;
        m.module_name = "MusicPlayer";
        m.description = "Background music tracks, crossfading, and volume controls.";
        m.functions = {
            { "PlayMusic", "MusicPlayer.PlayMusic(musicname, x, y)", "Play `musicname`. The purpose of x and y is currently unknown", "void", { {"musicname", "string"}, {"x?", "boolean"}, {"y?", "boolean"} } },
            { "FadeIn", "MusicPlayer.FadeIn(time)", "", "void", { {"time?", "number"} } },
            { "FadeOut", "MusicPlayer.FadeOut(time)", "", "void", { {"time?", "number"} } }
        };
        add_mod(m);
    }

    // ── ObjectLinkController ──
    {
        LuaModuleMeta m;
        m.module_name = "ObjectLinkController";
        m.description = "Hierarchical entity links and parent-child attachment.";
        m.functions = {
            { "LinkToBone", "ObjectLinkController.LinkToBone(child_obj, parent_obj, bonename)", "Make `child_obj` follow one of `parent_obj`'s bones", "void", { {"child_obj", "SceneObject"}, {"parent_obj", "SceneObject"}, {"bonename", "string"} } }
        };
        add_mod(m);
    }

    // ── OverlayText ──
    {
        LuaModuleMeta m;
        m.module_name = "OverlayText";
        m.description = "On-screen floating text, dialog subtitles, and prompt messages.";
        m.functions = {
            { "SetText", "OverlayText.SetText(obj, text)", "", "void", { {"obj", "SceneObject"}, {"text", "string"} } }
        };
        add_mod(m);
    }

    // ── ParticleEmitter ──
    {
        LuaModuleMeta m;
        m.module_name = "ParticleEmitter";
        m.description = "Spawns particle effects, bursts, and visual FX.";
        m.functions = {
            { "SetOriginOffset", "ParticleEmitter.SetOriginOffset(obj, emitter_identifier, offset)", "", "void", { {"obj", "SceneObject"}, {"emitter_identifier", "string|number"}, {"offset", "Vector3"} } },
            { "SetParameterAtIndex", "ParticleEmitter.SetParameterAtIndex(obj, emitter_identifier, parameter, value)", "", "void", { {"obj", "SceneObject"}, {"emitter_identifier", "number"}, {"parameter", "number"}, {"value", "number"} } }
        };
        add_mod(m);
    }

    // ── PhysicsObject ──
    {
        LuaModuleMeta m;
        m.module_name = "PhysicsObject";
        m.description = "Rigid body physics impulses, velocity, gravity, and angular momentum.";
        m.functions = {
            { "SetEnabled", "PhysicsObject.SetEnabled(obj, enabled)", "Enable or disable the PhysicsObject component for `obj`", "void", { {"obj", "SceneObject"}, {"enabled", "boolean"} } },
            { "IsEnabled", "PhysicsObject.IsEnabled(obj)", "Test if the PhysicsObject component if enable for `obj`", "boolean", { {"obj", "SceneObject"} } },
            { "SetGravityDirection", "PhysicsObject.SetGravityDirection(obj, direction)", "", "void", { {"obj", "SceneObject"}, {"direction", "Vector3"} } },
            { "SetGravityMagnitude", "PhysicsObject.SetGravityMagnitude(obj, magnitude)", "", "void", { {"obj", "SceneObject"}, {"magnitude", "number"} } },
            { "SetDecelerationForce", "PhysicsObject.SetDecelerationForce(obj, force)", "", "void", { {"obj", "SceneObject"}, {"force", "number"} } },
            { "OriginalPosition", "PhysicsObject.OriginalPosition(obj)", "Get the position `obj` was spawned at", "Vector3", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Portal ──
    {
        LuaModuleMeta m;
        m.module_name = "Portal";
        m.description = "Level transition portals and destination scene markers.";
        m.functions = {
            { "Activate", "Portal.Activate(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "Deactivate", "Portal.Deactivate(obj)", "", "void", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Program ──
    {
        LuaModuleMeta m;
        m.module_name = "Program";
        m.description = "Embedded Lua chunk execution, variables, and runtime states.";
        m.functions = {
            { "Wait", "Program.Wait(time)", "Pause the execution of this program for `time` seconds", "void", { {"time", "number"} } },
            { "Print", "Program.Print(message)", "This function probably prints to the logcat when debug mode is set, but currently it does nothing", "void", { {"message", "string"} } },
            { "Execute", "Program.Execute(obj, program_identifier)", "Execute `program_identifier` for `obj`", "void", { {"obj", "SceneObject"}, {"program_identifier?", "number"} } },
            { "SetKeepActive", "Program.SetKeepActive(active)", "", "void", { {"active", "boolean"} } }
        };
        add_mod(m);
    }

    // ── Properties ──
    {
        LuaModuleMeta m;
        m.module_name = "Properties";
        m.description = "Engine property bags and level configuration values.";
        m.functions = {
            { "GetProperty", "Properties.GetProperty(obj, propertyname)", "", "string", { {"obj", "SceneObject"}, {"propertyname", "string"} } },
            { "SetProperty", "Properties.SetProperty(obj, propertyname, value)", "", "void", { {"obj", "SceneObject"}, {"propertyname", "string"}, {"value", "string"} } }
        };
        add_mod(m);
    }

    // ── Rectangle ──
    {
        LuaModuleMeta m;
        m.module_name = "Rectangle";
        m.description = "2D rectangle geometry constructors and intersection checks.";
        m.functions = {
            { "New", "Rectangle.New(x, y, width, height)", "Make a new Rectangle with the given dimensions", "Rectangle", { {"x", "number"}, {"y", "number"}, {"width", "number"}, {"height", "number"} } }
        };
        add_mod(m);
    }

    // ── Scene ──
    {
        LuaModuleMeta m;
        m.module_name = "Scene";
        m.description = "Scene object queries, spawning, and level lifecycle management.";
        m.functions = {
            { "AddObject", "Scene.AddObject(obj)", "Realize a cloned SceneObject instance. Use this function after SceneObject()", "SceneObject", { {"obj", "SceneObject"} } },
            { "CreateObject", "Scene.CreateObject(template, identifier, parent, x)", "Create a SceneObject instance using `template`, and set its identifier to `identifier`", "SceneObject", { {"template", "string"}, {"identifier?", "string"}, {"parent?", "SceneObject"}, {"x?", "boolean"} } },
            { "Find", "Scene.Find(identifier)", "Get the SceneObject which matches `identifier`", "SceneObject", { {"identifier", "string|number"} } },
            { "OverrideLights", "Scene.OverrideLights(red, green, blue)", "Set the light colour for the entire scene. All numbers should be in range(0.0-1.0) for best results", "void", { {"red", "number"}, {"green", "number"}, {"blue", "number"} } },
            { "ResetLights", "Scene.ResetLights()", "Set the light colour for the scene to (1, 1, 1)", "void", {  } },
            { "SetGroupHidden", "Scene.SetGroupHidden(groupname, hidden)", "Set the hidden status for all objects in `groupname` to `hidden`", "void", { {"groupname", "string"}, {"hidden", "boolean"} } },
            { "SetPaused", "Scene.SetPaused(paused)", "Pause or on pause the scene", "void", { {"paused", "boolean"} } }
        };
        add_mod(m);
    }

    // ── SceneObject ──
    {
        LuaModuleMeta m;
        m.module_name = "SceneObject";
        m.description = "Core game object: transform (pos/rot/scale), components, and hierarchy.";
        m.functions = {
            { "addComponent", "SceneObject:addComponent(component_class)", "Add a component to the object", "void", { {"self", "SceneObject"}, {"component_class", "string"} } },
            { "clone", "SceneObject:clone()", "Clone the object, return the clone. You can realize the clone using Scene.AddObject", "SceneObject", { {"self", "SceneObject"} } },
            { "destroy", "SceneObject:destroy()", "Delete the object", "void", { {"self", "SceneObject"} } },
            { "identifier", "SceneObject:identifier()", "Get the identifier of the object", "string", { {"self", "SceneObject"} } },
            { "position", "SceneObject:position()", "Get the position of the object", "Vector3", { {"self", "SceneObject"} } },
            { "depth", "SceneObject:depth()", "Get the depth (z position) of the object", "number", { {"self", "SceneObject"} } },
            { "rotation", "SceneObject:rotation()", "Get the rotation of the object", "number", { {"self", "SceneObject"} } },
            { "scaling", "SceneObject:scaling()", "Get the scaling of the object", "number", { {"self", "SceneObject"} } },
            { "velocity", "SceneObject:velocity()", "Get the velocity of the object", "Vector3", { {"self", "SceneObject"} } },
            { "setHidden", "SceneObject:setHidden(hidden)", "", "void", { {"self", "SceneObject"}, {"hidden", "boolean"} } },
            { "setPosition", "SceneObject:setPosition(position)", "", "void", { {"self", "SceneObject"}, {"position", "Vector3"} } },
            { "setRotation", "SceneObject:setRotation(rotation)", "", "void", { {"self", "SceneObject"}, {"rotation", "number"} } },
            { "setScaling", "SceneObject:setScaling(scaling)", "", "void", { {"self", "SceneObject"}, {"scaling", "number"} } },
            { "setVelocity", "SceneObject:setVelocity(velocity)", "", "void", { {"self", "SceneObject"}, {"velocity", "Vector3"} } },
            { "setAlwaysActive", "SceneObject:setAlwaysActive(always_active)", "Prevent the object from being unloaded when it is off screen", "void", { {"self", "SceneObject"}, {"always_active", "boolean"} } },
            { "setParentObject", "SceneObject:setParentObject(parent)", "", "void", { {"self", "SceneObject"}, {"parent", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Skill ──
    {
        LuaModuleMeta m;
        m.module_name = "Skill";
        m.description = "Magic spell abilities, fire, ice, dimensional rift, and shockwave skills.";
        m.functions = {
            { "BeginCasting", "Skill.BeginCasting(obj, casted_obj_identifier, position)", "Make `obj` start casting an object with the object starting and `position`", "SceneObject", { {"obj", "SceneObject"}, {"casted_obj_identifier", "string"}, {"position", "Vector3"} } },
            { "FinishCasting", "Skill.FinishCasting(obj)", "Make `obj` finish the spell casting animation", "void", { {"obj", "SceneObject"} } },
            { "CancelCasting", "Skill.CancelCasting(obj)", "Make `obj` finish the spell casting animation and cancel casting the object it was about to cast", "void", { {"obj", "SceneObject"} } },
            { "Origin", "Skill.Origin(obj)", "", "Vector3", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── SnappingMonsterController ──
    {
        LuaModuleMeta m;
        m.module_name = "SnappingMonsterController";
        m.description = "Controls snapping monster and carniplant attack actions.";
        m.functions = {
            { "Attack", "SnappingMonsterController.Attack(obj)", "Make a Snapper/Carniplant attack", "void", { {"obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── SoundLibrary ──
    {
        LuaModuleMeta m;
        m.module_name = "SoundLibrary";
        m.description = "Sound effect playback, volume, and 3D positional audio.";
        m.functions = {
            { "PlayEffect", "SoundLibrary.PlayEffect(effectname)", "Play a sound effect", "void", { {"effectname", "string"} } }
        };
        add_mod(m);
    }

    // ── Spell ──
    {
        LuaModuleMeta m;
        m.module_name = "Spell";
        m.description = "Magic spell cast triggers, projectiles, and magic damage.";
        m.functions = {
            { "CasterObject", "Spell.CasterObject(self)", "Find what object is casting self", "SceneObject", { {"self", "SceneObject"} } },
            { "CastPoint", "Spell.CastPoint(self)", "Find where self is being casted from", "Vector3", { {"self", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── TextBubble ──
    {
        LuaModuleMeta m;
        m.module_name = "TextBubble";
        m.description = "Interactive dialog bubbles, quest dialogues, and NPC speech.";
        m.functions = {
            { "ShowText", "TextBubble.ShowText(bubble_obj, text, max_width)", "Change the text show in `bubble_obj` to `text`", "void", { {"bubble_obj", "SceneObject"}, {"text", "string"}, {"max_width", "number"} } },
            { "SetTouchHandlingEnabled", "TextBubble.SetTouchHandlingEnabled(bubble_obj, enabled)", "Enable or disable touch handling for `bubble_obj`", "void", { {"bubble_obj", "SceneObject"}, {"enabled", "boolean"} } },
            { "IsTextFinished", "TextBubble.IsTextFinished(bubble_obj)", "Test if `bubble_obj` has been tapped to skip the text", "void", { {"bubble_obj", "SceneObject"} } }
        };
        add_mod(m);
    }

    // ── Touchable ──
    {
        LuaModuleMeta m;
        m.module_name = "Touchable";
        m.description = "Touch/tap interaction handling for screen controls and entities.";
        m.functions = {
            { "SetTouchRadius", "Touchable.SetTouchRadius(obj, radius)", "", "void", { {"obj", "SceneObject"}, {"radius", "number"} } }
        };
        add_mod(m);
    }

    // ── TransformController ──
    {
        LuaModuleMeta m;
        m.module_name = "TransformController";
        m.description = "Interpolated movement, path following, and smooth waypoint navigation.";
        m.functions = {
            { "SetOrigin", "TransformController.SetOrigin(obj, origin)", "", "void", { {"obj", "SceneObject"}, {"origin", "Vector3"} } },
            { "TranslateTo", "TransformController.TranslateTo(obj, translation, time)", "Move `obj` to position `translation` over `time` seconds", "void", { {"obj", "SceneObject"}, {"translation", "Vector3"}, {"time", "number"} } },
            { "TranslateBy", "TransformController.TranslateBy(obj, translation, time)", "Move `obj` by `translation` relative to its current position over `time` seconds", "void", { {"obj", "SceneObject"}, {"translation", "Vector3"}, {"time", "number"} } },
            { "RotateBy", "TransformController.RotateBy(obj, rotation, time)", "Rotate `obj` by `rotation` relative to its current rotation over `time` seconds", "void", { {"obj", "SceneObject"}, {"rotation", "number"}, {"time", "number"} } },
            { "ScaleTo", "TransformController.ScaleTo(obj, scale, time)", "Set the size of `obj` to scale over `time` seconds", "void", { {"obj", "SceneObject"}, {"scale", "number"}, {"time", "number"} } },
            { "ScaleBy", "TransformController.ScaleBy(obj, scale, time)", "Adjust the size of `obj` by scale over `time` seconds", "void", { {"obj", "SceneObject"}, {"scale", "number"}, {"time", "number"} } }
        };
        add_mod(m);
    }

    // ── Vector3 ──
    {
        LuaModuleMeta m;
        m.module_name = "Vector3";
        m.description = "3D vector math constructors, distances, dot/cross products, and normalization.";
        m.functions = {
            { "New", "Vector3.New(x, y, z)", "Make a new Vector3", "Vector3", { {"x", "number"}, {"y?", "number"}, {"z?", "number"} } },
            { "x", "Vector3.x(self)", "Get x component", "number", { {"self", "Vector3"} } },
            { "y", "Vector3.y(self)", "Get y component", "number", { {"self", "Vector3"} } },
            { "z", "Vector3.z(self)", "Get z component", "number", { {"self", "Vector3"} } },
            { "normalized", "Vector3.normalized(self)", "Get the normal of a Vector3", "Vector3", { {"self", "Vector3"} } },
            { "length", "Vector3.length(self)", "Get the length of a Vector3", "number", { {"self", "Vector3"} } },
            { "FromAngle", "Vector3.FromAngle(angle)", "", "Vector3", { {"angle", "number"} } }
        };
        add_mod(m);
    }

    // ── _G ──
    {
        LuaModuleMeta m;
        m.module_name = "_G";
        m.description = "Global Swordigo engine functions, dimension shifts, and quest helpers.";
        m.functions = {
            { "SetDimensionModeEnabled", "SetDimensionModeEnabled(enabled)", "Travel to or from the dark dimension!", "void", { {"enabled", "boolean"} } },
            { "GenerateDimensionMonsters", "GenerateDimensionMonsters(position, max_count)", "", "void", { {"position", "Vector3"}, {"max_count", "number"} } },
            { "DirectionToTargetFromPosition", "DirectionToTargetFromPosition(target, position)", "", "number", { {"target", "Vector3"}, {"position", "Vector3"} } },
            { "CreateShopItem", "CreateShopItem(obj, itemname, itemprice, item_identifier)", "Try to make a shop item given `itemname` and `itemprice`. Returns true if successful, false if the item has already been bought", "boolean", { {"obj", "SceneObject"}, {"itemname?", "string"}, {"itemprice?", "number"}, {"item_identifier?", "string"} } },
            { "DestroyShopItem", "DestroyShopItem(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "ShowShopItemInfo", "ShowShopItemInfo(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "HideShopItemInfo", "HideShopItemInfo(obj)", "", "void", { {"obj", "SceneObject"} } },
            { "EntityActionWait", "EntityActionWait(obj, time)", "", "void", { {"obj", "SceneObject"}, {"time", "number"} } },
            { "ShowTextBubble", "ShowTextBubble(identifier, position, text, max_width)", "Show a text bubble displaying `text`", "SceneObject", { {"identifier", "string"}, {"position", "Vector3"}, {"text", "string"}, {"max_width?", "number"} } },
            { "ShowTextBubbles", "ShowTextBubbles(identifier, position, handle_touches, text_array, max_width)", "Show a text bubble for every string in `text_array`. If `handle_touches` is true, wait until the button is clicked before showing the next bubble. If `handle_touches` is false, wait one second before showing the next bubble", "SceneObject", { {"identifier", "string"}, {"position", "Vector3"}, {"handle_touches", "boolean"}, {"text_array", "table"}, {"max_width?", "number"} } },
            { "ShowQuestBubbles", "ShowQuestBubbles(quest_name, identifier, position, handle_touches, text_array, max_width)", "Show a text bubble for every string in `text_array`, and add the text to the quest log for `quest_name`. If `handle_touches` is true, wait until the button is clicked before showing the next bubble. If `handle_touches` is false, wait one second before showing the next bubble", "SceneObject", { {"quest_name", "string"}, {"identifier", "string"}, {"position", "Vector3"}, {"handle_touches", "boolean"}, {"text_array", "table"}, {"max_width?", "number"} } },
            { "HideTextBubble", "HideTextBubble(bubble_name)", "Hide a TextBubble", "void", { {"bubble_name", "string"} } },
            { "ChestOnLoad", "ChestOnLoad(self)", "Utility function for when a chest is loaded", "void", { {"self", "SceneObject"} } },
            { "ChestOnUse", "ChestOnUse(self)", "Utility function for when a chest is used", "void", { {"self", "SceneObject"} } },
            { "AssembleQuestTrigger", "AssembleQuestTrigger(master)", "Trigger the quest to assemble the mageblade", "void", { {"master", "SceneObject"} } },
            { "FocusAtPointAndWait", "FocusAtPointAndWait(point)", "", "void", { {"point", "Vector3"} } }
        };
        add_mod(m);
    }

}

const ComponentMeta* SwordigoEngineDB::find_component(const std::string& name) const {
    auto cit = m_class_map.find(name);
    if (cit != m_class_map.end()) return &m_components[cit->second];
    auto tit = m_tag_map.find(name);
    if (tit != m_tag_map.end()) return &m_components[tit->second];
    return nullptr;
}

const std::vector<ComponentMeta>& SwordigoEngineDB::all_components() const {
    return m_components;
}

std::vector<std::string> SwordigoEngineDB::get_all_component_class_names() const {
    std::vector<std::string> names;
    names.reserve(m_components.size());
    for (const auto& c : m_components) names.push_back(c.class_name);
    return names;
}

const EnumMeta* SwordigoEngineDB::find_enum(const std::string& name) const {
    auto it = m_enum_map.find(name);
    return (it != m_enum_map.end()) ? &m_enums[it->second] : nullptr;
}

const std::vector<EnumMeta>& SwordigoEngineDB::all_enums() const {
    return m_enums;
}

const LuaModuleMeta* SwordigoEngineDB::find_lua_module(const std::string& module_name) const {
    auto it = m_module_map.find(module_name);
    return (it != m_module_map.end()) ? &m_lua_modules[it->second] : nullptr;
}

const LuaFunctionMeta* SwordigoEngineDB::find_lua_function(const std::string& module_name, const std::string& func_name) const {
    const auto* mod = find_lua_module(module_name);
    if (!mod) return nullptr;
    for (const auto& fn : mod->functions) {
        if (fn.name == func_name) return &fn;
    }
    return nullptr;
}

const std::vector<LuaModuleMeta>& SwordigoEngineDB::all_lua_modules() const {
    return m_lua_modules;
}

std::string SwordigoEngineDB::get_component_html_doc(const std::string& class_name) const {
    const auto* comp = find_component(class_name);
    if (!comp) return "";

    std::ostringstream ss;
    ss << "<div style='font-family: -apple-system, Segoe UI, sans-serif; padding: 6px; color: #abb2bf; font-size: 13px; line-height: 1.4;'>"
       << "<div style='border-bottom: 1px solid #3e4451; padding-bottom: 4px; margin-bottom: 8px;'>"
       << "<span style='color: #61afef; font-weight: bold; font-size: 15px;'>Component: " << comp->class_name << "</span>"
       << " <span style='color: #98c379; font-size: 11px; background: #282c34; padding: 2px 6px; border-radius: 3px;'>[" << comp->category << "]</span>"
       << "<div style='color: #e5c07b; font-size: 12px; margin-top: 2px;'>Protobuf Tag: <code>" << comp->tag_name << "</code></div>"
       << "</div>"
       << "<p style='margin: 0 0 8px 0; color: #dcdfe4;'>" << comp->description << "</p>";

    if (!comp->fields.empty()) {
        ss << "<div style='font-weight: bold; color: #e5c07b; margin-top: 8px; margin-bottom: 4px;'>Fields & Parameters:</div>"
           << "<table style='border-collapse: collapse; width: 100%; font-size: 12px;'>"
           << "<tr style='color: #5c6370; text-align: left;'><th style='padding: 2px 6px;'>Field</th><th style='padding: 2px 6px;'>Type</th><th style='padding: 2px 6px;'>Default</th><th style='padding: 2px 6px;'>Description</th></tr>";
        for (const auto& f : comp->fields) {
            ss << "<tr style='border-top: 1px solid #282c34;'>"
               << "<td style='padding: 3px 6px; color: #e06c75; font-weight: bold;'><code>" << f.name << "</code></td>"
               << "<td style='padding: 3px 6px; color: #d19a66;'><code>" << f.type << "</code></td>"
               << "<td style='padding: 3px 6px; color: #5c6370;'><code>" << f.default_val << "</code></td>"
               << "<td style='padding: 3px 6px; color: #abb2bf;'>" << f.description;
            if (!f.enum_name.empty()) {
                const auto* en = find_enum(f.enum_name);
                if (en) {
                    ss << "<br/><span style='color: #61afef; font-size: 11px;'>Values: ";
                    for (size_t i = 0; i < en->values.size(); ++i) {
                        if (i > 0) ss << ", ";
                        ss << en->values[i].value << "=" << en->values[i].name;
                    }
                    ss << "</span>";
                }
            }
            ss << "</td></tr>";
        }
        ss << "</table>";
    }

    if (!comp->lua_hooks.empty()) {
        ss << "<div style='font-weight: bold; color: #98c379; margin-top: 10px; margin-bottom: 4px;'>Lua Event Callbacks:</div>";
        for (const auto& hook : comp->lua_hooks) {
            ss << "<div style='background: #21252b; padding: 4px 8px; border-radius: 4px; margin-bottom: 4px;'>"
               << "<span style='color: #61afef; font-weight: bold;'>" << hook.event_name << "</span>"
               << " <code style='color: #e5c07b;'>{ String : $ " << hook.signature << " $end }</code>"
               << "<div style='color: #5c6370; font-size: 11px; margin-top: 2px;'>" << hook.description << "</div>"
               << "</div>";
        }
    }

    if (!comp->example_scl.empty()) {
        ss << "<div style='font-weight: bold; color: #5c6370; margin-top: 10px; margin-bottom: 4px;'>Blueprint Snippet:</div>"
           << "<pre style='background: #1e1e1e; padding: 6px; border-radius: 4px; color: #abb2bf; font-size: 11px; margin: 0;'>"
           << comp->example_scl << "</pre>";
    }

    ss << "</div>";
    return ss.str();
}

std::string SwordigoEngineDB::get_field_html_doc(const std::string& class_name, const std::string& field_name) const {
    const auto* comp = find_component(class_name);
    if (!comp) return "";

    for (const auto& f : comp->fields) {
        if (f.name == field_name) {
            std::ostringstream ss;
            ss << "<div style='font-family: -apple-system, Segoe UI, sans-serif; padding: 6px; color: #abb2bf; font-size: 13px;'>"
               << "<span style='color: #e06c75; font-weight: bold; font-size: 14px;'>" << comp->class_name << "::" << f.name << "</span>"
               << " <span style='color: #d19a66;'>(" << f.type << ")</span>"
               << "<p style='margin: 4px 0 6px 0; color: #dcdfe4;'>" << f.description << "</p>"
               << "<div style='color: #5c6370; font-size: 11px;'>Default value: <code>" << f.default_val << "</code></div>";

            if (!f.enum_name.empty()) {
                const auto* en = find_enum(f.enum_name);
                if (en) {
                    ss << "<div style='margin-top: 6px; font-weight: bold; color: #61afef;'>Valid Enum Options:</div><ul style='margin: 2px 0; padding-left: 18px;'>";
                    for (const auto& ev : en->values) {
                        ss << "<li><code>" << ev.value << "</code> (<b>" << ev.name << "</b>) — " << ev.description << "</li>";
                    }
                    ss << "</ul>";
                }
            }
            ss << "</div>";
            return ss.str();
        }
    }
    return "";
}

std::string SwordigoEngineDB::get_enum_html_doc(const std::string& enum_name) const {
    const auto* en = find_enum(enum_name);
    if (!en) return "";

    std::ostringstream ss;
    ss << "<div style='font-family: -apple-system, Segoe UI, sans-serif; padding: 6px; color: #abb2bf; font-size: 13px;'>"
       << "<span style='color: #61afef; font-weight: bold; font-size: 14px;'>Enum: " << en->name << "</span>"
       << "<p style='margin: 4px 0 6px 0; color: #dcdfe4;'>" << en->description << "</p>"
       << "<ul style='margin: 2px 0; padding-left: 18px;'>";
    for (const auto& ev : en->values) {
        ss << "<li><code>" << ev.value << "</code>: <b style='color: #e5c07b;'>" << ev.name << "</b> — " << ev.description << "</li>";
    }
    ss << "</ul></div>";
    return ss.str();
}

std::string SwordigoEngineDB::get_lua_function_html_doc(const std::string& module_name, const std::string& func_name) const {
    const auto* fn = find_lua_function(module_name, func_name);
    if (!fn) return "";

    std::ostringstream ss;
    ss << "<div style='font-family: -apple-system, Segoe UI, sans-serif; padding: 6px; color: #abb2bf; font-size: 13px;'>"
       << "<div style='color: #61afef; font-weight: bold; font-size: 14px;'><code>" << fn->signature << "</code></div>"
       << "<p style='margin: 4px 0 6px 0; color: #dcdfe4;'>" << fn->description << "</p>";
    if (!fn->params.empty()) {
        ss << "<div style='font-weight: bold; color: #e5c07b; margin-top: 4px;'>Parameters:</div><ul style='margin: 2px 0; padding-left: 18px;'>";
        for (const auto& p : fn->params) {
            ss << "<li><code>" << p.first << "</code> — " << p.second << "</li>";
        }
        ss << "</ul>";
    }
    ss << "<div style='color: #5c6370; margin-top: 4px;'>Returns: <code>" << fn->return_type << "</code></div>"
       << "</div>";
    return ss.str();
}

} // namespace ruby::database
