"""Static acceptance checks. Not a replacement for Pawn or game runtime tests."""
from pathlib import Path
import json
p=Path(__file__).resolve().parents[1]
read=lambda f:(p/f).read_text(encoding='utf-8')
sql=read("sql/001_core.sql")
auth=read("src/savana_auth.inc")
session=read("src/savana_sessions.inc")
game=read("gamemodes/savana.pwn")
config=json.loads(read("config.example.json"))
assert "whitelist_status TINYINT UNSIGNED NOT NULL DEFAULT 0" in sql
assert "COLLATE ascii_general_ci NOT NULL UNIQUE" in sql
assert "password_hash CHAR(60)" in sql
assert "INSERT IGNORE INTO accounts(account_name,password_hash)" in auth
assert "if (approval != 1)" in auth and auth.index("if (approval != 1)") < auth.index("gAuthState[playerid] = AUTH_READY")
assert "bcrypt_hash(inputtext, AUTH_COST" in auth and "bcrypt_check(inputtext," in auth
assert "gGeneration[playerid] == generation" in session
for name in ("AuthAccountLoaded","AuthPasswordHashed","AuthAccountCreated","AuthPasswordChecked","AuthWhitelistLoaded"):
    body=auth.split("public "+name,1)[1].split("public ",1)[0]
    assert "SessionMatches(playerid, generation," in body, name
assert "return 0; // Human character selection is controlled by Savana" in game
chars=read("src/savana_characters.inc")
migration=read("sql/002_characters.sql")
assert "CHAR_ACTIVE" in chars and "SessionReady(playerid)" in chars
assert "UNIQUE KEY uq_account_slot(account_id,slot)" in migration
assert "FOREIGN KEY(account_id) REFERENCES accounts(id)" in migration
assert "WHERE account_id=%d AND slot=%d" in chars
assert "INSERT IGNORE INTO characters(account_id,slot," in chars
assert "CHAR_FIELD_COUNT (7)" in chars and "CHAR_COMPLETE_MASK (127)" in chars
assert "STEP_HAIR" not in chars and "STEP_EYES" not in chars and "STEP_STORY" not in chars
assert "TEXT_DRAW_FONT_MODEL_PREVIEW" not in chars and "PlayerTextDrawSetPreviewRot" not in chars and "CHAR_PREVIEW" in chars
assert "gCharMask[playerid] != CHAR_COMPLETE_MASK" in chars
assert "AuthBackdrop(playerid);" in auth
scene=read("src/savana_scene.inc")
assert "NPC_Create(" in scene and "NPC_ApplyAnimation(" in scene
assert "SceneNPCSpawn(npcid, model, SCENE_WORLD_BASE + playerid" in scene
assert "InterpolateCameraPos(" in scene and "InterpolateCameraLookAt(" in scene
assert "NPC_Destroy(" in scene and "SceneReset(playerid);" in chars
assert "gSceneNPC[MAX_PLAYERS][SCENE_SLOT_COUNT]" in scene
assert "SceneEnsureNPC(playerid, 0, model1)" in scene and "SceneEnsureNPC(playerid, 1, model2)" in scene
assert "SceneSlotX(playerid, index+1)" in scene and "ScenePresentPair(" in chars
assert "SetPlayerInterior(playerid, SCENE_INTERIOR)" in scene and "PositionSpawn(playerid)" in game
assert "gCharFocused[playerid] = false" in chars
assert "CreatePlayerObject(" in scene and "DestroyPlayerObject(" in scene
assert "NPC_IsStreamedIn(" in scene and "SceneReport(" in game
assert "640.0, 480.0," in chars # opaque stage loading mask only
assert "CharHitRegion(playerid, 60+i" in chars and "CharDisplayName(" in chars
assert "321.0, 616.0, 115.0" not in chars
menu=chars.split("stock CharMenuLayout(",1)[1].split("stock CharLayout(",1)[0]
assert "KARAKTER SECIMI" not in menu and "CharCenteredLabel(playerid, 10+i*2, center, 185.0" not in menu
assert "CharCompactButton(playerid, 58" in menu and "475.0, 129.0, 147.0, 207.0" in menu
assert "SceneTerraceBuild(playerid)" in scene and "SetPlayerTime(playerid, 23, 30)" in scene
assert "SetPlayerTime(playerid, 12, 0)" in game
assert "TEXT_DRAW_ALIGN_CENTER" in chars and "TEXT_DRAW_FONT_2" in chars
assert "UI_HOVER" in chars and "SelectTextDraw(playerid, 0xFFFFFFFF)" not in chars
assert "public OnPlayerClickTextDraw" in game and "CharCursorCancelled(playerid)" in game
assert "CharCanSelect(playerid)" in chars and "CharStopUITimers(playerid)" in chars
assert "CharFallbackModel(" not in chars and "CharModelTick" not in chars
assert "CharStageBegin(" in chars and "CharStageSpawn(" in game and "CharStageReady" in chars
assert "SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE" in game
assert "TogglePlayerControllable(playerid, false)" in chars and "SpawnPlayer(playerid)" in chars
assert "SCENE_ANCHOR_RADIUS" in scene and "NPC_GetVirtualWorld(npcid)" in scene
assert "SCENE_Y+SCENE_GROUP_RADIUS, SCENE_Z" in game
assert config["network"]["allow_037_clients"] is False
assert config["artwork"]["enable"] is True and config["artwork"]["web_server_bind"] == "127.0.0.1"
assert config["artwork"]["models_path"] == "models"
assert "CharMatches(playerid, generation, CHAR_ENTERING)" in chars
assert "TogglePlayerSpectating(playerid, false)" in chars
assert "SetCameraBehindPlayer(playerid);" in game
assert "DROP " not in migration.upper()
assert "return CharacterStart(playerid);" in auth
for name in ("CharLoaded","CharSaved","CharSelected"):
    body=chars.split("public "+name,1)[1].split("public ",1)[0]
    assert "CharMatches(playerid, generation," in body, name
assert "sql/002_characters.sql" in read("local-test/LocalTest.ps1")
assert config["announce"] is False and config["rcon"]["enable"] is False
assert "mysql.ini" in read(".gitignore")
assert not (p/"mysql.ini").exists()
assert config["max_bots"] >= 2 and "NPC_Spawn(npcid)" in scene
assert "IsPlayerNPC(playerid)" in game and "/sahnekontrol" in game
layout=chars.split("stock CharLayout(",1)[1].split("stock CharLoadProfile(",1)[0]
assert "CharRect(playerid, 1," not in layout and "KIMLIK VE GORUNUM" not in layout
assert "131.0, 24.0" in layout and "float(i)*29.0" in layout and "CharCompactButton" in layout
assert "#define SCENE_Z (500.0)" in scene and "#define SCENE_Y (-1771.0)" in scene
assert "CharStageReady\", 2200" in chars and "warmup player=" in chars
assert "HidePlayerDialog(playerid)" in chars and "DIALOG_CHAR_FIELD_BASE + _:gCharStep[playerid]" in chars
assert "dialogid != gCharDialogId[playerid]" in chars and "CharShowField" in chars
assert "640.0, 480.0," not in menu
assert "CharStageReveal" in chars and 'SetTimerEx("CharStageReveal", 1200' in chars
reveal=chars.split("public CharStageReveal(",1)[1].split("stock AuthBackdrop(",1)[0]
assert "SceneReset" not in reveal and "return CharMenu(playerid)" in reveal
assert "if (CharCanSelect(playerid)) CharStartSelection(playerid);" in chars
chat=read("src/savana_rpchat.inc")
assert "CharacterReady(playerid)" in chat and "!CharacterReady(i)" in chat and "IsPlayerNPC(i)" in chat
assert "GetPlayerVirtualWorld(i) != world" in chat and "GetPlayerInterior(i) != interior" in chat
assert "IsPlayerInRangeOfPoint(i, radius" in chat and "RPChatSend(playerid, RP_IC, text)" in game
assert "RPChatCommand(playerid, cmdtext)" in game and "RP_CHAT_MAX (100)" in chat
assert "case RP_DO: { colour = 0x92D39AFF" in chat and "case RP_ME: { colour = 0xC3A2E8FF" in chat
assert "clicked == gCharUI[playerid][20] ? 25.0 : -25.0" in chars
inv=read("src/savana_inventory.inc")
invsql=read("sql/003_inventory.sql")
assert "PRIMARY KEY (character_id,item_id)" in invsql and "FOREIGN KEY(character_id)" in invsql
assert "INSERT IGNORE INTO character_inventory" in inv and "AND quantity=%d" in inv
assert "InvMatches(playerid, generation, charid, token" in inv and "cache_affected_rows() == expected" in inv
assert "InvWeight(playerid) > INV_CAPACITY" in inv and "INV_CAPACITY (10000)" in inv
assert "sql/003_inventory.sql" in read("local-test/LocalTest.ps1") and "INV_SMOKE_OK" in read("local-test/LocalTest.ps1")
assert "SAVANA_SCHEMA_VERSION (54)" in read("src/savana_config.inc")
assert "147.0, 70.0, UI_PANEL" in menu and '147.0, 22.0, "KARAKTER OLUSTUR"' in menu
bank=read("src/savana_bank.inc")
banksql=read("sql/004_banking.sql")
assert "character_wallets" in banksql and "trg_wallet_audit" in banksql
assert "WHERE character_id=%d AND cash=%d AND bank=%d" in bank and "cache_affected_rows() != 1" in bank
assert "BankNear(playerid)" in bank and "BankAtmNearest(playerid,3.0)" in bank and "GetPlayerVirtualWorld(playerid) == 0" in bank
assert "sql/004_banking.sql" in read("local-test/LocalTest.ps1") and "BANK_SMOKE_OK" in read("local-test/LocalTest.ps1")
assert "BankReset(playerid)" in game and "BankLoad(playerid, false)" in game
print("PASS: source contract (whitelist, bcrypt, async guards, config defaults). Not runtime validation.")

cef=read("src/savana_cef.inc")
assert "http://cef/savana055/index.html" in cef and "http://cef/savana055/bank.html" in cef
assert "InvClick" not in game and "InvDialog" not in game and "/iklasik" not in game
assert "CharBeginUI" not in inv and "ShowPlayerDialog" not in inv and "ShowPlayerDialog" not in bank
assert "START TRANSACTION" in inv and "ROLLBACK" in inv and "COMMIT" in inv
assert "InvNearPlayer(playerid,target)" in inv and "FOR UPDATE" in inv
assert "ground_inventory" in read("sql/005_ground_inventory.sql") and "GROUND_SMOKE_OK" in read("local-test/LocalTest.ps1")
assert "SavanaCefActionEvent" in cef and "SavanaCefBankEvent" in cef
# v0.4.7: no browser request before CEF handshake and resource readiness.
assert 'public OnCefInitialize(playerid,bool:success,E_CEF_INIT_REASON:reason,const message[])' in cef
assert 'if (!gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid)) return 1;' in cef
assert cef.index('if (!gCefReady[playerid] || !CEF_PlayerHasPlugin(playerid))') < cef.index('else CEF_CreateBrowser(playerid,gCefBrowser')
assert 'if(!CharacterReady(playerid)||gCefOpen[playerid]||gCefPool[playerid]||!gCefReady[playerid]||!CEF_PlayerHasPlugin(playerid))' in cef
assert 'CEF_ESCAPE_MENU_CUSTOM' in cef and 'CEF_ESCAPE_MENU_GTA' in cef
for page in ('inventory.js','bank.js'):
    assert 'cef:escape_menu' in read('cef/savana/'+page)
