# ReCaver C++ Plugin SDK Reference (Generated)

Total verified C++ plugin symbols: **344**

### `OnEntitySpawned` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntitySpawned(std::function<void(SceneObject* object)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:79`

### `OnEntityTakeDamage` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntityTakeDamage(std::function<bool(SceneObject* target, float* damage)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:80`

### `OnEntityTakeDamageWithSource` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnEntityTakeDamageWithSource(std::function<bool(SceneObject* attacker, SceneObject* target, float* damage)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:81`

### `OnHeroCastSkill` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnHeroCastSkill(std::function<void(SceneObject* hero, const std::string& spellName, int facing)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:83`

### `OnHeroSwing` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnHeroSwing(std::function<void(SceneObject* hero, int comboIndex, int facing)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:82`

### `OnLuaStateInit` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnLuaStateInit(std::function<void(lua_State* L)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:86`

### `OnPostRender` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPostRender(std::function<void(RenderingContext* context)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:76`

### `OnPostUpdate` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPostUpdate(std::function<void(float dt)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:74`

### `OnPreRender` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPreRender(std::function<void(RenderingContext* context)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:75`

### `OnPreUpdate` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnPreUpdate(std::function<void(float dt)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:73`

### `OnResolveArmorModel` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnResolveArmorModel(std::function<std::string(const std::string& armorItemName)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:85`

### `OnResolveAsset` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnResolveAsset(std::function<bool(const std::string& virtualPath, void** outBytes, size_t* outSize)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:84`

### `OnSceneLoaded` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnSceneLoaded(std::function<void(Scene* scene, const std::string& name)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:77`

### `OnSceneUnload` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnSceneUnload(std::function<void(Scene* scene)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:78`

### `OnWorld3DModeChanged` (Caver::Mod::Events)
```cpp
void Caver::Mod::Events::OnWorld3DModeChanged(std::function<void(Scene* scene, bool enabled)> callback)
```
- **Kind**: `event_callback` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModEvents.h:87`

### `AllowExternalGameInput` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalGameInput()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:66`

### `AllowExternalLocalBreak` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalLocalBreak(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:65`

### `AllowExternalPickup` (Caver::Mod (ExternalSession))
```cpp
bool AllowExternalPickup(SceneObject*, SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:61`

### `BeginExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API bool BeginExternalSession(MainMenuViewController&, const char* scene, const char* displayName, const ExternalAvatarStatsV1* stats)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:51`

### `CreateExternalStartupController` (Caver::Mod (ExternalSession))
```cpp
boost::shared_ptr<GameViewController> CreateExternalStartupController()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:57`

### `DispatchExternalGameButton` (Caver::Mod (ExternalSession))
```cpp
bool DispatchExternalGameButton(int button, bool down)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:58`

### `DispatchExternalMenu` (Caver::Mod (ExternalSession))
```cpp
bool DispatchExternalMenu(MainMenuViewController*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:59`

### `ExternalOwnsFallRecovery` (Caver::Mod (ExternalSession))
```cpp
bool ExternalOwnsFallRecovery(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:70`

### `HandleExternalCoin` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalCoin(SceneObject* collector, SceneObject* coin)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:67`

### `HandleExternalPortal` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalPortal(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:69`

### `HandleExternalSpell` (Caver::Mod (ExternalSession))
```cpp
bool HandleExternalSpell(SceneObject*, const char* templateName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:64`

### `HasExternalSession` (Caver::Mod (ExternalSession))
```cpp
bool HasExternalSession()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:63`

### `InstallExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API bool InstallExternalSession(const ExternalSessionV1*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:44`

### `IsExternalProfile` (Caver::Mod (ExternalSession))
```cpp
bool IsExternalProfile(const PlayerProfile*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:62`

### `RemoveExternalSession` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API void RemoveExternalSession(void* context)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:46`

