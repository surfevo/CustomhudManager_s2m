/**
 * vim: set ts=4 sw=4 tw=99 noet:
 * =============================================================================
 * CustomhudManager_s2m
 * Copyright (C) 2026 Michal "Slynx (˙·٠● S l y n x ●٠·˙)" Přikryl.
 * =============================================================================
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License, version 3.0, as published by the
 * Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * As a special exception, Michal "Slynx (˙·٠● S l y n x ●٠·˙)" Přikryl gives
 * you permission to link the code of this program (as well as its derivative
 * works) to "Counter-Strike 2," "Source 2," "Steam," and any Game MODs or
 * server software running on software by Valve Corporation. You must obey the
 * GNU General Public License in all respects for all other code used.
 *
 * Additionally, this exception applies to all derivative works unless
 * otherwise stated in LICENSE.txt.
 *
 * Authors:
 *   - Michal "Slynx (˙·٠● S l y n x ●٠·˙)" Přikryl
 *
 * Project: CustomhudManager_s2m
 */
#include "plugin.h"
#include "version_gen.h"

#include "hud.h"
#include "hudmenu.h"

#include <cstdarg>
#include <cstring>


HudPlugin g_Plugin;
SOURCE2MOD_EXPOSE(g_Plugin);

namespace
{
    void Reply(const Source2ModCommandContext& ctx, const char* pszFmt, ...)
    {
        if (!g_pSource2ModCommands || !g_pSource2ModAPI)
            return;
        char buf[1024];
        va_list ap;
        va_start(ap, pszFmt);
        g_pSource2ModAPI->FormatArgs(buf, sizeof(buf), pszFmt, ap);
        va_end(ap);
        g_pSource2ModCommands->ReplyToCommand(ctx, buf);
    }

    bool ParseBoolArg(const char* pszVal, bool& outVal)
    {
        if (!pszVal || !*pszVal)
            return false;
        if (!std::strcmp(pszVal, "1") || !std::strcmp(pszVal, "on") || !std::strcmp(pszVal, "ON") || !std::strcmp(pszVal, "true") || !std::strcmp(pszVal, "TRUE"))
        {
            outVal = true;
            return true;
        }
        if (!std::strcmp(pszVal, "0") || !std::strcmp(pszVal, "off") || !std::strcmp(pszVal, "OFF") || !std::strcmp(pszVal, "false") || !std::strcmp(pszVal, "FALSE"))
        {
            outVal = false;
            return true;
        }
        return false;
    }
}

void HudPlugin::OnDeclareConfigs(ISource2ModConfigDeclarations* pConfigs)
{
    if (!pConfigs)
        return;

    pConfigs->Add("config", R"json({
  // Global master switch for CustomhudManager menus and widgets
  "Enabled": true,
  "Menus": {
    "Enabled": true
  },
  "Widgets": {
    "Enabled": true,
    "Toasts": true,
    "Announce": true,
    "Timers": true,
    "Overlays": true,
    "Chips": true,
    "Feed": true,
    "Stats": true,
    "Tracker": true,
    "Card": true,
    "Reveal": true,
    "Hit": true,
    "Text": true
  },
  "BuiltIn": {
    // Default visibility for built-in widgets (players can toggle via !hud / !hudstats / !hudcard / !hudfeed)
    "ServerStats": false,
    "ServerCard": false,
    "ActivityFeed": true,
    "UpdateInterval": 1.0
  }
})json");
}