assert 'cef-omp-v1.4.2-x86.zip' in read('.github/workflows/build.yml')
print('PASS: pinned CEF v1.4.2, readiness and ESC source contracts.')

assert "InvCanTransfer" in inv and "item == _:INV_WATER || item == _:INV_FOOD || item == _:INV_BANDAGE || item == _:INV_MEDBAG || item == _:INV_PEPPER" in inv
assert "action != 1 && action != 3" in inv
assert inv.index("action != 1 && action != 3") < inv.index('InvSQL("START TRANSACTION")')
assert "ground_inventory" not in inv and "ground_inventory" not in cef
assert "#include <savana_ground>" not in game and "GroundStart()" not in game and "GroundReset(playerid)" not in game
assert 'const canTransfer=item=>[0,1,2,10,11].includes(item)' in read("cef/savana/inventory.js")
assert 'id="ground"' not in read("cef/savana/index.html") and 'id="drop"' not in read("cef/savana/index.html")
assert 'operation(2)' not in read("cef/savana/inventory.js") and 'operation(4)' not in read("cef/savana/inventory.js")
print("PASS: ground feature paused, no runtime queries or models, transfer retained.")
needs = (p / "src/savana_needs.inc").read_text()
hud = (p / "src/savana_hud.inc").read_text()
itemanim = (p / "src/savana_itemanim.inc").read_text()
hudhtml = (p / "cef/savana/hud.html").read_text()
assert "NEED_HUNGER_STEP (180)" in needs and "NEED_THIRST_STEP (120)" in needs
assert "if (!NeedsActive(i) || !IsPlayerConnected(i) || IsPlayerNPC(i)) continue;" in needs
assert "gNeedsReady[playerid] && CharacterReady(playerid) && gNeedsCharacter[playerid] == gCharId[playerid]" in needs
assert "gNeedsDirty[i] && --gNeedsSaveTicks[i] <= 0" in needs
assert "FOR UPDATE" in needs and "NeedsWrite(playerid,hunger,thirst)" in needs
assert inv.index("NeedsStageConsume") < inv.index('InvSQL("COMMIT")',inv.index("NeedsStageConsume")) < inv.index("NeedsCommitConsume")
assert '"http://cef/savana055/hud.html",false,false' in hud
assert "CEF_FocusBrowser" not in hud
assert "HUD_COMPONENT_HEALTH" in hud and "HUD_COMPONENT_ARMOUR" in hud
assert "HUD_COMPONENT_MONEY" not in hud and "HUD_COMPONENT_RADAR" not in hud
assert 'id="health"' in hudhtml and 'id="thirst"' in hudhtml and 'id="cash"' not in hudhtml
assert "IsPlayerAttachedObjectSlotUsed" in itemanim and "RemovePlayerAttachedObject" in itemanim
print("PASS: active-play needs, transactional consumption, unfocused HUD and item animation guards.")

hudcss=read("cef/savana/hud.css")
assert "width:var(--level)" in hudcss and "height:var(--level)" in hudcss and "pointer-events:none" in hudcss
assert 'id="name"' not in hudhtml and 'id="player-id"' not in hudhtml
assert 'id="breath"' in hudhtml and 'stat("breath",breath)' in read("cef/savana/hud.js")
assert "NeedsBreathTick(i);" in needs and "gNeedsBreath[playerid]" in hud and "CEF_INT(vals[7])" in hud
assert "SWIM_TREAD" in needs and "SWIM_UNDER" in needs and "RUN_STOP" in needs
print("PASS: compact passive HUD, breath reserve and no character name or ID.")

assert "SetPlayerHealth(" not in needs and "gNeedsDamageTicks" not in needs
assert "SetPlayerSpecialAction" not in itemanim and "SPECIAL_ACTION_DRINK_SPRUNK" not in itemanim
assert '"VENDING","VEND_Drink2_P"' in itemanim and '"VENDING","null"' in itemanim
assert 'duration = 3500; model = 2601; bone = 5;' in itemanim
assert 'duration = 2500; model = 2703;' in itemanim and '"FOOD","EAT_Burger"' in itemanim and '"BD_FIRE","wash_up"' in itemanim
assert 'duration = 3000; }' in itemanim  # bandage still has no held model
assert itemanim.index('SetTimerEx("ItemAnimFinish"') < itemanim.index('played = ApplyAnimation') < itemanim.index('SetPlayerAttachedObject')
assert 'serial != gItemAnimSerial[playerid]' in itemanim and 'SessionMatches(playerid,generation,AUTH_READY)' in itemanim
assert "CallMode(playerid)==3" in inv and inv.index("CallMode(playerid)==3") < inv.index('InvSQL("START TRANSACTION")',inv.index("stock InvAction("))
print("PASS: needs never drain health, automatic VENDING drink, left-hand can, retained burger/bandage and safe cleanup.")

assert inv.index('if (!ok || !InvSQL("COMMIT"))') < inv.index("InvEmote(playerid,item)",inv.index('if (!ok || !InvSQL("COMMIT"))'))
assert "bool:automatic = false" in chat and "if (!automatic)" in chat
print("PASS: commit-only local consumption emotes.")


market=read("src/savana_market.inc")
assert "FOR UPDATE" in market and 'InvSQL("START TRANSACTION")' in market and 'InvSQL("COMMIT")' in market and 'InvSQL("ROLLBACK")' in market
assert "MarketWriteWallet" in market and "InvAdjust" in market and "INV_CAPACITY" in market and "revision != gMarketRevision[playerid]" in market
assert "MARKET_SMOKE_OK" in read("local-test/LocalTest.ps1") and "sql/007_market.sql" in read("local-test/LocalTest.ps1")
assert "http://cef/savana055/market.html" in cef and "savana:marketbuy" in read("cef/savana/market.js")
assert "RPChatTurkish(clean)" in read("src/savana_rpchat.inc")
print("PASS: market transaction, CEF and Turkish chat source contracts.")

pos=read("src/savana_position.inc")
assert "PositionSave(playerid)" in game and "PositionSpawn(playerid)" in game and "PositionCapture(playerid)" in game
assert "character_positions" in pos and "PositionValid" in pos and "POSITION_SAVE_SECONDS (60)" in pos and 'SetTimer("PositionAutosave",1000,true)' in pos
assert "KEY_YES" in game and "MarketInteract(playerid)" in game and "MarketCommand" not in game
assert "MARKET_COUNT PUBLIC_SLOT_LIMIT" in market and "PublicPointActive(0," in market and "MarketOwnerAction" not in market
assert "savana:rpchat" in hud and "String.fromCharCode" in read("cef/savana/hud.js")
for page in ("index.html","bank.html","hud.html","market.html"):
    assert "ui_guard.js" in read("cef/savana/"+page) and "ui_guard.css" in read("cef/savana/"+page)
assert "POSITION_SMOKE_OK" in read("local-test/LocalTest.ps1")
print("PASS: state market, last location, Turkish CEF emotes and UI selection guards.")

veh=read("src/savana_vehicle.inc")
assert "character_vehicles" in read("sql/009_vehicles.sql") and "vehicle_keys" in read("sql/009_vehicles.sql") and "vehicle_trunk" in read("sql/009_vehicles.sql")
assert "MarketWriteWallet" in veh and 'InvSQL("START TRANSACTION")' in veh and 'InvSQL("COMMIT")' in veh and 'InvSQL("ROLLBACK")' in veh
assert "VehicleHasKey" in veh and "RemovePlayerFromVehicle" in veh and "VehicleSave" in veh and "VehicleTestTimeout" in veh
assert "http://cef/savana055/gallery.html" in cef and "http://cef/savana055/vehicle.html" in cef and "VEHICLE_SMOKE_OK" in read("local-test/LocalTest.ps1")
assert "VehicleGallery" in veh and "VehicleTrunkMove" in veh and "InvAdjust" in veh
print("PASS: vehicle ownership, atomic purchase/trunk, temporary test drive and gallery contracts.")

admin = read("src/savana_admin.inc")
assert "AdminCommand(playerid,cmdtext)" in read("gamemodes/savana.pwn")
assert "account_admins" in read("sql/010_admin.sql") and "admin_actions" in read("sql/010_admin.sql")
assert "a.whitelist_status=1" in admin and "level<ADMIN_OWNER" in admin
assert "AdminAudit(playerid,target" in admin and "MarketWriteWallet" in admin and "InvAdjust" in admin
assert "GRANT SELECT ON savana.account_admins" in read("local-test/LocalTest.ps1")
assert "GRANT INSERT ON savana.admin_actions" in read("local-test/LocalTest.ps1")
assert "-Mode Admin" in read("local-test/Admin_Yonet.cmd")
print("Admin contract OK")

vehicle = read("src/savana_vehicle.inc")
gallery_entry=vehicle.split("stock VehicleGallery(playerid)",1)[1].split("\nstock ",1)[0]
assert not any(x in gallery_entry for x in ("SetPlayerPos","SetPlayerVirtualWorld","SetPlayerCamera","SetPlayerTime","VehicleShowroom"))
assert "PlayerTextDrawSetPreviewModel" not in vehicle and "gallery-model.js" in read("cef/savana/gallery.html")
assert "savana:vehviewport" not in cef and "native-model" not in read("cef/savana/gallery.html")
assert "gallery-models/" in read("cef/savana/gallery-model.js") and "webgl" in read("cef/savana/gallery-model.js")
assert "VehicleOrbit(playerid,heading,revision)" in vehicle and "heading<0 || heading>359" in vehicle
assert "savana:vehorbit" in cef and "SavanaCefVehicleOrbitEvent" in cef
assert "gCefMode[playerid]!=4" in cef and "gVehOrbitTick[playerid]<40" in vehicle
assert ".details" in read("cef/savana/gallery.css")
assert "gallery-orbit.js" in read("cef/savana/gallery.html")
print("Gallery orbit contract OK")

assert config["game"]["use_entry_exit_markers"] is False
assert "DisableInteriorEnterExits();" in game.split("public OnGameModeInit()",1)[1].split("public OnGameModeExit()",1)[0]
assert "DisablePlayerCheckpoint(playerid);" in game and "DisablePlayerRaceCheckpoint(playerid);" in game
assert "VehicleClose(playerid,false)" in vehicle and "nextState!=PLAYER_STATE_WASTED" in vehicle
assert "PositionCapture(playerid,true)" in vehicle and "PutPlayerInVehicle(playerid,vid,0))" in vehicle
assert "PositionRemember(playerid" in read("src/savana_market.inc") and "stock PositionRemember" in read("src/savana_position.inc")
assert "if (!gItemAnimTimer[playerid])" in read("src/savana_itemanim.inc")
assert "if (!gCefTimer[playerid]) return SavanaCefFail" in cef
assert 'Vanilla interior markers disabled=1' in read("local-test/LocalTest.ps1")
print("PASS: vanilla entrance disable, saved transitions and lifecycle cleanup source contracts.")

assert "HouseAdminCommand(playerid,cmdtext)" in game
assert "owner_id IS NULL" in read("src/savana_house.inc")
assert "CREATE TABLE IF NOT EXISTS houses" in read("sql/011_houses.sql")
assert "HouseModalValid(playerid)" in read("src/savana_cef.inc")
print("House contract OK")