### `SetExternalStartupScene` (Caver::Mod (ExternalSession))
```cpp
CAVER_MOD_API bool SetExternalStartupScene(void* context, const char* scene, const char* title)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:56`

### `SuppressExternalLocalMonster` (Caver::Mod (ExternalSession))
```cpp
bool SuppressExternalLocalMonster(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSession.h:68`

### `recaver_action_cooldown` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API float recaver_action_cooldown(RecHandle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:56`

### `recaver_actor_depth` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_actor_depth(RecHandle,float* depth)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:144`

### `recaver_actor_portal` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_actor_portal(RecHandle, char* level, char* marker, uint32_t capacity, int* tap)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:164`

### `recaver_apply_body` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_apply_body(const RecObject*, const RecBody*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:118`

### `recaver_baseline` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_baseline(RecMotion* motion, int apply)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:168`

### `recaver_bind_policy` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_bind_policy(uint64_t token, RecOwnsTemplate)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:104`

### `recaver_bind_requirements` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_bind_requirements(uint64_t token, RecProgramRequirements)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:103`

### `recaver_body` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_body(RecHandle, RecBody*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:117`

### `recaver_can_fast_travel` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_can_fast_travel(RecHandle,const char* destination)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:142`

### `recaver_cast_skill` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_cast_skill(RecHandle, const char* skill)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:57`

### `recaver_component_name` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_component_name(RecHandle, uint32_t index, char* output, uint32_t capacity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:115`

### `recaver_describe` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_describe(RecHandle, RecTemplateInfo*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:114`

### `recaver_dimension` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_dimension(uint64_t epoch, int desired)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:77`

### `recaver_equip` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_equip(RecHandle, const char* item)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:58`

### `recaver_export_character` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_export_character(RecHandle, void*, uint32_t, RecVitals*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:137`

### `recaver_finish` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_finish(uint64_t epoch, int commit)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:169`

### `recaver_grip` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_grip(RecHandle hook,RecGrip*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:91`

### `recaver_import_character` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_import_character(RecHandle, const void*, uint32_t, RecVitals)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:138`

### `recaver_input` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_input(RecHandle, uint32_t held, uint32_t pressed)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:124`

### `recaver_learn_skill` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_learn_skill(RecHandle, const char* skill)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:54`

### `recaver_level_state` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_level_state(uint64_t epoch,void* data,uint32_t size,int restore)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:152`

### `recaver_move_to_marker` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_move_to_marker(RecHandle,const char* marker)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:143`

### `recaver_nametag` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_nametag(RecHandle, const char* name)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:154`

### `recaver_object` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_object(RecHandle, RecObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:67`

### `recaver_party_status` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API void recaver_party_status(const char* text)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:171`

### `recaver_place_participant` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_place_participant(RecHandle,const char* marker)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:145`

### `recaver_portal` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_portal(uint64_t epoch, char* level, char* marker, uint32_t capacity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:166`

### `recaver_prepare` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_prepare(uint64_t epoch, const char* level, const char* marker)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:167`

### `recaver_present` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_present(RecHandle, uint32_t swingIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:161`

### `recaver_profile` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_profile(RecHandle, RecPropertyRow* rows, uint32_t count, int apply)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:134`

### `recaver_quests` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_quests(uint64_t epoch,RecQuest* rows,uint32_t size,int apply)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:157`

### `recaver_read_actor` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_read_actor(RecHandle, RecMotion*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:53`

### `recaver_record_portal` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_record_portal(RecHandle,const char* level)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:141`

### `recaver_release_body` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_release_body(RecHandle, int destroyed, int broken)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:119`

### `recaver_replica` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_replica(const RecMotion*, int visible)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:162`

### `recaver_request_headless_stop` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_request_headless_stop(uint64_t token)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:52`

### `recaver_restore_actor` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_restore_actor(const RecMotion*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:125`

### `recaver_restore_authored` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_restore_authored(RecHandle,uint32_t kind,int value,int removed)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:153`

