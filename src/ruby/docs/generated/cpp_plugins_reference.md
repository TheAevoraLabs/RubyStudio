# ReCaver C++ Plugin SDK Reference (Generated)

Total verified C++ plugin symbols: **203**

### `OnEntitySpawned` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntitySpawned(std::function<void(SceneObject* object)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:70`

### `OnEntityTakeDamage` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntityTakeDamage(std::function<bool(SceneObject* target, float* damage)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:71`

### `OnEntityTakeDamageWithSource` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntityTakeDamageWithSource(std::function<bool(SceneObject* attacker, SceneObject* target, float* damage)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:72`

### `OnHeroCastSkill` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnHeroCastSkill(std::function<void(SceneObject* hero, const std::string& spellName, int facing)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:74`

### `OnHeroSwing` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnHeroSwing(std::function<void(SceneObject* hero, int comboIndex, int facing)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:73`

### `OnLuaStateInit` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnLuaStateInit(std::function<void(lua_State* L)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:77`

### `OnPostRender` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPostRender(std::function<void(RenderingContext* context)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:67`

### `OnPostUpdate` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPostUpdate(std::function<void(float dt)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:65`

### `OnPreRender` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPreRender(std::function<void(RenderingContext* context)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:66`

### `OnPreUpdate` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPreUpdate(std::function<void(float dt)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:64`

### `OnResolveArmorModel` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnResolveArmorModel(std::function<std::string(const std::string& armorItemName)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:76`

### `OnResolveAsset` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnResolveAsset(std::function<bool(const std::string& virtualPath, void** outBytes, size_t* outSize)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:75`

### `OnSceneLoaded` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnSceneLoaded(std::function<void(Scene* scene, const std::string& name)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:68`

### `OnSceneUnload` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnSceneUnload(std::function<void(Scene* scene)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:69`

### `OnWorld3DModeChanged` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnWorld3DModeChanged(std::function<void(Scene* scene, bool enabled)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:78`

### `AllowExternalGameInput` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalGameInput()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:56`

### `AllowExternalLocalBreak` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalLocalBreak(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:55`

### `AllowExternalPickup` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalPickup(SceneObject*, SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:51`

### `BeginExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API bool BeginExternalSession(MainMenuViewController&, const char* scene, const char* displayName, const ExternalAvatarStatsV1* stats)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:47`

### `DispatchExternalMenu` (Caver::Mod (ExternalSession))
```cpp
bool DispatchExternalMenu(MainMenuViewController*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:49`

### `ExternalOwnsFallRecovery` (Caver::Mod (ExternalSession))
```cpp
bool ExternalOwnsFallRecovery(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:60`

### `HandleExternalCoin` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalCoin(SceneObject* collector, SceneObject* coin)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:57`

### `HandleExternalPortal` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalPortal(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:59`

### `HandleExternalSpell` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalSpell(SceneObject*, const char* templateName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:54`

### `HasExternalSession` (Caver::Mod (ExternalSession))
```cpp
bool HasExternalSession()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:53`

### `InstallExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API bool InstallExternalSession(const ExternalSessionV1*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:40`

### `IsExternalProfile` (Caver::Mod (ExternalSession))
```cpp
bool IsExternalProfile(const PlayerProfile*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:52`

### `RemoveExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API void RemoveExternalSession(void* context)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:42`

### `SuppressExternalLocalMonster` (Caver::Mod (ExternalSession))
```cpp
bool SuppressExternalLocalMonster(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:58`

### `AddExternalStoreTab` (Caver::Mod (ExternalStorePage))
```cpp
bool AddExternalStoreTab(PlayerProfile* profile, const boost::shared_ptr<TabbedMenuView>& menu)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalStorePage.h:24`

### `BuildExternalStorePage` (Caver::Mod (ExternalStorePage))
```cpp
boost::shared_ptr<MenuViewPage> BuildExternalStorePage(PlayerProfile* profile)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalStorePage.h:26`