# Login approval query must fit its Pawn buffer, including max signed account ID and EOS.
import re
approval_callback=auth.split("public AuthPasswordChecked",1)[1].split("public AuthWhitelistLoaded",1)[0]
size=int(re.search(r'new query\[(\d+)\]',approval_callback).group(1))
query=re.search(r'"(SELECT a\.whitelist_status[^"]+)"',approval_callback).group(1)
assert len(query.replace("%d","2147483647"))+1 <= size, "Approval SQL buffer truncation"
print("PASS: login approval SQL fits buffer")

# Compact vehicle menu and authoritative close-on-success.
vehhtml=read("cef/savana/vehicle.html")
vehjs=read("cef/savana/vehicle.js")
vehcss=read("cef/savana/vehicle.css")
for page in ("main","doors","windows","services"):
    assert 'data-page="'+page+'"' in vehhtml
assert ".manager{justify-content:flex-end" in vehcss
for action in (10,11,12):
    assert 'data-action="'+str(action)+'"' in vehhtml
assert "Number(b.dataset.item||0)" in vehjs
assert "SetVehicleParamsCarDoors" in vehicle and "SetVehicleParamsCarWindows" in vehicle
lock_block=vehicle.split("else if (action==2)",1)[1].split("else if (action==3)",1)[0]
assert lock_block.index("if (!VehicleWrite(slot))") < lock_block.index("return VehicleClose(playerid);")
assert "revision!=gVehRevision[playerid]" in vehicle
print("PASS: compact vehicle controls and successful lock closes modal.")

# Both committed ownership transitions update the existing public label.
house=read("src/savana_house.inc")
assert 'Update3DTextLabelText(gHouse[s][H_LABEL]' in house
assert "Sahipli konut" in house and "Satilik" in house
for start,end,owner in (("stock HouseBuy","stock HouseRent","gHouse[s][H_OWNER]=gCharId[playerid]"),("stock HouseSell","stock HousePositionCoordinates","gHouse[s][H_OWNER]=0")):
    body=house.split(start,1)[1].split(end,1)[0]
    assert body.index('InvSQL("COMMIT")') < body.index(owner) < body.index("HouseRefreshLabel(s)")
print("PASS: house marker refresh after committed purchase and sale.")

# Rental signs: persisted owner identity, immediate updates and lease expiry.
assert "LEFT JOIN characters c ON c.id=h.owner_id" in house
assert 'cache_get_value_name(i,"owner_name",gHouseOwnerName[s],25)' in house
assert 'CharDisplayName(gHouseOwnerName[s],owner,sizeof owner)' in house
assert "Haftalik: $%s" in house and "Kiralik" in house and "Kiraci:" in house
assert "gHouse[s][H_RENT]=value;HouseRefreshLabel(s);" in house
assert "gHouse[s][H_UNTIL]=until;format(gHouseTenantName[s]" in house
assert "if(HouseLabelStatus(s)!=gHouseLabelState[s])" in house
assert 'HouseStop();' in game
print("PASS: rental signage, owner name, rent and lease expiry refresh.")

# Shared contextual inventory, server verifies every transfer and vehicle standstill.
assert "InvStorageTransfer(playerid,kind,id,item,amount,direction)" in cef
assert "kind!=currentKind || id!=currentId" in house
assert "VehicleTrunkNear(playerid,i)&&VehicleHasKey(playerid,i)" in house
assert "HouseLocation(playerid)==s && HouseAccess(playerid,s)" in house
assert "VehicleStationary(gVehManaged[playerid])" in vehicle
assert "InvStorageTick(i)" in vehicle and "gInvStorageKind[playerid]" in inv
assert 'bridge.emit("savana:storage"' in read("cef/savana/inventory.js")
assert 'id="storage-panel"' in read("cef/savana/index.html")
assert 'id="trunkitems"' not in vehhtml and 'id="storage"' not in read("cef/savana/house.html")
print("PASS: contextual inventory storage, restricted rear access and stationary vehicle menu.")

# Exterior lock denies all entrants; authorized keyholders can unlock, exiting is unconditional.
action=house.split("stock HouseAction",1)[1].split("stock HouseAdminCommand",1)[0]
entry=action.split("if(action==3)",1)[1].split("if(action==4)",1)[0]
assert entry.index("HouseMove(playerid,s,false)") < entry.index("gHouse[s][H_LOCK] || !gHouse[s][H_OWNER]") < entry.index("HouseMove(playerid,s,true)")
assert "if(inside && (gHouse[s][H_LOCK] || !gHouse[s][H_OWNER]))" in house
assert "if(!HouseAccess(playerid,s))return HouseNotice" in action
assert "!data.inside&&!!data.locked" in read("cef/savana/house.js")
assert "#define HOUSE_LABEL_RANGE (3.5)" in house and "#define HOUSE_MARKER_Z (-0.45)" in house
assert "HOUSE_LABEL_RANGE,0,true" in house and "Y - Emlak" not in house
print("PASS: locked entrance, authorized unlock, close-range property label.")

# Rental-only house keys and transferable vehicle copies share a strict capacity.
assert "house_key_items" in read("sql/014_house_key_items.sql")
assert "HOUSE_KEY_PRICE (200)" in house and "cash-HOUSE_KEY_PRICE" in house
assert "INSERT INTO house_key_items(house_id,character_id)" in house
assert "UPDATE vehicle_key_items SET character_id=%d" in house and "h.rent_until>UNIX_TIMESTAMP()" in house
assert "InvNearPlayer(playerid,target)" in house and "HouseKeyCount(gCharId[target])" in house
assert "DELETE FROM house_key_items" in house and "HouseOwner(playerid,s) || HouseTenant(playerid,s)" in house
assert "HOUSE_KEY_LIMIT (5)" in house and "INSERT INTO vehicle_key_items" in house
assert 'savana:keygive' in cef and 'savana:keygive' in read("cef/savana/inventory.js")
assert 'data-action="14"' not in read("cef/savana/house.html")
assert 'data-action="13"' in read("cef/savana/vehicle.html")
assert 'id="furniture"' not in read("cef/savana/house.html") and 'data-action="6"' not in read("cef/savana/house.html")
assert "HouseFurnitureSync" not in game and "HouseFurnitureEdit" not in house
assert "sql/014_house_key_items.sql" in read("local-test/LocalTest.ps1")
print("PASS: persistent physical house keys and disabled furniture.")

# Green: for sale or unlocked; red: owned and locked. Refresh only on model change.
assert "#define HOUSE_MARKER_GREEN (1273)" in house and "#define HOUSE_MARKER_RED (19522)" in house
assert "if(!gHouse[s][H_OWNER])return 19470;" in house and "return gHouse[s][H_LOCK] ? HOUSE_MARKER_RED : HOUSE_MARKER_GREEN;" in house
assert "CreatePickup(HouseMarkerModel(s),1," in house
assert "if(GetPickupModel(gHouse[s][H_PICKUP])!=model)SetPickupModel(gHouse[s][H_PICKUP],model);" in house
assert "gHouse[s][H_LOCK]=locked;HouseRefreshLabel(s);" in house
print("PASS: green sale/open and red locked house marker transitions.")

# Identity is non-transferable and recipient-only; authoritative item and session checks.
doc=read("src/savana_documents.inc")
assert "item_id=%d AND quantity>0" in doc and "item<5||item>7" in doc
assert "playerid==target" in doc and "DOC_RANGE (3.0)" in doc
assert "GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(target)" in doc
assert "gGeneration[source]==gDocGeneration[playerid]" in doc
assert "gCharId[source]==gDocCharacter[playerid]" in doc
assert "SavanaCefOpenMode(target,DOC_MODE)" in doc and "SavanaCefOpenMode(playerid,DOC_MODE)" not in doc
assert "if(!gDocPresented[playerid])" in doc and "DocumentRelease(playerid)" in cef
assert "DocumentAbort(playerid)" in game and "DocumentStart()" in game
assert "DocumentSeed(charid)" in chars and "DocumentSeed(gCharId[playerid])" in game
assert "DocumentCommand(playerid,cmdtext)" in game
assert "savana:docshow" in cef and 'bridge.emit("savana:docshow",target)' in read("cef/savana/inventory.js")
assert "http://cef/savana055/document.html" in cef
assert "ui_guard.js" in read("cef/savana/document.html") and "ui_guard.css" in read("cef/savana/document.html")
print("PASS: server-owned identity, recipient-only presentation, lifecycle and document protection.")

phone=read("src/savana_phone.inc")
assert "phone_profiles" in read("sql/015_phones.sql") and "PHONE_SMOKE_OK" in read("local-test/LocalTest.ps1")
assert "FOR UPDATE" in phone and "phone_transfers" in phone and "PHONE_LINE_PRICE (100)" in phone
assert "savana:phoneaction" in cef and "savana:phoneaction" in read("cef/savana/phone.js")
print("PASS: handset, permanent line, contact, SMS and bank contracts.")

assert "random(PHONE_LAST-PHONE_FIRST+1)" in phone and "UPDATE IGNORE phone_profiles SET number" in phone
assert "PHONE_FIRST (1000000)" in phone and "PHONE_NUMBER_OK" in read("local-test/LocalTest.ps1")
assert "SPECIAL_ACTION_USECELLPHONE" not in phone and "RemovePlayerAttachedObject(playerid,PHONE_ANIM_SLOT)" in phone
assert "PhoneReadPose" in phone and "CLOTHES" in read("src/savana_itemanim.inc")
assert "home-number" in read("cef/savana/phone.html") and "home-number" in read("cef/savana/phone.js")
print("PASS: seven-digit random line allocation, animation lifecycle and home screen.")

med=read("src/savana_medical.inc")
assert "MED_WAIT (120)" in med and "MED_TREAT_TIME (300)" in med and "MED_PRICE (3000)" in med
assert "MedicalDown(playerid" in game and "MedicalLoad(playerid)" in game and "MedicalBlocked(playerid)" in game
assert "MEDICAL_CK_OK" in read("local-test/LocalTest.ps1") and "condition_code" in read("sql/016_medical.sql")
assert "MED_DIALOG" in med and "medical_code" in read("src/savana_characters.inc")
assert 'data-op="19"' in read("cef/savana/admin.html")
print("PASS: injury persistence, optional treatment and confirmed CK contracts.")

assert 'CALL_SQL_OK' in read('local-test/LocalTest.ps1')
assert 'phone_calls' in read('sql/017_calls.sql')
assert 'CallFinish(playerid,4)' in game and 'CallKeys(playerid,newkeys,oldkeys)' in game

calls=read("src/savana_calls.inc")
assert 'WHERE owner_id=%d AND number=%d' in calls and 'CallContactLoad(playerid);CallContactLoad(p);' in calls
assert 'strpack(gCallAlias[playerid],aliasHex,sizeof gCallAlias[])' in calls
assert 'strunpack(aliasHex,gCallAlias[playerid],sizeof aliasHex)' in calls
assert calls.count('CEF_STR(aliasHex)')==2 and 'CEF_STR(gCallAlias' not in calls
assert 'CallFinish(playerid,mode==2?3:4)' in calls and 'CallCommand(' not in game
assert '/tkapat' not in calls and '/telefonkapat' not in calls

