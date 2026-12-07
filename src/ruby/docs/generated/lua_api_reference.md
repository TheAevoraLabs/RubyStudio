# CaverEngine Lua API Reference (Generated)

Total verified Lua bindings: **765** | Events: **28**

## AnimationController

### `AnimationController.BlendToAnimation() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/AnimationControllerComponent.cpp:76`

### `AnimationController.TimeToCompletion() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/AnimationControllerComponent.cpp:77`

## Async

### `Async.After(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:504`

### `Async.Cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:508`

### `Async.Every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:506`

### `Async.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:513`

### `Async.Run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:510`

### `Async.WaitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:518`

### `Async.WaitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:516`

### `Async.WaitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:520`

### `Async.Yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:522`

### `Async.after(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:505`

### `Async.cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:509`

### `Async.every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:507`

### `Async.load() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:514`

### `Async.new() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:512`

### `Async.run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:511`

### `Async.running() -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:515`

### `Async.waitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:519`

### `Async.waitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:517`

### `Async.waitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:521`

### `Async.yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:523`

## Button

### `Button:Delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1014`

### `Button:GetDimensions() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:979`

### `Button:GetID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:949`

### `Button:GetPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:959`

### `Button:GetPositionX() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:961`

### `Button:GetPositionY() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:963`

### `Button:GetSize() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:981`

### `Button:GetText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1002`

### `Button:IsDeleted() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1016`

### `Button:IsDragging() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:955`

### `Button:IsPressed() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:951`

### `Button:MakeMovable(arg1: boolean?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1010`

### `Button:OnClick() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1019`

### `Button:OnPress() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1021`

### `Button:OnRelease() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1023`

### `Button:SetAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:984`

### `Button:SetBackgroundAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:986`

### `Button:SetBackgroundColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:990`

### `Button:SetBackgroundResource(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:988`

### `Button:SetBorderColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:992`

### `Button:SetBorderWidth(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:994`

### `Button:SetClickable(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:969`

### `Button:SetCornerRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:996`

### `Button:SetDimensions(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:975`

### `Button:SetHidden(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:965`

### `Button:SetPosition(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:957`

### `Button:SetRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:998`

### `Button:SetScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:973`

### `Button:SetScaling(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:971`

### `Button:SetSize(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:977`

### `Button:SetText(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1000`

### `Button:SetTextColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1008`

### `Button:SetTextScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1005`

### `Button:SetVisible(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:967`

### `Button:SimulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:952`

### `Button:delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1013`

### `Button:getDimensions() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:978`

### `Button:getID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:948`

### `Button:getPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:958`

### `Button:getPositionX() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:960`

### `Button:getPositionY() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:962`

### `Button:getSize() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:980`

### `Button:getText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1001`

### `Button:isDeleted() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1015`

### `Button:isDragging() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:954`

### `Button:isPressed() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:950`

### `Button:makeMovable(arg1: boolean?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1009`

### `Button:onClick() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1018`

### `Button:onPress() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1020`

### `Button:onRelease() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1022`

### `Button:setAlignment() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1012`

### `Button:setAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:983`

### `Button:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1017`

### `Button:setBackgroundAlpha(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:985`

### `Button:setBackgroundColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:989`

### `Button:setBackgroundResource(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:987`

### `Button:setBorderColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:991`

### `Button:setBorderWidth(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:993`

### `Button:setClickable(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:968`

### `Button:setConfined() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:982`

### `Button:setCornerRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:995`

### `Button:setDimensions(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:974`

### `Button:setHidden(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:964`

### `Button:setPadding() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1011`

### `Button:setPosition(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:956`

### `Button:setRadius(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:997`

### `Button:setScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:972`

### `Button:setScaling(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:970`

### `Button:setSize(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:976`

### `Button:setText(arg1: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:999`

### `Button:setTextColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1007`

### `Button:setTextFont() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1003`

### `Button:setTextScale(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1004`

### `Button:setTextSizeSp(arg1: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1006`

### `Button:setVisible(arg1: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:966`

### `Button:simulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:953`