void HudPlugin::OnConfigChanged(ISource2ModConfig* pConfig, ConfigChange eReason)
{
    if (!pConfig)
        return;

    hud::HudConfig cfg;
    const ISource2ModJSONValue* root = pConfig->Root();
    if (root)
        cfg.enabled = root->GetBool("Enabled", true);

    if (const ISource2ModJSONValue* v = pConfig->Find("/Menus/Enabled")) cfg.menusEnabled = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Enabled")) cfg.widgetsEnabled = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Toasts")) cfg.toasts = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Announce")) cfg.announce = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Timers")) cfg.timers = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Overlays")) cfg.overlays = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Chips")) cfg.chips = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Feed")) cfg.feed = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Stats")) cfg.stats = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Tracker")) cfg.tracker = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Card")) cfg.card = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Reveal")) cfg.reveal = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Hit")) cfg.hit = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/Widgets/Text")) cfg.text = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/BuiltIn/ServerStats")) cfg.builtInServerStats = v->AsBool(false);
    if (const ISource2ModJSONValue* v = pConfig->Find("/BuiltIn/ServerCard")) cfg.builtInServerCard = v->AsBool(false);
    if (const ISource2ModJSONValue* v = pConfig->Find("/BuiltIn/ActivityFeed")) cfg.builtInActivityFeed = v->AsBool(true);
    if (const ISource2ModJSONValue* v = pConfig->Find("/BuiltIn/UpdateInterval"))
    {
        const float interval = v->AsFloat(1.0f);
        cfg.updateInterval = interval < 0.25f ? 0.25f : (interval > 10.0f ? 10.0f : interval);
    }

    hud::hudManager.ApplyConfig(cfg);
    SOURCE2MOD_LOG("[CustomHud] Config %s (enabled=%d, menus=%d, widgets=%d, serverStats=%d, serverCard=%d, activityFeed=%d)\n",
                   eReason == ConfigChange::Loaded ? "loaded" : "reloaded",
                   cfg.enabled ? 1 : 0,
                   cfg.menusEnabled ? 1 : 0,
                   cfg.widgetsEnabled ? 1 : 0,
                   cfg.builtInServerStats ? 1 : 0,
                   cfg.builtInServerCard ? 1 : 0,
                   cfg.builtInActivityFeed ? 1 : 0);
}

bool HudPlugin::Load(ISource2ModAPI* api, char* pszError, size_t uMaxlen, bool bLate)
{
    SOURCE2MOD_SAVEVARS();

    if (!g_pSource2ModCustomHud || !g_pSource2ModMenus || !g_pSource2ModEntities || !g_pSource2ModHooks)
    {
        if (pszError && uMaxlen)
            g_pSource2ModAPI->Format(pszError, uMaxlen, "the core is missing an interface this plugin needs (custom HUD, menus, entities, hooks): update Source2Mod");
        return false;
    }

    if (!g_pSource2ModFunctions)
        SOURCE2MOD_LOG("[CustomHud] Warning: ISource2ModFunctions unavailable; custom_hud_layout will use fallback state updates\n");

    if (g_pSource2ModConfigs)
    {
        char cfgErr[256] = {};
        if (!g_pSource2ModConfigs->AddListener(this, cfgErr, sizeof(cfgErr)))
            SOURCE2MOD_LOG("[CustomHud] Warning: config listener failed (%s); running on defaults\n", cfgErr);
    }
    else
    {
        SOURCE2MOD_LOG("[CustomHud] Info: ISource2ModConfigs unavailable; running on default HUD toggles\n");
    }

    // OnLevelShutdown, OnSource2ModQuery.
    api->AddListener(this);
    RegisterCustomHudNatives();

    // After the game's frame; before the engine lets a player go. Dropped by
    // the core when this plugin unloads.
    m_hGameFrame = g_pSource2ModHooks->Hook(HookPoint::GameFrame, HookTarget::All(), { this, &HudPlugin::OnGameFrame }, true);
    m_hClientPutInServer = g_pSource2ModHooks->Hook(HookPoint::ClientPutInServer, HookTarget::All(), { this, &HudPlugin::OnClientPutInServer }, true);
    m_hClientDisconnect = g_pSource2ModHooks->Hook(HookPoint::ClientDisconnect, HookTarget::All(), { this, &HudPlugin::OnClientDisconnect });

    if (m_hGameFrame == 0)
        SOURCE2MOD_LOG("[CustomHud] Warning: failed to hook HookPoint::GameFrame; timed HUD expiry will not tick and layouts will spawn on demand\n");
    if (m_hClientDisconnect == 0)
        SOURCE2MOD_LOG("[CustomHud] Warning: failed to hook HookPoint::ClientDisconnect; disconnected slot cleanup may be delayed\n");

    if (g_pSource2ModCommands)
    {
        g_pSource2ModCommands->RegisterConCommand("hud", { this, &HudPlugin::Cmd_Hud });
        g_pSource2ModCommands->RegisterConCommand("hudstats", { this, &HudPlugin::Cmd_HudStats });
        g_pSource2ModCommands->RegisterConCommand("hudcard", { this, &HudPlugin::Cmd_HudCard });
        g_pSource2ModCommands->RegisterConCommand("hudfeed", { this, &HudPlugin::Cmd_HudFeed });
        g_pSource2ModCommands->RegisterConCommand("hudstatus", { this, &HudPlugin::Cmd_HudStatus }, "admin.generic");
        g_pSource2ModCommands->RegisterConCommand("hudtoggle", { this, &HudPlugin::Cmd_HudToggle }, "admin.config");
    }
    else
    {
        SOURCE2MOD_LOG("[CustomHud] Warning: ISource2ModCommands unavailable; !hud / !hudstatus / !hudtoggle commands not registered\n");
    }

    hud::hudManager.Init(bLate, m_hGameFrame != 0);

    SOURCE2MOD_LOG("[CustomHud] Loaded %s (late=%d, natives=%d, gameFrameHook=%llu, putInServerHook=%llu, disconnectHook=%llu)\n",
                   GetVersion(),
                   bLate ? 1 : 0,
                   g_pSource2ModNatives ? 1 : 0,
                   static_cast<unsigned long long>(m_hGameFrame),
                   static_cast<unsigned long long>(m_hClientPutInServer),
                   static_cast<unsigned long long>(m_hClientDisconnect));

    return true;
}