assert 'PHONE_MODEL (18868)' in phone and 'AddSimpleModel(-1,PHONE_MODEL,PHONE_CUSTOM_MODEL' in phone
assert 'phone_prop.ok' in read('local-test/LocalTest.ps1') and 'PhonePropAttach(playerid,true)' in calls
assert 'if(action==2)PhoneList(playerid,1,0,0,profile[PH_UNREAD])' in phone and 'messageMatches(value)' in read('cef/savana/phone.js')

# SMS serialization headroom: avoid holding a large query across nested CEF responses.
assert '#pragma dynamic 32768' in game
phone_action=phone.split('stock PhoneAction(',1)[1]
assert 'query[1700]' not in phone_action and 'PhoneStoreSms(id,peer,hex)' in phone_action
assert 'return InvSQL(query,1);' in phone.split('stock bool:PhoneStoreSms(',1)[1].split('stock PhoneAction(',1)[0]
print("PASS: bounded Pawn stack headroom and isolated SMS query buffer.")

# Each player owns a single focused menu; entry guards also cover pending DB callbacks.
assert 'gCefLastReady[MAX_PLAYERS]' in cef and 'now-gCefLastReady[playerid]<750' in cef
assert 'SavanaCefMenuBusy(playerid,2)' in read('src/savana_bank.inc')
assert 'SavanaCefMenuBusy(playerid,1)' in read('src/savana_inventory.inc')
assert 'if (SavanaCefIsMode(playerid,1)) SavanaCefClose(playerid);' in read('src/savana_inventory.inc')
assert '!SavanaCefMenuBusy(playerid) && !gVehicleMode[playerid]' in read('src/savana_vehicle.inc')
assert '|| SavanaCefMenuBusy(playerid) || gVehicleMode[playerid]' in read('src/savana_market.inc')
assert 'if(gCefOpen[playerid] || MedicalBlocked(playerid)' in game
print("PASS: per-player focused menu guards, async inventory isolation, and coalesced ready events.")

assert 'SavanaCefNearList' in cef and 'savana:nearby' in cef and 'CharDisplayName(gCharName[i]' in cef
assert 'readNearby' in read('cef/savana/inventory.js') and 'savana:nearby' in read('cef/savana/inventory.js')
assert 'YARALANDIN' in med and 'GameTextForPlayer(i,remaining,1100,3)' in med
print("PASS: nearby character names, refresh, and native injury countdown.")

assert 'senderNumber' in phone and 'PhoneAlert(peer,false,number,INVALID_PLAYER_ID,hex)' in phone
assert 'scheduleLive' in read('cef/savana/phone.js') and 'targetId' in read('cef/savana/inventory.js')
assert '<select id="target"' not in read('cef/savana/index.html')
print("PASS: incoming SMS refresh and CEF-native recipient buttons.")

assert 'MedicalQueueRespawn(playerid)' in game and 'forward MedicalRespawn' in med and 'SpawnPlayer(playerid)' in med
assert 'MED_RESPAWN_DELAY (500)' in med and 'gMedRespawnPending[MAX_PLAYERS]' in med
assert 'TogglePlayerSpectating(' not in med and 'MED_RESPAWN_RETRY' in med and 'gMedRespawnAttempts[playerid]>=3' in med
assert 'CEF_ToggleSpawnScreen(playerid,false)' in med and 'if(CharacterReady(playerid))MedicalHideSpawn(playerid);' in game
assert 'gMedCode[i]==MED_CK||gMedRespawnPending[i]' in med
assert 'if(!initial&&gMedCode[playerid]&&gMedCode[playerid]!=MED_CK)' in game and 'if(initial&&!gMedCode[playerid])' in game
assert 'MedicalDown(playerid,_:reason)' in game and '[SAVANA][SESSION] disconnect' in game
assert 'bankPending=true;scheduleLive()' in read('cef/savana/phone.js') and 'if(!send(7))' in read('cef/savana/phone.js')
assert '<div id="actions" hidden>' in read('cef/savana/house.html') and '$("actions").hidden=housePage==="operations"' in read('cef/savana/house.js')
assert 'savana:banktransfer' not in cef and 'savana:banktransfer' not in read('cef/savana/bank.js')
assert 'atm-transfer' not in read('cef/savana/bank.html')
assert 'HouseRentalCommand(playerid,cmdtext)' in game and 'HouseOfferReset(playerid)' in game
assert 'if(action==2)return HouseOffer(playerid,s,value);' in house and 'return HouseRent(playerid,s,landlord,price);' in house
assert 'gGeneration[landlord]!=generation' in house and 'HouseNear(target)!=s' in house and 'gHouseOfferUntil[playerid]<=gettime()' in house
assert 'gPositionDirty[playerid]=false;' in pos and '!gPositionDirty[playerid]' in pos
assert 'SAVANA_CEF_BROWSER_STRIDE' in cef and 'HUD_BROWSER_STRIDE' in hud
print("PASS: automatic injury spawn, shared authorized storage, phone-only transfers, consensual rentals, position write deduplication and per-player browser ranges.")

assert 'gSceneNPCSerial' in scene and '"SVS_%d_%d_%d"' in scene and 'SceneRefreshUnstreamed' in chars
stage_ready=chars.split('public CharStageReady(',1)[1].split('public CharStageReveal(',1)[0]
assert 'SceneReset(playerid)' not in stage_ready
assert 'SavanaCefBeginSession' in game and 'SavanaCefRecover' in game and 'CEF_ToggleSpawnScreen(playerid,false)' in cef
assert 'gHudSnapshotKnown' in hud and 'if(!changed)return 1;' in hud
print("PASS: bounded NPC refresh, unique actor names, CEF recovery guards and HUD deduplication.")

# v0.12.14: no empty property shell or purchase action for an owned house; no native manual spawn for active characters.
assert '<main id="house-panel" hidden>' in read("cef/savana/house.html")
assert 'data-action="1"' not in read("cef/savana/house.html")
assert 'if(data.owned){if(buy)buy.remove()' in read("cef/savana/house.js")
assert '(action===1&&data.owned)' in read("cef/savana/house.js")
assert '$("house-panel").hidden=false' in read("cef/savana/house.js")
assert 'if(action==1)\n    {\n        if(gHouse[s][H_OWNER])' in read("src/savana_house.inc")
down = med.split('stock MedicalDown(',1)[1].split('stock MedicalNear(',1)[0]
assert down.index('MedicalPrepareSpawn(playerid);') < down.index('MedicalClose(playerid);')
assert 'MedicalReleaseSpawnInput(playerid)' in game
assert 'return SessionReady(playerid) && gCharPhase[playerid] == CHAR_STAGE;' in game
assert 'Savana | CEF yukleniyor...' not in cef
assert 'Banka bakiyesi icin ATM kullanin.' not in read("src/savana_bank.inc")

# Optimization guards: approve transfers using live game state even when the UI is already open.
storage_context = house.split('stock InvStorageContext(',1)[1].split('stock InvStorageRead(',1)[0]
assert 'gOpenTrunkCount' in storage_context and 'gOpenTrunks[n]' in storage_context and 'VEH_LIMIT' not in storage_context
assert 'VehicleTrunkNear(playerid,i)&&VehicleHasKey(playerid,i)' in storage_context
assert 'InvStorageContext(playerid,currentKind,currentId)' in house
assert 'VehicleSetTrunk(slot,false)' in vehicle.split('stock VehicleRestore(',1)[1].split('stock bool:VehicleCreateSlot',1)[0]
assert 'VehicleSetTrunk(slot,!gVehicles[slot][V_BOOT])' in vehicle
assert 'if(owner && !inside)garage=HouseGarageExists(s)' in house
assert 'JOIN character_inventory i ON i.character_id=p.character_id AND i.item_id=4 AND i.quantity>0' in phone
assert 'if(kind==3)unread=PhoneUnread(id)' in phone
assert 'BankReset(playerid)' not in game.split('public OnPlayerDeath(',1)[1].split('public OnDialogResponse(',1)[0]
assert 'if (!data[0]) HudEncodeRoleplay(' in hud
print("PASS: open trunk candidates, live access checks, phone ownership and unread count, same-character wallet and shared chat encoding.")

# v0.13: the client can only preview and buy models allowed by the server.
binco = read("src/savana_binco.inc")
binco_js = read("cef/savana/binco.js")
assert "#define BINCO_MODE (10)" in read("src/savana_config.inc")
assert 'CEF_AddResource("savana055")' in cef and "scriptfiles/cef/savana055" in read("scripts/pack_local.ps1")
assert "http://cef/savana055/binco.html" in cef and "BINCO_MODE" in cef
for event in ("savana:bincoaction", "savana:bincoorbit"):
    assert f'CEF_RegisterEvent("{event}"' in cef and f'bridge.emit("{event}"' in binco_js, event
assert '"savana:binco"' in binco and 'bridge.on("savana:binco"' in binco_js
assert "SkinAllowed(gGender[playerid],gBincoBase[playerid],model)" in binco
assert "revision!=gBincoRevision[playerid]" in binco
assert "UPDATE characters SET skin" not in binco
wear = binco.split("stock BincoWear(", 1)[1].split("stock BincoAction(", 1)[0]
assert "BincoItemIndex(" in wear and "BincoOwns(" in wear and "gBincoHome[playerid]" in wear
assert wear.index("START TRANSACTION") < wear.index("MarketWriteWallet(") < wear.index("INSERT INTO character_clothing") < wear.index("COMMIT")
assert "ROLLBACK" in wear[wear.index("COMMIT"):]
clothing = read("sql/018_binco.sql")
assert "PRIMARY KEY (character_id, category, model)" in clothing
assert "UNIQUE KEY uq_clothing_worn (character_id, category, equipped)" in clothing
assert "schema_migrations(version) VALUES (18)" in clothing
local_test = read("local-test/LocalTest.ps1")
assert local_test.index("017_calls.sql") < local_test.index("018_binco.sql")
for host in ("localhost", "127.0.0.1"):
    assert f"GRANT SELECT, INSERT, UPDATE ON savana.character_clothing TO 'savana_app'@'{host}'" in local_test
for marker in ("BINCO_BUY_OK", "BINCO_DUP_OK", "BINCO_WEAR_OK", "BINCO_ROLLBACK_OK"):
    assert local_test.count(marker) >= 2, marker
print("PASS: Binco CEF bindings, model filters, wardrobe purchases and migration.")

# Preserve the original medical record until the scheduled or admin revive.
assert "MedicalIsDown(playerid)?MED_GUARD_HP" in med
assert "MedicalIsDown(playerid) ? 1" in hud
assert "MedicalIsDown(hitid))return 0" in med
damage = med.split("public OnPlayerTakeDamage(",1)[1].split("stock MedicalBlocked(",1)[0]
assert "MedicalIsDown(playerid)" in damage and "SetPlayerHealth(playerid,MED_GUARD_HP)" in damage
assert not any(word in damage for word in ("gMedUntil", "MedicalApply(", "MedicalWrite(", "MedicalDown(", "SpawnPlayer("))
assert "if(category && !model)break;" in binco
assert "AND equipped=1),-1) AS outfit" in read("src/savana_characters.inc")
assert "019_binco_skin_zero.sql" in local_test and "BINCO_ZERO_OK" in local_test
assert "schema_migrations(version) VALUES (19)" in read("sql/019_binco_skin_zero.sql")
assert "custom prop=1" in local_test and "models ready" in game
print("PASS: downed damage guard, skin 0 persistence and custom handset integration.")

