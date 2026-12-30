# CaverEngine Lua API Reference (Generated)

Total verified Lua bindings: **741** | Events: **28**

## AnimationController

### `AnimationController.BlendToAnimation() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/AnimationControllerComponent.cpp:114`

### `AnimationController.TimeToCompletion() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/AnimationControllerComponent.cpp:115`

### `AnimationController.TryBlendToAnimation(arg1: SceneObject, arg2: integer, arg3: number?) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/AnimationControllerComponent.cpp:112`

## Async

### `Async.After(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:500`

### `Async.Cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:504`

### `Async.Every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:502`

### `Async.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:509`

### `Async.Run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:506`

### `Async.WaitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:514`

### `Async.WaitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:512`

### `Async.WaitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:516`

### `Async.Yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:518`

### `Async.after(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:501`

### `Async.cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:505`

### `Async.every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:503`

### `Async.load() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:510`

### `Async.new() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:508`

### `Async.run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:507`

### `Async.running() -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:511`

### `Async.waitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:515`

### `Async.waitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:513`

### `Async.waitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:517`

### `Async.yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:519`

## Button

### `Button:Delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1028`

### `Button:GetDimensions() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:993`

### `Button:GetID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:963`

### `Button:GetPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:973`

### `Button:GetPositionX() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:975`

### `Button:GetPositionY() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:977`

### `Button:GetSize() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:995`

### `Button:GetText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1016`

### `Button:IsDeleted() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1030`

### `Button:IsDragging() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:969`

### `Button:IsPressed() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:965`

### `Button:MakeMovable(arg1: boolean?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1024`

### `Button:OnClick() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1033`

### `Button:OnPress() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1035`

### `Button:OnRelease() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1037`

### `Button:SetAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:998`

### `Button:SetBackgroundAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1000`

### `Button:SetBackgroundColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1004`

### `Button:SetBackgroundResource(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1002`

### `Button:SetBorderColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1006`

### `Button:SetBorderWidth(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1008`

### `Button:SetClickable(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:983`

### `Button:SetCornerRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1010`

### `Button:SetDimensions(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:989`

### `Button:SetHidden(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:979`

### `Button:SetPosition(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:971`

### `Button:SetRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1012`

### `Button:SetScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:987`

### `Button:SetScaling(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:985`

### `Button:SetSize(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:991`

### `Button:SetText(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1014`

### `Button:SetTextColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1022`

### `Button:SetTextScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1019`

### `Button:SetVisible(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:981`

### `Button:SimulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:966`

### `Button:delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1027`

### `Button:getDimensions() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:992`

### `Button:getID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:962`

### `Button:getPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:972`

### `Button:getPositionX() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:974`

### `Button:getPositionY() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:976`

### `Button:getSize() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:994`

### `Button:getText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1015`

### `Button:isDeleted() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1029`

### `Button:isDragging() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:968`

### `Button:isPressed() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:964`

### `Button:makeMovable(arg1: boolean?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1023`

### `Button:onClick() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1032`

### `Button:onPress() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1034`

### `Button:onRelease() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1036`

### `Button:setAlignment() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1026`

### `Button:setAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:997`

### `Button:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1031`

### `Button:setBackgroundAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:999`

### `Button:setBackgroundColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1003`

### `Button:setBackgroundResource(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1001`

### `Button:setBorderColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1005`

### `Button:setBorderWidth(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1007`

### `Button:setClickable(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:982`

### `Button:setConfined() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:996`

### `Button:setCornerRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1009`

### `Button:setDimensions(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:988`

### `Button:setHidden(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:978`

### `Button:setPadding() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1025`

### `Button:setPosition(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:970`

### `Button:setRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1011`

### `Button:setScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:986`

### `Button:setScaling(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:984`

### `Button:setSize(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:990`

### `Button:setText(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1013`

### `Button:setTextColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1021`

### `Button:setTextFont() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1017`

### `Button:setTextScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1018`

### `Button:setTextSizeSp(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1020`

### `Button:setVisible(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:980`

### `Button:simulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:967`

## Camera

### `Camera.FocusAtPoint(arg2: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:948`

### `Camera.FocusAtShape() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:949`

### `Camera.FollowObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:950`

### `Camera.FollowShape() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:951`

### `Camera.GetForwardDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:963`

### `Camera.GetOrbit() -> tuple<3>`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:967`

### `Camera.GetPosition() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:962`

### `Camera.GetViewportBounds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:957`

### `Camera.GetVisibleAreaSize(arg1: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:960`

### `Camera.Is3DMode() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:965`

### `Camera.IsObjectVisible() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:955`

### `Camera.IsPointVisible() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:954`

### `Camera.IsSphereVisible(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:961`

### `Camera.JumpToFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:952`

### `Camera.ProjectRayNormal(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:970`

### `Camera.ProjectRayOrigin(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:969`