### `InstallExternalStorePage` (Caver::Mod (ExternalStorePage))
```cpp
CAVER_MOD_API bool InstallExternalStorePage(void* context, ExternalStoreFactory factory, ExternalStoreAvailable available)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalStorePage.h:21`

### `RemoveExternalStorePage` (Caver::Mod (ExternalStorePage))
```cpp
CAVER_MOD_API void RemoveExternalStorePage(void* context)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalStorePage.h:23`

### `InstallExternalWorldUse` (Caver::Mod (ExternalWorldObject))
```cpp
CAVER_MOD_API bool InstallExternalWorldUse(void* context, ExternalWorldUse, ExternalPressureOwnership pressure = nullptr)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalWorldObject.h:14`

### `OwnsExternalPressure` (Caver::Mod (ExternalWorldObject))
```cpp
bool OwnsExternalPressure(const SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalWorldObject.h:17`

### `RemoveExternalWorldUse` (Caver::Mod (ExternalWorldObject))
```cpp
CAVER_MOD_API void RemoveExternalWorldUse(void* context)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalWorldObject.h:16`

### `Delete` (Caver::Mod (GUILuaButton))
```cpp
void Delete()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:90`

### `Draw` (Caver::Mod (GUILuaButton))
```cpp
void Draw(RenderingContext* context, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:97`

### `FireCallback` (Caver::Mod (GUILuaButton))
```cpp
void FireCallback(int ref)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:159`

### `GUILuaButton` (Caver::Mod (GUILuaButton))
```cpp
explicit GUILuaButton(int id)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:30`

### `GetAlpha` (Caver::Mod (GUILuaButton))
```cpp
float GetAlpha()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:57`

### `GetCoordinateMode` (Caver::Mod (GUILuaButton))
```cpp
ButtonCoordinateMode GetCoordinateMode()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:43`

### `GetCornerRadius` (Caver::Mod (GUILuaButton))
```cpp
float GetCornerRadius()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:51`

### `GetHeight` (Caver::Mod (GUILuaButton))
```cpp
float GetHeight()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:48`

### `GetId` (Caver::Mod (GUILuaButton))
```cpp
int GetId()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:32`

### `GetPosition` (Caver::Mod (GUILuaButton))
```cpp
Vector2 GetPosition()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:40`

### `GetPositionX` (Caver::Mod (GUILuaButton))
```cpp
float GetPositionX()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:41`

### `GetPositionY` (Caver::Mod (GUILuaButton))
```cpp
float GetPositionY()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:42`

### `GetScaling` (Caver::Mod (GUILuaButton))
```cpp
float GetScaling()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:54`

### `GetScreenBounds` (Caver::Mod (GUILuaButton))
```cpp
Rectangle GetScreenBounds(float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:91`

### `GetScreenCenter` (Caver::Mod (GUILuaButton))
```cpp
Vector2 GetScreenCenter(float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:93`

### `GetSize` (Caver::Mod (GUILuaButton))
```cpp
Vector2 GetSize()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:46`

### `GetTag` (Caver::Mod (GUILuaButton))
```cpp
const std::string& GetTag()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:35`

### `GetText` (Caver::Mod (GUILuaButton))
```cpp
const std::string& GetText()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:70`

### `GetWidth` (Caver::Mod (GUILuaButton))
```cpp
float GetWidth()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:47`

### `IsClickable` (Caver::Mod (GUILuaButton))
```cpp
bool IsClickable()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:63`

### `IsDeleted` (Caver::Mod (GUILuaButton))
```cpp
bool IsDeleted()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:89`

### `IsDown` (Caver::Mod (GUILuaButton))
```cpp
bool IsDown()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:87`

### `IsDragging` (Caver::Mod (GUILuaButton))
```cpp
bool IsDragging()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:88`

### `IsMovable` (Caver::Mod (GUILuaButton))
```cpp
bool IsMovable()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:66`

### `IsPressed` (Caver::Mod (GUILuaButton))
```cpp
bool IsPressed()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:80`

### `IsVisible` (Caver::Mod (GUILuaButton))
```cpp
bool IsVisible()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:60`

