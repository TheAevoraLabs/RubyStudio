# FileRift Components & Schema Reference (Generated)

Total registered components: **96** | Enums: **22**

## Sprite (`SpriteComponent`)
- **Extension Tag**: `100` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:124`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `texture_name` | 1 | `string` | length-delimited | `-` | `-` |

## Model (`ModelComponent`)
- **Extension Tag**: `101` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:125`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `name` | 1 | `string` | length-delimited | `-` | `-` |
| `origin` | 6 | `Vector3` | length-delimited | `-` | `-` |
| `x_rotation` | 4 | `float` | 32-bit | `-` | `0.0f` |
| `y_rotation` | 2 | `float` | 32-bit | `-` | `0.0f` |
| `emission_factor` | 3 | `float` | 32-bit | `-` | `0.0f` |
| `shatter_color` | 5 | `FloatColor` | length-delimited | `-` | `-` |
| `transparent` | 7 | `bool` | varint | `-` | `false` |
| `diffuse_color` | 8 | `FloatColor` | length-delimited | `-` | `-` |

## KeyframeAnimation (`KeyframeAnimationComponent`)
- **Extension Tag**: `102` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:126`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `model_id` | 1 | `int32` | varint | `-` | `-` |
| `name` | 2 | `string` | length-delimited | `-` | `-` |
| `repeating` | 3 | `bool` | varint | `-` | `-` |
| `running` | 5 | `bool` | varint | `-` | `-` |
| `speed_multiplier` | 4 | `float` | 32-bit | `-` | `-` |

## BlendAnimation (`BlendAnimationComponent`)
- **Extension Tag**: `103` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:127`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `animation1_id` | 1 | `int32` | varint | `-` | `-` |
| `animation2_id` | 2 | `int32` | varint | `-` | `-` |
| `blend_time` | 3 | `float` | 32-bit | `-` | `-` |
| `reverse_blend_time` | 4 | `float` | 32-bit | `-` | `-` |

## GroundPolygon (`GroundPolygonComponent`)
- **Extension Tag**: `110` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:128`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `on_collide` | 6 | `Program` | length-delimited | `-` | `-` |
| `vertex` | 1 | `Vector2` | length-delimited | `-` | `-` |
| `polygon` | 2 | `Polygon` | length-delimited | `-` | `-` |
| `collides` | 3 | `bool` | varint | `true` | `-` |
| `min_depth` | 4 | `float` | 32-bit | `-` | `-` |
| `max_depth` | 5 | `float` | 32-bit | `-` | `-` |
| `friction` | 7 | `float` | 32-bit | `-` | `-` |
| `unsafe_ground` | 8 | `bool` | varint | `-` | `-` |

## GroundMesh (`GroundMeshComponent`)
- **Extension Tag**: `111` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:129`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `vertex_data` | 4 | `bytes` | length-delimited | `-` | `-` |
| `indices` | 5 | `bytes` | length-delimited | `-` | `-` |
| `mesh` | 6 | `Mesh` | length-delimited | `-` | `-` |
| `local_aabb` | 7 | `Rectangle` | length-delimited | `-` | `-` |
| `surface_mesh` | 8 | `Mesh` | length-delimited | `-` | `-` |
| `front_mesh` | 9 | `Mesh` | length-delimited | `-` | `-` |
| `color` | 10 | `FloatColor` | length-delimited | `-` | `-` |
| `transparent` | 11 | `bool` | varint | `-` | `-` |

## GroundMeshGenerator (`GroundMeshGeneratorComponent`)
- **Extension Tag**: `112` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:130`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `ground_polygon_id` | 1 | `int32` | varint | `-` | `-` |
| `target_mesh_id` | 2 | `int32` | varint | `-` | `-` |
| `front_texture_mapping_id` | 3 | `int32` | varint | `-` | `-` |
| `surface_texture_mapping_id` | 4 | `int32` | varint | `-` | `-` |
| `random_seed` | 5 | `int32` | varint | `-` | `0` |
| `horiz_noise` | 6 | `float` | 32-bit | `-` | `0.0f` |
| `mesh_type` | 7 | `GroundMeshGeneratorComponent.Type` | varint | `-` | `MeshTypePlain` |
| `surface_width` | 8 | `float` | 32-bit | `-` | `100.0f` |
| `hat_height` | 9 | `float` | 32-bit | `-` | `0.0f` |
| `hat_width_offset1` | 10 | `float` | 32-bit | `-` | `0.0f` |
| `hat_width_offset2` | 11 | `float` | 32-bit | `-` | `0.0f` |

## WaterMesh (`WaterMeshComponent`)
- **Extension Tag**: `114` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:131`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `bounds_shape_id` | 1 | `int32` | varint | `-` | `-` |
| `texture_mapping_id` | 2 | `int32` | varint | `-` | `-` |
| `front_color` | 3 | `FloatColor` | length-delimited | `-` | `-` |
| `surface_color` | 4 | `FloatColor` | length-delimited | `-` | `-` |