### `Camera.ResetFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:947`

### `Camera.Rumble() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:953`

### `Camera.ScreenToWorld(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:959`

### `Camera.Set3DMode(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:964`

### `Camera.SetLockOnTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:968`

### `Camera.SetOrbit(arg1: number?, arg2: number?, arg3: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:966`

### `Camera.WorldToScreen(arg1: number, arg2: number, arg3: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:958`

## Camera3D

### `Camera3D.ConfigureSpringArm(arg1: number, arg2: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1018`

### `Camera3D.Enable(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:975`

### `Camera3D.Focus(arg1: number, arg2: number, arg3: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:990`

### `Camera3D.Follow(arg2: number?, arg3: number?, arg4: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1001`

### `Camera3D.GetArmLength() -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1025`

### `Camera3D.GetFocus() -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1032`

### `Camera3D.GetForwardDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:984`

### `Camera3D.GetOrbit() -> tuple<3>`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:978`

### `Camera3D.GetPosition() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:983`

### `Camera3D.IsActive() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:976`

### `Camera3D.IsSphereVisible(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:989`

### `Camera3D.JumpToFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:981`

### `Camera3D.ProjectRayNormal(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:986`

### `Camera3D.ProjectRayOrigin(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:985`

### `Camera3D.ResetFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:980`

### `Camera3D.Rumble() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:982`

### `Camera3D.ScreenToWorld(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:988`

### `Camera3D.SetLockOnTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:979`

### `Camera3D.SetOrbit(arg1: number?, arg2: number?, arg3: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:977`

### `Camera3D.WorldToScreen(arg1: number, arg2: number, arg3: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:987`

## CharController

### `CharController.CarriedObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:116`

### `CharController.DropObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:118`

### `CharController.PickupObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:117`

### `CharController.SetWeaponsHidden() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:119`

## Character

### `Character.AddFlag() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1655`

### `Character.AddItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1642`

### `Character.AddQuest() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1651`

### `Character.AddQuestText() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1653`

### `Character.AddSceneFlag() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1657`

### `Character.AddSkill() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1645`

### `Character.HasFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1654`

### `Character.HasItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1640`

### `Character.HasQuest() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1648`

### `Character.HasSceneFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1656`

### `Character.HasSkill() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1644`

### `Character.IsQuestCompleted() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1650`

### `Character.IsQuestInProgress() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1649`

### `Character.ItemCount() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1641`

### `Character.NumCoins() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1646`

### `Character.RegisterTreasure() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1658`

### `Character.RegisterTreasureCollection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1659`

### `Character.RemoveItem() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1643`

### `Character.SetNumCoins() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1647`

### `Character.SetQuestCompleted() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1652`

### `Character.SetSceneFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1662`

## CollectableItem

### `CollectableItem.IsItemCollected() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:125`

### `CollectableItem.ItemIdentifier() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:122`

### `CollectableItem.ItemName() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:121`

### `CollectableItem.ItemTitle() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:124`

### `CollectableItem.RequiresPickup() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:126`

### `CollectableItem.SetItemIdentifier() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollectableItemComponent.cpp:123`

## CollisionShape

### `CollisionShape.DisableAll() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:174`

### `CollisionShape.IsEnabled() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:172`

### `CollisionShape.SetEnabled() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:173`

## Component.Entity

### `Component.Entity.FacingDirection(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2572`

### `Component.Entity.Gravity(arg2: number?) -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2571`

## Component.Health

### `Component.Health.CurrentHealth(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2558`

### `Component.Health.MaxHealth(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2559`

## Component.Mana

### `Component.Mana.CurrentMana(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2564`

### `Component.Mana.CurrentManaPercent() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2566`

### `Component.Mana.MaxMana() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2565`

## Component.Physics

### `Component.Physics.GroundDeceleration(arg2: number?) -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2577`

## Damage

### `Damage.IsActive() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DamageComponent.cpp:62`

### `Damage.SetActive() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DamageComponent.cpp:63`

## DoorController

### `DoorController.Close() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DoorControllerComponent.cpp:48`

### `DoorController.Open() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DoorControllerComponent.cpp:47`

## Drawer

### `Drawer:addButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1078`

### `Drawer:getPressedItem() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1080`

### `Drawer:removeAllItems() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1082`

### `Drawer:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1081`

### `Drawer:setStyle() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1079`

## ElevatorController

### `ElevatorController.GetMode() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ElevatorControllerComponent.cpp:119`

### `ElevatorController.SetMode() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ElevatorControllerComponent.cpp:120`

## Entity

### `Entity.GetFacingDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:59`

### `Entity.GetPreviousGroundPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:62`

### `Entity.IsOnGround() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:61`

### `Entity.SetFacingDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:60`

### `Entity.SetPhysicsEnabled() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:63`

## Entity3D

### `Entity3D.CanSee() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2267`