bool HudPlugin::Unload(char* pszError, size_t uMaxlen)
{
    // Prevent handle destructors from scheduling NextFrame work into an unloading DLL.
    ShutdownCustomHudNatives();

    // The instances' code is in this library: nothing of them may stay open.
    hudmenu::CloseAll();
    hud::hudManager.Shutdown();

    m_hGameFrame = 0;
    m_hClientPutInServer = 0;
    m_hClientDisconnect = 0;
    return true;
}

void* HudPlugin::OnSource2ModQuery(const char* pszIface, int* pRet)
{
    if (!pszIface)
        return nullptr;

    if (!strcmp(pszIface, CUSTOMHUD_MANAGER_INTERFACE_VERSION))
    {
        if (pRet) *pRet = SOURCE2MOD_IFACE_OK;
        return static_cast<ICustomhudManager*>(&hud::hudManager);
    }

    if (pRet) *pRet = SOURCE2MOD_IFACE_FAILED;

    return nullptr;
}

HookReturn<void> HudPlugin::OnGameFrame(GameFrameContext& ctx, bool bPost)
{
    hud::hudManager.Tick();
    return Action::Ignore;
}

void HudPlugin::OnLevelShutdown()
{
    // Close active HUD menus before player controllers and layout entities are torn down.
    hudmenu::CloseAll();
    // The layouts do not survive the level change.
    hud::hudManager.Clear();
}

HookReturn<void> HudPlugin::OnClientPutInServer(ClientPutInServerContext& ctx, bool bPost)
{
    hud::hudManager.OnClientPutInServer(ctx.slot, ctx.name);
    return Action::Ignore;
}

HookReturn<void> HudPlugin::OnClientDisconnect(ClientDisconnectContext& ctx, bool bPost)
{
    hudmenu::OnClientDisconnect(ctx.slot);
    hud::hudManager.OnClientDisconnect(ctx.slot);
    return Action::Ignore;
}

void HudPlugin::Cmd_Hud(const Source2ModCommandContext& ctx, const Source2ModCommandArgs&, bool)
{
    const CPlayerSlot slot = ctx.GetPlayerSlot();
    if (!slot.IsValid() || slot.Get() < 0 || slot.Get() >= hud::HudManager::kMaxPlayers)
    {
        char diag[1024];
        hud::hudManager.DumpDiagnostics(diag, sizeof(diag));
        Reply(ctx, "%s", diag);
        return;
    }

    if (!hud::hudManager.IsAvailable())
    {
        Reply(ctx, "[CustomHud] Unavailable: %s", hud::hudManager.UnavailableReason());
        return;
    }

    hud::hudManager.OpenControlMenu(this, slot);
}