## WorldMesh (`WorldMeshComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:132`

## Body3D (`Body3DComponent`)
- **Extension Tag**: `561` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:133`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `capsule_radius` | 1 | `float` | 32-bit | `15` | `-` |
| `capsule_half_height` | 2 | `float` | 32-bit | `20` | `-` |
| `collision_layer` | 3 | `int32` | varint | `2` | `1` |
| `mass` | 4 | `float` | 32-bit | `70` | `1.0f` |
| `step_height` | 5 | `float` | 32-bit | `12` | `-` |
| `floor_snap_length` | 6 | `float` | 32-bit | `5` | `-` |
| `mode` | 7 | `int32` | varint | `0` | `Body3DMode::Static` |
| `shape_type` | 8 | `int32` | varint | `1` | `Body3DShapeType::Box` |
| `box_half_extents` | 9 | `Vector3` | length-delimited | `-` | `-` |

## CharController3D (`CharController3DComponent`)
- **Extension Tag**: `562` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:134`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `acceleration` | 1 | `float` | 32-bit | `1600` | `45.0f` |
| `deceleration` | 2 | `float` | 32-bit | `2100` | `35.0f` |
| `gravity` | 3 | `float` | 32-bit | `-930` | `-25.0f` |
| `look_sensitivity` | 4 | `float` | 32-bit | `1` | `0.004f` |
| `attack_range` | 5 | `float` | 32-bit | `32` | `-` |
| `attack_arc` | 6 | `float` | 32-bit | `35` | `-` |
| `attack_damage` | 7 | `int32` | varint | `15` | `15` |
| `attack_cooldown` | 8 | `float` | 32-bit | `0.35` | `0.35f` |
| `fast_run_drag_threshold` | 9 | `float` | 32-bit | `0.84` | `-` |
| `fast_run_acceleration` | 10 | `float` | 32-bit | `2400` | `-` |
| `jump_speed_scale` | 11 | `float` | 32-bit | `1.46` | `-` |

## Platform3D (`Platform3DComponent`)
- **Extension Tag**: `565` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:135`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `end_offset` | 1 | `Vector3` | length-delimited | `-` | `0.0f, 5.0f, 0.0f` |
| `angular_velocity` | 2 | `Vector3` | length-delimited | `-` | `0.0f, 0.0f, 0.0f` |
| `speed` | 3 | `float` | 32-bit | `2` | `2.0f` |
| `pause_time` | 4 | `float` | 32-bit | `0.5` | `0.5f` |
| `ping_pong` | 5 | `bool` | varint | `true` | `true` |
| `active` | 6 | `bool` | varint | `true` | `true` |

## Trigger3D (`Trigger3DComponent`)
- **Extension Tag**: `566` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:136`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `radius` | 1 | `float` | 32-bit | `2` | `2.0f` |
| `half_extents` | 2 | `Vector3` | length-delimited | `-` | `2.0f, 2.0f, 2.0f` |
| `use_box` | 3 | `bool` | varint | `false` | `false` |
| `target_tag` | 4 | `string` | length-delimited | `hero` | `"hero"` |
| `one_shot` | 5 | `bool` | varint | `false` | `false` |
| `enter_message` | 6 | `int32` | varint | `-` | `0` |
| `exit_message` | 7 | `int32` | varint | `-` | `0` |
| `message_target` | 8 | `string` | length-delimited | `-` | `-` |
| `on_enter` | 9 | `Program` | length-delimited | `-` | `-` |
| `on_exit` | 10 | `Program` | length-delimited | `-` | `-` |

## MonsterAI3D (`MonsterAI3DComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:137`

## NavigationAgent3D (`NavigationAgent3DComponent`)
- **Extension Tag**: `567` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:138`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `enabled` | 1 | `bool` | varint | `true` | `-` |
| `repath_interval` | 2 | `float` | 32-bit | `0.45` | `-` |
| `arrival_radius` | 3 | `float` | 32-bit | `6` | `-` |

## NavigationRegion3D (`NavigationRegion3DComponent`)
- **Extension Tag**: `568` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:139`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `asset` | 1 | `string` | length-delimited | `-` | `-` |
| `enabled` | 2 | `bool` | varint | `true` | `-` |

## WorldWind (`WorldWindComponent`)
- **Extension Tag**: `563` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:140`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `enabled` | 1 | `bool` | varint | `true` | `-` |
| `wind_x` | 2 | `float` | 32-bit | `5.5` | `-` |
| `wind_z` | 3 | `float` | 32-bit | `2.8` | `-` |
| `gust_strength` | 4 | `float` | 32-bit | `1` | `-` |
| `sway_strength` | 5 | `float` | 32-bit | `0.85` | `-` |
| `breeze_rate` | 6 | `float` | 32-bit | `10` | `-` |

## Entity (`EntityComponent`)
- **Extension Tag**: `152` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:141`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `facing_direction` | 1 | `int32` | varint | `1` | `1` |
| `physics_enabled` | 2 | `bool` | varint | `true` | `-` |