### `Entity3D.GetDetectedTarget() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2260`

### `Entity3D.GetMotion() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2263`

### `Entity3D.GetTarget() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2259`

### `Entity3D.GetTuning() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2262`

### `Entity3D.Jump(arg2: number) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2266`

### `Entity3D.LookAt(arg2: Vector3) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2268`

### `Entity3D.MoveToward(arg2: Vector3, arg5: number?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2265`

### `Entity3D.SetAnimationOverride(arg2: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2270`

### `Entity3D.SetMoveIntent(arg2: Vector3) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2264`

### `Entity3D.SetTarget(arg2: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2261`

### `Entity3D.TryAttack() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2269`

## EntityController

### `EntityController.Acceleration() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:475`

### `EntityController.CancelAction() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:480`

### `EntityController.DefaultAcceleration() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:478`

### `EntityController.DefaultMoveAnimation() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:491`

### `EntityController.DefaultMoveSpeed() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:476`

### `EntityController.FacingDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:468`

### `EntityController.HasRoamBounds() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:484`

### `EntityController.IdleTime() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:483`

### `EntityController.IsActionCancelled() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:481`

### `EntityController.IsIdle() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:482`

### `EntityController.MoveDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:469`

### `EntityController.MoveSpeed() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:474`

### `EntityController.MovementBehavior() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:486`

### `EntityController.PerformAction() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:479`

### `EntityController.RoamBounds() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:485`

### `EntityController.SetAcceleration() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:473`

### `EntityController.SetDefaultMoveSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:477`

### `EntityController.SetFacingDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:470`

### `EntityController.SetMoveAnimation() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:492`

### `EntityController.SetMoveDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:471`

### `EntityController.SetMoveSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:472`

### `EntityController.SetMovementBehavior() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:487`

### `EntityController.SetTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:489`

### `EntityController.StartSwing() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:490`

### `EntityController.Target() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:488`

## Fs

### `Fs.attributes(arg1: string, arg2: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:250`

### `Fs.dir(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:252`

### `Fs.exists(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:251`

### `Fs.mkdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:248`

### `Fs.rmdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:249`

### `Fs.touch(arg1: string, arg2: number?, arg3: number?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:253`

## Fs.Dir

### `Fs.Dir:close() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:259`

## Game

### `Game.CurrentLevelName() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1676`

### `Game.DefaultMusicName() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1678`

### `Game.EnterPortal() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1677`

### `Game.FadeIn() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1673`

### `Game.FadeOut() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1672`

### `Game.Flash() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1675`

### `Game.GotoCredits() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1681`

### `Game.HideItemInfoPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1670`

### `Game.IncCounter() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1680`

### `Game.IsItemUnique() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1668`

### `Game.SetCinematicMode() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1674`

### `Game.SetDefaultMusicName() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1679`

### `Game.ShowItemBuyPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1671`

### `Game.ShowItemInfoPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1669`

### `Game.ShowNotification(arg1: string, arg2: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1666`

### `Game.TitleForItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1667`

## Geometry2D

### `Geometry2D.AngleDifference(arg1: number, arg2: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:373`

### `Geometry2D.BezierInterpolate(arg1: number, arg2: number, arg3: number, arg4: number, arg5: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:377`

### `Geometry2D.ClosestPointOnSegment() -> tuple<2>`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:367`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.DistanceToSegment() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:368`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.Ease(arg1: string, arg2: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:378`

### `Geometry2D.GetOffscreenArrow() -> boolean | number | table`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:379`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.LerpAngle(arg1: number, arg2: number, arg3: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:372`

### `Geometry2D.LineIntersectsLine() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:366`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.MoveToward(arg1: number, arg2: number, arg3: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:374`

### `Geometry2D.PointInCircle() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:370`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.PointInPolygon() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:369`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.PointInTriangle() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:371`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.RotateToward(arg1: number, arg2: number, arg3: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:375`

### `Geometry2D.SegmentIntersectsCircle() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:365`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.SegmentIntersectsRect() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:364`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.SegmentIntersectsSegment() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:363`
- **Guards**: `may_raise_lua_error`

### `Geometry2D.Smoothstep(arg1: number, arg2: number, arg3: number) -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramGeometry2D.cpp:376`

## Global

### `hero: SceneObject`
- **Context**: `console_only` | **Call**: `global` | **Provenance**: `CaverEngine/engine/caver/terminal/TerminalServer.cpp:508`
- **Guards**: `requires_active_scene, console_only`

### `hiro: SceneObject`
- **Context**: `console_only` | **Call**: `global` | **Provenance**: `CaverEngine/engine/caver/terminal/TerminalServer.cpp:510`
- **Guards**: `requires_active_scene, console_only`

## Health

### `Health.CurrentHealth() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:226`

### `Health.CurrentPercent() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:229`

### `Health.HasTakenDamage() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:230`