### `OnTouchBegan` (Caver::Mod (GUILuaButton))
```cpp
bool OnTouchBegan(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:100`

### `OnTouchEnded` (Caver::Mod (GUILuaButton))
```cpp
bool OnTouchEnded(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:102`

### `OnTouchMoved` (Caver::Mod (GUILuaButton))
```cpp
bool OnTouchMoved(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:101`

### `RebuildText` (Caver::Mod (GUILuaButton))
```cpp
void RebuildText()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:161`

### `SetAlpha` (Caver::Mod (GUILuaButton))
```cpp
void SetAlpha(float alpha)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:55`

### `SetBackgroundColor` (Caver::Mod (GUILuaButton))
```cpp
void SetBackgroundColor(const Color& color)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:73`

### `SetBackgroundResource` (Caver::Mod (GUILuaButton))
```cpp
void SetBackgroundResource(const std::string& normalRes, const std::string& pressedRes = "")
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:77`

### `SetBorderColor` (Caver::Mod (GUILuaButton))
```cpp
void SetBorderColor(const Color& color)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:74`

### `SetBorderWidth` (Caver::Mod (GUILuaButton))
```cpp
void SetBorderWidth(float width)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:75`

### `SetClickable` (Caver::Mod (GUILuaButton))
```cpp
void SetClickable(bool clickable)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:61`

### `SetCornerRadius` (Caver::Mod (GUILuaButton))
```cpp
void SetCornerRadius(float radius)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:49`

### `SetMovable` (Caver::Mod (GUILuaButton))
```cpp
void SetMovable(bool movable)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:64`

### `SetOnClickRef` (Caver::Mod (GUILuaButton))
```cpp
void SetOnClickRef(lua_State* L, int funcIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:105`

### `SetOnPressRef` (Caver::Mod (GUILuaButton))
```cpp
void SetOnPressRef(lua_State* L, int funcIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:106`

### `SetOnReleaseRef` (Caver::Mod (GUILuaButton))
```cpp
void SetOnReleaseRef(lua_State* L, int funcIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:107`

### `SetPosition` (Caver::Mod (GUILuaButton))
```cpp
void SetPosition(float x, float y, ButtonCoordinateMode mode = ButtonCoordinateMode::Normalized)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:39`

### `SetScaling` (Caver::Mod (GUILuaButton))
```cpp
void SetScaling(float scale)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:52`

### `SetSize` (Caver::Mod (GUILuaButton))
```cpp
void SetSize(float width, float height)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:44`

### `SetTag` (Caver::Mod (GUILuaButton))
```cpp
void SetTag(const std::string& tag)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:34`

### `SetText` (Caver::Mod (GUILuaButton))
```cpp
void SetText(const std::string& text)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:69`

### `SetTextColor` (Caver::Mod (GUILuaButton))
```cpp
void SetTextColor(const Color& color)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:71`

### `SetTextScale` (Caver::Mod (GUILuaButton))
```cpp
void SetTextScale(float scale)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:76`

### `SetVisible` (Caver::Mod (GUILuaButton))
```cpp
void SetVisible(bool visible)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:58`

### `Update` (Caver::Mod (GUILuaButton))
```cpp
void Update(float deltaTime)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:96`

### `UseKiwiLayout` (Caver::Mod (GUILuaButton))
```cpp
void UseKiwiLayout()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButton.h:38`

### `CreateButton` (Caver::Mod (GUILuaButtonManager))
```cpp
boost::shared_ptr<GUILuaButton> CreateButton()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:21`

### `GUILuaButtonManager` (Caver::Mod (GUILuaButtonManager))
```cpp
private: GUILuaButtonManager()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:39`

### `GetButton` (Caver::Mod (GUILuaButtonManager))
```cpp
boost::shared_ptr<GUILuaButton> GetButton(int id)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:23`

### `GetButtonByTag` (Caver::Mod (GUILuaButtonManager))
```cpp
boost::shared_ptr<GUILuaButton> GetButtonByTag(const std::string& tag)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:24`

