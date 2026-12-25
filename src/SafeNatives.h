#pragma once

// Safe native invocation layer for Aru's ScriptHook v0.5.1 + LMS's aCompleteEditionHook.asi.
// - Never uses USE_SPEEDY_INVOKE (no self-modifying code).
// - Resolves every native by exact hash verified from ScriptHook/ScriptingNatives.h.
// - Logs missing natives once instead of crashing or spamming.

#include <windows.h>
#include <unordered_set>

#include "Types.h"
#include "GameTypes.h"
#include "Game.h"
#include "NativeContext.h"
#include "Logger.h"

namespace SafeNatives {

    // Every hash below is audited automatically against ScriptHook/ScriptingNatives.h
    enum Hash : u32 {
        // Core / Player / Session (Stage 1)
        H_GET_PLAYER_ID                         = 0x1cc648ea,
        H_CONVERT_INT_TO_PLAYERINDEX            = 0x8035e327,
        H_GET_PLAYER_CHAR                       = 0x6b86410e,
        H_IS_PLAYER_PLAYING                     = 0xe15d777f,
        H_IS_PLAYER_CONTROL_ON                  = 0x618857f2,
        H_IS_PLAYER_DEAD                        = 0x140ca5a8,
        H_IS_PLAYER_BEING_ARRESTED              = 0x7f6a60d3,
        H_IS_PLAYER_ONLINE                      = 0x9fab6729,
        H_IS_NETWORK_SESSION                    = 0x1d8fef54,
        H_IS_PAUSE_MENU_ACTIVE                  = 0xd3600591,
        H_IS_SCREEN_FADED_OUT                   = 0x9caa05fa,
        H_IS_SCREEN_FADING                      = 0xd4216cc0,
        H_IS_SCREEN_FADING_OUT                  = 0x79275a57,
        H_HAS_CUTSCENE_FINISHED                 = 0x5ded14b4,
        H_DOES_CHAR_EXIST                       = 0xbbd7272c,
        H_IS_CHAR_DEAD                          = 0x931f73a2,
        H_GET_CURRENT_EPISODE                   = 0x0ece0b08,
        H_GET_GAME_TIMER                        = 0xa4ea0691,

        // HUD / drawing (Stage 1)
        H_DRAW_RECT                             = 0xdd2bfc77,
        H_SET_TEXT_SCALE                        = 0xb6e15b23,
        H_SET_TEXT_COLOUR                       = 0xe54dd2c8,
        H_SET_TEXT_FONT                         = 0x80bc530d,
        H_SET_TEXT_DROPSHADOW                   = 0xe6587517,
        H_SET_TEXT_EDGE                         = 0x3f1a5dab,
        H_SET_TEXT_CENTRE                       = 0xe26d39a1,
        H_SET_TEXT_RIGHT_JUSTIFY                = 0x45b60520,
        H_SET_TEXT_PROPORTIONAL                 = 0xf49d8a08,
        H_SET_TEXT_WRAP                         = 0x6f60ab54,
        H_DISPLAY_TEXT_WITH_LITERAL_STRING      = 0x247f4d85,
        H_PRINT_STRING_WITH_LITERAL_STRING_NOW  = 0x40d7612d,

        // Models & Vehicles (Stage 2)
        H_GET_HASH_KEY                          = 0x98eff6f1,
        H_REQUEST_MODEL                         = 0xfff1b500,
        H_HAS_MODEL_LOADED                      = 0x62bfdb37,
        H_MARK_MODEL_AS_NO_LONGER_NEEDED        = 0xe1fe3fdf,
        H_IS_MODEL_IN_CDIMAGE                   = 0x1094782f,
        H_IS_THIS_MODEL_A_VEHICLE               = 0x92b9dad2,
        H_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS  = 0x9d90d752,
        H_GET_CHAR_HEADING                      = 0x96843575,
        H_CREATE_CAR                            = 0x8b3fed78,
        H_DELETE_CAR                            = 0x0d4680b4,
        H_MARK_CAR_AS_NO_LONGER_NEEDED          = 0xd5db8210,
        H_DOES_VEHICLE_EXIST                    = 0x8737cc23,
        H_IS_CAR_DEAD                           = 0xa9d6179f,
        H_IS_CHAR_IN_ANY_CAR                    = 0x74c3e7a5,
        H_IS_CHAR_IN_CAR                        = 0xd60a5a37,
        H_GET_CAR_CHAR_IS_USING                 = 0x73ea87e1,
        H_WARP_CHAR_INTO_CAR                    = 0xe2afccba,
        H_GET_CAR_HEADING                       = 0x94b9a4ef,
        H_SET_CAR_HEADING                       = 0x951cb856,
        H_SET_CAR_ON_GROUND_PROPERLY            = 0xfda951d9,
        H_FIX_CAR                               = 0x5ade88c7,
        H_SET_ENGINE_HEALTH                     = 0x60ccb3d1,
        H_GET_CAR_HEALTH                        = 0xbcf5c60b,
        H_SET_CAR_HEALTH                        = 0xb3b086a2,
        H_GET_ENGINE_HEALTH                     = 0x1236bace,
        H_SET_VEHICLE_DIRT_LEVEL                = 0x2b39128b,
        H_SET_CAR_CAN_BE_DAMAGED                = 0xfcf9e81a,
        H_SET_CAR_CAN_BE_VISIBLY_DAMAGED        = 0x22c60f92,
        H_SET_CAR_PROOFS                        = 0x9bd55895,
        H_SET_CAN_BURST_CAR_TYRES               = 0xc5beaa57,
        H_SET_CAR_STRONG                        = 0x1c729a0c,
        H_LOAD_ALL_OBJECTS_NOW                  = 0xc9dbda90,
        H_GET_NUM_STREAMING_REQUESTS            = 0xdda8f000,
        H_GET_CAR_MODEL                         = 0xbfd2172a,
        H_GET_DRIVER_OF_CAR                     = 0xa73ce2da,
        H_GET_CAR_SPEED                         = 0xf2a1769d,
        H_GET_CAR_SPEED_VECTOR                  = 0x373119b2,
        H_SET_CAR_FORWARD_SPEED                 = 0x8baaf091,
        H_IS_CAR_UPRIGHT                        = 0x6705b8b8,
        H_IS_CAR_IN_AIR_PROPER                  = 0xe6a991df,
        H_IS_VEHICLE_ON_ALL_WHEELS              = 0x10089f8e,
        H_GET_CAR_ROLL                          = 0x06b074f4,
        H_APPLY_FORCE_TO_CAR                    = 0x3343a65b,