### `Health.MaxHealth() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:228`

### `Health.MaxMana() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:233`

### `Health.SetCurrentHealth() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:227`

### `Health.SetCurrentMana() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:232`

### `Health.SetImmunityTime() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:231`

## Input3D

### `Input3D.GetMoveVector() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2476`

## Keyboard

### `Keyboard.Close() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:64`

### `Keyboard.GetText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:65`

### `Keyboard.IsDone() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:66`

### `Keyboard.IsOpen() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:67`

### `Keyboard.Open(arg1: string?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:63`

## KeyframeAnimation

### `KeyframeAnimation.Duration() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:136`

### `KeyframeAnimation.SetCurrentTime() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:135`

### `KeyframeAnimation.SetReversed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:134`

### `KeyframeAnimation.SetRunning() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:133`

### `KeyframeAnimation.TimeToCompletion() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:138`

### `KeyframeAnimation.TimeToFrame() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/KeyframeAnimationComponent.cpp:137`

## LNI

### `LNI.Bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:215`

### `LNI.Copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:222`

### `LNI.CopyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:220`

### `LNI.Execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:213`

### `LNI.GetClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:224`

### `LNI.GetSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:237`

### `LNI.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:227`

### `LNI.OpenUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:229`

### `LNI.PlayVideo(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:217`

### `LNI.Quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:232`

### `LNI.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:235`

### `LNI.bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:216`

### `LNI.copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:223`

### `LNI.copyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:221`

### `LNI.execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:214`

### `LNI.getClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:225`

### `LNI.getSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:238`

### `LNI.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:228`

### `LNI.openUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:230`

### `LNI.playVideo(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:218`

### `LNI.quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:233`

### `LNI.setSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:236`

### `LNI.GetClipboard() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:231`

### `LNI.GetDeviceModel() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:235`

### `LNI.GetGameSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:243`

### `LNI.GetLocale() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:236`

### `LNI.GetPlatform() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:233`

### `LNI.GetSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:245`

### `LNI.GetTimeMS() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:237`

### `LNI.GetUnixTime() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:239`

### `LNI.KeepScreenOn(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:250`

### `LNI.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:226`

### `LNI.SetClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:228`

### `LNI.SetGameSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:240`

### `LNI.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:242`

### `LNI.ShowToast(arg1: string) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:248`

### `LNI.Vibrate(arg1: integer) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:246`

### `LNI.copyToClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:230`

### `LNI.getClipboard() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:232`

### `LNI.getGameSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:244`

### `LNI.getPlatform() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:234`

### `LNI.getTimeMS() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:238`

### `LNI.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:227`

### `LNI.setClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:229`

### `LNI.setGameSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:241`

### `LNI.showToast(arg1: string) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:249`

### `LNI.vibrate(arg1: integer) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:247`

## Light

### `Light.OverlayIntensity() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/LightComponent.cpp:142`

### `Light.SetOverlayIntensity() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/LightComponent.cpp:143`

## Math

### `Math.Abs() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:347`

### `Math.RandomFloat() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:345`

### `Math.RandomInt() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:346`

### `Math.Sin() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:348`

## Matrix

### `Matrix.Identity() -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:841`

### `Matrix.LookAt(arg1: Vector3, arg2: Vector3, arg3: Vector3) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:849`

### `Matrix.New() -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:839`

### `Matrix.Ortho(arg1: number, arg2: number, arg3: number, arg4: number, arg5: number, arg6: number) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:853`

### `Matrix.Perspective(arg1: number, arg2: number, arg3: number, arg4: number) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:851`

### `Matrix.Rotate(arg1: Vector3, arg2: number) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:845`

### `Matrix.Scale(arg1: number, arg2: number, arg3: number) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:847`

### `Matrix.Translate(arg1: number, arg2: number, arg3: number) -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:843`

### `Matrix:invert() -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:831`

### `Matrix:transpose() -> Matrix`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:833`

## Mini

### `Mini.Arch() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2481`

### `Mini.DrivePuppet(arg2: number, arg3: number, arg4: number?, arg5: number?, arg6: number?, arg7: integer?, arg8: integer?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2507`

### `Mini.GetEquippedGear() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2511`

### `Mini.GetHero() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2491`

### `Mini.GetHeroAnimState() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2510`

### `Mini.GetLevelName() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2485`

### `Mini.GetProfileID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2483`

### `Mini.GetSceneObject(arg1: string) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2493`

### `Mini.ListMods() -> boolean | string | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2500`

### `Mini.Log() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2502`

### `Mini.Map(arg1: number) -> number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2505`

### `Mini.RecreateHero() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2489`

### `Mini.SceneFindAll(arg1: string?) -> SceneObject | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2495`

### `Mini.SetCoinLimit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2499`

### `Mini.SetControlsHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2487`