### `HandleTouchBegan` (Caver::Mod (GUILuaButtonManager))
```cpp
bool HandleTouchBegan(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:33`

### `HandleTouchEnded` (Caver::Mod (GUILuaButtonManager))
```cpp
bool HandleTouchEnded(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:35`

### `HandleTouchMoved` (Caver::Mod (GUILuaButtonManager))
```cpp
bool HandleTouchMoved(const Vector2& windowPoint, int touchId, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:34`

### `OnSceneUnload` (Caver::Mod (GUILuaButtonManager))
```cpp
void OnSceneUnload()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:38`

### `RemoveAll` (Caver::Mod (GUILuaButtonManager))
```cpp
void RemoveAll()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:26`

### `RemoveButton` (Caver::Mod (GUILuaButtonManager))
```cpp
void RemoveButton(int id)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:25`

### `Render` (Caver::Mod (GUILuaButtonManager))
```cpp
void Render(RenderingContext* context, float screenW, float screenH)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:30`

### `Shared` (Caver::Mod (GUILuaButtonManager))
```cpp
GUILuaButtonManager& Shared()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:20`

### `Update` (Caver::Mod (GUILuaButtonManager))
```cpp
void Update(float deltaTime)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/GUILuaButtonManager.h:29`

### `Available` (Caver::Mod (ModLoader))
```cpp
bool Available()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:51`

### `Clear` (Caver::Mod (ModLoader))
```cpp
void Clear()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:50`

### `Context` (Caver::Mod (ModLoader))
```cpp
EngineContext& Context()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:101`

### `CreateHost` (Caver::Mod (ModLoader))
```cpp
void CreateHost()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:110`

### `DestroyHost` (Caver::Mod (ModLoader))
```cpp
bool DestroyHost()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:112`

### `DispatchFrame` (Caver::Mod (ModLoader))
```cpp
void DispatchFrame(float deltaTime)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:114`

### `DispatchSceneLoad` (Caver::Mod (ModLoader))
```cpp
void DispatchSceneLoad(const std::string& levelName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:115`

### `DispatchShutdown` (Caver::Mod (ModLoader))
```cpp
void DispatchShutdown()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:116`

### `EngineContext` (Caver::Mod (ModLoader))
```cpp
 EngineContext()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:48`

### `EnsureInitialized` (Caver::Mod (ModLoader))
```cpp
void EnsureInitialized()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:102`

### `Get` (Caver::Mod (ModLoader))
```cpp
ModLoader& Get()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:78`

### `IsInitialized` (Caver::Mod (ModLoader))
```cpp
bool IsInitialized()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:100`

### `LoadMod` (Caver::Mod (ModLoader))
```cpp
bool LoadMod(const std::string& directory, ModInfo* info)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:113`

### `LuaState` (Caver::Mod (ModLoader))
```cpp
lua_State* LuaState()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:99`

### `ModInfo` (Caver::Mod (ModLoader))
```cpp
 ModInfo()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:72`

### `ModLoader` (Caver::Mod (ModLoader))
```cpp
 ModLoader(const ModLoader&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:108`

### `Mods` (Caver::Mod (ModLoader))
```cpp
const std::vector<ModInfo>& Mods()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:97`

### `ModsDirectory` (Caver::Mod (ModLoader))
```cpp
const std::string& ModsDirectory()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:83`

### `PumpTerminal` (Caver::Mod (ModLoader))
```cpp
void PumpTerminal(float deltaTime, GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:90`

### `RefreshContext` (Caver::Mod (ModLoader))
```cpp
void RefreshContext(GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:96`

### `Reload` (Caver::Mod (ModLoader))
```cpp
void Reload()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:86`

### `RunHook` (Caver::Mod (ModLoader))
```cpp
bool RunHook(int modIndex, const char* hookName, bool hasNumberArgument, float number, bool hasStringArgument, const std::string& text)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:117`

### `SetModsDirectory` (Caver::Mod (ModLoader))
```cpp
void SetModsDirectory(const std::string& directory)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:82`