# A call must leave locomotion to the client and own only its handset.
pose = calls.split("stock CallPoseUpdate(", 1)[1].split("stock CallReset(", 1)[0]
accept = calls.split("stock CallAccept(", 1)[1].split("stock CallList(", 1)[0]
for side in ("playerid", "p"):
    assert accept.index(f"PhoneCloseAnimated({side})") < accept.index(f"CallPoseUpdate({side})")
assert "SPECIAL_ACTION_USECELLPHONE" in pose and "SPECIAL_ACTION_STOPUSECELLPHONE" in pose
assert "gCallAttached[playerid]=PhonePropAttach(playerid,true)" in pose
assert "if(gCallAttached[playerid])" in pose and "RemovePlayerAttachedObject" in pose
assert not any(word in pose for word in ("ApplyAnimation(", "ClearAnimations(", "TogglePlayerControllable(", "phone_talk"))
assert "if(!custom&&atEar)turn-=180.0" in phone and "PhonePropAttach(playerid);" in phone
assert "CallPoseUpdate(playerid);" in game.split("public OnPlayerStateChange(",1)[1].split("public OnPlayerKeyStateChange(",1)[0]
# Both approved preview angles are baked into distinct pose models sharing a TXD.
from build_phone import POSE_READ, POSE_CALL, clump, dictionary, mesh, preview_rotation
from math import isclose
assert POSE_READ == (-11, 11, 0) and POSE_CALL == (3, 2, 10)
assert "atEar ? PHONE_CUSTOM_CALL_MODEL : PHONE_CUSTOM_MODEL" in phone
assert 'AddSimpleModel(-1,PHONE_MODEL,PHONE_CUSTOM_CALL_MODEL,"mobilephone4_call.dff","mobilephone4.txd")' in phone
assert "custom prop=1 call prop=1" in local_test
assert "mobilephone4_call.dff" in read("scripts/pack_local.ps1")
vertices, normals, uv, faces = mesh()
# The display is +Y; the camera face is -Y.
assert uv[0] == (0.75, 0.5)
assert uv[21] == (0.25, 0.5)
# Check the coordinate permutation on all three axes independently.
for angles, source, expected in (
    ((90, 0, 0), (0, 0, 1), (0, 1, 0)),
    ((0, 90, 0), (0, 1, 0), (1, 0, 0)),
    ((0, 0, 90), (1, 0, 0), (0, 0, 1)),
):
    assert all(isclose(a,b,abs_tol=1e-8) for a,b in zip(preview_rotation(source,angles),expected))
for preset, name in ((POSE_READ,"mobilephone4"),(POSE_CALL,"mobilephone4_call")):
    for vector in vertices + normals:
        assert isclose(sum(n*n for n in vector),sum(n*n for n in preview_rotation(vector,preset)),abs_tol=1e-9)
    assert (p / "assets/savana-phone" / (name+".dff")).read_bytes() == clump(preset,name)
assert (p / "assets/savana-phone/mobilephone4.txd").read_bytes() == dictionary()
print("PASS: selected reading and call angles, front/back UVs and deterministic assets.")
# Confine ghost mode to the injured player and undo it on every release path.
assert "if(!MedicalIsDown(playerid))return 1;" in med and "if(!GetPlayerGhostMode(playerid))" in med
assert med.count("DisableRemoteVehicleCollisions(")==2
assert "gMedRemoteOff[playerid]=DisableRemoteVehicleCollisions(playerid,true)" in med
assert "if(gMedRemoteOff[playerid])DisableRemoteVehicleCollisions(playerid,false)" in med
assert "TogglePlayerGhostMode(playerid,true)" in med and "TogglePlayerGhostMode(playerid,false)" in med
assert med.count("MedicalGhost(playerid,true);") == 1
for function, argument in (("MedicalApply", "playerid,true"), ("MedicalFinish", "playerid,false"),
                           ("MedicalReset", "playerid,false"), ("MedicalAdminCommand", "target,false"),
                           ("MedicalDialog", "target,false"), ("MedicalStop", "i,false")):
    body = med.split("stock "+function+"(",1)[1].split("\n}",1)[0]
    assert "MedicalGhost("+argument+");" in body, function
print("PASS: native mobile calls, separate prop orientation and injury collision lifecycle.")

# v0.14.1: native upper-admin-only global phone calibration.
fit=read("src/savana_phone_fit.inc")
fit_sql=read("sql/021_phone_prop_settings.sql")
assert "PhoneFitLoad()" in game and "PHONEFIT ready=1" in local_test
assert "phone_prop_settings" in fit_sql and "INSERT IGNORE INTO phone_prop_settings" in fit_sql
assert "schema_migrations(version) VALUES (21)" in fit_sql and "021_phone_prop_settings.sql" in local_test
assert all(f"GRANT SELECT, INSERT, UPDATE ON savana.phone_prop_settings TO 'savana_app'@'{host}'" in local_test for host in ("localhost","127.0.0.1"))
assert "PHONEFIT_SQL_OK" in local_test and "PHONEFIT_ROLLBACK_OK" in local_test
assert '"/telefonayar"' in fit and '"/telefonayariptal"' in fit and "EditAttachedObject(playerid,PHONE_ANIM_SLOT)" in fit
assert "ShowPlayerDialog" in fit and "CEF_" not in fit
assert "PhoneFitEditing(playerid)" in read("src/savana_accessories.inc")
assert "PhoneFitCancel(playerid)" in read("src/savana_accessories.inc")
assert "PhoneFitEdited(playerid,response,index,modelid,boneid" in game
assert "PhoneFitTick(playerid)" in game and "PhoneFitDialog(playerid,dialogid,response,listitem)" in game
save=fit.split("stock bool:PhoneFitSave(",1)[1].split("stock PhoneFitResetDefaults(",1)[0]
assert "AdminLevel(playerid)!=ADMIN_OWNER" in save and "PhoneFitStillValid(playerid)" in save and "AccessoryValuesValid(v)" in save
assert save.index('AdminAudit(')<save.index('InvSQL("COMMIT")')<save.index("gPhonePropValues[pose][j]=v[j]")
assert 'InvSQL("ROLLBACK")' in save
assert "gPhoneFitOwner==playerid" in fit and "gGeneration[playerid]" in fit and "modelid==gPhoneFit[playerid][PF_MODEL]" in fit
for body in (phone.split("stock bool:PhonePropSet(",1)[1].split("stock PhoneShopState(",1)[0],
             fit.split("stock PhoneFitRefresh(",1)[1].split("stock bool:PhoneFitWrite(",1)[0],
             fit.split("stock PhoneFitTick(",1)[1].split("stock PhoneFitRefresh(",1)[0]):
    assert "mysql_" not in body and "InvSQL(" not in body and "AdminLevel(" not in body
print("PASS: native global phone prop editor, owner/session checks, pose cache, atomic audit, migration and cleanup contracts.")


# v0.14.2: single source of truth for the selected phone reading pose.
assert 'stock bool:PhoneReadPose(playerid)' in phone
assert phone.count('"CLOTHES","CLO_Pose_Watch"')==1
assert '"CLOTHES","null"' in itemanim
assert 'gPhoneHeld[playerid]=PhoneReadPose(playerid);' in phone
assert 'gPhoneFitAnimated[playerid]=PhoneReadPose(playerid);' in fit
assert 'return atEar ? 6 : 5;' in phone and 'model,PhonePropBone(atEar)' in phone
assert 'boneid==PhonePropBone(pose!=0)' in fit
assert 'SPECIAL_ACTION_USECELLPHONE' in fit and 'SPECIAL_ACTION_USECELLPHONE' in calls
assert 'cards_loop' not in phone and 'cards_loop' not in fit
assert 'gItemAnimTimer[playerid]' in calls
print("PASS: selected phone pose and matching native calibrator, separate hand/call behavior.")

# v0.14.3: one-shot frozen reading pose; editor opens after the pose settles.
read_pose=phone.split("stock bool:PhoneReadPose(",1)[1].split("stock bool:PhonePropSet(",1)[0]
assert 'speed,false,false,false,true,ms,SYNC_ALL' in phone and 'PhoneReadPoseTimed(playerid,gPhoneReadSpeed,gPhoneReadMs)' in read_pose
begin=fit.split("stock PhoneFitBegin(",1)[1].split("stock PhoneFitCommand(",1)[0]
native=fit.split("stock PhoneFitOpenNative(",1)[1].split("stock PhoneFitTick(",1)[0]
tick=fit.split("stock PhoneFitTick(",1)[1].split("stock PhoneFitRefresh(",1)[0]
cancel=fit.split("stock PhoneFitCancel(",1)[1].split("stock PhoneFitOpenNative(",1)[0]
edited=fit.split("stock PhoneFitEdited(",1)[1]
assert "if(pose)return PhoneFitOpenNative(playerid);" in begin
assert "GetTickCount()+(gPhoneReadMs?gPhoneReadMs+250:floatround(PHONE_FIT_READ_SETTLE_MS*4.1/gPhoneReadSpeed))" in begin
assert "#define PHONE_FIT_READ_SETTLE_MS (3700)" in fit
assert "if(!PhoneFitStillValid(playerid))" in tick and "now-gPhoneFit[playerid][PF_EDIT_AT]>=0" in tick
assert "if(gPhoneFitNativeOpen[playerid])return 1;" in native
assert native.index("PhoneFitStillValid(playerid)")<native.index("EditAttachedObject(playerid,PHONE_ANIM_SLOT)")<native.index("gPhoneFitNativeOpen[playerid]=true")
assert "gPhoneFitNativeOpen[playerid]=false" in cancel and "gPhoneFit[playerid][PF_EDIT_AT]=0" in cancel
assert "if(pose&&nativeOpen&&cancelNative)CancelEdit(playerid);" in cancel
assert "ClearAnimations(playerid,SYNC_ALL)" in cancel and "ClearAnimations(playerid,SYNC_ALL)" in phone
assert "!gPhoneFitNativeOpen[playerid]" in edited
assert "SetTimer" not in fit and "mysql_" not in native and "InvSQL(" not in native
print("PASS: one-shot phone reading pose, delayed single native editor, pending-cancel and session cleanup.")

# v0.15-v0.17: licensed gameplay items, single practical exam, fuel/repair.
services=read("src/savana_services.inc")
migration22=read("sql/022_licenses_weapons.sql")
assert "INV_ITEMS (12)" in read("src/savana_inventory.inc") and "item_id BETWEEN 1 AND 9" in migration22
migration54=read("sql/054_inventory_ems_supplies.sql")
assert "item_id BETWEEN 1 AND 12" in migration54 and "054_inventory_ems_supplies.sql" in local_test
assert "character_weapons" in migration22 and "character_id INT NOT NULL UNIQUE" in migration22
assert "022_licenses_weapons.sql" in local_test and "SERVICE_SQL_OK" in local_test and "SERVICE_ROLLBACK_OK" in local_test
assert "WeaponSpendShot(playerid,weaponid)" in med and "AND native_ammo=%d AND native_ammo>0" in services
assert "--gEquippedAmmo[playerid]" in services and "WeaponHolster(playerid)" in med
assert "EXAM_PRICE (500)" in services and "EXAM_SPEED (80)" in services and "EXAM_WORLD (6000)" not in services
assert 'SetPlayerCheckpoint(playerid,gExamRoute[p][0]' in services and "OnPlayerEnterCheckpoint" in game
assert 'if(++gExamPoint[playerid]<sizeof gExamRoute)' in services and "ExamActive(playerid)" in read("src/savana_position.inc")
assert 'ExamEnd(playerid,false,"")' in game and "ExamEnd(playerid,false" in med
assert "gDocItem[target]=item" in doc and "savana:licenseshow" in cef
assert "ServiceAdminCommand(playerid,cmdtext)" in read("src/savana_admin.inc")
assert "VehicleRepairPoint(playerid,slot" in read("src/savana_vehicle.inc") and "#define VEH_FUEL_PRICE (2)" in read("src/savana_vehicle.inc")
assert "VehicleNeedsRepair(slot)" in read("src/savana_vehicle.inc") and "gVehicles[slot][V_FUEL]<=0.0" in read("src/savana_vehicle.inc")
assert "savana:vehhud" in read("src/savana_hud.inc") and "savana:vehhud" in read("cef/savana/hud.js")
assert "SERVICE_MODE (12)" in read("src/savana_config.inc") and "savana:serviceaction" in cef
print("PASS: unique licensed inventory, authoritative native shot deduction, public city practical exam, service stations and passive driving HUD.")

