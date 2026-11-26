---@meta
---@diagnostic disable unused-local
---@diagnostic disable undefined-global
---@diagnostic disable undefined-global

---@class SceneObject
SceneObject = {}
---@class Vector3
Vector3 = {}
---@class Rectangle
Rectangle = {}

---@type boolean
inAnotherDimension = false

Mini = {}
AnimationController = {}
Camera = {}
Character = {}
CharController = {}
SnappingMonsterController = {}
CollectableItem = {}
CollisionShape = {}
Entity = {}
EntityController = {}
Game = {}
Health = {}
Damage = {}
Spell = {}
Program = {}
Scene = {}
ItemDrop = {}
KeyframeAnimation = {}
Light = {}
ModelTransformController = {}
MusicPlayer = {}
ObjectLinkController = {}
ParticleEmitter = {}
Properties = {}
PhysicsObject = {}
SoundLibrary = {}
TransformController = {}
TextBubble = {}
Skill = {}
Portal = {}
DoorController = {}
ElevatorController = {}
Rectangle = {}
Math = {}
Touchable = {}
OverlayText = {}

SceneObject = {}

---Get the ID of the current save
---@return string ProfileID
function Mini.GetProfileID() end

---Blend `obj` smoothly from the current animation to `animation` over `time` seconds
---@param obj SceneObject
---@param animation number
---@param time? number
function AnimationController.BlendToAnimation(obj, animation, time) end

---Make the screen shake
function Camera.Rumble() end

---Focus the camera at `obj`'s position, making sure `rect` is visible on the screen
---@param obj SceneObject
---@param rect? Rectangle
function Camera.FocusAtShape(obj, rect) end

---Focus the camera at `point`, making sure `rect` is visible on the screen
---@param point Vector3
---@param rect? Rectangle
function Camera.FocusAtPoint(point, rect) end

---Make the camera immediately move to the currently focused position, without any smoothing
function Camera.JumpToFocus() end

---Make the camera go back to following Hiro
function Camera.ResetFocus() end

---Test if `point` is visible on the screen
---@param point Vector3
---@return boolean visible
function Camera.IsPointVisible(point) end

---Make the camera keep focusing on `obj` as it moves, making sure `rect` is visible on the screen
---@param obj SceneObject
---@param rect? Rectangle
function Camera.FollowShape(obj, rect) end

---Add an item from the inventory, unless it is a unique item
---@param itemname string
function Character.AddItem(itemname) end

---Remove an item, if it is in the inventory
---@param itemname string
function Character.RemoveItem(itemname) end

---Test if an item is in the inventory
---@param itemname string
---@return boolean hasitem
function Character.HasItem(itemname) end

---Get the number of items in the inventory
---@param itemname string
---@return number
function Character.ItemCount(itemname) end

---Add a magic spell
---@param skillname string
function Character.AddSkill(skillname) end

---Test if Hiro has a magic spell
---@param skillname string
---@return boolean hasskill
function Character.HasSkill(skillname) end

---Set the number of coins Hiro has to `count`
---@param count number
function Character.SetNumCoins(count) end

---Get the number of coins Hiro has
---@return number
function Character.NumCoins() end

---Test if a quest has been given
---@param questname string
---@return boolean hasquest
function Character.HasQuest(questname) end

---Test if a quest has been given, but has not been completed
---@param questname string
---@return boolean inprogress
function Character.IsQuestInProgress(questname) end

---Test if a quest has been completed
---@param questname string
---@return boolean completed
function Character.IsQuestCompleted(questname) end

---Give a quest
---@param questname string
function Character.AddQuest(questname) end

---Mark that a quest has been completed
---@param questname string
function Character.SetQuestCompleted(questname) end

---Add a flag to the save
---@param flagname string
function Character.AddFlag(flagname) end

---Test if a flag has been set in this save
---@param flagname string
---@return boolean hasflag
function Character.HasFlag(flagname) end

---Add a flag that applies only to the current level
---@param sceneflagname string
function Character.AddSceneFlag(sceneflagname) end

---Add a flag that applies only to the current level
---@param sceneflagname string
function Character.SetSceneFlag(sceneflagname) end