## ButtonController

### `ButtonController.Create(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1152`

### `ButtonController.Delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1158`

### `ButtonController.DeleteAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1163`

### `ButtonController.GetButton() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1153`

### `ButtonController.GetPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1178`

### `ButtonController.GetPositionX() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1176`

### `ButtonController.GetPositionY() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1177`

### `ButtonController.IsDragging() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1162`

### `ButtonController.IsPressed() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1159`

### `ButtonController.MakeMovable(arg2: boolean?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1154`

### `ButtonController.New(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1150`

### `ButtonController.SetAlignment() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1175`

### `ButtonController.SetAlpha(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1164`

### `ButtonController.SetBackgroundAlpha(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1181`

### `ButtonController.SetBackgroundColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1169`

### `ButtonController.SetBackgroundResource(arg2: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1180`

### `ButtonController.SetBorderColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1170`

### `ButtonController.SetBorderWidth(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1171`

### `ButtonController.SetClickable(arg2: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1155`

### `ButtonController.SetCornerRadius(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1172`

### `ButtonController.SetDimensions(arg2: number, arg3: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1174`

### `ButtonController.SetHidden(arg2: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1156`

### `ButtonController.SetPadding() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1173`

### `ButtonController.SetPosition(arg2: number, arg3: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1179`

### `ButtonController.SetScaling(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1165`

### `ButtonController.SetText(arg2: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1166`

### `ButtonController.SetTextColor() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1168`

### `ButtonController.SetTextScale(arg2: number) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1167`

### `ButtonController.SetVisible(arg2: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1157`

### `ButtonController.SimulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1160`

### `ButtonController.new(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1151`

### `ButtonController.simulateClick() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1161`

## Camera

### `Camera.FocusAtPoint(arg2: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:964`

### `Camera.FocusAtShape() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:965`

### `Camera.FollowObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:966`

### `Camera.FollowShape() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:967`

### `Camera.GetForwardDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:979`

### `Camera.GetOrbit() -> tuple<3>`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:983`

### `Camera.GetPosition() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:978`

### `Camera.GetViewportBounds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:973`

### `Camera.GetVisibleAreaSize(arg1: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:976`

### `Camera.Is3DMode() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:981`

### `Camera.IsObjectVisible() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:971`

### `Camera.IsPointVisible() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:970`

### `Camera.IsSphereVisible(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:977`

### `Camera.JumpToFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:968`

### `Camera.ProjectRayNormal(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:986`

### `Camera.ProjectRayOrigin(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:985`

### `Camera.ResetFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:963`

### `Camera.Rumble() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:969`

### `Camera.ScreenToWorld(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:975`

### `Camera.Set3DMode(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:980`

### `Camera.SetLockOnTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:984`

### `Camera.SetOrbit(arg1: number?, arg2: number?, arg3: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:982`

### `Camera.WorldToScreen(arg1: number, arg2: number, arg3: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:974`

## Camera3D

### `Camera3D.ConfigureSpringArm(arg1: number, arg2: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1034`

### `Camera3D.Enable(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:991`

### `Camera3D.Focus(arg1: number, arg2: number, arg3: number) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1006`

### `Camera3D.Follow(arg2: number?, arg3: number?, arg4: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1017`

### `Camera3D.GetArmLength() -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1041`

### `Camera3D.GetFocus() -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1048`

### `Camera3D.GetForwardDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1000`

### `Camera3D.GetOrbit() -> tuple<3>`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:994`

### `Camera3D.GetPosition() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:999`

### `Camera3D.IsActive() -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:992`

### `Camera3D.IsSphereVisible(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1005`

### `Camera3D.JumpToFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:997`

### `Camera3D.ProjectRayNormal(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1002`

### `Camera3D.ProjectRayOrigin(arg1: number, arg2: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1001`

### `Camera3D.ResetFocus() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:996`

### `Camera3D.Rumble() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:998`

### `Camera3D.ScreenToWorld(arg1: number, arg2: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1004`

### `Camera3D.SetLockOnTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:995`

### `Camera3D.SetOrbit(arg1: number?, arg2: number?, arg3: number?) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:993`