# v0.17.1: stagger non-transactional autosaves, preserve hot-path behavior.
pos_opt=read("src/savana_position.inc")
capture=pos_opt.split("stock PositionCapture(",1)[1].split("stock PositionSave(",1)[0]
assert capture.index("gPositionLast[playerid]=now")<capture.index("GetPlayerPos(playerid")
assert "if (!force && now-gPositionLast[playerid] < 1000)" in capture
assert "ExamActive(playerid)" in capture and "SavanaCefIsMode(playerid,BINCO_MODE)" in capture
autosave=pos_opt.split("public PositionAutosave()\n{",1)[1].split("stock PositionStop()",1)[0]
assert "i=gPositionSavePhase" in autosave and "i+=POSITION_SAVE_SECONDS" in autosave
assert "gPositionSavePhase=(gPositionSavePhase+1)%POSITION_SAVE_SECONDS" in autosave
stop=pos_opt.split("stock PositionStop()",1)[1]
assert "for (new i, slotLimit = PlayerSlotLimit(); i < slotLimit; i++)" in stop
assert "PositionCapture(i,true);PositionSave(i);" in stop
for slots in (1,50,60,61,1000):
    visited=[i for phase in range(60) for i in range(phase,slots,60)]
    assert sorted(visited)==list(range(slots)),slots
needs_opt=read("src/savana_needs.inc")
assert "NEED_SAVE_TICKS-(playerid%NEED_SAVE_TICKS)" in needs_opt
assert "gNeedsSaveTicks[playerid] = NEED_SAVE_TICKS;" in needs_opt
assert "(!gMedCode[i] && i%30!=savePhase)" in med
assert "gMedTick=(gMedTick+1)%30" in med and "if(now>=gMedUntil[i])" in med
vehicle_opt=read("src/savana_vehicle.inc")
veh_tick=vehicle_opt.split("public VehicleTick()\n{",1)[1].split("stock VehicleAdminFuel",1)[0]
assert "VehicleCapture(slot,true);" in veh_tick and "captured[slot]=true;" in veh_tick
assert "if (pollParked)" in veh_tick and "if (!captured[i] && gVehicles[i][V_DB]) VehicleCapture(i,false);" in veh_tick
assert "if (++gVehTicks>=60)" in veh_tick
assert "distanceSquared<=22500.0" in vehicle_opt and "floatsqroot(distanceSquared)" in vehicle_opt
assert "distance/1000.0*1.25+0.003" in vehicle_opt
assert "#define SAVANA_SCHEMA_VERSION (54)" in read("src/savana_config.inc")
print("PASS: phased autosaves, complete shutdown flush, bounded position polling, direct vehicle captures and unchanged fuel formula/schema.")

# v0.20: initial full inventory/authorized storage, smooth preview, server-owned economy.
economy=read("src/savana_economy.inc")
eco_sql=read("sql/023_economy.sql")
assert 'id="inventory" hidden' in read("cef/savana/index.html")
assert 'render();$("inventory").hidden=false' in read("cef/savana/inventory.js")
assert 'InvStorageRead(playerid,kind,id,qty)<0' in cef
assert 'gVehOrbit[playerid]=heading' in vehicle_opt
assert 'timer=setTimeout(flush,48)' in read("cef/savana/gallery-orbit.js")
assert 'ECO_JOB_COUNT (6)' in economy and 'ECO_ROUTE_POINTS (4)' in economy
assert 'gGeneration[playerid]!=gEcoJobGeneration[playerid]' in economy and 'GetPlayerVehicleID(playerid)==vid' in economy
assert 'if(p==ECO_ROUTE_POINTS-1)' in economy and 'EcoJobCancel(playerid);' in economy
assert 'EcoPay(playerid,1,j+1,gEcoJobGross[j])' in economy
assert 'revision!=gEcoRevision[playerid]' in economy and 'SavanaCefValid(playerid,browserid)' in economy
assert 'private_businesses' in eco_sql and 'INSERT IGNORE INTO private_businesses' in eco_sql
assert 'owner_character_id IS NULL' in economy and 'owner!=gCharId[playerid]' in economy
assert 'InvAdjust(playerid,item,amount)' not in economy and 'InvSQL("COMMIT")' in economy
assert 'ECO_PAYDAY_SECONDS (3600)' in economy and 'gross/10' in economy and 'tax=total*5/100' not in economy
assert 'active_seconds=%d WHERE character_id=%d AND active_seconds=%d' in economy
assert 'EcoReset(playerid);' in game and 'EcoStop();' in game and 'EcoJobCancel(playerid,' in med
assert '023_economy.sql' in local_test and 'ECONOMY_SQL_OK' in local_test and 'ECONOMY_ROLLBACK_OK' in local_test
assert 'savana:economyaction' in cef and 'savana:economyaction' in read("cef/savana/economy.js")
print("PASS: hidden-first storage, interpolated preview, six guarded routes, independent businesses, persistent payday and tax ledger.")

# v0.20.1: preserved business IDs, bounded in-memory catalogue, no read query per browser refresh.
biz=read("src/savana_business.inc")
dyn=read("sql/024_dynamic_businesses.sql")
assert 'ECO_BIZ_MAX (128)' in biz and 'ECO_BIZ_WORLD (2000000)' in biz
assert "INSERT IGNORE INTO business_locations" in dyn and "FOREIGN KEY(id) REFERENCES private_businesses(id)" in dyn
assert "KEY idx_business_enabled(enabled,id)" in dyn and 'ix_phone_sender_peer_id' in dyn and 'ix_phone_receiver_peer_id' in dyn
assert 'WHERE l.enabled=1 ORDER BY l.id LIMIT 129' in biz
assert 'gEcoBiz[b][EB_ID]=0;gEcoBizCount--' in biz and 'UPDATE business_locations SET enabled=0' in biz
assert 'EcoBizRefreshViewers(b,playerid)' in economy and 'gEcoBiz[b][EB_OWNER]=owner' in economy
snap= economy.split('stock EcoSnapshot(playerid)',1)[1].split('stock EcoOpen',1)[0]
assert 'mysql_query' not in snap and 'EcoBusiness(' not in snap
assert 'FOR UPDATE' in economy and 'AdminLevel(playerid)<ADMIN_OWNER' in biz
assert 'EcoBusinessPosition(world,interior,x,y,z)' in read('src/savana_position.inc')
assert 'savana:adminbusiness' in cef and 'savana:adminbusiness' in read('cef/savana/admin.js')
assert 'DYNAMIC_BIZ_OK' in local_test and 'DYNAMIC_BIZ_ARCHIVE_OK' in local_test and 'PHONE_THREAD_INDEX_OK' in local_test
assert '$installedSchema -eq 23' in local_test and '$installedSchema -gt 54' in local_test
assert 'UNION ALL SELECT sender_id AS peer' in read('src/savana_phone.inc')
print('PASS: dynamic business IDs, cached snapshots, owner-only administration, interior position validation, non-destructive migration and indexed conversations.')

# v0.23.1: indexed runtime vehicles, guarded taxi sampling and police/faction state.
taxi=read("src/savana_taxi.inc")
law=read("src/savana_law.inc")
fac=read("src/savana_factions.inc")
assert "gEcoVehicleOwner[vehicleid]-1" in economy and "gVehRuntimeSlot[vehicleid]-1" in vehicle_opt
assert economy.index("gEcoVehicleOwner[vid]=0;")<economy.index("DestroyVehicle(vid);")
assert "gEcoJobGeneration[owner]!=gGeneration[owner]" in economy
assert "if(LawRestricted(i))LawTick(i,now);" in economy
near=law.split("stock bool:LawNear(",1)[1].split("stock ",1)[0]
assert "InvNearPlayer" not in near and "GetPlayerVirtualWorld" in near and "GetPlayerInterior" in near
assert "gLawReleaseRetry[playerid]=now+5;" in law
assert "TaxiPairedDriver" in taxi and "gTaxiRequesterGen[playerid]!=gGeneration[playerid]" in taxi
assert "PLAYER_STATE_ENTER_VEHICLE_PASSENGER" in taxi and "TaxiPassengerState(playerid,newstate);" in game
assert "if(elapsed<=0)return 1;" in taxi and "floatsqroot(distanceSquared)" in taxi
assert "10+gTaxiMetres[playerid]*15/1000+gTaxiWait[playerid]/60*2" in taxi
assert "TaxiDetach(driver,matched?p:-1);" in taxi and taxi.index("TaxiDetach(driver,matched?p:-1);")<taxi.index("if(!TaxiPay(driver,p,")
assert "FacInviteCurrent" in fac and "revision!=gFacRevision[playerid]||op==0" in fac
print("PASS: indexed vehicle lookups, bounded law retries, matched taxi sessions and unchanged fare formula, guarded faction revisions.")


assert "VehicleFuelNear(playerid,slot)" in vehicle and "VehicleRepairPoint(playerid,slot" in vehicle
assert '"/aractamir"' in vehicle and "gRepairStations" in vehicle and "public_service_points" in read("src/savana_mapedit.inc")
assert "VehicleShowroomBuild(playerid)" not in vehicle and "VehicleShowroomDestroy(playerid)" not in vehicle
assert 'AdminFlyActive(playerid)' in read("src/savana_position.inc") and "AdminLevel(playerid)<ADMIN_MOD" in read("src/savana_fly.inc")
assert 'document-list' in read("cef/savana/index.html") and "DocumentBadge(playerid)" in read("src/savana_cef.inc")
assert '031_service_keys.sql' in local_test and "vehicle_key_items" in read("sql/031_service_keys.sql")
print("PASS: staged service/key/department document and safe-return flight contracts.")

# v0.40.3: DB-owned service positions; old stock and interiors are archived.
public_points=read("src/savana_mapedit.inc")
migration=read("sql/032_dynamic_public_points.sql")
assert "CREATE TABLE IF NOT EXISTS public_service_points" in migration and "WHERE NOT EXISTS (SELECT 1 FROM schema_migrations WHERE version=32)" in migration
assert "INSERT INTO public_service_points" in public_points and "UPDATE public_service_points SET enabled=0" in public_points
for command in ("/marketekle","/bincoekle","/benzinekle","/tamirekle","/marketsil","/bincosil","/benzinsil","/tamirsil","/markerkaydet"):
    assert command in public_points