---Test if a flag has been set in this scene
---@param sceneflagname string
---@return boolean hassceneflag
function Character.HasSceneFlag(sceneflagname) end

---@param obj SceneObject
function Character.RegisterTreasure(obj) end

---@param obj SceneObject
function Character.RegisterTreasureCollection(obj) end

---Add `text` to the quest log for quest `questname`
---@param questname string
---@param text string
function Character.AddQuestText(questname, text) end

---Get the Name for a CollectableItem
---@param obj SceneObject
---@return string name
function CollectableItem.ItemName(obj) end

---Get the Title for a CollectableItem
---@param obj SceneObject
---@return string title
function CollectableItem.ItemTitle(obj) end

---Test if a CollectableItem should trigger a cutscene when picked up
---@param obj SceneObject
---@return boolean requirespickup
function CollectableItem.RequiresPickup(obj) end

---Test if a CollectableItem has been picked up
---@param obj SceneObject
---@return boolean collected
function CollectableItem.IsItemCollected(obj) end

---Set the identifier of a CollectableItem
---@param obj SceneObject
---@param ident string
function CollectableItem.SetItemIdentifier(obj, ident) end

---Set `collision_shape_identifier` to `enabled` for `obj`
---@param obj SceneObject
---@param collision_shape_identifier number
---@param enabled? boolean
function CollisionShape.SetEnabled(obj, collision_shape_identifier, enabled) end

---Disable all CollisionShapes for `obj`
---@param obj SceneObject
function CollisionShape.DisableAll(obj) end

---Test if `collision_shape_identifier` is enabled for `obj`
---@param obj SceneObject
---@param collision_shape_identifier number
---@return boolean enabled
function CollisionShape.IsEnabled(obj, collision_shape_identifier) end

---Test if `obj` is touching a GroundMesh
---@param obj SceneObject
---@return boolean onground
function Entity.IsOnGround(obj) end

---Make an entity face left of right: -1 for left, 1 for right
---@param obj SceneObject
---@param direction number
function Entity.SetFacingDirection(obj, direction) end

---Get the facing direction of `obj`
---@param obj SceneObject
---@return number
function Entity.GetFacingDirection(obj) end

---Enable or disable gravity and physics for `obj`
---@param obj SceneObject
---@param enabled boolean
function Entity.SetPhysicsEnabled(obj, enabled) end

---Get the SceneObject that `obj` is targeting
---@param obj SceneObject
---@return SceneObject target
function EntityController.Target(obj) end

---Get the acceleration (how fast an entity speeds up when beginning to move) for `obj`
---@param obj SceneObject
---@return number acceleration
function EntityController.Acceleration(obj) end

---Test if `obj` is idle (not walking or attacking)
---@param obj SceneObject
---@return boolean idle
function EntityController.IsIdle(obj) end

---Make `obj` perform `action` (an EntityAction)
---@param obj SceneObject
---@param action number
function EntityController.PerformAction(obj, action) end

---@param obj SceneObject
---@return boolean cancelled
function EntityController.IsActionCancelled(obj) end

---Make an entity face left of right: -1 for left, 1 for right
---@param obj SceneObject
---@param direction number
---@param time? number
function EntityController.SetFacingDirection(obj, direction, time) end

---Set the acceleration (how fast an entity speeds up when beginning to move) for `obj`
---@param obj SceneObject
---@param acceleration number
---@param x? boolean
function EntityController.SetAcceleration(obj, acceleration, x) end

---Set the max speed for `obj` to `move_speed`
---@param obj SceneObject
---@param move_speed number
---@param x? boolean
function EntityController.SetMoveSpeed(obj, move_speed, x) end

---Set the animation that should play when `obj` moves to `animation_identifier`
---@param obj SceneObject
---@param animation_identifier number
function EntityController.SetMoveAnimation(obj, animation_identifier) end

---Set MovementBehavior for `obj` to `behaviour`. Options:("none"|"follow"|"fight")
---@param obj SceneObject
---@param behaviour string
function EntityController.SetMovementBehavior(obj, behaviour) end

---Run animation `animation_identifier` for `obj` over `time` seconds
---@param obj SceneObject
---@param animation_identifier number
---@param time number
function EntityController.StartSwing(obj, animation_identifier, time) end