### `Mini.SetPuppetEquipment(arg2: string?, arg3: string?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2509`

### `Mini.SetTrinketColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2497`

### `Mini.SpawnPuppet(arg1: string?, arg2: string?, arg3: string?, arg4: number?, arg5: number?, arg6: integer?, arg7: integer?, arg8: integer?) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2506`

### `Mini.ToggleDebug() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2498`

### `Mini.TriggerPuppetSwing(arg2: integer?, arg3: integer?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2508`

### `Mini.arch() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2482`

### `Mini.getHero() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2492`

### `Mini.getLevelName() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2486`

### `Mini.getProfileID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2484`

### `Mini.getSceneObject(arg1: string) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2494`

### `Mini.listMods() -> boolean | string | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2501`

### `Mini.log() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2503`

### `Mini.map(arg1: number) -> number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2504`

### `Mini.recreateHero() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2490`

### `Mini.sceneFindAll(arg1: string?) -> SceneObject | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2496`

### `Mini.setControlsHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2488`

## Mini.Character

### `Mini.Character.CanBeginCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2538`

### `Mini.Character.CanDoSomething() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2537`

### `Mini.Character.CanJump() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2540`

### `Mini.Character.CanPickup() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2542`

### `Mini.Character.CanSwing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2541`

### `Mini.Character.CanUse() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2539`

### `Mini.Character.CancelCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2530`

### `Mini.Character.Die() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2532`

### `Mini.Character.DropQuickly() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2527`

### `Mini.Character.ExpForLevel(arg1: integer) -> integer`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2549`

### `Mini.Character.FinishCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2531`

### `Mini.Character.GetAirJumpUsed() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2524`

### `Mini.Character.GetCoins() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2552`

### `Mini.Character.GetExp() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2547`

### `Mini.Character.GetJumpHeight() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2522`

### `Mini.Character.GetJumpSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2520`

### `Mini.Character.GetLevel() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2545`

### `Mini.Character.GetLevelAttributes() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2550`

### `Mini.Character.GetRunSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2518`

### `Mini.Character.GetWalkSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2516`

### `Mini.Character.Hurt() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2534`

### `Mini.Character.ResetAirJumpCount() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2526`

### `Mini.Character.SetAirJumpUsed(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2525`

### `Mini.Character.SetCoins(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2553`

### `Mini.Character.SetExp(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2548`

### `Mini.Character.SetJumpHeight(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2523`

### `Mini.Character.SetJumpSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2521`

### `Mini.Character.SetLevel(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2546`

### `Mini.Character.SetLevelAttributes(arg1: integer, arg2: integer, arg3: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2551`

### `Mini.Character.SetRunSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2519`

### `Mini.Character.SetWalkSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2517`

### `Mini.Character.StartJumping() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2528`

### `Mini.Character.StartMovingToDirection(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2543`

### `Mini.Character.StopJumping() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2529`

### `Mini.Character.StopMovingToDirection(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2544`

### `Mini.Character.StopSwing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2536`

### `Mini.Character.Swing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2535`

### `Mini.Character.Use() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2533`

## ModData

### `ModData.Delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2584`

### `ModData.Get() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2582`

### `ModData.Keys() -> table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2585`

### `ModData.Save() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2586`

### `ModData.Set() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2583`

## ModelTransformController

### `ModelTransformController.SetOrigin() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:42`

### `ModelTransformController.SetRotationAngle() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:44`

### `ModelTransformController.SetRotationAxis() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:43`

### `ModelTransformController.SetRotationSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:45`

## MusicPlayer

### `MusicPlayer.FadeIn() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:460`

### `MusicPlayer.FadeOut() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:459`

### `MusicPlayer.PlayMusic() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:458`

### `MusicPlayer.TransitionTo(arg1: string, arg2: number?, arg3: number?) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:456`

## ObjectLinkController

### `ObjectLinkController.LinkToBone() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:134`

### `ObjectLinkController.LinkToObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:133`

### `ObjectLinkController.SetLocalOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:131`

### `ObjectLinkController.SetWorldOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:132`

## Overlay

### `Overlay:AddButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1045`

### `Overlay:NewButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1046`

### `Overlay:addButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1044`

### `Overlay:addDrawer() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1047`

### `Overlay:addSeekBar() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1048`

### `Overlay:addTextInput() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1049`

### `Overlay:getPinchFactor() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1060`

### `Overlay:getPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1053`

### `Overlay:isPinching() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1061`

### `Overlay:makeMovable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1058`

### `Overlay:makePinchable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1059`

### `Overlay:remove() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1063`

### `Overlay:separator() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1050`

### `Overlay:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1062`

### `Overlay:setBackgroundAlpha() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1055`

### `Overlay:setBackgroundColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1054`

### `Overlay:setCornerRadius() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1056`

### `Overlay:setDimensions() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1057`

### `Overlay:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1051`