## EntityInfo (`EntityInfoComponent`)
- **Extension Tag**: `164` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:142`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `entity_class` | 1 | `string` | length-delimited | `-` | `-` |

## EntityController (`EntityControllerComponent`)
- **Extension Tag**: `161` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:143`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `entity_id` | 1 | `int32` | varint | `-` | `-` |
| `animation_controller_id` | 2 | `int32` | varint | `-` | `-` |
| `default_move_animation_id` | 3 | `int32` | varint | `-` | `-` |
| `roam_area_id` | 4 | `int32` | varint | `-` | `-` |
| `default_move_speed` | 5 | `float` | 32-bit | `-` | `100.0f` |
| `default_acceleration` | 6 | `float` | 32-bit | `-` | `800.0f` |
| `targeting_distance` | 7 | `float` | 32-bit | `-` | `0.0f` |
| `movement_behavior` | 8 | `EntityControllerComponent.MovementBehavior` | varint | `-` | `0` |

## EntityAction (`EntityActionComponent`)
- **Extension Tag**: `162` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:144`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `on_activate` | 1 | `Program` | length-delimited | `-` | `-` |

## CharController (`CharControllerComponent`)
- **Extension Tag**: `151` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:145`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `entity_id` | 7 | `int32` | varint | `-` | `-` |
| `default_animation_controller_id` | 1 | `int32` | varint | `-` | `-` |
| `lift_animation_controller_id` | 9 | `int32` | varint | `-` | `-` |
| `lift_animation_id` | 10 | `int32` | varint | `-` | `-` |
| `drop_animation_id` | 11 | `int32` | varint | `-` | `-` |
| `throw_animation_id` | 12 | `int32` | varint | `-` | `-` |
| `push_animation_id` | 15 | `int32` | varint | `-` | `-` |
| `hurt_animation_id` | 13 | `int32` | varint | `-` | `-` |
| `die_animation_id` | 14 | `int32` | varint | `-` | `-` |
| `jump_sound_id` | 18 | `int32` | varint | `-` | `-` |
| `air_jump_sound_id` | 19 | `int32` | varint | `-` | `-` |
| `jump_land_sound_id` | 20 | `int32` | varint | `-` | `-` |
| `right_weapon_controller_id` | 2 | `int32` | varint | `-` | `-` |
| `left_weapon_controller_id` | 6 | `int32` | varint | `-` | `-` |
| `swing_component_id` | 8 | `int32` | varint | `-` | `-` |
| `normal_run_speed` | 3 | `float` | 32-bit | `-` | `-` |
| `jump_speed` | 4 | `float` | 32-bit | `-` | `250.0f` |
| `normal_max_jump_time` | 5 | `float` | 32-bit | `-` | `-` |
| `fast_run_speed` | 16 | `float` | 32-bit | `-` | `320.0f` |
| `fast_max_jump_time` | 17 | `float` | 32-bit | `-` | `0.11f` |

## HeroEntity (`HeroEntityComponent`)
- **Extension Tag**: `165` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:146`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `on_item_get` | 1 | `Program` | length-delimited | `-` | `-` |

## BushController (`BushControllerComponent`)
- **Extension Tag**: `153` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:147`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `wobble_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `wobble_sound_id` | 2 | `int32` | varint | `-` | `-` |
| `cut_sound_id` | 3 | `int32` | varint | `-` | `-` |

## ElevatorController (`ElevatorControllerComponent`)
- **Extension Tag**: `154` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:148`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `elevation_shape_id` | 1 | `int32` | varint | `-` | `-` |
| `mode` | 2 | `ElevatorControllerComponent.Mode` | varint | `-` | `ModeWait` |

## ModelTransformController (`ModelTransformControllerComponent`)
- **Extension Tag**: `104` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:149`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `model_id` | 1 | `int32` | varint | `-` | `-` |
| `origin` | 2 | `Vector3` | length-delimited | `-` | `-` |
| `rotation_axis` | 3 | `Vector3` | length-delimited | `-` | `-` |
| `rotation_angle` | 4 | `float` | 32-bit | `-` | `0.0f` |
| `rotation_speed` | 5 | `float` | 32-bit | `-` | `0.0f` |

## Properties (`PropertiesComponent`)
- **Extension Tag**: `210` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:150`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `on_load` | 1 | `Program` | length-delimited | `-` | `-` |

## Shadow (`ShadowComponent`)
- **Extension Tag**: `131` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:151`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `width_radius` | 1 | `float` | 32-bit | `-` | `0.0f` |
| `depth_radius` | 2 | `float` | 32-bit | `-` | `0.0f` |
| `offset` | 3 | `Vector3` | length-delimited | `-` | `-` |

## ObjectLinkController (`ObjectLinkControllerComponent`)
- **Extension Tag**: `125` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:152`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `target_object_identifier` | 1 | `string` | length-delimited | `-` | `-` |
| `target_bone_identifier` | 2 | `string` | length-delimited | `-` | `-` |
| `local_offset` | 3 | `Vector3` | length-delimited | `-` | `-` |
| `local_rotation` | 5 | `Vector3` | length-delimited | `-` | `-` |
| `world_offset` | 4 | `Vector3` | length-delimited | `-` | `-` |