---Show a notification on the screen
---@param notification string|number
function Game.ShowNotification(notification) end

---Flash the screen
function Game.Flash() end

---Fade the screen to black over `time` seconds
---@param time? number
function Game.FadeOut(time) end

---Fade the screen from black to colour over `time` seconds
---@param time? number
function Game.FadeIn(time) end

---Turn cinematic mode on or off. If `animate` is true, the black borders will slide smoothly on or off the screen
---@param enabled boolean
---@param animate boolean
function Game.SetCinematicMode(enabled, animate) end

---Teleport to a `scenename` and spawn in at `portalname`
---@param scenename string
---@param portalname string
function Game.EnterPortal(scenename, portalname) end

---Add one to the value of a counter. Counters are used to stort achievement status
---@param counter string
function Game.IncCounter(counter) end

---@param musicname string
function Game.SetDefaultMusicName(musicname) end

---Get the Title for the item that matches `itemname`
---@param itemname string
---@return string title
function Game.TitleForItem(itemname) end

---Get the name for the current level
---@return string name
function Game.CurrentLevelName() end

---Get the current health (in half-hearts) for `obj`
---@param obj SceneObject
---@return number health
function Health.CurrentHealth(obj) end

---Get the current health (in percentage) for `obj`
---@param obj SceneObject
---@return number percent
function Health.CurrentPercent(obj) end

---Make `obj` immune for `time` seconds
---@param obj SceneObject
---@param time number
function Health.SetImmunityTime(obj, time) end

---Enable or disable damage for obj
---@param obj SceneObject
---@param active boolean
function Damage.SetActive(obj, active) end

---Find what object is casting self
---@param self SceneObject
---@return SceneObject caster
function Spell.CasterObject(self) end

---Find where self is being casted from
---@param self SceneObject
---@return Vector3 point
function Spell.CastPoint(self) end

---Pause the execution of this program for `time` seconds
---@param time number
function Program.Wait(time) end

---This function probably prints to the logcat when debug mode is set, but currently it does nothing
---@param message string
function Program.Print(message) end

---Execute `program_identifier` for `obj`
---@param obj SceneObject
---@param program_identifier? number
function Program.Execute(obj, program_identifier) end

---@param active boolean
function Program.SetKeepActive(active) end

---Realize a cloned SceneObject instance. Use this function after SceneObject()
---@param obj SceneObject
---@return SceneObject obj
function Scene.AddObject(obj) end

---Create a SceneObject instance using `template`, and set its identifier to `identifier`
---@param template string
---@param identifier? string
---@param parent? SceneObject
---@param x? boolean
---@return SceneObject obj
function Scene.CreateObject(template, identifier, parent, x) end

---Get the SceneObject which matches `identifier`
---@param identifier string|number
---@return SceneObject obj
function Scene.Find(identifier) end

---Set the light colour for the entire scene. All numbers should be in range(0.0-1.0) for best results
---@param red number
---@param green number
---@param blue number
function Scene.OverrideLights(red, green, blue) end

---Set the light colour for the scene to (1, 1, 1)
function Scene.ResetLights() end

---Set the hidden status for all objects in `groupname` to `hidden`
---@param groupname string
---@param hidden boolean
function Scene.SetGroupHidden(groupname, hidden) end

---Pause or on pause the scene
---@param paused boolean
function Scene.SetPaused(paused) end

---Make a chest drop all its items
---@param obj SceneObject
function ItemDrop.Trigger(obj) end

---Get the number of items in a chest
---@param obj SceneObject
---@return number
function ItemDrop.NumItems(obj) end

---Set the identifier of a chest drop item
---@param obj SceneObject
---@param itemnum number
---@param identifier string
function ItemDrop.SetItemIdentifier(obj, itemnum, identifier) end

---Get the identifier of a chest drop item
---@param obj SceneObject
---@param itemnum number
---@return string ident
function ItemDrop.ItemIdentifier(obj, itemnum) end

---Test if all the items dropped from a chest have been picked up
---@param obj SceneObject
---@return boolean collected
function ItemDrop.AllItemsCollected(obj) end