### `recaver_sample` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_sample(RecHandle, RecSample*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:113`

### `recaver_saved_body` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_saved_body(RecHandle,uint32_t kind,RecSavedBody*,int restore)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:151`

### `recaver_scene_name` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_scene_name(char* name, uint32_t capacity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:170`

### `recaver_selector_contact` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_selector_contact(RecHandle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:140`

### `recaver_session_install` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API uint64_t recaver_session_install(const ExternalSessionV2*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:50`

### `recaver_session_remove` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API void recaver_session_remove(uint64_t token)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:51`

### `recaver_set_participants` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_set_participants(uint64_t epoch, uint32_t mask)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:123`

### `recaver_spawn` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_spawn(uint64_t epoch, const char* library, const char* name, float x, float y, const char* fixedDrop)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:59`

### `recaver_swing_index` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_swing_index(RecHandle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:160`

### `recaver_take_travel` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_take_travel(uint64_t epoch, char* level, char* marker, uint32_t capacity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:165`

### `recaver_task` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_task(const RecTask*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:116`

### `recaver_tracked` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_tracked(RecHandle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:66`

### `recaver_treasure` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_treasure(RecHandle, RecMotion* location, int apply)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:65`

### `recaver_visual` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_visual(const RecObject*, int visible)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:120`

### `recaver_visual_armor` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_visual_armor(RecHandle,const char* item)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:155`

### `recaver_visual_weapon` (Caver::Mod (ExternalSessionV2))
```cpp
REC_V2_API int recaver_visual_weapon(RecHandle, const char* item)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ExternalSessionV2.h:158`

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