## Transform (`TransformComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:153`

## AnimationController (`AnimationControllerComponent`)
- **Extension Tag**: `149` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:154`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `model_id` | 1 | `int32` | varint | `-` | `-` |
| `default_animation_id` | 2 | `int32` | varint | `-` | `-` |
| `self_update` | 3 | `bool` | varint | `-` | `false` |

## CharAnimController (`CharAnimControllerComponent`)
- **Extension Tag**: `150` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:155`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `stand_animation_id` | 4 | `int32` | varint | `-` | `-` |
| `walk_animation_id` | 5 | `int32` | varint | `-` | `-` |
| `jump_animation_id` | 6 | `int32` | varint | `-` | `-` |
| `air_jump_animation_id` | 9 | `int32` | varint | `-` | `-` |
| `fall_animation_id` | 7 | `int32` | varint | `-` | `-` |
| `cast_animation_id` | 8 | `int32` | varint | `-` | `-` |

## Background (`BackgroundComponent`)
- **Extension Tag**: `200` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:156`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `texture_name` | 1 | `string` | length-delimited | `-` | `-` |

## TextureMapping (`TextureMappingComponent`)
- **Extension Tag**: `113` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:157`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `texture_name` | 1 | `string` | length-delimited | `-` | `-` |
| `scale` | 2 | `float` | 32-bit | `-` | `250.0f` |
| `offset` | 3 | `Vector2` | length-delimited | `-` | `-` |

## UtilityShape (`UtilityShapeComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:158`

## CollisionShape (`CollisionShapeComponent`)
- **Extension Tag**: `121` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:159`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `enabled` | 11 | `bool` | varint | `true` | `true` |
| `is_ground` | 2 | `bool` | varint | `-` | `false` |
| `collides` | 3 | `bool` | varint | `-` | `false` |
| `receives_damage` | 4 | `bool` | varint | `-` | `false` |
| `inflicts_damage` | 5 | `bool` | varint | `-` | `false` |
| `min_depth` | 6 | `float` | 32-bit | `-` | `-15.0f` |
| `max_depth` | 7 | `float` | 32-bit | `-` | `15.0f` |
| `special_type` | 8 | `CollisionShapeComponent.SpecialType` | varint | `-` | `0` |
| `friction` | 13 | `float` | 32-bit | `-` | `1.0f` |
| `unsafe_ground` | 14 | `bool` | varint | `-` | `false` |
| `on_collide` | 9 | `Program` | length-delimited | `-` | `-` |
| `on_collision_end` | 10 | `Program` | length-delimited | `-` | `-` |
| `on_receive_damage` | 12 | `Program` | length-delimited | `-` | `-` |

## BoneControlledCollisionShape (`BoneControlledCollisionShapeComponent`)
- **Extension Tag**: `124` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:160`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `controlling_model_id` | 1 | `int32` | varint | `-` | `-` |
| `controlling_bone_name` | 2 | `string` | length-delimited | `-` | `-` |

## Damage (`DamageComponent`)
- **Extension Tag**: `122` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:161`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `min_damage` | 1 | `int32` | varint | `-` | `0` |
| `max_damage` | 5 | `int32` | varint | `-` | `-` |
| `damage_type` | 2 | `DamageType` | varint | `-` | `DamageType_V0` |
| `special_damage_type` | 3 | `SpecialDamageType` | varint | `-` | `SpecialDamageType_V0` |
| `stand_alone` | 4 | `bool` | varint | `-` | `false` |
| `physical_damage_factor` | 6 | `float` | 32-bit | `-` | `1.0f` |
| `magic_damage_factor` | 7 | `float` | 32-bit | `-` | `0.0f` |
| `ignore_target_immunity` | 8 | `bool` | varint | `-` | `false` |
| `can_be_blocked` | 9 | `bool` | varint | `true` | `true` |

## Health (`HealthComponent`)
- **Extension Tag**: `123` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:162`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `max_health` | 1 | `int32` | varint | `-` | `0` |
| `HEALTH_TYPE` | 2 | `HealthComponent.Type` | varint | `-` | `-` |
| `bar_offset` | 3 | `Vector2` | length-delimited | `-` | `-` |