        // Player (Stage 3)
        H_SET_PLAYER_INVINCIBLE                 = 0xdfb9a2a2,
        H_SET_CHAR_INVINCIBLE                   = 0x6677fa86,
        H_SET_CHAR_PROOFS                       = 0xbf7c253d,
        H_SET_CHAR_SUFFERS_CRITICAL_HITS        = 0x6d0edbc8,
        H_SET_CHAR_CAN_BE_KNOCKED_OFF_BIKE      = 0xb856ef1c,
        H_SET_CHAR_HEALTH                       = 0x5bc562bf,
        H_GET_CHAR_HEALTH                       = 0xa1dfed67,
        H_GET_CHAR_ARMOUR                       = 0x7ff4e3ce,
        H_ADD_ARMOUR_TO_CHAR                    = 0xd74c40dd,
        H_GET_PLAYER_MAX_ARMOUR                 = 0x02a50657,
        H_CLEAR_WANTED_LEVEL                    = 0x66e84958,
        H_APPLY_WANTED_LEVEL_CHANGE_NOW         = 0x2bcb3b77,
        H_SET_MAX_WANTED_LEVEL                  = 0x665a06f5,
        H_SET_POLICE_IGNORE_PLAYER              = 0xe6de71b7,
        H_SET_WANTED_MULTIPLIER                 = 0x0f964d27,
        H_CLEAR_AREA_OF_COPS                    = 0x95c53824,

        // Weapons (Stage 4)
        H_GIVE_WEAPON_TO_CHAR                   = 0x5302dbc4,
        H_HAS_CHAR_GOT_WEAPON                   = 0x6852825a,
        H_GET_CURRENT_CHAR_WEAPON               = 0x0c058ff9,
        H_GET_MAX_AMMO                          = 0x0b294796,
        H_GET_MAX_AMMO_IN_CLIP                  = 0x6961e2a4,
        H_SET_CHAR_AMMO                         = 0x370e18d4,
        H_SET_AMMO_IN_CLIP                      = 0xa54b0b10,
        H_ENABLE_MAX_AMMO_CAP                   = 0xba9cc5c1,

        // World / Teleport (Stage 5)
        H_GET_TIME_OF_DAY                       = 0x4e1de7a5,
        H_SET_TIME_OF_DAY                       = 0xad03186c,
        H_FORCE_WEATHER_NOW                     = 0x96641599,
        H_RELEASE_WEATHER                       = 0xd03ac6a6,
        H_GET_CHAR_COORDINATES                  = 0xc5892f5f,
        H_SET_CHAR_COORDINATES                  = 0x049727e0,
        H_SET_CAR_COORDINATES                   = 0x98ee9042,
        H_REQUEST_COLLISION_AT_POSN             = 0xd5cd7371,
        H_LOAD_SCENE                            = 0xb72403f5,
        H_GET_FIRST_BLIP_INFO_ID                = 0x64c0273d,
        H_DOES_BLIP_EXIST                       = 0xae92dd96,
        H_GET_BLIP_COORDS                       = 0xef6ff47b,
        H_GET_GROUND_Z_FOR_3D_COORD             = 0xa1bfd5e0,
        H_FREEZE_CHAR_POSITION                  = 0x6410a13f,
    };

    typedef void(__cdecl* NativeCallFn)(GameTypes::scrNativeCallContext* ctx);

    inline bool CallWithSeh(NativeCallFn fn, GameTypes::scrNativeCallContext* ctx, DWORD* outExc) {
        __try {
            fn(ctx);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            if (outExc) *outExc = GetExceptionCode();
            return false;
        }
    }