### `Shutdown` (Caver::Mod (ModLoader))
```cpp
void Shutdown()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:93`

### `SkipAutoLoad` (Caver::Mod (ModLoader))
```cpp
void SkipAutoLoad()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:103`

### `Tick` (Caver::Mod (ModLoader))
```cpp
void Tick(float deltaTime, GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:89`

### `DestroyLuaInputButtons` (Caver::Mod (ModLuaApi))
```cpp
void DestroyLuaInputButtons(lua_State* state = 0)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaApi.h:29`

### `PushModEnvironment` (Caver::Mod (ModLuaApi))
```cpp
void PushModEnvironment(lua_State* state, const std::string& identifier, const std::string& scriptDirectory, const std::string& dataDirectory)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaApi.h:37`

### `RegisterLuaApis` (Caver::Mod (ModLuaApi))
```cpp
void RegisterLuaApis(lua_State* state)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaApi.h:24`

### `RegisterComponentReflectionApis` (Caver::Mod (ModLuaComponents))
```cpp
void RegisterComponentReflectionApis(lua_State* L)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaComponents.h:17`

### `RegisterFsApi` (Caver::Mod (ModLuaFs))
```cpp
void RegisterFsApi(lua_State* L)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaFs.h:9`

### `RegisterOverlayStubs` (Caver::Mod (ModLuaFs))
```cpp
void RegisterOverlayStubs(lua_State* L)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaFs.h:11`

### `RegisterPlatformAndKeyboardApis` (Caver::Mod (ModLuaPlatform))
```cpp
void RegisterPlatformAndKeyboardApis(lua_State*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaPlatform.h:15`

### `RegisterSkeletonAndAnimApis` (Caver::Mod (ModLuaSkeleton))
```cpp
void RegisterSkeletonAndAnimApis(lua_State*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaSkeleton.h:15`

### `RegisterVisualAndCameraApis` (Caver::Mod (ModLuaVisuals))
```cpp
void RegisterVisualAndCameraApis(lua_State* L)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLuaVisuals.h:13`

### `GetActiveModId` (Caver::Mod (ModSupport))
```cpp
const std::string& GetActiveModId()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:38`

### `GetAndroidActivity` (Caver::Mod (ModSupport))
```cpp
void* GetAndroidActivity()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:60`

### `GetAndroidCacheDirPath` (Caver::Mod (ModSupport))
```cpp
const std::string& GetAndroidCacheDirPath()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:56`

### `GetAndroidJavaVM` (Caver::Mod (ModSupport))
```cpp
void* GetAndroidJavaVM()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:54`

### `GetCinematicCamera` (Caver::Mod (ModSupport))
```cpp
bool GetCinematicCamera(float* focusX, float* focusY, float* focusZ, float* zoomScale, float* shakeIntensity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:67`

### `GetCurrentModDirectory` (Caver::Mod (ModSupport))
```cpp
const std::string& GetCurrentModDirectory()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:59`

### `GetLauncherExternalDir` (Caver::Mod (ModSupport))
```cpp
const std::string& GetLauncherExternalDir()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:35`

### `GetModSavesDirectory` (Caver::Mod (ModSupport))
```cpp
bool GetModSavesDirectory(std::string* outDir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:51`

### `GetRubyBootScene` (Caver::Mod (ModSupport))
```cpp
const std::string& GetRubyBootScene()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:46`

### `GetRubyResourceDir` (Caver::Mod (ModSupport))
```cpp
const std::string& GetRubyResourceDir()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:44`

### `GetTimeScale` (Caver::Mod (ModSupport))
```cpp
float GetTimeScale()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:64`

### `LoadAndroidDexClass` (Caver::Mod (ModSupport))
```cpp
void* LoadAndroidDexClass(const char* dexPath, const char* className)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:61`

### `RedirectSavePath` (Caver::Mod (ModSupport))
```cpp
bool RedirectSavePath(const std::string& origPath, std::string* outSavePath)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:50`