## SwingableWeapon (`SwingableWeaponComponent`)
- **Extension Tag**: `400` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:163`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `model_id` | 1 | `int32` | varint | `-` | `-` |
| `collision_shape_id` | 8 | `int32` | varint | `-` | `-` |
| `base_length` | 10 | `float` | 32-bit | `-` | `50.0f` |
| `glow_length` | 11 | `float` | 32-bit | `-` | `65.0f` |
| `glow_intensity` | 12 | `float` | 32-bit | `-` | `0.0f` |
| `glow_color` | 14 | `FloatColor` | length-delimited | `-` | `-` |
| `width` | 13 | `float` | 32-bit | `-` | `10.0f` |
| `trail_id` | 2 | `int32` | varint | `-` | `-` |
| `glow_trail_id` | 7 | `int32` | varint | `-` | `-` |
| `glow_id` | 9 | `int32` | varint | `-` | `-` |
| `impact_particle_emitter_id` | 4 | `int32` | varint | `-` | `-` |
| `swing_sound_id` | 5 | `int32` | varint | `-` | `-` |
| `damage_impact_sound_id` | 6 | `int32` | varint | `-` | `-` |

## SwingableWeaponController (`SwingableWeaponControllerComponent`)
- **Extension Tag**: `401` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:164`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `controlling_model_id` | 1 | `int32` | varint | `-` | `-` |
| `controlling_bone_name` | 2 | `string` | length-delimited | `-` | `-` |
| `weapon_template_name` | 3 | `string` | length-delimited | `-` | `-` |

## Swing (`SwingComponent`)
- **Extension Tag**: `402` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:165`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `animation_id` | 1 | `int32` | varint | `-` | `-` |
| `swing_left_weapon` | 2 | `bool` | varint | `-` | `true` |
| `swing_right_weapon` | 3 | `bool` | varint | `-` | `true` |
| `start_frame` | 6 | `float` | 32-bit | `-` | `0.0f` |
| `end_frame` | 7 | `float` | 32-bit | `-` | `0.0f` |

## WeaponTrail (`WeaponTrailComponent`)
- **Extension Tag**: `404` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:166`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `color` | 1 | `FloatColor` | length-delimited | `-` | `-` |

## WeaponGlow (`WeaponGlowComponent`)
- **Extension Tag**: `403` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:167`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `color` | 2 | `FloatColor` | length-delimited | `-` | `-` |
| `particle_color` | 3 | `FloatColor` | length-delimited | `-` | `-` |
| `width` | 4 | `float` | 32-bit | `-` | `15.0f` |

## Light (`LightComponent`)
- **Extension Tag**: `130` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:168`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `type` | 1 | `LightComponent.Type` | varint | `-` | `TypeUnknown` |
| `intensity` | 2 | `float` | 32-bit | `-` | `1.0f` |
| `color` | 3 | `FloatColor` | length-delimited | `-` | `-` |
| `linear_attenuation` | 4 | `float` | 32-bit | `-` | `0.0f` |
| `quadratic_attenuation` | 5 | `float` | 32-bit | `-` | `0.0002f` |
| `radius` | 7 | `float` | 32-bit | `-` | `250.0f` |
| `offset` | 6 | `Vector3` | length-delimited | `-` | `-` |

## PhysicsObject (`PhysicsObjectComponent`)
- **Extension Tag**: `159` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:169`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `physics_enabled` | 1 | `bool` | varint | `true` | `true` |
| `gravity_direction` | 2 | `Vector2` | length-delimited | `-` | `-` |
| `gravity_magnitude` | 3 | `float` | 32-bit | `1` | `-` |
| `ground_deceleration` | 4 | `float` | 32-bit | `-` | `0.0f` |
| `air_deceleration` | 5 | `float` | 32-bit | `-` | `-` |
| `max_speed` | 6 | `float` | 32-bit | `-` | `-` |
| `allow_rotation` | 7 | `bool` | varint | `-` | `-` |
| `elasticity` | 8 | `float` | 32-bit | `-` | `-` |

## PhysicsPlatform (`PhysicsPlatformComponent`)
- **Extension Tag**: `163` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:170`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `mass` | 1 | `float` | 32-bit | `-` | `1.0f` |
| `spring_force` | 2 | `float` | 32-bit | `-` | `5.0f` |
| `deceleration_force` | 3 | `float` | 32-bit | `-` | `0.15f` |
| `min_speed` | 4 | `float` | 32-bit | `-` | `0.2f` |

## BreakableObject (`BreakableObjectComponent`)
- **Extension Tag**: `160` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:171`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `breaks_on_impact` | 1 | `bool` | varint | `-` | `false` |
| `num_hits_to_break` | 2 | `int32` | varint | `-` | `0` |
| `required_damage_type` | 3 | `SpecialDamageType` | varint | `-` | `SpecialDamageType_V0` |
| `on_break` | 4 | `Program` | length-delimited | `-` | `-` |

## Shatter (`ShatterComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:172`

## MonsterEntity (`MonsterEntityComponent`)
- **Extension Tag**: `158` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:173`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `on_hurt` | 2 | `Program` | length-delimited | `-` | `-` |
| `on_kill` | 1 | `Program` | length-delimited | `-` | `-` |
| `gives_experience` | 3 | `bool` | varint | `-` | `true` |
| `default_death_animation` | 4 | `bool` | varint | `-` | `true` |