### `Camera3D.WorldToScreen(arg1: number, arg2: number, arg3: number) -> number?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/CameraController.cpp:1003`

## CharController

### `CharController.CarriedObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:117`

### `CharController.DropObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:119`

### `CharController.PickupObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:118`

### `CharController.SetWeaponsHidden() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CharControllerComponent.cpp:120`

## Character

### `Character.AddFlag() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1256`

### `Character.AddItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1243`

### `Character.AddQuest() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1252`

### `Character.AddQuestText() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1254`

### `Character.AddSceneFlag() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1258`

### `Character.AddSkill() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1246`

### `Character.HasFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1255`

### `Character.HasItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1241`

### `Character.HasQuest() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1249`

### `Character.HasSceneFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1257`

### `Character.HasSkill() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1245`

### `Character.IsQuestCompleted() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1251`

### `Character.IsQuestInProgress() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1250`

### `Character.ItemCount() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1242`

### `Character.NumCoins() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1247`

### `Character.RegisterTreasure() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1259`

### `Character.RegisterTreasureCollection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1260`

### `Character.RemoveItem() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1244`

### `Character.SetNumCoins() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1248`

### `Character.SetQuestCompleted() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1253`

### `Character.SetSceneFlag() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1263`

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
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:166`

### `CollisionShape.IsEnabled() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:164`

### `CollisionShape.SetEnabled() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/CollisionShapeComponent.cpp:165`

## Component.Entity

### `Component.Entity.FacingDirection(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2475`

### `Component.Entity.Gravity(arg2: number?) -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2474`

## Component.Health

### `Component.Health.CurrentHealth(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2461`

### `Component.Health.MaxHealth(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2462`

## Component.Mana

### `Component.Mana.CurrentMana(arg2: integer?) -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2467`

### `Component.Mana.CurrentManaPercent() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2469`

### `Component.Mana.MaxMana() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2468`

## Component.Physics

### `Component.Physics.GroundDeceleration(arg2: number?) -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2480`

## Damage

### `Damage.IsActive() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DamageComponent.cpp:55`

### `Damage.SetActive() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DamageComponent.cpp:56`

## DoorController

### `DoorController.Close() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DoorControllerComponent.cpp:48`

### `DoorController.Open() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/DoorControllerComponent.cpp:47`

## Drawer

### `Drawer:addButton(arg1: number?, arg2: number?, arg3: number?, arg4: number?, arg5: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1064`

### `Drawer:getPressedItem() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1066`

### `Drawer:removeAllItems() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1068`

### `Drawer:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1067`

### `Drawer:setStyle() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1065`

## ElevatorController

### `ElevatorController.GetMode() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ElevatorControllerComponent.cpp:118`

### `ElevatorController.SetMode() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ElevatorControllerComponent.cpp:119`

## Entity

### `Entity.GetFacingDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:67`

### `Entity.GetPreviousGroundPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:70`

### `Entity.IsOnGround() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:69`

### `Entity.SetFacingDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:68`

### `Entity.SetPhysicsEnabled() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityComponent.cpp:71`

## Entity3D

### `Entity3D.CanSee() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2255`

### `Entity3D.GetDetectedTarget() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2248`

### `Entity3D.GetMotion() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2251`

### `Entity3D.GetTarget() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2247`

### `Entity3D.GetTuning() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2250`

### `Entity3D.Jump(arg2: number) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2254`

### `Entity3D.LookAt(arg2: Vector3) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2256`

### `Entity3D.MoveToward(arg2: Vector3, arg5: number?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2253`

### `Entity3D.SetAnimationOverride(arg2: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2258`

### `Entity3D.SetMoveIntent(arg2: Vector3) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2252`

### `Entity3D.SetTarget(arg2: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2249`

### `Entity3D.TryAttack() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2257`

## EntityController

### `EntityController.Acceleration() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:470`

### `EntityController.CancelAction() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:475`

### `EntityController.DefaultAcceleration() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:473`

### `EntityController.DefaultMoveAnimation() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:486`

### `EntityController.DefaultMoveSpeed() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:471`

### `EntityController.FacingDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:463`

### `EntityController.HasRoamBounds() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:479`

### `EntityController.IdleTime() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:478`

### `EntityController.IsActionCancelled() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:476`

### `EntityController.IsIdle() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:477`

### `EntityController.MoveDirection() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:464`

### `EntityController.MoveSpeed() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:469`

### `EntityController.MovementBehavior() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:481`

### `EntityController.PerformAction() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:474`

### `EntityController.RoamBounds() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:480`

### `EntityController.SetAcceleration() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:468`

### `EntityController.SetDefaultMoveSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:472`

### `EntityController.SetFacingDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:465`

### `EntityController.SetMoveAnimation() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:487`

### `EntityController.SetMoveDirection() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:466`

### `EntityController.SetMoveSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:467`

### `EntityController.SetMovementBehavior() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:482`

### `EntityController.SetTarget() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:484`

### `EntityController.StartSwing() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:485`

### `EntityController.Target() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/EntityControllerComponent.cpp:483`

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
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1277`

### `Game.DefaultMusicName() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1279`

### `Game.EnterPortal() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1278`

### `Game.FadeIn() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1274`

### `Game.FadeOut() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1273`

### `Game.Flash() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1276`

### `Game.GotoCredits() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1282`

### `Game.HideItemInfoPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1271`

### `Game.IncCounter() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1281`

### `Game.IsItemUnique() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1269`

### `Game.SetCinematicMode() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1275`

### `Game.SetDefaultMusicName() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1280`

### `Game.ShowItemBuyPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1272`

### `Game.ShowItemInfoPopup() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1270`

### `Game.ShowNotification() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1267`

### `Game.TitleForItem() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/gui/GameViewController.cpp:1268`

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
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:230`

### `Health.CurrentPercent() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:233`

### `Health.HasTakenDamage() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:234`

### `Health.MaxHealth() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:232`

### `Health.MaxMana() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:237`

### `Health.SetCurrentHealth() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:231`

### `Health.SetCurrentMana() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:236`

### `Health.SetImmunityTime() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/HealthComponent.cpp:235`

## Input3D

### `Input3D.GetMoveVector() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2379`

## Keyboard

### `Keyboard.Close() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:58`

### `Keyboard.GetText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:59`

### `Keyboard.IsDone() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:60`

### `Keyboard.IsOpen() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:61`

### `Keyboard.Open(arg1: string?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:57`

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
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:151`

### `LNI.Copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:158`

### `LNI.CopyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:156`

### `LNI.Execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:149`

### `LNI.GetClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:160`

### `LNI.GetSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:173`

### `LNI.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:163`

### `LNI.OpenUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:165`

### `LNI.PlayVideo(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:153`

### `LNI.Quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:168`

### `LNI.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:171`

### `LNI.bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:152`

### `LNI.copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:159`

### `LNI.copyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:157`

### `LNI.execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:150`

### `LNI.getClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:161`

### `LNI.getSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:174`

### `LNI.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:164`

### `LNI.openUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:166`

### `LNI.playVideo(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:154`

### `LNI.quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:169`

### `LNI.setSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:172`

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
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/LightComponent.cpp:155`

### `Light.SetOverlayIntensity() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/LightComponent.cpp:156`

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
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2384`

### `Mini.DrivePuppet(arg2: number, arg3: number, arg4: number?, arg5: number?, arg6: number?, arg7: integer?, arg8: integer?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2410`

### `Mini.GetEquippedGear() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2414`

### `Mini.GetHero() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2394`

### `Mini.GetHeroAnimState() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2413`

### `Mini.GetLevelName() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2388`

### `Mini.GetProfileID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2386`

### `Mini.GetSceneObject(arg1: string) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2396`

### `Mini.ListMods() -> boolean | string | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2403`

### `Mini.Log() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2405`

### `Mini.Map(arg1: number) -> number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2408`

### `Mini.RecreateHero() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2392`

### `Mini.SceneFindAll(arg1: string?) -> SceneObject | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2398`

### `Mini.SetCoinLimit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2402`

### `Mini.SetControlsHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2390`

### `Mini.SetPuppetEquipment(arg2: string?, arg3: string?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2412`

### `Mini.SetTrinketColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2400`

### `Mini.SpawnPuppet(arg1: string?, arg2: string?, arg3: string?, arg4: number?, arg5: number?, arg6: integer?, arg7: integer?, arg8: integer?) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2409`

### `Mini.ToggleDebug() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2401`

### `Mini.TriggerPuppetSwing(arg2: integer?, arg3: integer?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2411`

### `Mini.arch() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2385`

### `Mini.getHero() -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2395`

### `Mini.getLevelName() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2389`

### `Mini.getProfileID() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2387`

### `Mini.getSceneObject(arg1: string) -> SceneObject`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2397`

### `Mini.listMods() -> boolean | string | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2404`

### `Mini.log() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2406`

### `Mini.map(arg1: number) -> number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2407`

### `Mini.recreateHero() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2393`

### `Mini.sceneFindAll(arg1: string?) -> SceneObject | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2399`

### `Mini.setControlsHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2391`

## Mini.Character

### `Mini.Character.CanBeginCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2441`

### `Mini.Character.CanDoSomething() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2440`

### `Mini.Character.CanJump() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2443`

### `Mini.Character.CanPickup() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2445`

### `Mini.Character.CanSwing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2444`

### `Mini.Character.CanUse() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2442`

### `Mini.Character.CancelCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2433`

### `Mini.Character.Die() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2435`

### `Mini.Character.DropQuickly() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2430`

### `Mini.Character.ExpForLevel(arg1: integer) -> integer`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2452`

### `Mini.Character.FinishCasting() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2434`

### `Mini.Character.GetAirJumpUsed() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2427`

### `Mini.Character.GetCoins() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2455`

### `Mini.Character.GetExp() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2450`

### `Mini.Character.GetJumpHeight() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2425`

### `Mini.Character.GetJumpSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2423`

### `Mini.Character.GetLevel() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2448`

### `Mini.Character.GetLevelAttributes() -> integer?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2453`

### `Mini.Character.GetRunSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2421`

### `Mini.Character.GetWalkSpeed() -> number?`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2419`

### `Mini.Character.Hurt() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2437`

### `Mini.Character.ResetAirJumpCount() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2429`

### `Mini.Character.SetAirJumpUsed(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2428`

### `Mini.Character.SetCoins(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2456`

### `Mini.Character.SetExp(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2451`

### `Mini.Character.SetJumpHeight(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2426`

### `Mini.Character.SetJumpSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2424`

### `Mini.Character.SetLevel(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2449`

### `Mini.Character.SetLevelAttributes(arg1: integer, arg2: integer, arg3: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2454`

### `Mini.Character.SetRunSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2422`

### `Mini.Character.SetWalkSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2420`

### `Mini.Character.StartJumping() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2431`

### `Mini.Character.StartMovingToDirection(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2446`

### `Mini.Character.StopJumping() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2432`

### `Mini.Character.StopMovingToDirection(arg1: integer) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2447`

### `Mini.Character.StopSwing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2439`

### `Mini.Character.Swing() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2438`

### `Mini.Character.Use() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2436`

## ModData

### `ModData.Delete() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2487`

### `ModData.Get() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2485`

### `ModData.Keys() -> table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2488`

### `ModData.Save() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2489`

### `ModData.Set() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2486`

## ModelTransformController

### `ModelTransformController.SetOrigin() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:41`

### `ModelTransformController.SetRotationAngle() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:43`

### `ModelTransformController.SetRotationAxis() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:42`

### `ModelTransformController.SetRotationSpeed() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ModelTransformControllerComponent.cpp:44`

## MusicPlayer

### `MusicPlayer.FadeIn() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:350`

### `MusicPlayer.FadeOut() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:349`

### `MusicPlayer.PlayMusic() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/MusicPlayer.cpp:348`

## ObjectLinkController

### `ObjectLinkController.LinkToBone() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:234`

### `ObjectLinkController.LinkToObject() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:233`

### `ObjectLinkController.SetLocalOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:231`

### `ObjectLinkController.SetWorldOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ObjectLinkControllerComponent.cpp:232`

## Overlay

### `Overlay:AddButton(arg1: number?, arg2: number?, arg3: number?, arg4: number?, arg5: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1031`

### `Overlay:NewButton(arg1: number?, arg2: number?, arg3: number?, arg4: number?, arg5: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1032`

### `Overlay:addButton(arg1: number?, arg2: number?, arg3: number?, arg4: number?, arg5: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1030`

### `Overlay:addDrawer() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1033`

### `Overlay:addSeekBar() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1034`

### `Overlay:addTextInput() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1035`

### `Overlay:getPinchFactor() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1046`

### `Overlay:getPosition() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1039`

### `Overlay:isPinching() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1047`

### `Overlay:makeMovable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1044`

### `Overlay:makePinchable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1045`

### `Overlay:remove() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1049`

### `Overlay:separator() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1036`

### `Overlay:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1048`

### `Overlay:setBackgroundAlpha() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1041`

### `Overlay:setBackgroundColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1040`

### `Overlay:setCornerRadius() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1042`

### `Overlay:setDimensions() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1043`

### `Overlay:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1037`

### `Overlay:setPosition() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1038`

## OverlayController

### `OverlayController.AddButton(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1138`

### `OverlayController.HideAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1145`

### `OverlayController.NewButton(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1136`

### `OverlayController.NewDrawer() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1140`

### `OverlayController.NewOverlay() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1139`

### `OverlayController.NewSeekBar() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1141`

### `OverlayController.NewTextInput() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1142`

### `OverlayController.RemoveAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1143`

### `OverlayController.addButton(arg1: string?, arg2: number?, arg3: number?, arg4: number?, arg5: number?, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1137`

### `OverlayController.removeAll() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1144`

## OverlayText

### `OverlayText.SetText() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/OverlayTextComponent.cpp:70`

## ParticleEmitter

### `ParticleEmitter.ParameterAtIndex() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:152`

### `ParticleEmitter.SetColor() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:151`

### `ParticleEmitter.SetOriginOffset() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:150`

### `ParticleEmitter.SetParameterAtIndex() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:153`

### `ParticleEmitter.Test() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ParticleEmitterComponent.cpp:149`

## Platform

### `Platform.Bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:151`

### `Platform.Copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:158`

### `Platform.CopyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:156`

### `Platform.Execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:149`

### `Platform.GetClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:160`

### `Platform.GetSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:173`

### `Platform.OpenURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:163`

### `Platform.OpenUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:165`

### `Platform.PlayVideo(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:153`

### `Platform.Quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:168`

### `Platform.SetSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:171`

### `Platform.bind(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:152`

### `Platform.copy(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:159`

### `Platform.copyToClipboard(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:157`

### `Platform.execute(arg1: string) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:150`

### `Platform.getClipboard() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:161`

### `Platform.getSpeed() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:174`

### `Platform.openURL(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:164`

### `Platform.openUrl(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:166`

### `Platform.playVideo(arg1: string) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:154`

### `Platform.quit() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:169`

### `Platform.setSpeed(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaPlatform.cpp:172`

## Portal

### `Portal.Activate() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PortalComponent.cpp:39`

### `Portal.Deactivate() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PortalComponent.cpp:40`

## Program

### `Program.Execute() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ProgramComponent.cpp:33`

### `Program.IsRunning() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/ProgramComponent.cpp:34`

### `Program.Print() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:41`

### `Program.SetKeepActive(arg1: boolean) -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:42`

### `Program.Wait(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramState.cpp:40`
- **Notes**: The scene scheduler resumes the program after its wait timer expires. This function yields the current Lua coroutine.

## Properties

### `Properties.GetProperty() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PropertiesComponent.cpp:31`

### `Properties.SetProperty() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/PropertiesComponent.cpp:30`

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
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:895`

### `Scene.CreateObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:893`

### `Scene.Find(arg1: string) -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:891`

### `Scene.HasObject(arg1: string) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:892`

### `Scene.LineOfSight(arg1: number, arg2: number, arg3: number, arg4: number) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:901`
- **Guards**: `may_raise_lua_error`

### `Scene.OverrideLights() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:898`

### `Scene.Raycast(arg1: number, arg2: number, arg3: number, arg4: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:900`
- **Guards**: `may_raise_lua_error`

### `Scene.ResetLights() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:899`

### `Scene.SetGroupHidden() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:897`

### `Scene.SetPaused() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:896`

### `Scene.Spawn(arg1: string, arg2: string?) -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scene/Scene.cpp:894`

## SceneObject

### `SceneObject:GetPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1099`

### `SceneObject:SetPosition() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1101`

### `SceneObject:activate() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1091`

### `SceneObject:addComponent() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1093`

### `SceneObject:clone() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1094`

### `SceneObject:depth() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1102`

### `SceneObject:destroy() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1089`

### `SceneObject:getPosition() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1100`

### `SceneObject:identifier() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1085`

### `SceneObject:isAlive() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1088`

### `SceneObject:isHidden() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1086`

### `SceneObject:position() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1097`

### `SceneObject:position2() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1095`

### `SceneObject:rotation() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1104`

### `SceneObject:scaling() -> unknown`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1108`

### `SceneObject:setAlwaysActive() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1090`

### `SceneObject:setDepth() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1103`

### `SceneObject:setHidden() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1087`

### `SceneObject:setParentObject(arg1: SceneObject) -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1092`

### `SceneObject:setPosition() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1098`

### `SceneObject:setPosition2() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1096`

### `SceneObject:setRotation() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1105`

### `SceneObject:setScaling() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1109`

### `SceneObject:setVelocity() -> void`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1107`

### `SceneObject:velocity() -> Vector3`
- **Context**: `scene_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/scene/SceneObject.cpp:1106`

### `SceneObject:Hidden() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1964`

### `SceneObject:Identifier() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1956`

### `SceneObject:Position() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1958`

### `SceneObject:SetHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1962`

### `SceneObject:SetPosition(arg1: number, arg2: number, arg3: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1960`

### `SceneObject:forward() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1970`

### `SceneObject:getPosition3D() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1967`

### `SceneObject:hidden() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1965`

### `SceneObject:identifier() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1957`

### `SceneObject:isOnFloor3D() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1973`

### `SceneObject:lookAt(arg1: number, arg2: number?, arg3: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1968`

### `SceneObject:moveAndSlide(arg1: number, arg2: number, arg3: number, arg4: number?) -> tuple<4>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1972`
- **Guards**: `requires_world3d`

### `SceneObject:position() -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1959`

### `SceneObject:right() -> tuple<3>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1971`

### `SceneObject:rotateY(arg1: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1969`

### `SceneObject:setBody3DMode(arg1: integer, arg2: string, arg3: number?, arg4: number?, arg5: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1974`
- **Guards**: `requires_world3d`

### `SceneObject:setHidden(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1963`

### `SceneObject:setPosition(arg1: number, arg2: number, arg3: number?) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1961`

### `SceneObject:setPosition3D(arg1: number, arg2: number, arg3: number) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:1966`

## SeekBar

### `SeekBar:getMax() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1087`

### `SeekBar:getProgress() -> number`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1085`

### `SeekBar:isTouching() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1088`

### `SeekBar:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1083`

### `SeekBar:setClickable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1090`

### `SeekBar:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1089`

### `SeekBar:setMax() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1086`

### `SeekBar:setProgress() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1084`

## Skill

### `Skill.BeginCasting() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:215`

### `Skill.CancelCasting() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:217`

### `Skill.FinishCasting() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:216`

### `Skill.Origin() -> Vector3?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SkillComponent.cpp:218`

## SnappingMonsterController

### `SnappingMonsterController.Attack() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SnappingMonsterControllerComponent.cpp:54`

## SoundLibrary

### `SoundLibrary.PlayEffect() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/audio/SoundLibrary.cpp:461`

## Spell

### `Spell.CastPoint() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SpellComponent.cpp:117`

### `Spell.CasterObject() -> SceneObject?`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/SpellComponent.cpp:116`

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
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1123`

### `TextInput:getSelection() -> tuple<2>`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1121`

### `TextInput:getText() -> string`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1106`

### `TextInput:isFocused() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1119`

### `TextInput:setAlpha() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1113`

### `TextInput:setAlwaysActive() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1122`

### `TextInput:setBackgroundColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1110`

### `TextInput:setBackgroundResource() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1109`

### `TextInput:setClickable() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1114`

### `TextInput:setDimensions() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1116`

### `TextInput:setFont() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1118`

### `TextInput:setHidden() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1108`

### `TextInput:setHint() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1107`

### `TextInput:setPadding() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1117`

### `TextInput:setPosition() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1115`

### `TextInput:setSelection() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1120`

### `TextInput:setText() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1105`

### `TextInput:setTextColor() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1111`

### `TextInput:setTextSizeSp() -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `method` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaFs.cpp:1112`

## Touchable

### `Touchable.SetTouchRadius() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TouchableComponent.cpp:38`

## TransformController

### `TransformController.RotateBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:128`

### `TransformController.RotateTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:131`

### `TransformController.ScaleBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:130`

### `TransformController.ScaleTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:133`

### `TransformController.SetOrigin() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:127`

### `TransformController.TranslateBy() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:129`

### `TransformController.TranslateTo() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/component/TransformControllerComponent.cpp:132`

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

### `World3D.ConfigurePlatform(arg2: Vector3, arg5: number, arg6: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2365`
- **Guards**: `requires_world3d`

### `World3D.ConfigureTrigger(arg2: number, arg3: string?, arg4: string?, arg5: string?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2367`
- **Guards**: `requires_world3d`

### `World3D.Enable(arg1: boolean) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2360`
- **Guards**: `requires_world3d`

### `World3D.FindGroundPath(arg2: Vector3) -> table | table{x,y,z}`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2364`

### `World3D.GetSky() -> boolean | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2372`

### `World3D.GetWind() -> boolean | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2374`

### `World3D.ImportGLB(arg1: string, arg2: string?) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2369`

### `World3D.IsEnabled() -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2361`
- **Guards**: `requires_world3d`

### `World3D.LoadWMesh(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2368`

### `World3D.OverlapSphere(arg1: number, arg2: number, arg3: number, arg4: number) -> SceneObject | number | table`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2363`
- **Guards**: `requires_world3d`

### `World3D.Raycast(arg1: number, arg2: number, arg3: number, arg4: number, arg5: number, arg6: number, arg7: number?) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2362`
- **Guards**: `requires_world3d`

### `World3D.SetPlatformActive(arg2: boolean) -> unknown`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2366`
- **Guards**: `requires_world3d`

### `World3D.SetSky(arg1: table) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2370`

### `World3D.SetSkyPreset(arg1: string) -> boolean`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2371`

### `World3D.SetWind(arg1: table) -> void`
- **Context**: `scene_lua, mod_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/mod/ModLuaApi.cpp:2373`

## async

### `async.After(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:504`

### `async.Cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:508`

### `async.Every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:506`

### `async.New() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:513`

### `async.Run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:510`

### `async.WaitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:518`

### `async.WaitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:516`

### `async.WaitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:520`

### `async.Yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:522`

### `async.after(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:505`

### `async.cancel(arg1: integer) -> boolean`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:509`

### `async.every(arg1: number, arg2: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:507`

### `async.load() -> void`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:514`

### `async.new() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:512`

### `async.run(arg1: function) -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:511`

### `async.running() -> integer`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:515`

### `async.waitFrames(arg1: integer) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:519`

### `async.waitSeconds(arg1: number) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:517`

### `async.waitUntil(arg1: function) -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:521`

### `async.yield() -> unknown`
- **Context**: `scene_lua` | **Call**: `dot` | **Provenance**: `CaverEngine/engine/caver/scripting/ProgramAsync.cpp:523`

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