### `ResolveVFSPath` (Caver::Mod (ModSupport))
```cpp
bool ResolveVFSPath(const std::string& virtualPath, std::string* outDiskPath)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:49`

### `SetActiveModId` (Caver::Mod (ModSupport))
```cpp
void SetActiveModId(const std::string& modId)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:36`

### `SetAndroidCacheDirPath` (Caver::Mod (ModSupport))
```cpp
void SetAndroidCacheDirPath(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:55`

### `SetAndroidJavaVM` (Caver::Mod (ModSupport))
```cpp
void SetAndroidJavaVM(void* vm)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:52`

### `SetCinematicCamera` (Caver::Mod (ModSupport))
```cpp
void SetCinematicCamera(bool active, float focusX, float focusY, float focusZ, float zoomScale, float shakeIntensity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:65`

### `SetCurrentModDirectory` (Caver::Mod (ModSupport))
```cpp
void SetCurrentModDirectory(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:57`

### `SetLauncherExternalDir` (Caver::Mod (ModSupport))
```cpp
void SetLauncherExternalDir(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:33`

### `SetLauncherMode` (Caver::Mod (ModSupport))
```cpp
void SetLauncherMode(bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:32`

### `SetRubyBootScene` (Caver::Mod (ModSupport))
```cpp
void SetRubyBootScene(const std::string& scene)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:45`

### `SetRubyMode` (Caver::Mod (ModSupport))
```cpp
void SetRubyMode(bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:42`

### `SetRubyResourceDir` (Caver::Mod (ModSupport))
```cpp
void SetRubyResourceDir(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:43`

### `SetTimeScale` (Caver::Mod (ModSupport))
```cpp
void SetTimeScale(float scale)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:62`

### `isLauncher` (Caver::Mod (ModSupport))
```cpp
bool isLauncher()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:31`

### `isRuby` (Caver::Mod (ModSupport))
```cpp
bool isRuby()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:41`

### `CodePatch` (Caver::Mod (NativeHook))
```cpp
bool CodePatch(void* address, const uint8_t* bytes, uint32_t size)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:62`

### `DispatchDamage` (Caver::Mod (NativeHook))
```cpp
void DispatchDamage(NativeCombatContext* ctx)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:80`

### `DispatchPostUpdate` (Caver::Mod (NativeHook))
```cpp
void DispatchPostUpdate(float dt)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:82`

### `DispatchPreUpdate` (Caver::Mod (NativeHook))
```cpp
void DispatchPreUpdate(float dt)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:81`

### `DispatchRender` (Caver::Mod (NativeHook))
```cpp
void DispatchRender(RenderingContext* ctx)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:84`

### `DispatchSceneLoaded` (Caver::Mod (NativeHook))
```cpp
void DispatchSceneLoaded(Scene* scene, const std::string& name)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:83`

### `GetGameState` (Caver::Mod (NativeHook))
```cpp
GameState* GetGameState()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:48`

### `GetGameViewController` (Caver::Mod (NativeHook))
```cpp
GameViewController* GetGameViewController()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:45`

### `GetInfo` (Caver::Mod (NativeHook))
```cpp
const char* GetInfo()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:64`

### `GetPlayerProfile` (Caver::Mod (NativeHook))
```cpp
PlayerProfile* GetPlayerProfile()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:49`

### `GetScene` (Caver::Mod (NativeHook))
```cpp
Scene* GetScene()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:47`

### `GetSceneController` (Caver::Mod (NativeHook))
```cpp
GameSceneController* GetSceneController()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:46`

### `HookFunction` (Caver::Mod (NativeHook))
```cpp
HookHandle HookFunction(void* target, void* detour, void** original)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:57`

### `HookSymbol` (Caver::Mod (NativeHook))
```cpp
HookHandle HookSymbol(const char* imageName, const char* symbolName, void* detour, void** original)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:58`

### `HookVTable` (Caver::Mod (NativeHook))
```cpp
bool HookVTable(void* instance, size_t slotIndex, void* hookFunc, void** outOrigFunc)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:53`