### `ActiveModDisplayName` (Caver::Mod (ModLoader))
```cpp
std::string ActiveModDisplayName()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:79`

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
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:102`

### `CreateHost` (Caver::Mod (ModLoader))
```cpp
void CreateHost()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:111`

### `DestroyHost` (Caver::Mod (ModLoader))
```cpp
bool DestroyHost()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:113`

### `DispatchFrame` (Caver::Mod (ModLoader))
```cpp
void DispatchFrame(float deltaTime)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:115`

### `DispatchSceneLoad` (Caver::Mod (ModLoader))
```cpp
void DispatchSceneLoad(const std::string& levelName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:116`

### `DispatchShutdown` (Caver::Mod (ModLoader))
```cpp
void DispatchShutdown()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:117`

### `EngineContext` (Caver::Mod (ModLoader))
```cpp
 EngineContext()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:48`

### `EnsureInitialized` (Caver::Mod (ModLoader))
```cpp
void EnsureInitialized()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:103`

### `Get` (Caver::Mod (ModLoader))
```cpp
ModLoader& Get()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:78`

### `IsInitialized` (Caver::Mod (ModLoader))
```cpp
bool IsInitialized()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:101`

### `LoadMod` (Caver::Mod (ModLoader))
```cpp
bool LoadMod(const std::string& directory, ModInfo* info)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:114`

### `LuaState` (Caver::Mod (ModLoader))
```cpp
lua_State* LuaState()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:100`

### `ModInfo` (Caver::Mod (ModLoader))
```cpp
 ModInfo()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:72`

### `ModLoader` (Caver::Mod (ModLoader))
```cpp
 ModLoader(const ModLoader&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:109`

### `Mods` (Caver::Mod (ModLoader))
```cpp
const std::vector<ModInfo>& Mods()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:98`

### `ModsDirectory` (Caver::Mod (ModLoader))
```cpp
const std::string& ModsDirectory()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:84`

### `PumpTerminal` (Caver::Mod (ModLoader))
```cpp
void PumpTerminal(float deltaTime, GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:91`

### `RefreshContext` (Caver::Mod (ModLoader))
```cpp
void RefreshContext(GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:97`

### `Reload` (Caver::Mod (ModLoader))
```cpp
void Reload()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:87`

### `RunHook` (Caver::Mod (ModLoader))
```cpp
bool RunHook(int modIndex, const char* hookName, bool hasNumberArgument, float number, bool hasStringArgument, const std::string& text)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:118`

### `SetModsDirectory` (Caver::Mod (ModLoader))
```cpp
void SetModsDirectory(const std::string& directory)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:83`

### `Shutdown` (Caver::Mod (ModLoader))
```cpp
void Shutdown()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:94`

### `SkipAutoLoad` (Caver::Mod (ModLoader))
```cpp
void SkipAutoLoad()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:104`

### `Tick` (Caver::Mod (ModLoader))
```cpp
void Tick(float deltaTime, GameViewController* viewController)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModLoader.h:90`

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

### `recaver_security_query_v1` (Caver::Mod (ModSecurity))
```cpp
CAVER_SECURITY_API int recaver_security_query_v1(CaverSecurityStatusV1* out)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSecurity.h:43`

### `recaver_security_request_shutdown_v1` (Caver::Mod (ModSecurity))
```cpp
CAVER_SECURITY_API int recaver_security_request_shutdown_v1(void)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSecurity.h:51`

### `recaver_security_require_protected_v1` (Caver::Mod (ModSecurity))
```cpp
CAVER_SECURITY_API int recaver_security_require_protected_v1(void)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSecurity.h:48`

### `recaver_security_restrict_v1` (Caver::Mod (ModSecurity))
```cpp
CAVER_SECURITY_API int recaver_security_restrict_v1(uint64_t deny,uint32_t ceiling)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSecurity.h:47`

### `GetActiveModId` (Caver::Mod (ModSupport))
```cpp
const std::string& GetActiveModId()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:40`

### `GetAndroidActivity` (Caver::Mod (ModSupport))
```cpp
void* GetAndroidActivity()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:62`

### `GetAndroidCacheDirPath` (Caver::Mod (ModSupport))
```cpp
const std::string& GetAndroidCacheDirPath()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:58`

### `GetAndroidJavaVM` (Caver::Mod (ModSupport))
```cpp
void* GetAndroidJavaVM()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:56`

### `GetCinematicCamera` (Caver::Mod (ModSupport))
```cpp
bool GetCinematicCamera(float* focusX, float* focusY, float* focusZ, float* zoomScale, float* shakeIntensity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:69`

### `GetCurrentModDirectory` (Caver::Mod (ModSupport))
```cpp
const std::string& GetCurrentModDirectory()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:61`

### `GetLauncherExternalDir` (Caver::Mod (ModSupport))
```cpp
const std::string& GetLauncherExternalDir()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:36`

### `GetModSavesDirectory` (Caver::Mod (ModSupport))
```cpp
bool GetModSavesDirectory(std::string* outDir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:53`

### `GetRubyBootScene` (Caver::Mod (ModSupport))
```cpp
const std::string& GetRubyBootScene()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:48`

### `GetRubyResourceDir` (Caver::Mod (ModSupport))
```cpp
const std::string& GetRubyResourceDir()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:46`

### `GetTimeScale` (Caver::Mod (ModSupport))
```cpp
float GetTimeScale()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:66`

### `LoadAndroidDexClass` (Caver::Mod (ModSupport))
```cpp
void* LoadAndroidDexClass(const char* dexPath, const char* className)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:63`

### `RedirectSavePath` (Caver::Mod (ModSupport))
```cpp
bool RedirectSavePath(const std::string& origPath, std::string* outSavePath)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:52`

### `ResolveVFSPath` (Caver::Mod (ModSupport))
```cpp
bool ResolveVFSPath(const std::string& virtualPath, std::string* outDiskPath)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:51`

### `SetActiveModId` (Caver::Mod (ModSupport))
```cpp
void SetActiveModId(const std::string& modId)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:39`

### `SetAndroidCacheDirPath` (Caver::Mod (ModSupport))
```cpp
void SetAndroidCacheDirPath(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:57`

### `SetAndroidJavaVM` (Caver::Mod (ModSupport))
```cpp
void SetAndroidJavaVM(void* vm)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:54`

### `SetCinematicCamera` (Caver::Mod (ModSupport))
```cpp
void SetCinematicCamera(bool active, float focusX, float focusY, float focusZ, float zoomScale, float shakeIntensity)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:67`

### `SetCurrentModDirectory` (Caver::Mod (ModSupport))
```cpp
void SetCurrentModDirectory(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:59`

### `SetLauncherAssetRoots` (Caver::Mod (ModSupport))
```cpp
void SetLauncherAssetRoots(const std::vector<std::string>& roots)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:37`

### `SetLauncherExternalDir` (Caver::Mod (ModSupport))
```cpp
void SetLauncherExternalDir(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:34`

### `SetLauncherMode` (Caver::Mod (ModSupport))
```cpp
void SetLauncherMode(bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:33`

### `SetRubyBootScene` (Caver::Mod (ModSupport))
```cpp
void SetRubyBootScene(const std::string& scene)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:47`

### `SetRubyMode` (Caver::Mod (ModSupport))
```cpp
void SetRubyMode(bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:44`

### `SetRubyResourceDir` (Caver::Mod (ModSupport))
```cpp
void SetRubyResourceDir(const std::string& dir)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:45`

### `SetTimeScale` (Caver::Mod (ModSupport))
```cpp
void SetTimeScale(float scale)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:64`

### `isLauncher` (Caver::Mod (ModSupport))
```cpp
bool isLauncher()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:32`

### `isRuby` (Caver::Mod (ModSupport))
```cpp
bool isRuby()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ModSupport.h:43`

### `recaver_native_runtime_contract_v1` (Caver::Mod (NativeCompatibility))
```cpp
uint32_t recaver_native_runtime_contract_v1()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeCompatibility.h:17`

### `CodePatch` (Caver::Mod (NativeHook))
```cpp
bool CodePatch(void* address, const uint8_t* bytes, uint32_t size)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:63`

### `DispatchDamage` (Caver::Mod (NativeHook))
```cpp
void DispatchDamage(NativeCombatContext* ctx)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:81`

### `DispatchPostUpdate` (Caver::Mod (NativeHook))
```cpp
void DispatchPostUpdate(float dt)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:83`

### `DispatchPreUpdate` (Caver::Mod (NativeHook))
```cpp
void DispatchPreUpdate(float dt)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:82`

### `DispatchRender` (Caver::Mod (NativeHook))
```cpp
void DispatchRender(RenderingContext* ctx)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:85`

### `DispatchSceneLoaded` (Caver::Mod (NativeHook))
```cpp
void DispatchSceneLoaded(Scene* scene, const std::string& name)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:84`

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
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:65`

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

### `HasEnabledHook` (Caver::Mod (NativeHook))
```cpp
bool HasEnabledHook(void* target)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:59`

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
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:77`

### `ResolveSymbol` (Caver::Mod (NativeHook))
```cpp
void* ResolveSymbol(const char* imageName, const char* symbolName)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:64`

### `SetHookEnabled` (Caver::Mod (NativeHook))
```cpp
bool SetHookEnabled(HookHandle handle, bool enabled)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:62`

### `TranslateCString` (Caver::Mod (NativeHook))
```cpp
const char* TranslateCString(const char* original)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:78`

### `TryUnhookAll` (Caver::Mod (NativeHook))
```cpp
bool TryUnhookAll()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:67`

### `Unhook` (Caver::Mod (NativeHook))
```cpp
bool Unhook(void* target)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:60`

### `UnhookAll` (Caver::Mod (NativeHook))
```cpp
void UnhookAll()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:66`

### `UnhookHandle` (Caver::Mod (NativeHook))
```cpp
bool UnhookHandle(HookHandle handle)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeHook.h:61`

### `recaver_query_service_v1` (Caver::Mod (NativeServices))
```cpp
CAVER_SERVICE_API const void* recaver_query_service_v1(const char* name, uint32_t version, uint32_t minimumSize)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeServices.h:20`

### `recaver_register_service_v1` (Caver::Mod (NativeServices))
```cpp
CAVER_SERVICE_API uint64_t recaver_register_service_v1(const char* name, uint32_t version, uint32_t size, const void* table)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeServices.h:17`

### `recaver_unregister_service_v1` (Caver::Mod (NativeServices))
```cpp
CAVER_SERVICE_API int recaver_unregister_service_v1(uint64_t token)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/NativeServices.h:19`

### `Active` (Caver::Mod (PlayerSlot))
```cpp
PlayerSlot*& Active()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:17`

### `AttachGuest` (Caver::Mod (PlayerSlot))
```cpp
bool AttachGuest(GameSceneController& leader, const Vector3& spawn, bool sharedCoins = false, const CharacterState* saved = nullptr)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:33`

### `Controller` (Caver::Mod (PlayerSlot))
```cpp
GameSceneController& Controller()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:82`

### `Credit` (Caver::Mod (PlayerSlot))
```cpp
 Credit(*slot->leader_->m_gameState, value)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:80`

### `GrantCoin` (Caver::Mod (PlayerSlot))
```cpp
void GrantCoin(SceneObject* actor, int value, bool personal = false)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:73`

### `Owns` (Caver::Mod (PlayerSlot))
```cpp
bool Owns(SceneObject* actor)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:67`

### `actor` (Caver::Mod (PlayerSlot))
```cpp
boost::intrusive_ptr<SceneObject> actor(controller_.m_heroObject, false)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/PlayerSlot.h:89`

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

### `BeginObservedTick` (Caver::Mod (SceneObservation))
```cpp
void BeginObservedTick()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:115`

### `ClearSceneObservers` (Caver::Mod (SceneObservation))
```cpp
void ClearSceneObservers()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:114`

### `DispatchSceneObservation` (Caver::Mod (SceneObservation))
```cpp
void DispatchSceneObservation(GameViewController&,float dt,uint64_t tick)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:110`

### `EndObservedTick` (Caver::Mod (SceneObservation))
```cpp
void EndObservedTick()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:116`

### `FindObservedAuthored` (Caver::Mod (SceneObservation))
```cpp
SceneObject* FindObservedAuthored(Scene*,uint32_t authoredIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:119`

### `FingerprintSceneAsset` (Caver::Mod (SceneObservation))
```cpp
bool FingerprintSceneAsset(const char*,uint64_t&,uint64_t&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:118`

### `ForgetObservedObject` (Caver::Mod (SceneObservation))
```cpp
void ForgetObservedObject(Scene*,SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:112`

### `ForgetObservedScene` (Caver::Mod (SceneObservation))
```cpp
void ForgetObservedScene(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:113`

### `IndexObservedObject` (Caver::Mod (SceneObservation))
```cpp
void IndexObservedObject(Scene*,SceneObject*,uint32_t authoredIndex)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:111`

### `RecordObservedSound` (Caver::Mod (SceneObservation))
```cpp
void RecordObservedSound(const char*,float delay,float volume)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:117`

### `recaver_observe_scene_v1` (Caver::Mod (SceneObservation))
```cpp
CAVER_OBSERVE_API uint64_t recaver_observe_scene_v1(const CaverSceneObserverV1*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:103`

### `recaver_scene_bridge_abi_v1` (Caver::Mod (SceneObservation))
```cpp
CAVER_OBSERVE_API const CaverSceneBridgeAbiV1* recaver_scene_bridge_abi_v1()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:102`

### `recaver_unobserve_scene_v1` (Caver::Mod (SceneObservation))
```cpp
CAVER_OBSERVE_API int recaver_unobserve_scene_v1(uint64_t token)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SceneObservation.h:104`

### `ClearPresentation` (Caver::Mod (ScenePresentation))
```cpp
void ClearPresentation()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:31`

### `DrawPresentation` (Caver::Mod (ScenePresentation))
```cpp
bool DrawPresentation(const GameSceneController&,RenderingContext*,const Matrix4&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:28`

### `ForgetPresentationOwner` (Caver::Mod (ScenePresentation))
```cpp
void ForgetPresentationOwner(const GameViewController*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:32`

### `IsPresentationScene` (Caver::Mod (ScenePresentation))
```cpp
bool IsPresentationScene(const Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:26`

### `PresentationActive` (Caver::Mod (ScenePresentation))
```cpp
bool PresentationActive(const GameViewController&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:27`

### `PresentationGlowMatrix` (Caver::Mod (ScenePresentation))
```cpp
bool PresentationGlowMatrix(const WeaponGlowComponent&,Matrix4&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:30`

### `PresentationModelMatrix` (Caver::Mod (ScenePresentation))
```cpp
bool PresentationModelMatrix(const ModelComponent&,Matrix4&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:29`

### `recaver_close_presentation_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API void recaver_close_presentation_v1(uint64_t)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:14`

### `recaver_open_presentation_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API uint64_t recaver_open_presentation_v1()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:9`

### `recaver_present_frame_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API int recaver_present_frame_v1(uint64_t,const CaverObservedTickV1*, const CaverObservedObjectV1*,uint32_t,const CaverObservedModelV1*,uint32_t, const CaverObservedParticlesV1*,uint32_t,const CaverObservedWeaponFxV1*,uint32_t)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:10`

### `recaver_present_sound_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API int recaver_present_sound_v1(uint64_t,const CaverObservedSoundV1*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:13`

### `recaver_presentation_error_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API const char* recaver_presentation_error_v1()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:15`

### `recaver_presentation_stats_v1` (Caver::Mod (ScenePresentation))
```cpp
CAVER_OBSERVE_API int recaver_presentation_stats_v1(uint64_t,CaverPresentationStatsV1*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/ScenePresentation.h:20`

### `recaver_selective_pause_v1` (Caver::Mod (SelectivePause))
```cpp
const CaverSelectivePauseV1* recaver_selective_pause_v1(void)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SelectivePause.h:44`

### `AllowProgram` (Caver::Mod (SessionRuntime))
```cpp
bool AllowProgram(ProgramComponent*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:38`

### `AssignDrop` (Caver::Mod (SessionRuntime))
```cpp
void AssignDrop(SceneObject* source, SceneObject* drop)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:42`

### `BindSessionOwner` (Caver::Mod (SessionRuntime))
```cpp
void BindSessionOwner(const boost::shared_ptr<ProgramState>&,SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:17`

### `CanResumeProgram` (Caver::Mod (SessionRuntime))
```cpp
bool CanResumeProgram(const ProgramState*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:36`

### `ControlledBody` (Caver::Mod (SessionRuntime))
```cpp
bool ControlledBody(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:37`

### `DropOwner` (Caver::Mod (SessionRuntime))
```cpp
SceneObject* DropOwner(SceneObject* drop)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:43`

### `FinishTransition` (Caver::Mod (SessionRuntime))
```cpp
void FinishTransition(GameViewController&, bool)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:54`

### `ForgetScene` (Caver::Mod (SessionRuntime))
```cpp
void ForgetScene(Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:27`

### `HeadlessStopRequested` (Caver::Mod (SessionRuntime))
```cpp
bool HeadlessStopRequested()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:22`

### `InactiveParticipant` (Caver::Mod (SessionRuntime))
```cpp
bool InactiveParticipant(const SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:24`

### `IndexAuthored` (Caver::Mod (SessionRuntime))
```cpp
void IndexAuthored(Scene*, SceneObject*, uint32_t ordinal)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:26`

### `InteractionOwner` (Caver::Mod (SessionRuntime))
```cpp
SceneObject* InteractionOwner(SceneObject* source)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:41`

### `NearestPlayer` (Caver::Mod (SessionRuntime))
```cpp
SceneObject* NearestPlayer(SceneObject*, float radius)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:25`

### `PresentImpact` (Caver::Mod (SessionRuntime))
```cpp
void PresentImpact(MonsterEntityComponent&, int result)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:46`

### `PresentingUse` (Caver::Mod (SessionRuntime))
```cpp
bool PresentingUse()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:40`

### `ReleaseSessionScene` (Caver::Mod (SessionRuntime))
```cpp
void ReleaseSessionScene(GameViewController*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:55`

### `RequestTravel` (Caver::Mod (SessionRuntime))
```cpp
bool RequestTravel(GameViewController&,const std::string&,const std::string&)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:44`

### `SessionActive` (Caver::Mod (SessionRuntime))
```cpp
bool SessionActive()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:16`

### `SessionAttaching` (Caver::Mod (SessionRuntime))
```cpp
bool SessionAttaching(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:29`

### `SessionBoltCast` (Caver::Mod (SessionRuntime))
```cpp
void SessionBoltCast(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:33`

### `SessionBoltImpact` (Caver::Mod (SessionRuntime))
```cpp
void SessionBoltImpact(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:35`

### `SessionBoltOpponent` (Caver::Mod (SessionRuntime))
```cpp
bool SessionBoltOpponent(SceneObject* projectile, SceneObject* target)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:32`

### `SessionBoltReflected` (Caver::Mod (SessionRuntime))
```cpp
void SessionBoltReflected(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:34`

### `SessionBoltReplica` (Caver::Mod (SessionRuntime))
```cpp
bool SessionBoltReplica(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:30`

### `SessionButton` (Caver::Mod (SessionRuntime))
```cpp
void SessionButton(GameSceneController*, int, bool)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:48`

### `SessionClient` (Caver::Mod (SessionRuntime))
```cpp
bool SessionClient()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:28`

### `SessionGuestFor` (Caver::Mod (SessionRuntime))
```cpp
GameSceneController* SessionGuestFor(GameSceneController* leader)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:52`

### `SessionObject` (Caver::Mod (SessionRuntime))
```cpp
void SessionObject(SceneObject*, uint32_t kind, int value = 0)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:50`

### `SessionOpponents` (Caver::Mod (SessionRuntime))
```cpp
bool SessionOpponents(SceneObject*,SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:31`

### `SessionOwner` (Caver::Mod (SessionRuntime))
```cpp
GameSceneController* SessionOwner(const ProgramState*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:18`

### `SessionPortalTap` (Caver::Mod (SessionRuntime))
```cpp
bool SessionPortalTap(SceneObject*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:21`

### `SessionRender` (Caver::Mod (SessionRuntime))
```cpp
void SessionRender()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:47`

### `SessionSkipsTextures` (Caver::Mod (SessionRuntime))
```cpp
bool SessionSkipsTextures()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:19`

### `SessionTapTarget` (Caver::Mod (SessionRuntime))
```cpp
PortalComponent* SessionTapTarget(const GameSceneController*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:20`

### `SessionTick` (Caver::Mod (SessionRuntime))
```cpp
void SessionTick(GameViewController&, bool)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:49`

### `SilentPresentation` (Caver::Mod (SessionRuntime))
```cpp
bool SilentPresentation()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:39`

### `SimulatesScene` (Caver::Mod (SessionRuntime))
```cpp
bool SimulatesScene(const Scene*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:23`

### `StageTransition` (Caver::Mod (SessionRuntime))
```cpp
bool StageTransition(GameViewController&, const char*, const char*)
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:51`

### `StagedController` (Caver::Mod (SessionRuntime))
```cpp
GameSceneController* StagedController()
```
- **Kind**: `cpp_api` | **Provenance**: `ReCaver-SDK/include/caver/mod/SessionRuntime.h:53`