---Start or stop an animation for `obj`
---@param obj SceneObject
---@param animation_identifier number
---@param running boolean
function KeyFrameAnimation.SetRunning(obj, animation_identifier, running) end

---Jump to a point in an animation
---@param obj SceneObject
---@param animation_identifier number
---@param time number
function KeyFrameAnimation.SetCurrentTime(obj, animation_identifier, time) end

---Get the number of seconds until an animation finishes
---@param obj SceneObject
---@param animation_identifier number
---@return number time
function KeyFrameAnimation.TimeToCompletion(obj, animation_identifier) end

---Get the number of seconds from `framenum` to the end of `animation_identifier` for `obj`
---@param obj SceneObject
---@param animation_identifier number
---@param framenum number
---@return number time
function KeyFrameAnimation.TimeToFrame(obj, animation_identifier, framenum) end

---Make a Snapper/Carniplant attack
---@param obj SceneObject
function SnappingMonsterController.Attack(obj) end

---Set the brightness of all lights for `obj`
---@param obj SceneObject
---@param intensity number
function Light.SetOverlayIntensity(obj, intensity) end

---Get the brightness of all lights for `obj`
---@param obj SceneObject
---@return number intensity
function Light.OverlayIntensity(obj) end

---Rotate `obj` at `speed` degrees per second
---@param obj SceneObject
---@param speed number
function ModelTransformController.SetRotationSpeed(obj, speed) end

---Rotate `obj` to `angle` degrees
---@param obj SceneObject
---@param angle number
function ModelTransformController.SetRotationAngle(obj, angle) end

---Play `musicname`. The purpose of x and y is currently unknown
---@param musicname string
---@param x? boolean
---@param y? boolean
function MusicPlayer.PlayMusic(musicname, x, y) end

---@param time? number
function MusicPlayer.FadeIn(time) end

---@param time? number
function MusicPlayer.FadeOut(time) end

---Make `child_obj` follow one of `parent_obj`'s bones
---@param child_obj SceneObject
---@param parent_obj SceneObject
---@param bonename string
function ObjectLinkController.LinkToBone(child_obj, parent_obj, bonename) end

---@param obj SceneObject
---@param emitter_identifier string|number
---@param offset Vector3
function ParticleEmitter.SetOriginOffset(obj, emitter_identifier, offset) end

---@param obj SceneObject
---@param emitter_identifier number
---@param parameter number
---@param value number
function ParticleEmitter.SetParameterAtIndex(obj, emitter_identifier, parameter, value) end

---@param obj SceneObject
---@param propertyname string
---@return string property
function Properties.GetProperty(obj, propertyname) end

---@param obj SceneObject
---@param propertyname string
---@param value string
function Properties.SetProperty(obj, propertyname, value) end

---Enable or disable the PhysicsObject component for `obj`
---@param obj SceneObject
---@param enabled boolean
function PhysicsObject.SetEnabled(obj, enabled) end

---Test if the PhysicsObject component if enable for `obj`
---@param obj SceneObject
---@return boolean enabledf
function PhysicsObject.IsEnabled(obj) end

---@param obj SceneObject
---@param direction Vector3
function PhysicsObject.SetGravityDirection(obj, direction) end

---@param obj SceneObject
---@param magnitude number
function PhysicsObject.SetGravityMagnitude(obj, magnitude) end

---@param obj SceneObject
---@param force number
function PhysicsObject.SetDecelerationForce(obj, force) end

---Get the position `obj` was spawned at
---@param obj SceneObject
---@return Vector3 pos
function PhysicsObject.OriginalPosition(obj) end

---Play a sound effect
---@param effectname string
function SoundLibrary.PlayEffect(effectname) end

---@param obj SceneObject
---@param origin Vector3
function TransformController.SetOrigin(obj, origin) end

---Move `obj` to position `translation` over `time` seconds
---@param obj SceneObject
---@param translation Vector3
---@param time number
function TransformController.TranslateTo(obj, translation, time) end

---Move `obj` by `translation` relative to its current position over `time` seconds
---@param obj SceneObject
---@param translation Vector3
---@param time number
function TransformController.TranslateBy(obj, translation, time) end