## Attack (`AttackComponent`)
- **Extension Tag**: `306` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:174`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `animation_id` | 1 | `int32` | varint | `-` | `-` |
| `collision_shape_id` | 2 | `int32` | varint | `-` | `-` |
| `attack_area_id` | 3 | `int32` | varint | `-` | `-` |
| `sound_effect_id` | 4 | `int32` | varint | `-` | `-` |
| `on_attack` | 11 | `Program` | length-delimited | `-` | `-` |
| `attack_interval` | 5 | `float` | 32-bit | `-` | `1.0f` |
| `attack_duration` | 6 | `float` | 32-bit | `-` | `0.0f` |
| `damage_start_time` | 7 | `float` | 32-bit | `-` | `0.0f` |
| `damage_end_time` | 8 | `float` | 32-bit | `-` | `1.0f` |
| `damage_start_time2` | 12 | `float` | 32-bit | `-` | `0.0f` |
| `damage_end_time2` | 13 | `float` | 32-bit | `-` | `0.0f` |
| `animation_start_blend_time` | 9 | `float` | 32-bit | `-` | `0.4f` |
| `animation_end_blend_time` | 10 | `float` | 32-bit | `-` | `0.2f` |

## WalkingMonsterController (`WalkingMonsterControllerComponent`)
- **Extension Tag**: `303` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:175`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `walk_animation_id` | 1 | `int32` | varint | `-` | `-` |

## ChargingMonsterController (`ChargingMonsterControllerComponent`)
- **Extension Tag**: `304` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:176`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `walk_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `charge_animation_id` | 2 | `int32` | varint | `-` | `-` |
| `run_animation_id` | 3 | `int32` | varint | `-` | `-` |
| `run_speed` | 4 | `float` | 32-bit | `-` | `230.0f` |
| `run_acceleration` | 5 | `float` | 32-bit | `-` | `300.0f` |

## SnappingMonsterController (`SnappingMonsterControllerComponent`)
- **Extension Tag**: `305` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:177`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `stand_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `attack_animation_id` | 2 | `int32` | varint | `-` | `-` |
| `blend_animation_id` | 3 | `int32` | varint | `-` | `-` |
| `attack_area_id` | 4 | `int32` | varint | `-` | `-` |
| `attack_sound_id` | 5 | `int32` | varint | `-` | `-` |

## LeapingMonsterController (`LeapingMonsterControllerComponent`)
- **Extension Tag**: `307` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:178`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `walk_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `leap_attack_id` | 2 | `int32` | varint | `-` | `-` |

## SkellyMonsterController (`SkellyMonsterControllerComponent`)
- **Extension Tag**: `308` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:179`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `char_controller_id` | 1 | `int32` | varint | `-` | `-` |
| `attack_area_id` | 2 | `int32` | varint | `-` | `-` |

## StaticMonsterController (`StaticMonsterControllerComponent`)
- **Extension Tag**: `309` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:180`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `animation_id` | 1 | `int32` | varint | `-` | `-` |
| `sound_id` | 2 | `int32` | varint | `-` | `-` |

## ShootingMonsterController (`ShootingMonsterControllerComponent`)
- **Extension Tag**: `310` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:181`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `walk_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `shoot_animation_id` | 2 | `int32` | varint | `-` | `-` |

## ProjectileMonsterController (`ProjectileMonsterControllerComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:182`

## BatMonsterController (`BatMonsterControllerComponent`)
- **Extension Tag**: `311` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:183`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `fly_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `flap_sound_id` | 2 | `int32` | varint | `-` | `-` |

## BouncingMonsterController (`BouncingMonsterControllerComponent`)
- **Extension Tag**: `312` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:184`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `jump_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `fall_animation_id` | 2 | `int32` | varint | `-` | `-` |
| `jump_angle` | 3 | `float` | 32-bit | `-` | `4010.7043457f` |
| `jump_speed` | 4 | `float` | 32-bit | `-` | `450.0f` |

## MonsterDeathController (`MonsterDeathControllerComponent`)
- **Extension Tag**: `313` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:185`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |

## GenericMonsterController (`GenericMonsterControllerComponent`)
- **Extension Tag**: `314` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:186`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `walk_animation_id` | 1 | `int32` | varint | `-` | `-` |

## ParticleEmitter (`ParticleEmitterComponent`)
- **Extension Tag**: `250` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:187`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `parent_emitter_id` | 5 | `int32` | varint | `-` | `-` |
| `model_binding_id` | 3 | `int32` | varint | `-` | `-` |
| `local_system` | 8 | `bool` | varint | `-` | `false` |
| `max_particles` | 4 | `int32` | varint | `-` | `30` |
| `destroy_when_finished` | 6 | `bool` | varint | `-` | `false` |
| `particle_id` | 2 | `int32` | varint | `-` | `-` |
| `emitter` | 7 | `ParticleEmitter` | length-delimited | `-` | `-` |
| `gravity` | 9 | `Vector3` | length-delimited | `-` | `-` |
| `rotation` | 10 | `Vector3` | length-delimited | `-` | `-` |

## Particle (`ParticleComponent`)
- **Extension Tag**: `251` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:188`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `texture_name` | 1 | `string` | length-delimited | `-` | `-` |
| `size` | 2 | `float` | 32-bit | `-` | `0.0f` |