void HudPlugin::Cmd_HudStats(const Source2ModCommandContext& ctx, const Source2ModCommandArgs&, bool)
{
    const CPlayerSlot slot = ctx.GetPlayerSlot();
    bool nowOn = false;
    if (!hud::hudManager.TogglePlayerBuiltIn(slot, hud::HudCategory::ServerStats, nowOn))
    {
        Reply(ctx, "[CustomHud] Use this command in-game.");
        return;
    }
    Reply(ctx, "[CustomHud] Server Stats widget: %s", nowOn ? "ON" : "OFF");
}

void HudPlugin::Cmd_HudCard(const Source2ModCommandContext& ctx, const Source2ModCommandArgs&, bool)
{
    const CPlayerSlot slot = ctx.GetPlayerSlot();
    bool nowOn = false;
    if (!hud::hudManager.TogglePlayerBuiltIn(slot, hud::HudCategory::ServerCard, nowOn))
    {
        Reply(ctx, "[CustomHud] Use this command in-game.");
        return;
    }
    Reply(ctx, "[CustomHud] Server Card widget: %s", nowOn ? "ON" : "OFF");
}

void HudPlugin::Cmd_HudFeed(const Source2ModCommandContext& ctx, const Source2ModCommandArgs&, bool)
{
    const CPlayerSlot slot = ctx.GetPlayerSlot();
    bool nowOn = false;
    if (!hud::hudManager.TogglePlayerBuiltIn(slot, hud::HudCategory::ActivityFeed, nowOn))
    {
        Reply(ctx, "[CustomHud] Use this command in-game.");
        return;
    }
    Reply(ctx, "[CustomHud] Activity Feed widget: %s", nowOn ? "ON" : "OFF");
}

void HudPlugin::Cmd_HudStatus(const Source2ModCommandContext& ctx, const Source2ModCommandArgs&, bool)
{
    char diag[1024];
    hud::hudManager.DumpDiagnostics(diag, sizeof(diag));
    Reply(ctx, "%s", diag);
}

void HudPlugin::Cmd_HudToggle(const Source2ModCommandContext& ctx, const Source2ModCommandArgs& args, bool)
{
    const char* name = args.Arg(1);
    if (!name || !*name)
    {
        Reply(ctx, "[CustomHud] Usage: hudtoggle <all|menus|widgets|toasts|announce|timers|overlays|chips|feed|stats|tracker|card|reveal|hit|text|serverstats|servercard|activityfeed> [0|1]");
        return;
    }

    hud::HudCategory cat;
    if (!hud::HudManager::ParseCategory(name, cat))
    {
        Reply(ctx, "[CustomHud] Unknown category '%s'.", name);
        return;
    }

    bool enabled = !hud::hudManager.GetGlobalCategory(cat);
    const char* valArg = args.Arg(2);
    if (valArg && *valArg && !ParseBoolArg(valArg, enabled))
    {
        Reply(ctx, "[CustomHud] Invalid state '%s' (use 0/1 or on/off).", valArg);
        return;
    }

    hud::hudManager.SetGlobalCategory(cat, enabled);
    Reply(ctx, "[CustomHud] Global '%s' set to %s.", hud::HudManager::CategoryName(cat), enabled ? "ON" : "OFF");
    SOURCE2MOD_LOG("[CustomHud] Global toggle '%s' -> %s\n", hud::HudManager::CategoryName(cat), enabled ? "ON" : "OFF");
}

const char* HudPlugin::GetAuthor()
{
    return PLUGIN_AUTHOR;
}

const char* HudPlugin::GetName()
{
    return PLUGIN_DISPLAY_NAME;
}

const char* HudPlugin::GetDescription()
{
    return PLUGIN_DESCRIPTION;
}

const char* HudPlugin::GetVersion()
{
    return PLUGIN_FULL_VERSION;
}