---Rotate `obj` by `rotation` relative to its current rotation over `time` seconds
---@param obj SceneObject
---@param rotation number
---@param time number
function TransformController.RotateBy(obj, rotation, time) end

---Set the size of `obj` to scale over `time` seconds
---@param obj SceneObject
---@param scale number
---@param time number
function TransformController.ScaleTo(obj, scale, time) end

---Adjust the size of `obj` by scale over `time` seconds
---@param obj SceneObject
---@param scale number
---@param time number
function TransformController.ScaleBy(obj, scale, time) end

---Change the text show in `bubble_obj` to `text`
---@param bubble_obj SceneObject
---@param text string
---@param max_width number
function TextBubble.ShowText(bubble_obj, text, max_width) end

---Enable or disable touch handling for `bubble_obj`
---@param bubble_obj SceneObject
---@param enabled boolean
function TextBubble.SetTouchHandlingEnabled(bubble_obj, enabled) end

---Test if `bubble_obj` has been tapped to skip the text
---@param bubble_obj SceneObject
function TextBubble.IsTextFinished(bubble_obj) end

---Make `obj` start casting an object with the object starting and `position`
---@param obj SceneObject
---@param casted_obj_identifier string
---@param position Vector3
---@return SceneObject casted_obj
function Skill.BeginCasting(obj, casted_obj_identifier, position) end

---Make `obj` finish the spell casting animation
---@param obj SceneObject
function Skill.FinishCasting(obj) end

---Make `obj` finish the spell casting animation and cancel casting the object it was about to cast
---@param obj SceneObject
function Skill.CancelCasting(obj) end

---@param obj SceneObject
---@return Vector3 origin
function Skill.Origin(obj) end

---Open a door
---@param obj SceneObject
function DoorController.Open(obj) end

---Close a door
---@param obj SceneObject
function DoorController.Close(obj) end

---@param elevator SceneObject
---@param mode string
function ElevatorController.SetMode(elevator, mode) end

---Get a random whole number between `min` and `max`
---@param min number
---@param max number
---@return number int
function Math.RandomInt(min, max) end

---Get a random float between `min` and `max`
---@param min number
---@param max number
---@return number float
function Math.RandomFloat(min, max) end

---Get the absolute of `x`
---@param x number
---@return number absolute
function Math.Abs(x) end

---Hide Hiro's weapon
---@param char SceneObject
---@param hidden boolean
function CharController.SetWeaponsHidden(char, hidden) end

---Make Hiro pick up `obj`. The purpose of `x` is currently unknown
---@param char SceneObject
---@param obj SceneObject
---@param x boolean
function CharController.PickupObject(char, obj, x) end

---Make Hiro drop `obj`. The purpose of `x` is currently unknown
---@param char SceneObject
---@param x boolean
function CharController.DropObject(char, x) end

---Get the SceneObject that Hiro is carrying
---@param char SceneObject
---@return SceneObject obj
function CharController.CarriedObject(char) end

---Make a new Rectangle with the given dimensions
---@param x number
---@param y number
---@param width number
---@param height number
---@return Rectangle rect
function Rectangle.New(x, y, width, height) end

---Make a new Vector3
---@param x number
---@param y? number
---@param z? number
---@return Vector3 vector3
function Vector3.New(x, y, z) end

---Get x component
---@param self Vector3
---@return number
function Vector3.x(self) end

---Get y component
---@param self Vector3
---@return number
function Vector3.y(self) end

---Get z component
---@param self Vector3
---@return number
function Vector3.z(self) end

---Get the normal of a Vector3
---@param self Vector3
---@return Vector3 normal
function Vector3.normalized(self) end

---Get the length of a Vector3
---@param self Vector3
---@return number length
function Vector3.length(self) end

---@param angle number
---@return Vector3 vector
function Vector3.FromAngle(angle) end

---@param obj SceneObject
function Portal.Activate(obj) end

---@param obj SceneObject
function Portal.Deactivate(obj) end

---@param obj SceneObject
---@param radius number
function Touchable.SetTouchRadius(obj, radius) end

---@param obj SceneObject
---@param text string
function OverlayText.SetText(obj, text) end