assert "MapEditOccupied(kind,index)" in public_points and "MapEditSeedMarket(index)" in public_points
assert "PublicPointActive(2,i)" in vehicle and "PublicPointActive(5,i)" in vehicle
assert "RemoveBuildingForPlayer(playerid,gRepairOriginalModels" in vehicle and "CreateObject(gRepairStaticModels[i]" in vehicle
assert "BankAtmEditSave" in read("src/savana_admin.inc") and "public OnPlayerEditObject" in game
assert "UPDATE map_atms SET x=" in read("src/savana_admin.inc")
assert "gPhoneFitDraftMs" in fit and "/telefonpozkaydet" in fit and "read_speed" in migration
assert "PUBLIC_DYNAMIC_OK" in local_test and "PUBLIC_ROLLBACK_OK" in local_test
print("PASS: persistent public-service registry, archived IDs, registered pump checks, native ATM editing and experimental pose preview.")

# v0.40.4: persistent globally unique public addresses and handset-only GPS.
address=read("src/savana_property.inc")
address_sql=read("sql/033_property_addresses.sql")
gps=read("src/savana_address_gps.inc")
assert "PRIMARY KEY" in address_sql and "UNIQUE KEY uq_property_entity(kind,entity_id)" in address_sql and "CHECK(code BETWEEN 1 AND 9999)" in address_sql
assert "ORDER BY RAND()" in address_sql and "INSERT INTO property_addresses" in address and "random(ADDRESS_MAX)+1" in address
assert "AddressCommitted(code,ADDRESS_HOUSE,houseid)" in house and "AddressCommitted(code,ADDRESS_BUSINESS,id)" in biz and "AddressCommitted(code,addressKind,index+1)" in public_points
assert "AddressZone(gHouse[s][H_X]" in house and "AddressZone(gEcoBiz[b][EB_X]" in biz and "ADDRESS_PUBLIC_PICKUP" in public_points
assert "SetPlayerMapIcon(playerid,PROPERTY_GPS_ICON" in gps and "PublicPointActive(kind,index)" in gps and "PropertyGpsReset(playerid)" in game
assert "gPhoneGpsCheckpoint" in gps and "PhoneGpsVehicleMark" in gps and "SetPlayerCheckpoint(" in gps and "DisablePlayerCheckpoint(" in gps
assert "if(action>=21&&action<=24)" in phone and "savana:propertygps" in read("cef/savana/phone.js") and 'data-app="gps"' in read("cef/savana/phone.html")
assert "PROPERTY_MIGRATION_OK" in local_test and "PROPERTY_UNIQUE_OK" in local_test and "PROPERTY_ROLLBACK_OK" in local_test
print("PASS: four-digit permanent shared address namespace, region-aware labels, server-validated phone GPS and non-conflicting map icon.")

# v0.40.5: full-height fixed shutters with per-opening origin compensation.
def garage_array(name):
    return re.search(r"\b"+name+r"\[.*?\]\s*=\s*\{(.*?)\};", vehicle, re.S).group(1)
originals = [int(x) for x in garage_array("gRepairOriginalModels").split(",")]
replacements = [int(x) for x in garage_array("gRepairStaticModels").split(",")]
def garage_rows(name):
    return [tuple(map(float,row.split(","))) for row in re.findall(r"\{([^{}]+)\}",garage_array(name))]
openings = garage_rows("gRepairDoorBounds")
placements = garage_rows("gRepairStaticPlacement")
assert len(originals)==len(replacements)==len(openings)==len(placements)==len(garage_rows("gRepairDoors"))==16
assert 7709 not in originals and 7707 not in originals
assert "if(id==17||id==18)continue;" in vehicle
assert not set(originals).intersection(replacements)
assert replacements[0]==10150 and abs(placements[0][2]-0.0156)<0.0001
# Collision extents of the chosen models. Allow only tiny differences in nearly
# identical stock shutters; the authoritative passage guard handles those edges.
sizes = {10150:(4.2109,4.0391),10154:(5.6641,5.5937),8957:(7.2344,5.7891),
         10246:(6.7812,3.4766),2885:(10.9269,6.7090),11416:(5.1415,4.2004),
         5061:(7.1641,3.2422),9823:(5.5703,3.7344),3055:(7.8329,4.4191),
         8948:(7.3672,3.5547),1508:(6.308,3.37)}
for model,(width,height,base) in zip(replacements,openings):
    w,h=sizes[model]
    assert w+0.04>=width and h+0.04>=height and base<0
assert "gRepairDoorBounds[i][0]*0.5+0.55" in vehicle and "floorZ+gRepairDoorBounds[i][1]+0.6" in vehicle
assert "CreateObject(19861" not in vehicle and "gRepairStaticPlacement[i][j]" in vehicle
print("PASS: 16 independent full-height garage shutters; LV bomb-shop doors restored.")

# v0.40.8: daily bills, timed RP and persistent parking.
billing=read("src/savana_billing.inc")
daily=read("sql/034_daily_billing.sql")
timed=read("src/savana_vehicle_extra.inc")
transition=read("src/savana_transition.inc")
assert "uq_bill_event(kind,asset_id,payer_id,due_at)" in daily and "rent_daily" in daily
assert 'rent_next_at=rent_next_at+86400' in billing and 'FOR UPDATE' in billing and 'paid_at=0' in billing
assert 'SetTimer("BillingTick",60000,true)' in billing and 'BillingRestricted' in timed
assert 'SET parked=1' in timed and 'SET parked=0' in timed and 'DestroyVehicle(vid)' in timed
assert '4500,false' in timed and '5000,false' in timed and 'gGeneration[playerid]!=generation' in timed
assert '2500,false' in transition and 'TransitionDamage(playerid,issuerid,amount)' in med
assert 'AmmuWorld' in services and 'SetPlayerCheckpoint' in services and 'CreateVehicle' in services
assert 'savana:billrow' in read("cef/savana/phone.js") and 'savana:billrow' in billing
assert '034_daily_billing.sql' in local_test
print("PASS: idempotent daily bills and transactional payment, persistent parking, timed vehicle operations and per-entry protection.")

# v0.40.9: exact garage editor persistence, authorized door exits, government revenue.
gov=read("src/savana_government.inc")
migration=read("sql/035_government_garage.sql")
garage=read("src/savana_garage_edit.inc")
assert "Government of Savana City" in migration and "government_budget_audit" in migration
assert "GovernmentPost(playerid,total" in read("src/savana_market.inc") and "GovernmentPost(playerid,amount" in billing
assert "garage_door_overrides" in garage and "EditPlayerObject" in garage and "EDIT_RESPONSE_FINAL" in garage
assert "HouseExitNear(playerid,s)" in house and "HouseNear(playerid)!=s" in house
assert "BincoHouseOpenLater" in read("src/savana_binco.inc")
assert "VehicleRepairPoint(playerid,slot)" in timed and "VehicleRepairStopped(slot)" in timed
assert "ADDRESS_AMMU" in read("src/savana_property.inc") and "ADDRESS_AMMU" in read("src/savana_address_gps.inc")
assert "035_government_garage.sql" in local_test
print("PASS: persistent garage editor, separate doorway exits, Ammu addresses and transactional government ledger.")

# v0.40.10: paid classifieds, ownership transfer, fines, taxi map, school fleet.
sale=read("src/savana_vehicle_market.inc")
sql36=read("sql/036_transport_market.sql")
taxi=read("src/savana_taxi.inc")
assert "uq_sale_bay" in sql36 and "vehicle_sale_history" in sql36 and "036_transport_market.sql" in local_test
assert "SalePost" in sale and "SaleCancel" in sale and "SaleAccept" not in sale and "SaleExhibit" not in sale
assert 'GovernmentPost(playerid,SALE_LIST_PRICE,"vehicle_listing",id)' in sale and "VehicleMarketDisplay(slot)" not in vehicle
assert "character_law l" in billing and "l.jail_until<>0" in billing and "LawResumeTaxes" in read("src/savana_law.inc")
assert "kind==4" in billing and "debt=debt-%d" in billing and "law_fines WHERE id=LAST_INSERT_ID()" in read("src/savana_beta.inc")
assert "TaxiMapEmit" in taxi and "TAXI_GPS_ICON (55)" in taxi and 'GovernmentPost(playerid,150,"taxi_ad")' in taxi
assert "EXAM_FLEET (4)" in services and "ExamBoard(playerid,newstate)" in game
assert "VehicleRepairHeading(nearest)" in read("src/savana_vehicle_extra.inc") and "SetVehicleZAngle(vid,heading)" in read("src/savana_vehicle_extra.inc")
assert "037_classifieds_door.sql" in local_test and "entry_custom" in read("sql/037_classifieds_door.sql")
assert "BincoPreviewReady" in read("src/savana_binco.inc") and "RemovePlayerMapIcon(playerid,51)" in services
assert "1219.1810" in services and "1219.1810" not in read("src/savana_vehicle.inc")
assert "SNVNEWS" in read("src/savana_news.inc") and "0x84C880FF" in read("src/savana_news.inc")
print("PASS: taxi destination and paid advert, pre-parked driving fleet, tax suspension, fine invoices and classifieds-only source contracts.")

safety_vehicle=read("src/savana_vehicle.inc")
safety_medical=read("src/savana_medical.inc")
safety_fuel=read("src/savana_fuel_protection.inc")
safety_sql=read("sql/039_vehicle_safety_wounds.sql")
assert "VEH_BREAK_HEALTH (150.0)" in safety_vehicle and "VEH_NATIVE_FLOOR (300.0)" in safety_vehicle
assert "roleplay_health" in safety_sql and "wound_data" in safety_sql and "COALESCE(v.roleplay_health,v.health)" in safety_vehicle
assert "VehicleFlashStep" in safety_vehicle and "gVehicles[slot][V_LOCK]?4:2" in safety_vehicle
assert "VehicleSafetyCheck" in game and "MedicalCarryKeys" in game and "MedicalCarryDetach" in game
assert "SPECIAL_ACTION_CARRY" in safety_medical and "gMedCarryGeneration" in safety_medical
assert "CreateObject(3465" in safety_fuel and "RemoveBuildingForPlayer(playerid,1676" in safety_fuel and "RemoveBuildingForPlayer(playerid,1686" in safety_fuel
assert "039_vehicle_safety_wounds.sql" in local_test and "VEHICLE_SAFETY_OK" in local_test and "MEDICAL_WOUND_OK" in local_test
print("PASS: vehicle health reserve, lock flash, persistent wound and guarded carry contracts.")

# v0.41: additive property and social state.
upgrade=read("sql/041_property_social.sql")
assert "entry_fee BETWEEN 100 AND 500" in upgrade and "business_admissions" in upgrade
assert "paid_at>UNIX_TIMESTAMP()-300" in biz and "cash=cash+%d" in biz
assert "action!=2&&action!=5" in economy and "EcoBizExitNear(playerid,b)" in economy
assert "uq_social_handle" in upgrade and "phone_social_follows" in upgrade
assert "SocialProfile" in read("src/savana_phone_social.inc") and "AdminLevel(playerid)<ADMIN_OWNER" in read("src/savana_phone_social.inc")
assert "PhoneCameraEnd(playerid)" in phone and "PhoneCameraRestore" in phone
assert "retired=1" in vehicle_opt and "v.retired=0" in vehicle_opt
print("PASS: paid business access, independent Twitter profile, safe camera return and archived vehicle sale source checks.")