### `Overlay:setPosition() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1052`

## OverlayController

### `OverlayController.AddButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1152`

### `OverlayController.HideAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1159`

### `OverlayController.NewButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1150`

### `OverlayController.NewDrawer() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1154`

### `OverlayController.NewOverlay() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1153`

### `OverlayController.NewSeekBar() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1155`

### `OverlayController.NewTextInput() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1156`

### `OverlayController.RemoveAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1157`

### `OverlayController.addButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1151`

### `OverlayController.removeAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1158`

## OverlayText

### `OverlayText.SetText() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/OverlayTextComponent.cpp:65`

## ParticleEmitter

### `ParticleEmitter.ParameterAtIndex() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:142`

### `ParticleEmitter.SetColor() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:141`

### `ParticleEmitter.SetOriginOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:140`

### `ParticleEmitter.SetParameterAtIndex() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:143`

### `ParticleEmitter.Test() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:139`

## Platform

### `Platform.Bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:215`

### `Platform.Copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:222`

### `Platform.CopyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:220`

### `Platform.Execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:213`

### `Platform.GetClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:224`

### `Platform.GetSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:237`

### `Platform.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:227`

### `Platform.OpenUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:229`

### `Platform.PlayVideo(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:217`

### `Platform.Quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:232`

### `Platform.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:235`

### `Platform.bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:216`

### `Platform.copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:223`

### `Platform.copyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:221`

### `Platform.execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:214`

### `Platform.getClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:225`

### `Platform.getSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:238`

### `Platform.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:228`

### `Platform.openUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:230`

### `Platform.playVideo(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:218`

### `Platform.quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:233`

### `Platform.setSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:236`

## Portal

### `Portal.Activate() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PortalComponent.cpp:40`

### `Portal.Deactivate() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PortalComponent.cpp:41`

## Program

### `Program.Execute() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ProgramComponent.cpp:33`

### `Program.IsRunning() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ProgramComponent.cpp:34`

### `Program.Print() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:49`

### `Program.SetKeepActive(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:50`

### `Program.Wait(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:48`
- **Notes**: The scene scheduler resumes the program after its wait timer expires. This function yields the current Lua coroutine.

## Properties

### `Properties.GetProperty() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PropertiesComponent.cpp:30`

### `Properties.SetProperty() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PropertiesComponent.cpp:29`

## Quaternion

### `Quaternion.FromEuler(arg1: number, arg2: number, arg3: number) -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:815`

### `Quaternion.Identity() -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:813`

### `Quaternion.New() -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:811`

### `Quaternion:invert() -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:801`

### `Quaternion:length() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:797`

### `Quaternion:normalize() -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:799`

### `Quaternion:slerp(arg1: Quaternion, arg2: number) -> Quaternion`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:803`

### `Quaternion:toEuler() -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:805`

## Rectangle

### `Rectangle.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:249`

### `Rectangle:bottom() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:301`

### `Rectangle:left() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:300`

### `Rectangle:right() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:302`

### `Rectangle:toString() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:304`

### `Rectangle:top() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:303`

## Scene

### `Scene.AddObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:963`

### `Scene.CreateObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:961`

### `Scene.Find(arg1: string) -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:959`

### `Scene.HasObject(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:960`

### `Scene.LineOfSight(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:969`
- **Guards**: `may_raise_lua_error`

### `Scene.OverrideLights() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:966`

### `Scene.Raycast(arg1: number, arg2: number, arg3: number, arg4: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:968`
- **Guards**: `may_raise_lua_error`

### `Scene.ResetLights() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:967`

### `Scene.SetGroupHidden() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:965`

### `Scene.SetPaused() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:964`

### `Scene.Spawn(arg1: string, arg2: string?) -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:962`

## SceneObject

### `SceneObject:GetPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1278`

### `SceneObject:SetPosition() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1280`

### `SceneObject:activate() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1270`

### `SceneObject:addComponent() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1272`

### `SceneObject:clone() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1273`

### `SceneObject:depth() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1281`

### `SceneObject:destroy() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1268`

### `SceneObject:getPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1279`

### `SceneObject:identifier() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1264`

### `SceneObject:isAlive() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1267`

### `SceneObject:isHidden() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1265`

### `SceneObject:position() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1276`

### `SceneObject:position2() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1274`

### `SceneObject:rotation() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1283`

### `SceneObject:scaling() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1287`

### `SceneObject:setAlwaysActive() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1269`

### `SceneObject:setDepth() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1282`

### `SceneObject:setHidden() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1266`

### `SceneObject:setParentObject(arg1: SceneObject) -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1271`

### `SceneObject:setPosition() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1277`

### `SceneObject:setPosition2() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1275`

### `SceneObject:setRotation() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1284`

### `SceneObject:setScaling() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1288`

### `SceneObject:setVelocity() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1286`