---Travel to or from the dark dimension!
---@param enabled boolean
function SetDimensionModeEnabled(enabled) end

---@param position Vector3
---@param max_count number
function GenerateDimensionMonsters(position, max_count) end

---@param target Vector3
---@param position Vector3
---@return number direction
function DirectionToTargetFromPosition(target, position) end

---Try to make a shop item given `itemname` and `itemprice`. Returns true if successful, false if the item has already been bought
---@param obj SceneObject
---@param itemname? string
---@param itemprice? number
---@param item_identifier? string
---@return boolean successful
function CreateShopItem(obj, itemname, itemprice, item_identifier) end

---@param obj SceneObject
function DestroyShopItem(obj) end

---@param obj SceneObject
function ShowShopItemInfo(obj) end

---@param obj SceneObject
function HideShopItemInfo(obj) end

---@param obj SceneObject
---@param time number
function EntityActionWait(obj, time) end

---Show a text bubble displaying `text`
---@param identifier string
---@param position Vector3
---@param text string
---@param max_width? number
---@return SceneObject obj
function ShowTextBubble(identifier, position, text, max_width) end

---Show a text bubble for every string in `text_array`. If `handle_touches` is true, wait until the button is clicked before showing the next bubble. If `handle_touches` is false, wait one second before showing the next bubble
---@param identifier string
---@param position Vector3
---@param handle_touches boolean
---@param text_array table
---@param max_width? number
---@return SceneObject obj
function ShowTextBubbles(identifier, position, handle_touches, text_array, max_width) end

---Show a text bubble for every string in `text_array`, and add the text to the quest log for `quest_name`. If `handle_touches` is true, wait until the button is clicked before showing the next bubble. If `handle_touches` is false, wait one second before showing the next bubble
---@param quest_name string
---@param identifier string
---@param position Vector3
---@param handle_touches boolean
---@param text_array table
---@param max_width? number
---@return SceneObject obj
function ShowQuestBubbles(quest_name, identifier, position, handle_touches, text_array, max_width) end

---Hide a TextBubble
---@param bubble_name string
function HideTextBubble(bubble_name) end

---Utility function for when a chest is loaded
---@param self SceneObject
function ChestOnLoad(self) end

---Utility function for when a chest is used
---@param self SceneObject
function ChestOnUse(self) end

---Trigger the quest to assemble the mageblade
---@param master SceneObject
function AssembleQuestTrigger(master) end

---@param point Vector3
function FocusAtPointAndWait(point) end

---Add a component to the object
---@param self SceneObject
---@param component_class string
function SceneObject:addComponent(component_class) end

---Clone the object, return the clone. You can realize the clone using Scene.AddObject
---@param self SceneObject
---@return SceneObject obj
function SceneObject:clone() end

---Delete the object
---@param self SceneObject
function SceneObject:destroy() end

---Get the identifier of the object
---@param self SceneObject
---@return string ident
function SceneObject:identifier() end

---Get the position of the object
---@param self SceneObject
---@return Vector3 position
function SceneObject:position() end

---Get the depth (z position) of the object
---@param self SceneObject
---@return number
function SceneObject:depth() end

---Get the rotation of the object
---@param self SceneObject
---@return number rotation
function SceneObject:rotation() end

---Get the scaling of the object
---@param self SceneObject
---@return number scaling
function SceneObject:scaling() end

---Get the velocity of the object
---@param self SceneObject
---@return Vector3
function SceneObject:velocity() end

---@param self SceneObject
---@param hidden boolean
function SceneObject:setHidden(hidden) end

---@param self SceneObject
---@param position Vector3
function SceneObject:setPosition(position) end

---@param self SceneObject
---@param rotation number
function SceneObject:setRotation(rotation) end

---@param self SceneObject
---@param scaling number
function SceneObject:setScaling(scaling) end

---@param self SceneObject
---@param velocity Vector3
function SceneObject:setVelocity(velocity) end

---Prevent the object from being unloaded when it is off screen
---@param self SceneObject
---@param always_active boolean
function SceneObject:setAlwaysActive(always_active) end

---@param self SceneObject
---@param parent SceneObject
function SceneObject:setParentObject(parent) end