    inline bool CallRaw(u32 hash, NativeContext& ctx, const char* debugName) {
        static std::unordered_set<u32> s_missing;
        ptr fn = Game::GetNativeAddressFromHash(hash);
        if (!fn) {
            if (s_missing.insert(hash).second) {
                TrainerLog::Error("Native missing: %s (0x%08x)", debugName, hash);
            }
            return false;
        }
        DWORD exc = 0;
        if (!CallWithSeh(reinterpret_cast<NativeCallFn>(fn), &ctx, &exc)) {
            TrainerLog::Error("SEH exception 0x%08lx calling native %s (0x%08x)",
                              exc, debugName, hash);
            return false;
        }
        return true;
    }

    template <typename R>
    inline R Invoke0(u32 hash, const char* name, R fallback) {
        NativeContext ctx;
        if (!CallRaw(hash, ctx, name)) return fallback;
        return ctx.GetResult<R>();
    }

    template <typename R, typename T1>
    inline R Invoke1(u32 hash, const char* name, R fallback, T1 p1) {
        NativeContext ctx;
        ctx.Push(p1);
        if (!CallRaw(hash, ctx, name)) return fallback;
        return ctx.GetResult<R>();
    }

    template <typename R, typename T1, typename T2>
    inline R Invoke2(u32 hash, const char* name, R fallback, T1 p1, T2 p2) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        if (!CallRaw(hash, ctx, name)) return fallback;
        return ctx.GetResult<R>();
    }

    template <typename T1>
    inline bool Void1(u32 hash, const char* name, T1 p1) {
        NativeContext ctx;
        ctx.Push(p1);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2>
    inline bool Void2(u32 hash, const char* name, T1 p1, T2 p2) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3>
    inline bool Void3(u32 hash, const char* name, T1 p1, T2 p2, T3 p3) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3, typename T4>
    inline bool Void4(u32 hash, const char* name, T1 p1, T2 p2, T3 p3, T4 p4) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        ctx.Push(p4);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3, typename T4, typename T5>
    inline bool Void5(u32 hash, const char* name, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        ctx.Push(p4);
        ctx.Push(p5);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
    inline bool Void6(u32 hash, const char* name, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        ctx.Push(p4);
        ctx.Push(p5);
        ctx.Push(p6);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
    inline bool Void7(u32 hash, const char* name, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        ctx.Push(p4);
        ctx.Push(p5);
        ctx.Push(p6);
        ctx.Push(p7);
        return CallRaw(hash, ctx, name);
    }

    template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
    inline bool Void8(u32 hash, const char* name, T1 p1, T2 p2, T3 p3, T4 p4, T5 p5, T6 p6, T7 p7, T8 p8) {
        NativeContext ctx;
        ctx.Push(p1);
        ctx.Push(p2);
        ctx.Push(p3);
        ctx.Push(p4);
        ctx.Push(p5);
        ctx.Push(p6);
        ctx.Push(p7);
        ctx.Push(p8);
        return CallRaw(hash, ctx, name);
    }

    // ---- Stage 1 wrappers ----
    inline u32 GetPlayerId() {
        return Invoke0<u32>(H_GET_PLAYER_ID, "GET_PLAYER_ID", 0);
    }
    inline u32 ConvertIntToPlayerIndex(u32 playerId) {
        return Invoke1<u32>(H_CONVERT_INT_TO_PLAYERINDEX, "CONVERT_INT_TO_PLAYERINDEX", 0, playerId);
    }
    inline bool GetPlayerChar(u32 playerIndex, u32* pPed) {
        if (!pPed) return false;
        *pPed = 0;
        return Void2(H_GET_PLAYER_CHAR, "GET_PLAYER_CHAR", playerIndex, pPed);
    }
    inline bool IsPlayerPlaying(u32 playerIndex) {
        return Invoke1<b8>(H_IS_PLAYER_PLAYING, "IS_PLAYER_PLAYING", false, playerIndex);
    }
    inline bool IsPlayerControlOn(u32 playerIndex) {
        return Invoke1<b8>(H_IS_PLAYER_CONTROL_ON, "IS_PLAYER_CONTROL_ON", false, playerIndex);
    }
    inline bool IsPlayerDead(u32 playerIndex) {
        return Invoke1<b8>(H_IS_PLAYER_DEAD, "IS_PLAYER_DEAD", true, playerIndex);
    }
    inline bool IsPlayerBeingArrested() {
        return Invoke0<b8>(H_IS_PLAYER_BEING_ARRESTED, "IS_PLAYER_BEING_ARRESTED", false);
    }
    inline bool IsPlayerOnline() {
        return Invoke0<b8>(H_IS_PLAYER_ONLINE, "IS_PLAYER_ONLINE", false);
    }
    inline bool IsNetworkSession() {
        return Invoke0<b8>(H_IS_NETWORK_SESSION, "IS_NETWORK_SESSION", false);
    }
    inline bool IsPauseMenuActive() {
        return Invoke0<b8>(H_IS_PAUSE_MENU_ACTIVE, "IS_PAUSE_MENU_ACTIVE", false);
    }
    inline bool IsScreenFadedOut() {
        return Invoke0<b8>(H_IS_SCREEN_FADED_OUT, "IS_SCREEN_FADED_OUT", false);
    }
    inline bool IsScreenFading() {
        return Invoke0<b8>(H_IS_SCREEN_FADING, "IS_SCREEN_FADING", false);
    }
    inline bool IsScreenFadingOut() {
        return Invoke0<b8>(H_IS_SCREEN_FADING_OUT, "IS_SCREEN_FADING_OUT", false);
    }
    inline bool HasCutsceneFinished() {
        return Invoke0<u32>(H_HAS_CUTSCENE_FINISHED, "HAS_CUTSCENE_FINISHED", 1) != 0;
    }
    inline bool DoesCharExist(u32 ped) {
        if (!ped) return false;
        return Invoke1<b8>(H_DOES_CHAR_EXIST, "DOES_CHAR_EXIST", false, ped);
    }
    inline bool IsCharDead(u32 ped) {
        if (!ped) return true;
        return Invoke1<b8>(H_IS_CHAR_DEAD, "IS_CHAR_DEAD", true, ped);
    }
    inline u32 GetCurrentEpisode() {
        return Invoke0<u32>(H_GET_CURRENT_EPISODE, "GET_CURRENT_EPISODE", 0);
    }
    inline bool GetGameTimer(u32* pTimer) {
        if (!pTimer) return false;
        *pTimer = 0;
        return Void1(H_GET_GAME_TIMER, "GET_GAME_TIMER", pTimer);
    }

    // Drawing / HUD
    inline void DrawRect(f32 x, f32 y, f32 w, f32 h, u8 r, u8 g, u8 b, u8 a) {
        Void8(H_DRAW_RECT, "DRAW_RECT", x, y, w, h, r, g, b, a);
    }
    inline void SetTextScale(f32 w, f32 h) {
        Void2(H_SET_TEXT_SCALE, "SET_TEXT_SCALE", w, h);
    }
    inline void SetTextColour(u8 r, u8 g, u8 b, u8 a) {
        Void4(H_SET_TEXT_COLOUR, "SET_TEXT_COLOUR", r, g, b, a);
    }
    inline void SetTextFont(u32 font) {
        Void1(H_SET_TEXT_FONT, "SET_TEXT_FONT", font);
    }
    inline void SetTextDropshadow(b8 show, u8 r, u8 g, u8 b, u8 a) {
        Void5(H_SET_TEXT_DROPSHADOW, "SET_TEXT_DROPSHADOW", show, r, g, b, a);
    }
    inline void SetTextEdge(b8 show, u8 r, u8 g, u8 b, u8 a) {
        Void5(H_SET_TEXT_EDGE, "SET_TEXT_EDGE", show, r, g, b, a);
    }
    inline void SetTextCentre(b8 val) {
        Void1(H_SET_TEXT_CENTRE, "SET_TEXT_CENTRE", val);
    }
    inline void SetTextRightJustify(b8 val) {
        Void1(H_SET_TEXT_RIGHT_JUSTIFY, "SET_TEXT_RIGHT_JUSTIFY", val);
    }
    inline void SetTextProportional(b8 val) {
        Void1(H_SET_TEXT_PROPORTIONAL, "SET_TEXT_PROPORTIONAL", val);
    }
    inline void SetTextWrap(f32 start, f32 end) {
        Void2(H_SET_TEXT_WRAP, "SET_TEXT_WRAP", start, end);
    }
    inline void DisplayTextWithLiteralString(f32 x, f32 y, const char* text) {
        if (!text) return;
        Void4(H_DISPLAY_TEXT_WITH_LITERAL_STRING, "DISPLAY_TEXT_WITH_LITERAL_STRING", x, y, "STRING", text);
    }
    inline void PrintNotification(const char* text, u32 durationMs = 2500) {
        if (!text) return;
        Void4(H_PRINT_STRING_WITH_LITERAL_STRING_NOW, "PRINT_STRING_WITH_LITERAL_STRING_NOW", "STRING", text, durationMs, static_cast<b8>(true));
    }

    // ---- Stage 2: Models & Vehicles ----
    inline u32 GetHashKey(const char* name) {
        if (!name || !name[0]) return 0;
        return Invoke1<u32>(H_GET_HASH_KEY, "GET_HASH_KEY", 0, name);
    }
    inline bool IsModelInCdimage(u32 modelHash) {
        if (!modelHash) return false;
        return Invoke1<b8>(H_IS_MODEL_IN_CDIMAGE, "IS_MODEL_IN_CDIMAGE", false, modelHash);
    }
    inline bool IsThisModelAVehicle(u32 modelHash) {
        if (!modelHash) return false;
        return Invoke1<b8>(H_IS_THIS_MODEL_A_VEHICLE, "IS_THIS_MODEL_A_VEHICLE", false, modelHash);
    }
    inline bool RequestModel(u32 modelHash) {
        if (!modelHash) return false;
        return Void1(H_REQUEST_MODEL, "REQUEST_MODEL", modelHash);
    }
    inline bool HasModelLoaded(u32 modelHash) {
        if (!modelHash) return false;
        return Invoke1<b8>(H_HAS_MODEL_LOADED, "HAS_MODEL_LOADED", false, modelHash);
    }
    inline bool MarkModelAsNoLongerNeeded(u32 modelHash) {
        if (!modelHash) return false;
        return Void1(H_MARK_MODEL_AS_NO_LONGER_NEEDED, "MARK_MODEL_AS_NO_LONGER_NEEDED", modelHash);
    }
    inline bool GetOffsetFromCharInWorldCoords(u32 ped, f32 ox, f32 oy, f32 oz, f32* px, f32* py, f32* pz) {
        if (!ped || !px || !py || !pz) return false;
        return Void7(H_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS, "GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS", ped, ox, oy, oz, px, py, pz);
    }
    inline bool GetCharHeading(u32 ped, f32* pHeading) {
        if (!ped || !pHeading) return false;
        return Void2(H_GET_CHAR_HEADING, "GET_CHAR_HEADING", ped, pHeading);
    }
    inline bool CreateCar(u32 modelHash, f32 x, f32 y, f32 z, u32* pVehicle, b8 networkCreate = true) {
        if (!modelHash || !pVehicle) return false;
        *pVehicle = 0;
        return Void6(H_CREATE_CAR, "CREATE_CAR", modelHash, x, y, z, pVehicle, networkCreate);
    }
    inline bool DeleteCar(u32* pVehicle) {
        if (!pVehicle || !*pVehicle) return false;
        return Void1(H_DELETE_CAR, "DELETE_CAR", pVehicle);
    }
    inline bool MarkCarAsNoLongerNeeded(u32* pVehicle) {
        if (!pVehicle || !*pVehicle) return false;
        return Void1(H_MARK_CAR_AS_NO_LONGER_NEEDED, "MARK_CAR_AS_NO_LONGER_NEEDED", pVehicle);
    }
    inline bool DoesVehicleExist(u32 veh) {
        if (!veh) return false;
        return Invoke1<b8>(H_DOES_VEHICLE_EXIST, "DOES_VEHICLE_EXIST", false, veh);
    }
    inline bool IsCarDead(u32 veh) {
        if (!veh) return true;
        return Invoke1<b8>(H_IS_CAR_DEAD, "IS_CAR_DEAD", true, veh);
    }
    inline bool IsCharInAnyCar(u32 ped) {
        if (!ped) return false;
        return Invoke1<b8>(H_IS_CHAR_IN_ANY_CAR, "IS_CHAR_IN_ANY_CAR", false, ped);
    }
    inline bool IsCharInCar(u32 ped, u32 veh) {
        if (!ped || !veh) return false;
        return Invoke2<b8>(H_IS_CHAR_IN_CAR, "IS_CHAR_IN_CAR", false, ped, veh);
    }
    inline bool GetCarCharIsUsing(u32 ped, u32* pVehicle) {
        if (!ped || !pVehicle) return false;
        *pVehicle = 0;
        return Void2(H_GET_CAR_CHAR_IS_USING, "GET_CAR_CHAR_IS_USING", ped, pVehicle);
    }
    inline bool WarpCharIntoCar(u32 ped, u32 veh) {
        if (!ped || !veh) return false;
        return Void2(H_WARP_CHAR_INTO_CAR, "WARP_CHAR_INTO_CAR", ped, veh);
    }
    inline bool GetCarHeading(u32 veh, f32* pHeading) {
        if (!veh || !pHeading) return false;
        return Void2(H_GET_CAR_HEADING, "GET_CAR_HEADING", veh, pHeading);
    }
    inline bool SetCarHeading(u32 veh, f32 heading) {
        if (!veh) return false;
        return Void2(H_SET_CAR_HEADING, "SET_CAR_HEADING", veh, heading);
    }
    inline bool SetCarOnGroundProperly(u32 veh) {
        if (!veh) return false;
        return Void1(H_SET_CAR_ON_GROUND_PROPERLY, "SET_CAR_ON_GROUND_PROPERLY", veh);
    }
    inline bool FixCar(u32 veh) {
        if (!veh) return false;
        return Void1(H_FIX_CAR, "FIX_CAR", veh);
    }
    inline bool SetEngineHealth(u32 veh, f32 health) {
        if (!veh) return false;
        return Void2(H_SET_ENGINE_HEALTH, "SET_ENGINE_HEALTH", veh, health);
    }
    inline bool GetCarHealth(u32 veh, u32* pHealth) {
        if (!veh || !pHealth) return false;
        *pHealth = 0;
        return Void2(H_GET_CAR_HEALTH, "GET_CAR_HEALTH", veh, pHealth);
    }
    inline f32 GetEngineHealth(u32 veh) {
        if (!veh) return 0.0f;
        return Invoke1<f32>(H_GET_ENGINE_HEALTH, "GET_ENGINE_HEALTH", 0.0f, veh);
    }
    inline bool SetCarHealth(u32 veh, u32 health) {
        if (!veh) return false;
        return Void2(H_SET_CAR_HEALTH, "SET_CAR_HEALTH", veh, health);
    }
    inline bool SetVehicleDirtLevel(u32 veh, f32 dirt) {
        if (!veh) return false;
        return Void2(H_SET_VEHICLE_DIRT_LEVEL, "SET_VEHICLE_DIRT_LEVEL", veh, dirt);
    }
    inline bool SetCarCanBeDamaged(u32 veh, b8 canBeDamaged) {
        if (!veh) return false;
        return Void2(H_SET_CAR_CAN_BE_DAMAGED, "SET_CAR_CAN_BE_DAMAGED", veh, canBeDamaged);
    }
    inline bool SetCarCanBeVisiblyDamaged(u32 veh, b8 canBeVisiblyDamaged) {
        if (!veh) return false;
        return Void2(H_SET_CAR_CAN_BE_VISIBLY_DAMAGED, "SET_CAR_CAN_BE_VISIBLY_DAMAGED", veh, canBeVisiblyDamaged);
    }
    inline bool SetCarProofs(u32 veh, b8 bullet, b8 fire, b8 explosion, b8 collision, b8 melee) {
        if (!veh) return false;
        return Void6(H_SET_CAR_PROOFS, "SET_CAR_PROOFS", veh, bullet, fire, explosion, collision, melee);
    }
    inline bool SetCanBurstCarTyres(u32 veh, b8 canBurst) {
        if (!veh) return false;
        return Void2(H_SET_CAN_BURST_CAR_TYRES, "SET_CAN_BURST_CAR_TYRES", veh, canBurst);
    }
    inline bool SetCarStrong(u32 veh, b8 strong) {
        if (!veh) return false;
        return Void2(H_SET_CAR_STRONG, "SET_CAR_STRONG", veh, strong);
    }
    inline bool LoadAllObjectsNow() {
        NativeContext ctx;
        return CallRaw(H_LOAD_ALL_OBJECTS_NOW, ctx, "LOAD_ALL_OBJECTS_NOW");
    }
    inline u32 GetNumStreamingRequests() {
        return Invoke0<u32>(H_GET_NUM_STREAMING_REQUESTS, "GET_NUM_STREAMING_REQUESTS", 0);
    }
    inline bool GetCarModel(u32 veh, u32* pModel) {
        if (!veh || !pModel) return false;
        *pModel = 0;
        return Void2(H_GET_CAR_MODEL, "GET_CAR_MODEL", veh, pModel);
    }
    inline bool GetDriverOfCar(u32 veh, u32* pDriver) {
        if (!veh || !pDriver) return false;
        *pDriver = 0;
        return Void2(H_GET_DRIVER_OF_CAR, "GET_DRIVER_OF_CAR", veh, pDriver);
    }
    inline bool GetCarSpeed(u32 veh, f32* pSpeed) {
        if (!veh || !pSpeed) return false;
        *pSpeed = 0.0f;
        return Void2(H_GET_CAR_SPEED, "GET_CAR_SPEED", veh, pSpeed);
    }
    inline bool GetCarSpeedVector(u32 veh, f32* px, f32* py, f32* pz, b8 relative) {
        if (!veh || !px || !py || !pz) return false;
        struct { f32 x, y, z; } v = { 0.0f, 0.0f, 0.0f };
        bool ok = Void3(H_GET_CAR_SPEED_VECTOR, "GET_CAR_SPEED_VECTOR", veh, &v, relative);
        if (ok) { *px = v.x; *py = v.y; *pz = v.z; }
        return ok;
    }
    inline bool SetCarForwardSpeed(u32 veh, f32 speed) {
        if (!veh) return false;
        return Void2(H_SET_CAR_FORWARD_SPEED, "SET_CAR_FORWARD_SPEED", veh, speed);
    }
    inline bool IsCarUpright(u32 veh) {
        if (!veh) return false;
        return Invoke1<b8>(H_IS_CAR_UPRIGHT, "IS_CAR_UPRIGHT", false, veh);
    }
    inline bool IsCarInAirProper(u32 veh) {
        if (!veh) return true;
        return Invoke1<b8>(H_IS_CAR_IN_AIR_PROPER, "IS_CAR_IN_AIR_PROPER", true, veh);
    }
    inline bool IsVehicleOnAllWheels(u32 veh) {
        if (!veh) return false;
        return Invoke1<b8>(H_IS_VEHICLE_ON_ALL_WHEELS, "IS_VEHICLE_ON_ALL_WHEELS", false, veh);
    }
    inline bool GetCarRoll(u32 veh, f32* pRoll) {
        if (!veh || !pRoll) return false;
        *pRoll = 0.0f;
        return Void2(H_GET_CAR_ROLL, "GET_CAR_ROLL", veh, pRoll);
    }
    inline bool ApplyForceToCar(u32 veh, u32 flag3, f32 x, f32 y, f32 z,
                                f32 sx, f32 sy, f32 sz) {
        if (!veh) return false;
        NativeContext ctx;
        ctx.Push(veh);
        ctx.Push(flag3);
        ctx.Push(x); ctx.Push(y); ctx.Push(z);
        ctx.Push(sx); ctx.Push(sy); ctx.Push(sz);
        ctx.Push(static_cast<u32>(0));
        ctx.Push(static_cast<u32>(1));
        ctx.Push(static_cast<u32>(1));
        ctx.Push(static_cast<u32>(1));
        return CallRaw(H_APPLY_FORCE_TO_CAR, ctx, "APPLY_FORCE_TO_CAR");
    }

    // ---- Stage 3: Player ----
    inline bool SetPlayerInvincible(u32 playerIdx, b8 inv) {
        return Void2(H_SET_PLAYER_INVINCIBLE, "SET_PLAYER_INVINCIBLE", playerIdx, inv);
    }
    inline bool SetCharInvincible(u32 ped, b8 inv) {
        if (!ped) return false;
        return Void2(H_SET_CHAR_INVINCIBLE, "SET_CHAR_INVINCIBLE", ped, inv);
    }
    inline bool SetCharProofs(u32 ped, b8 bullet, b8 fire, b8 explosion, b8 collision, b8 melee) {
        if (!ped) return false;
        return Void6(H_SET_CHAR_PROOFS, "SET_CHAR_PROOFS", ped, bullet, fire, explosion, collision, melee);
    }
    inline bool SetCharSuffersCriticalHits(u32 ped, b8 suffers) {
        if (!ped) return false;
        return Void2(H_SET_CHAR_SUFFERS_CRITICAL_HITS, "SET_CHAR_SUFFERS_CRITICAL_HITS", ped, suffers);
    }
    inline bool SetCharCanBeKnockedOffBike(u32 ped, b8 canKnock) {
        if (!ped) return false;
        return Void2(H_SET_CHAR_CAN_BE_KNOCKED_OFF_BIKE, "SET_CHAR_CAN_BE_KNOCKED_OFF_BIKE", ped, canKnock);
    }
    inline bool SetCharHealth(u32 ped, u32 health) {
        if (!ped) return false;
        return Void2(H_SET_CHAR_HEALTH, "SET_CHAR_HEALTH", ped, health);
    }
    inline bool GetCharHealth(u32 ped, u32* pHealth) {
        if (!ped || !pHealth) return false;
        return Void2(H_GET_CHAR_HEALTH, "GET_CHAR_HEALTH", ped, pHealth);
    }
    inline bool GetCharArmour(u32 ped, u32* pArmour) {
        if (!ped || !pArmour) return false;
        return Void2(H_GET_CHAR_ARMOUR, "GET_CHAR_ARMOUR", ped, pArmour);
    }
    inline bool AddArmourToChar(u32 ped, u32 amount) {
        if (!ped) return false;
        return Void2(H_ADD_ARMOUR_TO_CHAR, "ADD_ARMOUR_TO_CHAR", ped, amount);
    }
    inline bool GetPlayerMaxArmour(u32 playerIdx, u32* pMax) {
        if (!pMax) return false;
        return Void2(H_GET_PLAYER_MAX_ARMOUR, "GET_PLAYER_MAX_ARMOUR", playerIdx, pMax);
    }
    inline bool ClearWantedLevel(u32 playerIdx) {
        return Void1(H_CLEAR_WANTED_LEVEL, "CLEAR_WANTED_LEVEL", playerIdx);
    }
    inline bool ApplyWantedLevelChangeNow(u32 playerIdx) {
        return Void1(H_APPLY_WANTED_LEVEL_CHANGE_NOW, "APPLY_WANTED_LEVEL_CHANGE_NOW", playerIdx);
    }
    inline bool SetMaxWantedLevel(u32 level) {
        return Void1(H_SET_MAX_WANTED_LEVEL, "SET_MAX_WANTED_LEVEL", level);
    }
    inline bool SetPoliceIgnorePlayer(u32 playerIdx, b8 ignore) {
        return Void2(H_SET_POLICE_IGNORE_PLAYER, "SET_POLICE_IGNORE_PLAYER", playerIdx, ignore);
    }
    inline bool SetWantedMultiplier(f32 mult) {
        return Void1(H_SET_WANTED_MULTIPLIER, "SET_WANTED_MULTIPLIER", mult);
    }
    inline bool ClearAreaOfCops(f32 x, f32 y, f32 z, f32 radius) {
        return Void4(H_CLEAR_AREA_OF_COPS, "CLEAR_AREA_OF_COPS", x, y, z, radius);
    }

    // ---- Stage 4: Weapons ----
    inline bool GiveWeaponToChar(u32 ped, u32 weapon, u32 ammo, b8 hidden = false) {
        if (!ped) return false;
        return Void4(H_GIVE_WEAPON_TO_CHAR, "GIVE_WEAPON_TO_CHAR", ped, weapon, ammo, hidden);
    }
    inline bool HasCharGotWeapon(u32 ped, u32 weapon) {
        if (!ped) return false;
        return Invoke2<b8>(H_HAS_CHAR_GOT_WEAPON, "HAS_CHAR_GOT_WEAPON", false, ped, weapon);
    }
    inline bool GetCurrentCharWeapon(u32 ped, u32* pWeapon) {
        if (!ped || !pWeapon) return false;
        *pWeapon = 0;
        return Void2(H_GET_CURRENT_CHAR_WEAPON, "GET_CURRENT_CHAR_WEAPON", ped, pWeapon);
    }
    inline bool GetMaxAmmo(u32 ped, u32 weapon, u32* pMax) {
        if (!ped || !pMax) return false;
        *pMax = 0;
        return Void3(H_GET_MAX_AMMO, "GET_MAX_AMMO", ped, weapon, pMax);
    }
    inline bool GetMaxAmmoInClip(u32 ped, u32 weapon, u32* pMax) {
        if (!ped || !pMax) return false;
        *pMax = 0;
        return Void3(H_GET_MAX_AMMO_IN_CLIP, "GET_MAX_AMMO_IN_CLIP", ped, weapon, pMax);
    }
    inline bool SetCharAmmo(u32 ped, u32 weapon, u32 ammo) {
        if (!ped) return false;
        return Void3(H_SET_CHAR_AMMO, "SET_CHAR_AMMO", ped, weapon, ammo);
    }
    inline bool SetAmmoInClip(u32 ped, u32 weapon, u32 ammo) {
        if (!ped) return false;
        return Void3(H_SET_AMMO_IN_CLIP, "SET_AMMO_IN_CLIP", ped, weapon, ammo);
    }
    inline bool EnableMaxAmmoCap(b8 enable) {
        return Void1(H_ENABLE_MAX_AMMO_CAP, "ENABLE_MAX_AMMO_CAP", enable);
    }

    // ---- Stage 5: World / Teleport ----
    inline bool GetTimeOfDay(u32* pHour, u32* pMin) {
        if (!pHour || !pMin) return false;
        return Void2(H_GET_TIME_OF_DAY, "GET_TIME_OF_DAY", pHour, pMin);
    }
    inline bool SetTimeOfDay(u32 hour, u32 minute) {
        return Void2(H_SET_TIME_OF_DAY, "SET_TIME_OF_DAY", hour, minute);
    }
    inline bool ForceWeatherNow(u32 weather) {
        return Void1(H_FORCE_WEATHER_NOW, "FORCE_WEATHER_NOW", weather);
    }
    inline bool ReleaseWeather() {
        NativeContext ctx;
        return CallRaw(H_RELEASE_WEATHER, ctx, "RELEASE_WEATHER");
    }
    inline bool GetCharCoordinates(u32 ped, f32* px, f32* py, f32* pz) {
        if (!ped || !px || !py || !pz) return false;
        return Void4(H_GET_CHAR_COORDINATES, "GET_CHAR_COORDINATES", ped, px, py, pz);
    }
    inline bool SetCharCoordinates(u32 ped, f32 x, f32 y, f32 z) {
        if (!ped) return false;
        return Void4(H_SET_CHAR_COORDINATES, "SET_CHAR_COORDINATES", ped, x, y, z);
    }
    inline bool SetCarCoordinates(u32 veh, f32 x, f32 y, f32 z) {
        if (!veh) return false;
        return Void4(H_SET_CAR_COORDINATES, "SET_CAR_COORDINATES", veh, x, y, z);
    }
    inline bool RequestCollisionAtPosn(f32 x, f32 y, f32 z) {
        return Void3(H_REQUEST_COLLISION_AT_POSN, "REQUEST_COLLISION_AT_POSN", x, y, z);
    }
    inline bool LoadScene(f32 x, f32 y, f32 z) {
        return Void3(H_LOAD_SCENE, "LOAD_SCENE", x, y, z);
    }
    inline u32 GetFirstBlipInfoId(u32 blipSprite) {
        return Invoke1<u32>(H_GET_FIRST_BLIP_INFO_ID, "GET_FIRST_BLIP_INFO_ID", 0, blipSprite);
    }
    inline bool DoesBlipExist(u32 blip) {
        if (!blip) return false;
        return Invoke1<b8>(H_DOES_BLIP_EXIST, "DOES_BLIP_EXIST", false, blip);
    }
    inline bool GetBlipCoords(u32 blip, f32* px, f32* py, f32* pz) {
        if (!blip || !px || !py || !pz) return false;
        struct { f32 x, y, z; } v = { 0.0f, 0.0f, 0.0f };
        bool ok = Void2(H_GET_BLIP_COORDS, "GET_BLIP_COORDS", blip, &v);
        if (ok) { *px = v.x; *py = v.y; *pz = v.z; }
        return ok;
    }
    inline bool GetGroundZFor3DCoord(f32 x, f32 y, f32 z, f32* pGroundZ) {
        if (!pGroundZ) return false;
        return Void4(H_GET_GROUND_Z_FOR_3D_COORD, "GET_GROUND_Z_FOR_3D_COORD", x, y, z, pGroundZ);
    }
    inline bool FreezeCharPosition(u32 ped, b8 frozen) {
        if (!ped) return false;
        return Void2(H_FREEZE_CHAR_POSITION, "FREEZE_CHAR_POSITION", ped, frozen);
    }
}