### `SceneObject:velocity() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1285`

### `SceneObject:Hidden() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1976`

### `SceneObject:Identifier() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1968`

### `SceneObject:Position() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1970`

### `SceneObject:SetHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1974`

### `SceneObject:SetPosition(arg1: number, arg2: number, arg3: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1972`

### `SceneObject:forward() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1982`

### `SceneObject:getPosition3D() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1979`

### `SceneObject:hidden() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1977`

### `SceneObject:identifier() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1969`

### `SceneObject:isOnFloor3D() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1985`

### `SceneObject:lookAt(arg1: number, arg2: number?, arg3: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1980`

### `SceneObject:moveAndSlide(arg1: number, arg2: number, arg3: number, arg4: number?) -> tuple<4>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1984`
- **Guards**: `requires_world3d`

### `SceneObject:position() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1971`

### `SceneObject:right() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1983`

### `SceneObject:rotateY(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1981`

### `SceneObject:setBody3DMode(arg1: integer, arg2: string, arg3: number?, arg4: number?, arg5: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1986`
- **Guards**: `requires_world3d`

### `SceneObject:setHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1975`

### `SceneObject:setPosition(arg1: number, arg2: number, arg3: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1973`

### `SceneObject:setPosition3D(arg1: number, arg2: number, arg3: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1978`

## SeekBar

### `SeekBar:getMax() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1101`

### `SeekBar:getProgress() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1099`

### `SeekBar:isTouching() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1102`

### `SeekBar:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1097`

### `SeekBar:setClickable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1104`

### `SeekBar:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1103`

### `SeekBar:setMax() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1100`

### `SeekBar:setProgress() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1098`

## Skill

### `Skill.BeginCasting() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:167`

### `Skill.CancelCasting() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:169`

### `Skill.FinishCasting() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:168`

### `Skill.Origin() -> Vector3?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:170`

## SnappingMonsterController

### `SnappingMonsterController.Attack() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SnappingMonsterControllerComponent.cpp:54`

## SoundLibrary

### `SoundLibrary.PlayEffect() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/SoundLibrary.cpp:479`

## Spell

### `Spell.CastPoint() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SpellComponent.cpp:64`

### `Spell.CasterObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SpellComponent.cpp:63`

## System

### `System.GetClipboard() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:231`

### `System.GetDeviceModel() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:235`

### `System.GetGameSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:243`

### `System.GetLocale() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:236`

### `System.GetPlatform() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:233`

### `System.GetSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:245`

### `System.GetTimeMS() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:237`

### `System.GetUnixTime() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:239`

### `System.KeepScreenOn(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:250`

### `System.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:226`

### `System.SetClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:228`

### `System.SetGameSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:240`

### `System.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:242`

### `System.ShowToast(arg1: string) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:248`

### `System.Vibrate(arg1: integer) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:246`

### `System.copyToClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:230`

### `System.getClipboard() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:232`

### `System.getGameSpeed() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:244`

### `System.getPlatform() -> string`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:234`

### `System.getTimeMS() -> number`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:238`

### `System.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:227`

### `System.setClipboard(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:229`

### `System.setGameSpeed(arg1: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:241`

### `System.showToast(arg1: string) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:249`

### `System.vibrate(arg1: integer) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramSystem.cpp:247`

## TextBubble

### `TextBubble.IsTextFinished() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TextBubbleComponent.cpp:71`

### `TextBubble.SetTouchHandlingEnabled() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TextBubbleComponent.cpp:72`

### `TextBubble.ShowText() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TextBubbleComponent.cpp:70`

## TextInput

### `TextInput:dismiss() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1137`

### `TextInput:getSelection() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1135`

### `TextInput:getText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1120`

### `TextInput:isFocused() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1133`

### `TextInput:setAlpha() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1127`

### `TextInput:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1136`

### `TextInput:setBackgroundColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1124`

### `TextInput:setBackgroundResource() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1123`

### `TextInput:setClickable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1128`

### `TextInput:setDimensions() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1130`

### `TextInput:setFont() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1132`

### `TextInput:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1122`

### `TextInput:setHint() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1121`

### `TextInput:setPadding() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1131`

### `TextInput:setPosition() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1129`

### `TextInput:setSelection() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1134`

### `TextInput:setText() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1119`

### `TextInput:setTextColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1125`

### `TextInput:setTextSizeSp() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1126`

## Touchable

### `Touchable.SetTouchRadius() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TouchableComponent.cpp:28`

## TransformController

### `TransformController.RotateBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:105`

### `TransformController.RotateTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:108`

### `TransformController.ScaleBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:107`

### `TransformController.ScaleTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:110`

### `TransformController.SetOrigin() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:104`

### `TransformController.TranslateBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:106`

### `TransformController.TranslateTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:109`

## Vector2

### `Vector2.New() -> Vector2`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:727`