# v0.42: private property product code removed; state market inventory is independent.
cleanup = read("sql/042_private_business_cleanup.sql")
assert "ALTER COLUMN price SET DEFAULT 1" in cleanup and "ALTER COLUMN item_type SET DEFAULT 1" in cleanup
assert "042_private_business_cleanup.sql" in local_test
for obsolete in ("EB_ITEM", "EB_STOCK", "EB_PRICE", "gEcoBizCost", "isyeritur"):
    assert obsolete not in biz and obsolete not in economy
assert "item_type" not in biz and "business_stock" not in economy
assert "bizitem" not in read("cef/savana/admin.html") and "bizitem" not in read("cef/savana/admin.js")
assert "business_stock" in read("src/savana_market.inc")
assert "MarketWallet" in economy and "business_sale" in economy and "business_admissions" in biz
print("PASS: removed private product operations; kept admissions, property purchase, government market and wallet contracts.")

# v0.43: locally stored, user-initiated photos; the server only acknowledges framing.
camera_js = read("cef/savana/phone.js")
camera_html = read("cef/savana/phone.html")
assert "mode?4:8" in phone and "seconds*1000" in phone
assert "cameraRequest" in camera_js and "requestCameraShot(false)" in camera_js
assert "cameraStopTimer=setTimeout(stopCameraStream,0)" in camera_js
assert "saveLocalPhoto(canvas.toDataURL" in camera_js and "data.byteLength!==width*height*4" in camera_js
assert 'id="camera-manual"' not in camera_html and "Çekim yalnızca bu cihazdaki galeriye kaydedilir." in camera_html
assert "SavanaRoleplay-v0.56-Windows" in read(".github/workflows/build.yml")
print("PASS: local one-shot phone camera, timeout and teardown, no gallery import and version-labelled package.")

# v0.45 call card and bounded phone-close animation.
assert 'CallShowIncomingPhone' not in calls and 'PhoneOpen(playerid)' not in calls
assert 'phoneOpen=gCefMode[playerid]==PHONE_MODE && gCefOpen[playerid]' in calls
assert 'savana:phonepeek' in phone and 'gPhoneHeld[playerid]||gPhoneAttached[playerid]||CallMode(playerid)!=0' in phone
assert 'PhonePeekNotify(p,2,sender,hex)' in read('src/savana_phone_social.inc')
assert 'id="phone-peek"' in read('cef/savana/hud.html') and 'phoneOpen||modal||incomingCall' in read('cef/savana/hud.js')
assert 'PhoneCloseTimeout' in phone and 'SavanaCefClose(playerid)' in phone
assert 'gPhoneCloseTimer[playerid]=SetTimerEx("PhoneCloseTimeout",450' in phone
assert 'gCefBrowser[playerid]!=browserid' in phone
assert 'a!=CallNumber(playerid)' in phone
assert 'savana:phoneclosing' in read('cef/savana/phone.js')
assert 'id="call-accept"' in read('cef/savana/phone.html') and 'id="call-state"' not in read('cef/savana/phone.html')
assert '#health,#armour{width:78px' in read('cef/savana/hud.css')

assert "public_shop_exits" in read("sql/043_phone_shop_exits.sql") and "043_phone_shop_exits.sql" in local_test
assert "ShopExitCommand" not in read("src/savana_binco.inc") and "ShopExitLoad" not in read("src/savana_market.inc")
assert "DROP TABLE IF EXISTS public_shop_exits" in read("sql/044_fixed_shop_exits.sql")
assert "044_fixed_shop_exits.sql" in local_test and "GRANT SELECT, INSERT, UPDATE ON savana.public_shop_exits" not in local_test
assert "HUD_COMPONENT_ALL" in phone and "PhoneCameraHud(playerid,true)" in phone
assert "PhonePhotoValid" in phone and "profile_photo" in read("sql/043_phone_shop_exits.sql")
assert "SocialMentionNotify" in read("src/savana_phone_social.inc") and "Twitter'da yeni tweet var." not in camera_js
assert 'id="camera-controls"' in camera_html and 'id="social-avatar-options"' not in camera_html
assert "#phone.app-open #app{padding:0!important" in read("cef/savana/phone-v44.css")
assert "gCefPoolReady" in cef and "CEF_LoadUrl" in cef and "SavanaCefPoolDrop(playerid)" in cef
assert "SavanaCefPrewarm(playerid)" in read("src/savana_hud.inc")
assert "savana:poolready" in read("cef/savana/menu-idle.js")
assert "PhoneCameraMove(playerid,direction)" in cef and "savana:cameramove" in camera_js
assert 'id="photo-import"' not in camera_html and 'id="settings-view-profile"' not in camera_html
assert "social-profile-edit" in camera_js and 'id="performance-mode"' not in camera_html
assert "ms=%d reused=%d" in cef and "initial snapshot ms=%d" in cef
print("PASS: v0.48 fixed exits, warm browser lifecycle, camera movement, no import, profile editor icon; manual quality setting removed.")

assert "SavanaTextLoad();" in game and "marker_yazilari.ini" in read("src/savana_texts.inc")
assert "savana055/buyback.html" in cef and "19627" in read("src/savana_mapedit.inc")
assert "1000000" in read("sql/045_government_opening_grant.sql") and "version=45" in read("sql/045_government_opening_grant.sql")
assert "PropertyGpsShared" in read("src/savana_phone.inc") and "image_b64" in read("src/savana_phone_social.inc")
print("PASS: native dealership preview, buyback, opening grant, editable text and shared phone media source contracts.")

# v0.51: lockpick virtual-item migration and validated game session, focus fallback and bank transfer notice.
lockpick=read("src/savana_lockpick.inc")
assert "LOCKPICK_MODE (20)" in read("src/savana_config.inc")
assert "item_id BETWEEN 1 AND 10" in read("sql/046_lockpick.sql") and "046_lockpick.sql" in local_test
assert "InvAdjust(playerid,_:INV_LOCKPICK,-1)" in lockpick and "LockpickValid(playerid)" in lockpick
assert "savana:lockstep" in cef and "savana:lockstart" in read("cef/savana/lockpick.html")
assert "SavanaCefInputDialog" in read("src/savana_ui_input.inc") and "savana:inputdraft" in read("cef/savana/house.js")
assert 'id="wall-open"' in camera_html and "viewSharedPhoto" in camera_js
assert 'PhoneAlert(other,true,0,online,"",0,amount)' in phone and "Hesabınıza para girişi yapıldı." in read("cef/savana/hud.js")
print("PASS: v0.51 lockpick, focus fallback, wallpaper, photo viewer and notified transfers.")

# v0.53: shared media integrity, input fallbacks, common GPS destination and quick build.
media=read("src/savana_phone_media.inc")
assert "PHONE_MEDIA_LIMIT (65536)" in media and "PHONE_MEDIA_CHUNK (1024)" in media and "gMediaGeneration" in media
assert "m.sender_id=%d OR m.receiver_id=%d" in media and "t.hidden_at=0" in media
assert "047_phone_hd_media.sql" in local_test and "image_hd MEDIUMTEXT" in read("sql/047_phone_hd_media.sql")
assert "sendSharedMedia" in camera_js and "mediaPiece" in camera_js and "PhoneCameraKeyboard" in phone
assert "field==4" in read("src/savana_ui_input.inc") and "savana:inputdraft" in read("cef/savana/vehicle.js")
assert "VehiclePreviewViewport" not in vehicle and "gVehicleGps[playerid]=0" in gps
assert "bill-amount" in camera_js and "camera-key-mode" in camera_html
print("PASS: v0.53 HD transfer, GPS ownership, native input fallback, powered screen, solid gallery and cached build.")

# v0.53: keep shared coordinates and existing custom doors, data-only badge cleanup.
assert "048_social_badge_cleanup.sql" in local_test
assert "p.social_verified=0 WHERE c.character_name='Bugra_Akbas'" in read("sql/048_social_badge_cleanup.sql")
assert 'data-action="17"' not in read("cef/savana/house.html")
assert "if(action==17)return HouseNotice" in read("src/savana_house.inc")
assert "AddressZone(x,y,zone,sizeof zone)" in read("src/savana_phone.inc")
assert "CEF_STR(zone));" in read("src/savana_phone.inc")
assert "message-location-name" in read("cef/savana/phone.js")
assert "grid-template-columns:34px minmax(0,1fr) 34px" in read("cef/savana/phone-v44.css")
print("PASS: v0.53 location zone, centered title, target-only badge cleanup and door reset removal.")

# GPS pending fix: all three route types use one red icon and checkpoint lifecycle.
assert "PROPERTY_GPS_COLOUR (0xFF3030FF)" in gps and "0x338DFFFF" not in gps
assert "PropertyGpsStart(playerid,-2" in gps and "PropertyGpsStart(playerid,-1" in gps and "PropertyGpsStart(playerid,code" in gps
assert "PropertyGpsShowCheckpoint(playerid)" in gps and "PropertyGpsEnter(playerid)" in game
assert "PropertyGpsUpdate(playerid,true)" in gps and "IsPlayerInRangeOfPoint(playerid,PROPERTY_GPS_RADIUS" in gps
print("PASS: red phone GPS target, shared checkpoint creation and arrival validation.")

# v0.55 optional local graph and model pack; no proprietary game assets packaged.
assert "GpsRouteClear(playerid)" in gps and "SavanaGpsRouteEvent" in gps and "GPS_ROUTE_DOTS (32)" in gps
assert "savana:gpsstate" in gps and "savana:gpsroute" in cef and "OnPlayerClickMap" in game
assert "LockpickHouseTarget" in lockpick and "LockpickVehicleTarget" in lockpick and "!HouseAccess" not in lockpick and "!VehicleHasKey" not in lockpick
assert "savana:lockack" in lockpick and "pendingPin" in read("cef/savana/lockpick.html")
print("PASS: bounded road route, map click, GLB model viewer, and RP lock target/ack lifecycle.")

# v0.56 persistent EMS service; preserve the original NPC and timeout rules.
ems=read("src/savana_ems.inc")
ems_state=read("src/savana_ems_state.inc")
assert "{10,15,30,40,60,120}" in ems_state and "{100,150,250,350,500,750}" in ems_state
assert "gEmsEquipmentMax" not in ems_state and "gEmsKit" not in ems and "gEmsStock" not in ems
hospital=read("src/savana_hospital.inc")
assert "HospitalDepotItem" in hospital and "gEmsKit" not in hospital and "INV_MEDBAG" in hospital and "INV_PEPPER" in hospital
assert "054_inventory_ems_supplies.sql" in local_test and "EMS_EQUIPMENT" not in ems
assert "scrollbar-width:none!important" in read("cef/savana/ui_resolution.css") and "*::-webkit-scrollbar" in read("cef/savana/ui_resolution.css")
assert "EmsTreatmentValid" in ems and "EmsTreatmentReply" in ems and "INSERT INTO character_bills(kind,asset_id,payer_id,due_at,amount,reason,officer_id) VALUES(5" in ems
assert "EmsDutyFlush" in ems and "earned-paid" in ems and "GovernmentPost(playerid,-amount,\"ems_salary\")" in ems
assert "gEmsTransportGen" in ems and "EmsVehicleClear" in ems and "AttachObjectToVehicle" in ems
assert "050_ems_service.sql" in read("local-test/LocalTest.ps1") and "EMS_SQL_OK" in read("local-test/LocalTest.ps1")
print("PASS: EMS consent, persistent service records, treasury salary, fleet and migration contracts.")