## MagicParticleEmitter (`MagicParticleEmitterComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:189`

## FireEmitter (`FireEmitterComponent`)
- **Extension Tag**: `253` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:190`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `light_id` | 3 | `int32` | varint | `-` | `-` |
| `origin` | 2 | `Vector2` | length-delimited | `-` | `-` |
| `origin3` | 9 | `Vector3` | length-delimited | `-` | `-` |
| `color` | 5 | `FloatColor` | length-delimited | `-` | `-` |
| `particle_interval` | 6 | `float` | 32-bit | `-` | `0.1f` |
| `particle_max_age` | 7 | `float` | 32-bit | `-` | `0.9f` |
| `particle_spread` | 8 | `Vector3` | length-delimited | `-` | `-` |

## SimpleGlow (`SimpleGlowComponent`)
- **Extension Tag**: `254` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:191`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `color` | 1 | `FloatColor` | length-delimited | `-` | `-` |
| `size` | 2 | `float` | 32-bit | `-` | `20.0f` |
| `num_segments` | 3 | `int32` | varint | `-` | `10` |
| `depth` | 4 | `float` | 32-bit | `-` | `0.0f` |
| `offset` | 7 | `Vector2` | length-delimited | `-` | `-` |
| `pulse_amount` | 5 | `float` | 32-bit | `-` | `0.0f` |
| `pulse_time` | 6 | `float` | 32-bit | `-` | `0.0f` |

## ParticleObject (`ParticleObjectComponent`)
- **Extension Tag**: `255` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:192`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `model_id` | 1 | `int32` | varint | `-` | `-` |

## OrbitController (`OrbitControllerComponent`)
- **Extension Tag**: `256` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:193`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `rotation_axis` | 1 | `Vector3` | length-delimited | `-` | `-` |
| `rotation_speed` | 2 | `float` | 32-bit | `-` | `0.0f` |
| `orbit_distance` | 3 | `float` | 32-bit | `-` | `0.0f` |

## PortalEffect (`PortalEffectComponent`)
- **Extension Tag**: `507` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:194`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `polygon_id` | 1 | `int32` | varint | `-` | `-` |
| `texture_mapping_id` | 2 | `int32` | varint | `-` | `-` |
| `color` | 3 | `FloatColor` | length-delimited | `-` | `-` |
| `speed` | 4 | `Vector3` | length-delimited | `-` | `-` |

## ParticleField (`ParticleFieldComponent`)
- **Extension Tag**: `257` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:195`

## SoundEffect (`SoundEffectComponent`)
- **Extension Tag**: `140` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:196`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `name` | 1 | `string` | length-delimited | `-` | `-` |
| `volume` | 3 | `float` | 32-bit | `1` | `1.0f` |
| `delay` | 2 | `float` | 32-bit | `-` | `0.0f` |

## Portal (`PortalComponent`)
- **Extension Tag**: `500` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:197`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `trigger_shape_id` | 4 | `int32` | varint | `-` | `-` |
| `destination_scene_name` | 1 | `string` | length-delimited | `-` | `-` |
| `spawn_point_name` | 2 | `string` | length-delimited | `-` | `-` |
| `tap_to_enter` | 3 | `bool` | varint | `-` | `false` |

## SpawnPoint (`SpawnPointComponent`)
- **Extension Tag**: `501` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:198`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `facing_direction` | 1 | `int32` | varint | `-` | `1` |
| `spawn_offset` | 2 | `Vector3` | length-delimited | `-` | `-` |

## Touchable (`TouchableComponent`)
- **Extension Tag**: `504` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:199`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `touch_radius` | 1 | `float` | 32-bit | `-` | `90.0f` |
| `on_touch` | 2 | `Program` | length-delimited | `-` | `-` |

## PressureTrigger (`PressureTriggerComponent`)
- **Extension Tag**: `155` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:200`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `max_height_offset` | 1 | `float` | 32-bit | `-` | `5.0f` |
| `stay_pressed` | 4 | `bool` | varint | `-` | `true` |
| `on_press` | 2 | `Program` | length-delimited | `-` | `-` |
| `on_release` | 3 | `Program` | length-delimited | `-` | `-` |

## DoorController (`DoorControllerComponent`)
- **Extension Tag**: `156` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:201`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `animation_controller_id` | 1 | `int32` | varint | `-` | `-` |
| `animation_id` | 2 | `int32` | varint | `-` | `-` |
| `close_sound_id` | 5 | `int32` | varint | `-` | `-` |
| `open_sound_id` | 6 | `int32` | varint | `-` | `-` |
| `open` | 4 | `bool` | varint | `-` | `false` |

## RotatingBackground (`RotatingBackgroundComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:202`