### `Vector2:angle(arg1: Vector2) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:717`

### `Vector2:distance(arg1: Vector2) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:713`

### `Vector2:dot(arg1: Vector2) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:715`

### `Vector2:length() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:707`

### `Vector2:lengthSqr() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:709`

### `Vector2:lerp(arg1: Vector2, arg2: number) -> Vector2`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:721`

### `Vector2:normalize() -> Vector2`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:711`

### `Vector2:rotate(arg1: number) -> Vector2`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:719`

## Vector3

### `Vector3.FromAngle() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:65`

### `Vector3.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:64`

### `Vector3:angle() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:219`

### `Vector3:cross() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:223`

### `Vector3:distance() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:221`

### `Vector3:dot() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:222`

### `Vector3:length() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:220`

### `Vector3:normalized() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:224`

### `Vector3:toString() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:225`

### `Vector3:toVector2() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:215`

### `Vector3:x() -> number`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:212`

### `Vector3:y() -> number`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:213`

### `Vector3:z() -> number`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramMath.cpp:214`

### `Vector3.New() -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:779`

### `Vector3:angle(arg1: Vector3) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:767`

### `Vector3:cross(arg1: Vector3) -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:765`

### `Vector3:distance(arg1: Vector3) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:761`

### `Vector3:dot(arg1: Vector3) -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:763`

### `Vector3:length() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:755`

### `Vector3:lengthSqr() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:757`

### `Vector3:lerp(arg1: Vector3, arg2: number) -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:769`

### `Vector3:normalize() -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:759`

### `Vector3:rotateByAxis(arg1: Vector3, arg2: number) -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:773`

### `Vector3:rotateByQuat(arg1: Quaternion) -> Vector3`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scripting/LuaMathBinding.cpp:771`

## World3D

### `World3D.AddRigidImpulse(arg2: Vector3) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2461`

### `World3D.AttachMovingPlatform(arg2: Vector3, arg5: Vector3, arg8: number, arg9: number?, arg10: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2458`
- **Guards**: `requires_world3d`

### `World3D.AttachRigidBody(arg2: string, arg3: number, arg4: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2457`
- **Guards**: `requires_world3d`

### `World3D.ConfigurePlatform(arg2: Vector3, arg5: number, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2456`
- **Guards**: `requires_world3d`

### `World3D.ConfigureTrigger(arg2: number, arg3: string?, arg4: string?, arg5: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2464`
- **Guards**: `requires_world3d`

### `World3D.Enable(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2451`
- **Guards**: `requires_world3d`

### `World3D.FindGroundPath(arg2: Vector3) -> table | table{x,y,z}`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2455`

### `World3D.GetRigidVelocity() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2460`

### `World3D.GetSky() -> boolean | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2469`

### `World3D.GetWind() -> boolean | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2471`

### `World3D.ImportGLB(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2466`

### `World3D.IsEnabled() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2452`
- **Guards**: `requires_world3d`

### `World3D.LoadWMesh(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2465`

### `World3D.OverlapSphere(arg1: number, arg2: number, arg3: number, arg4: number) -> SceneObject | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2454`
- **Guards**: `requires_world3d`

### `World3D.Raycast(arg1: number, arg2: number, arg3: number, arg4: number, arg5: number, arg6: number, arg7: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2453`
- **Guards**: `requires_world3d`

### `World3D.SetPlatformActive(arg2: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2463`
- **Guards**: `requires_world3d`

### `World3D.SetRigidGravityFactor(arg2: number) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2462`

### `World3D.SetRigidVelocity(arg2: Vector3) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2459`

### `World3D.SetSky(arg1: table) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2467`

### `World3D.SetSkyPreset(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2468`

### `World3D.SetWind(arg1: table) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2470`

## async

### `async.After(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:500`

### `async.Cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:504`

### `async.Every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:502`

### `async.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:509`

### `async.Run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:506`

### `async.WaitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:514`

### `async.WaitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:512`

### `async.WaitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:516`

### `async.Yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:518`

### `async.after(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:501`

### `async.cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:505`

### `async.every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:503`

### `async.load() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:510`

### `async.new() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:508`

### `async.run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:507`

### `async.running() -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:511`

### `async.waitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:515`

### `async.waitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:513`

### `async.waitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:517`

### `async.yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:519`

## fs

### `fs.attributes(arg1: string, arg2: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:250`

### `fs.dir(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:252`

### `fs.exists(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:251`

### `fs.mkdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:248`

### `fs.rmdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:249`

### `fs.touch(arg1: string, arg2: number?, arg3: number?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:253`

## lfs

### `lfs.attributes(arg1: string, arg2: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:250`

### `lfs.dir(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:252`

### `lfs.exists(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:251`

### `lfs.mkdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:248`

### `lfs.rmdir(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:249`

### `lfs.touch(arg1: string, arg2: number?, arg3: number?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:253`