### `OverrideCString` (Caver::Mod (NativeHook))
```cpp
void OverrideCString(const std::string& original, const std::string& replacement)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:76`

### `ResolveSymbol` (Caver::Mod (NativeHook))
```cpp
void* ResolveSymbol(const char* imageName, const char* symbolName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:63`

### `SetHookEnabled` (Caver::Mod (NativeHook))
```cpp
bool SetHookEnabled(HookHandle handle, bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:61`

### `TranslateCString` (Caver::Mod (NativeHook))
```cpp
const char* TranslateCString(const char* original)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:77`

### `TryUnhookAll` (Caver::Mod (NativeHook))
```cpp
bool TryUnhookAll()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:66`

### `Unhook` (Caver::Mod (NativeHook))
```cpp
bool Unhook(void* target)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:59`

### `UnhookAll` (Caver::Mod (NativeHook))
```cpp
void UnhookAll()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:65`

### `UnhookHandle` (Caver::Mod (NativeHook))
```cpp
bool UnhookHandle(HookHandle handle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:60`

### `ProHook` (Caver::Mod (ProHook))
```cpp
PROHOOK_API PHHook ProHook(void* sym_addr, void* new_func, void** old_func)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:50`

### `ProHookAddr` (Caver::Mod (ProHook))
```cpp
PROHOOK_API PHHook ProHookAddr(void* func_addr, void* new_func, void** old_func, bool is_4_byte_hook, p_set mode)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:57`

### `ProHookAddrByName` (Caver::Mod (ProHook))
```cpp
PROHOOK_API PHHook ProHookAddrByName(const char* lib_name, uintptr_t offset_addr, void* new_func, void** old_func, bool is_4_byte_hook, p_set mode, ProHookCallback cb)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:62`

### `ProHookByName` (Caver::Mod (ProHook))
```cpp
PROHOOK_API PHHook ProHookByName(const char* lib_name, const char* sym_name, void* new_func, void** old_func, ProHookCallback cb)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:52`

### `ProHookClose` (Caver::Mod (ProHook))
```cpp
PROHOOK_API int ProHookClose(PHHandle handle, bool is_dlclose)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:47`

### `ProHookCommitSceneTravel` (Caver::Mod (ProHook))
```cpp
PROHOOK_API bool ProHookCommitSceneTravel(void* owner, void* controller, const char* scene, const char* marker)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:83`

### `ProHookDelete` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookDelete(PHHook hook)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:69`

### `ProHookDisable` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookDisable(PHHook hook)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:72`

### `ProHookEnable` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookEnable(PHHook hook)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:71`

### `ProHookEnableLog` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookEnableLog(bool enable)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:43`

### `ProHookGetInfo` (Caver::Mod (ProHook))
```cpp
PROHOOK_API const char* ProHookGetInfo(void)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:44`

### `ProHookGetLibBias` (Caver::Mod (ProHook))
```cpp
PROHOOK_API uintptr_t ProHookGetLibBias(const char* lib_name)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:48`

### `ProHookInit` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookInit(bool is_init_linker)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:41`

### `ProHookInstallSceneTravel` (Caver::Mod (ProHook))
```cpp
PROHOOK_API bool ProHookInstallSceneTravel(void* owner, PHSceneTravelHandler handler)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:80`

### `ProHookOpen` (Caver::Mod (ProHook))
```cpp
PROHOOK_API PHHandle ProHookOpen(const char* lib_name)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:45`

### `ProHookPatch` (Caver::Mod (ProHook))
```cpp
PROHOOK_API bool ProHookPatch(void* addr, const uint8_t* bytes, uint32_t size)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:73`

### `ProHookRemoveSceneTravel` (Caver::Mod (ProHook))
```cpp
PROHOOK_API void ProHookRemoveSceneTravel(void* owner)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:81`

### `ProHookSymbol` (Caver::Mod (ProHook))
```cpp
PROHOOK_API uintptr_t ProHookSymbol(PHHandle handle, const char* symbol, size_t* sym_size)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ProHook.h:49`