## CollectableItem (`CollectableItemComponent`)
- **Extension Tag**: `502` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:203`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `type` | 1 | `CollectableItemComponent.Type` | varint | `-` | `TYPE_UNKNOWN` |
| `value` | 2 | `int32` | varint | `-` | `0` |
| `item_name` | 5 | `string` | length-delimited | `-` | `-` |
| `identifier` | 4 | `string` | length-delimited | `-` | `-` |
| `requires_pickup` | 6 | `bool` | varint | `-` | `false` |
| `on_collect` | 3 | `Program` | length-delimited | `-` | `-` |

## ItemDrop (`ItemDropComponent`)
- **Extension Tag**: `505` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:204`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `item_name` | 1 | `string` | length-delimited | `-` | `-` |
| `item_identifier` | 2 | `string` | length-delimited | `-` | `-` |
| `drop_entry` | 3 | `ItemDropComponent.ItemDropEntry` | length-delimited | `-` | `-` |
| `can_drop_multiple_items` | 4 | `bool` | varint | `-` | `true` |
| `can_drop_default_items` | 5 | `bool` | varint | `-` | `false` |

## Program (`ProgramComponent`)
- **Extension Tag**: `157` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:205`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `enabled` | 3 | `bool` | varint | `-` | `false` |
| `execute_once` | 1 | `bool` | varint | `-` | `true` |
| `trigger` | 4 | `ProgramComponent.Trigger` | varint | `TRIGGER_ACTIVATE` | `TriggerActivate` |
| `program` | 2 | `Program` | length-delimited | `-` | `-` |

## OverlayText (`OverlayTextComponent`)
- **Extension Tag**: `506` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:206`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `text` | 1 | `string` | length-delimited | `-` | `-` |
| `text_offset` | 2 | `Vector2` | length-delimited | `-` | `-` |
| `sprite_name` | 3 | `string` | length-delimited | `-` | `-` |
| `sprite_offset` | 4 | `Vector2` | length-delimited | `-` | `-` |

## TextBubble (`TextBubbleComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:207`

## TransformController (`TransformControllerComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:208`

## MagicBomb (`MagicBombComponent`)
- **Extension Tag**: `556` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:209`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `color` | 1 | `FloatColor` | length-delimited | `-` | `-` |

## MagicBolt (`MagicBoltComponent`)
- **Extension Tag**: `550` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:210`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `swoosh_sound_id` | 2 | `int32` | varint | `-` | `-` |
| `hit_sound_id` | 3 | `int32` | varint | `-` | `-` |
| `color` | 4 | `FloatColor` | length-delimited | `-` | `-` |
| `speed` | 5 | `float` | 32-bit | `-` | `0.0f` |

## MagicHookshot (`MagicHookshotComponent`)
- **Extension Tag**: `557` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:211`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `swoosh_sound_id` | 2 | `int32` | varint | `-` | `-` |
| `hit_sound_id` | 3 | `int32` | varint | `-` | `-` |
| `ground_hit_sound_id` | 5 | `int32` | varint | `-` | `-` |
| `color` | 4 | `FloatColor` | length-delimited | `-` | `-` |

## HookshotTrail (`HookshotTrailComponent`)
- **Extension Tag**: `0` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:212`

## DimensionSpell (`DimensionSpellComponent`)
- **Extension Tag**: `560` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:213`

## DimensionObject (`DimensionObjectComponent`)
- **Extension Tag**: `559` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:214`

## MagicExplosion (`MagicExplosionComponent`)
- **Extension Tag**: `551` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:215`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `color` | 3 | `FloatColor` | length-delimited | `-` | `-` |
| `radius` | 4 | `float` | 32-bit | `-` | `100.0f` |
| `duration` | 5 | `float` | 32-bit | `-` | `0.3f` |
| `sound_id` | 2 | `int32` | varint | `-` | `-` |

## Skill (`SkillComponent`)
- **Extension Tag**: `552` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:216`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `cast_finish_animation_id` | 1 | `int32` | varint | `-` | `-` |
| `cast_object_template_name` | 3 | `string` | length-delimited | `-` | `-` |
| `origin` | 2 | `Vector2` | length-delimited | `-` | `-` |

## MagicSpellCast (`MagicSpellCastComponent`)
- **Extension Tag**: `553` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:217`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `sound_effect_id` | 2 | `int32` | varint | `-` | `-` |

## FireBreath (`FireBreathComponent`)
- **Extension Tag**: `554` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:218`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `particle_emitter_id` | 1 | `int32` | varint | `-` | `-` |
| `swoosh_sound_id` | 2 | `int32` | varint | `-` | `-` |
| `color` | 3 | `FloatColor` | length-delimited | `-` | `-` |

## ProjectileController (`ProjectileControllerComponent`)
- **Extension Tag**: `555` | **Provenance**: `CaverEngine/engine/caver/component/ComponentFactory.cpp:219`

| Field | Tag | Type | Wire | Schema Default | Runtime Default |
|---|---|---|---|---|---|
| `align_object_rotation` | 1 | `bool` | varint | `-` | `true` |
| `break_on_ground_collision` | 2 | `bool` | varint | `-` | `true` |
