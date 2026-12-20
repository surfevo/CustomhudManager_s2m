/*
 * SourcePawn natives of customhudmanager.inc: ICustomhudManager, and HudMenu behind a handle.
 */
#include "plugin.h"
#include "hud.h"
#include "source2mod/ISource2ModNatives.h"
#include "source2mod/sdk/schema/classes/CBasePlayerController.h"
#include "source2mod/sdk/schema/classes/CCSPlayerController.h"
#include "customhudmanager/ICustomhudManager.h"

#include <memory>
#include <string>

using namespace SourcePawn;

namespace
{
    const char* Str(IPluginContext* pCtx, cell_t iAddr)
    {
        char* s = nullptr;
        return pCtx->LocalToString(iAddr, &s) == SP_ERROR_NONE && s ? s : "";
    }

    ICustomhudManager* Hud()
    {
        return static_cast<ICustomhudManager*>(g_Plugin.OnSource2ModQuery(CUSTOMHUD_MANAGER_INTERFACE_VERSION, nullptr));
    }

    cell_t N_HideText(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideText(CPlayerSlot(pParams[1]), static_cast<HudSlot>(pParams[2]));
        return 0;
    }

    cell_t N_ShowPrompt(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowPrompt(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), Str(pCtx, pParams[3]), sp_ctof(pParams[4]));
        return 0;
    }

    cell_t N_HidePrompt(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HidePrompt(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_HideAll(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideAll(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowToast(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowToast(CPlayerSlot(pParams[1]), static_cast<HudToastStyle>(pParams[2]), Str(pCtx, pParams[3]), Str(pCtx, pParams[4]), sp_ctof(pParams[5]));
        return 0;
    }

    cell_t N_ClearToasts(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ClearToasts(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowAnnounce(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowAnnounce(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), Str(pCtx, pParams[3]), sp_ctof(pParams[4]), static_cast<HudColor>(pParams[5]));
        return 0;
    }

    cell_t N_HideAnnounce(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideAnnounce(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowCountdown(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowCountdown(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), sp_ctof(pParams[3]), static_cast<HudColor>(pParams[4]));
        return 0;
    }

    cell_t N_HideCountdown(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideCountdown(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowStatus(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowStatus(CPlayerSlot(pParams[1]), pParams[2], Str(pCtx, pParams[3]), Str(pCtx, pParams[4]), static_cast<HudColor>(pParams[5]));
        return 0;
    }

    cell_t N_HideStatus(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideStatus(CPlayerSlot(pParams[1]), pParams[2]);
        return 0;
    }

    cell_t N_ShowProgress(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowProgress(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), Str(pCtx, pParams[3]), sp_ctof(pParams[4]), static_cast<HudColor>(pParams[5]));
        return 0;
    }

    cell_t N_HideProgress(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideProgress(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowHit(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowHit(CPlayerSlot(pParams[1]), pParams[2], pParams[3] != 0, pParams[4] != 0);
        return 0;
    }

    cell_t N_AddFeed(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->AddFeed(CPlayerSlot(pParams[1]), static_cast<HudToastStyle>(pParams[2]), Str(pCtx, pParams[3]), Str(pCtx, pParams[4]), sp_ctof(pParams[5]));
        return 0;
    }

    cell_t N_ClearFeed(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ClearFeed(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowOverlay(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowOverlay(CPlayerSlot(pParams[1]), static_cast<HudOverlay>(pParams[2]), Str(pCtx, pParams[3]), sp_ctof(pParams[4]));
        return 0;
    }

    cell_t N_HideOverlay(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideOverlay(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowTimer(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowTimer(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), Str(pCtx, pParams[3]), Str(pCtx, pParams[4]), static_cast<HudColor>(pParams[5]));
        return 0;
    }

    cell_t N_HideTimer(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideTimer(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_ShowCard(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->ShowCard(CPlayerSlot(pParams[1]), Str(pCtx, pParams[2]), Str(pCtx, pParams[3]), Str(pCtx, pParams[4]), static_cast<HudColor>(pParams[5]));
        return 0;
    }

    cell_t N_HideCard(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideCard(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_HideReveal(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideReveal(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_HideStats(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideStats(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_HideTracker(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (ICustomhudManager* hud = Hud())
            hud->HideTracker(CPlayerSlot(pParams[1]));
        return 0;
    }

    cell_t N_IsAvailable(IPluginContext*, const cell_t*)
    {
        ICustomhudManager* hud = Hud();
        return hud && hud->IsAvailable();
    }

    cell_t N_IsMenuEnabled(IPluginContext*, const cell_t* pParams)
    {
        return hud::hudManager.IsCategoryEnabledFor(CPlayerSlot(pParams[1]), hud::HudCategory::Menus);
    }

    cell_t N_IsCategoryEnabled(IPluginContext* pCtx, const cell_t* pParams)
    {
        hud::HudCategory cat;
        if (!hud::HudManager::ParseCategory(Str(pCtx, pParams[2]), cat))
            return 0;
        return hud::hudManager.IsCategoryEnabledFor(CPlayerSlot(pParams[1]), cat);
    }

    cell_t N_LayoutName(IPluginContext* pCtx, const cell_t* pParams)
    {
        ICustomhudManager* hud = Hud();
        size_t written = 0;
        pCtx->StringToLocalUTF8(pParams[1], pParams[2], hud ? hud->LayoutName() : "", &written);
        return static_cast<cell_t>(written);
    }

    // ShowText(slot, hudSlot, text, seconds, color, size, offsetX, offsetY)
    cell_t N_ShowText(IPluginContext* pCtx, const cell_t* pParams)
    {
        ICustomhudManager* hud = Hud();
        if (!hud)
            return 0;
        HudTextStyle style;
        style.color = static_cast<HudColor>(pParams[5]);
        style.size = static_cast<HudSize>(pParams[6]);
        style.offsetX = pParams[7];
        style.offsetY = pParams[8];
        hud->ShowText(CPlayerSlot(pParams[1]), static_cast<HudSlot>(pParams[2]), Str(pCtx, pParams[3]), sp_ctof(pParams[4]), style);
        return 0;
    }

    // ShowReveal(slot, tag, title, sub, info, extraLabel, extra, color, seconds)
    cell_t N_ShowReveal(IPluginContext* pCtx, const cell_t* pParams)
    {
        ICustomhudManager* hud = Hud();
        if (!hud)
            return 0;
        HudReveal reveal;
        reveal.tag = Str(pCtx, pParams[2]);
        reveal.title = Str(pCtx, pParams[3]);
        reveal.sub = Str(pCtx, pParams[4]);
        reveal.info = Str(pCtx, pParams[5]);
        reveal.extraLabel = Str(pCtx, pParams[6]);
        reveal.extra = Str(pCtx, pParams[7]);
        reveal.color = static_cast<HudColor>(pParams[8]);
        reveal.seconds = sp_ctof(pParams[9]);
        hud->ShowReveal(CPlayerSlot(pParams[1]), reveal);
        return 0;
    }

    // What SetStatRow / SetTrackerRow gathered for the next ShowStats / ShowTracker.
    struct StatRow
    {
        std::string label, value;
        HudColor color = HudColor::White;
    };
    StatRow g_statRows[HudStats::kRows];

    struct TrackerRow
    {
        std::string title, sub, value;
        float progress = -1.0f;
        bool done = false;
    };
    TrackerRow g_trackerRows[HudTracker::kRows];

    cell_t N_SetStatRow(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (pParams[1] < 0 || pParams[1] >= HudStats::kRows)
            return pCtx->ThrowNativeError("Row %d is not 0 to %d", pParams[1], HudStats::kRows - 1);
        StatRow& row = g_statRows[pParams[1]];
        row.label = Str(pCtx, pParams[2]);
        row.value = Str(pCtx, pParams[3]);
        row.color = static_cast<HudColor>(pParams[4]);
        return 0;
    }

    // ShowStats(slot, title, color, bar, barColor, footLeftLabel, footLeftValue, footLeftColor, footRightLabel, footRightValue, footRightColor)
    cell_t N_ShowStats(IPluginContext* pCtx, const cell_t* pParams)
    {
        ICustomhudManager* hud = Hud();
        if (!hud)
            return 0;
        HudStats stats;
        stats.title = Str(pCtx, pParams[2]);
        stats.color = static_cast<HudColor>(pParams[3]);
        for (int i = 0; i < HudStats::kRows; i++)
        {
            stats.rows[i].label = g_statRows[i].label.empty() ? nullptr : g_statRows[i].label.c_str();
            stats.rows[i].value = g_statRows[i].value.c_str();
            stats.rows[i].color = g_statRows[i].color;
        }
        stats.bar = sp_ctof(pParams[4]);
        stats.barColor = static_cast<HudColor>(pParams[5]);
        const char* leftLabel = Str(pCtx, pParams[6]);
        stats.footLeftLabel = *leftLabel ? leftLabel : nullptr;
        stats.footLeftValue = Str(pCtx, pParams[7]);
        stats.footLeftColor = static_cast<HudColor>(pParams[8]);
        const char* rightLabel = Str(pCtx, pParams[9]);
        stats.footRightLabel = *rightLabel ? rightLabel : nullptr;
        stats.footRightValue = Str(pCtx, pParams[10]);
        stats.footRightColor = static_cast<HudColor>(pParams[11]);
        hud->ShowStats(CPlayerSlot(pParams[1]), stats);
        for (StatRow& row : g_statRows)
            row = {};
        return 0;
    }

    cell_t N_SetTrackerRow(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (pParams[1] < 0 || pParams[1] >= HudTracker::kRows)
            return pCtx->ThrowNativeError("Row %d is not 0 to %d", pParams[1], HudTracker::kRows - 1);
        TrackerRow& row = g_trackerRows[pParams[1]];
        row.title = Str(pCtx, pParams[2]);
        row.sub = Str(pCtx, pParams[3]);
        row.value = Str(pCtx, pParams[4]);
        row.progress = sp_ctof(pParams[5]);
        row.done = pParams[6] != 0;
        return 0;
    }

    // ShowTracker(slot, title, tag, footer, color)
    cell_t N_ShowTracker(IPluginContext* pCtx, const cell_t* pParams)
    {
        ICustomhudManager* hud = Hud();
        if (!hud)
            return 0;
        HudTracker tracker;
        tracker.title = Str(pCtx, pParams[2]);
        tracker.tag = Str(pCtx, pParams[3]);
        tracker.footer = Str(pCtx, pParams[4]);
        tracker.color = static_cast<HudColor>(pParams[5]);
        for (int i = 0; i < HudTracker::kRows; i++)
        {
            tracker.rows[i].title = g_trackerRows[i].title.empty() ? nullptr : g_trackerRows[i].title.c_str();
            tracker.rows[i].sub = g_trackerRows[i].sub.c_str();
            tracker.rows[i].value = g_trackerRows[i].value.c_str();
            tracker.rows[i].progress = g_trackerRows[i].progress;
            tracker.rows[i].done = g_trackerRows[i].done;
        }
        hud->ShowTracker(CPlayerSlot(pParams[1]), tracker);
        for (TrackerRow& row : g_trackerRows)
            row = {};
        return 0;
    }

    // ---- HudMenu behind a handle ----

    struct ScriptHudMenu
    {
        explicit ScriptHudMenu(const char* pszTitle) : menu(pszTitle) {}
        HudMenu menu;
        cell_t handle = 0;
        std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    };

    bool s_unloading = false;
    Source2ModHandleType s_menuType = 0;

    Source2ModHandleType MenuType()
    {
        if (s_menuType == 0 && g_pSource2ModNatives)
        {
            s_menuType = g_pSource2ModNatives->CreateHandleType("CustomHudMenu", [](void* p)
            {
                auto* m = static_cast<ScriptHudMenu*>(p);
                if (!m)
                    return;
                *m->alive = false;
                if (s_unloading || !g_pSource2ModScheduler)
                {
                    if (g_pSource2ModMenus)
                        g_pSource2ModMenus->CloseMenu(&m->menu);
                    delete m;
                    return;
                }
                g_pSource2ModScheduler->NextFrame([m]()
                {
                    if (g_pSource2ModMenus)
                        g_pSource2ModMenus->CloseMenu(&m->menu);
                    delete m;
                });
            });
        }
        return s_menuType;
    }

    ScriptHudMenu* MenuOf(IPluginContext* pCtx, cell_t iHandle)
    {
        if (!g_pSource2ModNatives)
            return nullptr;
        const Source2ModHandleType type = MenuType();
        if (type == 0)
            return nullptr;
        return static_cast<ScriptHudMenu*>(g_pSource2ModNatives->ReadHandle(pCtx, iHandle, type));
    }

    cell_t N_MenuNew(IPluginContext* pCtx, const cell_t* pParams)
    {
        if (!g_pSource2ModNatives)
            return 0;
        const Source2ModHandleType type = MenuType();
        if (type == 0)
        {
            SOURCE2MOD_LOG("[CustomHud] Error: CustomHudMenu handle type is not registered\n");
            return 0;
        }
        auto* m = new ScriptHudMenu(Str(pCtx, pParams[1]));
        const cell_t handle = g_pSource2ModNatives->CreateHandle(type, m, pCtx);
        if (!handle)
        {
            delete m;
            SOURCE2MOD_LOG("[CustomHud] Error: failed to allocate CustomHudMenu handle\n");
            return 0;
        }
        m->handle = handle;
        return handle;
    }

    // AddOption(text, handler, data, disabled)
    cell_t N_MenuAddOption(IPluginContext* pCtx, const cell_t* pParams)
    {
        ScriptHudMenu* m = MenuOf(pCtx, pParams[1]);
        if (!m)
            return -1;

        const cell_t option = static_cast<cell_t>(m->menu.Options().size());
        const bool disabled = pParams[5] != 0;
        const funcid_t funcId = static_cast<funcid_t>(pParams[3]);

        // Allow INVALID_FUNCTION for informational or disabled rows.
        if (pCtx->IsNullFunctionId(funcId))
        {
            m->menu.AddMenuOption(Str(pCtx, pParams[2]), nullptr, disabled);
            return option;
        }

        IPluginFunction* fn = pCtx->GetFunctionById(funcId);
        if (!fn)
        {
            SOURCE2MOD_LOG("[CustomHud] Warning: CustomHudMenu.AddOption invalid callback function id %d\n", static_cast<int>(funcId));
            return -1;
        }

        const cell_t data = pParams[4];
        const cell_t handle = m->handle;
        std::shared_ptr<bool> alive = m->alive;
        m->menu.AddMenuOption(Str(pCtx, pParams[2]), [fn, option, data, handle, alive](CCSPlayerController* pPlayer, ChatMenuOption&)
        {
            if (!*alive || !pPlayer || !g_pSource2ModNatives || !fn->IsRunnable())
                return;
            fn->PushCell(g_pSource2ModNatives->ScriptCellFromEntity(pPlayer));
            fn->PushCell(handle);
            fn->PushCell(option);
            fn->PushCell(data);
            const int err = fn->Execute(nullptr);
            if (err != SP_ERROR_NONE)
                SOURCE2MOD_LOG("[CustomHud] Error executing CustomHudMenu callback (option=%d, sp_err=%d)\n", static_cast<int>(option), err);
        }, disabled);
        return option;
    }

    // AddText(text)
    cell_t N_MenuAddText(IPluginContext* pCtx, const cell_t* pParams)
    {
        ScriptHudMenu* m = MenuOf(pCtx, pParams[1]);
        if (!m)
            return -1;
        const cell_t option = static_cast<cell_t>(m->menu.Options().size());
        m->menu.AddText(Str(pCtx, pParams[2]));
        return option;
    }

    // SetNavText(prev, next, close)
    cell_t N_MenuSetNavText(IPluginContext* pCtx, const cell_t* pParams)
    {
        ScriptHudMenu* m = MenuOf(pCtx, pParams[1]);
        if (!m)
            return 0;
        const char* prev = Str(pCtx, pParams[2]);
        const char* next = Str(pCtx, pParams[3]);
        const char* close = Str(pCtx, pParams[4]);
        if (prev && *prev) m->menu.PrevText = prev;
        if (next && *next) m->menu.NextText = next;
        if (close && *close) m->menu.CloseText = close;
        return 0;
    }

    // Open(slot)
    cell_t N_MenuOpen(IPluginContext* pCtx, const cell_t* pParams)
    {
        ScriptHudMenu* m = MenuOf(pCtx, pParams[1]);
        if (!m)
            return 0;

        ICustomhudManager* hud = Hud();
        if (!hud)
        {
            SOURCE2MOD_LOG("[CustomHud] Error: CustomHudMenu.Open called while ICustomhudManager is unavailable\n");
            return 0;
        }

        const cell_t slot = pParams[2];
        if (slot < 0 || slot >= 64)
        {
            SOURCE2MOD_LOG("[CustomHud] Warning: CustomHudMenu.Open called with invalid slot %d\n", static_cast<int>(slot));
            return 0;
        }

        hud->OpenMenu(&g_Plugin, CPlayerSlot(slot), &m->menu);
        return 0;
    }

    // Close(slot)
    cell_t N_MenuClose(IPluginContext* pCtx, const cell_t* pParams)
    {
        ScriptHudMenu* m = MenuOf(pCtx, pParams[1]);
        if (!m || !g_pSource2ModMenus)
            return 0;
        const cell_t slot = pParams[2];
        if (slot < 0 || slot >= 64)
            return 0;
        if (CCSPlayerController* player = CBasePlayerController::FromSlot(CPlayerSlot(slot)))
            g_pSource2ModMenus->CloseActiveMenu(player);
        return 0;
    }

    cell_t N_MenuTimeoutGet(IPluginContext* ctx, const cell_t* params)
    {
        ScriptHudMenu* m = MenuOf(ctx, params[1]);
        return m ? static_cast<cell_t>(m->menu.GetTimeout()) : 0;
    }

    cell_t N_MenuTimeoutSet(IPluginContext* ctx, const cell_t* params)
    {
        if (ScriptHudMenu* m = MenuOf(ctx, params[1]))
            m->menu.SetTimeout(static_cast<int>(params[2]));
        return 0;
    }

#define S2M_MENU_PROP(Name, Field, Cast)                                        \
    cell_t N_Menu##Name##Get(IPluginContext* ctx, const cell_t* params)         \
    {                                                                           \
        ScriptHudMenu* m = MenuOf(ctx, params[1]);                              \
        return m ? static_cast<cell_t>(m->menu.Field) : 0;                      \
    }                                                                           \
    cell_t N_Menu##Name##Set(IPluginContext* ctx, const cell_t* params)         \
    {                                                                           \
        if (ScriptHudMenu* m = MenuOf(ctx, params[1]))                          \
            m->menu.Field = Cast(params[2]);                                    \
        return 0;                                                               \
    }
    S2M_MENU_PROP(Position, Position, static_cast<HudMenuPosition>)
    S2M_MENU_PROP(Grid, Grid, static_cast<bool>)
    S2M_MENU_PROP(DimBackground, DimBackground, static_cast<bool>)
    S2M_MENU_PROP(CaptureInput, CaptureInput, static_cast<bool>)
    S2M_MENU_PROP(CaptureWhenDead, CaptureWhenDead, static_cast<bool>)
#undef S2M_MENU_PROP

    const sp_nativeinfo_t g_natives[] = {
        { "CustomHud.IsAvailable", N_IsAvailable },
        { "CustomHud.LayoutName", N_LayoutName },
        { "CustomHud.IsMenuEnabled", N_IsMenuEnabled },
        { "CustomHud.IsCategoryEnabled", N_IsCategoryEnabled },
        { "CustomHud.ShowText", N_ShowText },
        { "CustomHud.ShowReveal", N_ShowReveal },
        { "CustomHud.SetStatRow", N_SetStatRow },
        { "CustomHud.ShowStats", N_ShowStats },
        { "CustomHud.SetTrackerRow", N_SetTrackerRow },
        { "CustomHud.ShowTracker", N_ShowTracker },
        { "CustomHud.HideText", N_HideText },
        { "CustomHud.ShowPrompt", N_ShowPrompt },
        { "CustomHud.HidePrompt", N_HidePrompt },
        { "CustomHud.HideAll", N_HideAll },
        { "CustomHud.ShowToast", N_ShowToast },
        { "CustomHud.ClearToasts", N_ClearToasts },
        { "CustomHud.ShowAnnounce", N_ShowAnnounce },
        { "CustomHud.HideAnnounce", N_HideAnnounce },
        { "CustomHud.ShowCountdown", N_ShowCountdown },
        { "CustomHud.HideCountdown", N_HideCountdown },
        { "CustomHud.ShowStatus", N_ShowStatus },
        { "CustomHud.HideStatus", N_HideStatus },
        { "CustomHud.ShowProgress", N_ShowProgress },
        { "CustomHud.HideProgress", N_HideProgress },
        { "CustomHud.ShowHit", N_ShowHit },
        { "CustomHud.AddFeed", N_AddFeed },
        { "CustomHud.ClearFeed", N_ClearFeed },
        { "CustomHud.ShowOverlay", N_ShowOverlay },
        { "CustomHud.HideOverlay", N_HideOverlay },
        { "CustomHud.ShowTimer", N_ShowTimer },
        { "CustomHud.HideTimer", N_HideTimer },
        { "CustomHud.ShowCard", N_ShowCard },
        { "CustomHud.HideCard", N_HideCard },
        { "CustomHud.HideReveal", N_HideReveal },
        { "CustomHud.HideStats", N_HideStats },
        { "CustomHud.HideTracker", N_HideTracker },
        { "CustomHudMenu.CustomHudMenu", N_MenuNew },
        { "CustomHudMenu.AddOption", N_MenuAddOption },
        { "CustomHudMenu.AddText", N_MenuAddText },
        { "CustomHudMenu.SetNavText", N_MenuSetNavText },
        { "CustomHudMenu.Open", N_MenuOpen },
        { "CustomHudMenu.Close", N_MenuClose },
        { "CustomHudMenu.Timeout.get", N_MenuTimeoutGet },
        { "CustomHudMenu.Timeout.set", N_MenuTimeoutSet },
        { "CustomHudMenu.Position.get", N_MenuPositionGet },
        { "CustomHudMenu.Position.set", N_MenuPositionSet },
        { "CustomHudMenu.Grid.get", N_MenuGridGet },
        { "CustomHudMenu.Grid.set", N_MenuGridSet },
        { "CustomHudMenu.DimBackground.get", N_MenuDimBackgroundGet },
        { "CustomHudMenu.DimBackground.set", N_MenuDimBackgroundSet },
        { "CustomHudMenu.CaptureInput.get", N_MenuCaptureInputGet },
        { "CustomHudMenu.CaptureInput.set", N_MenuCaptureInputSet },
        { "CustomHudMenu.CaptureWhenDead.get", N_MenuCaptureWhenDeadGet },
        { "CustomHudMenu.CaptureWhenDead.set", N_MenuCaptureWhenDeadSet },
        { nullptr, nullptr },
    };
}

void RegisterCustomHudNatives()
{
    s_unloading = false;
    s_menuType = 0;

    if (!g_pSource2ModNatives)
    {
        SOURCE2MOD_LOG("[CustomHud] ISource2ModNatives unavailable; skipping SourcePawn native registration\n");
        return;
    }

    if (!g_pSource2ModNatives->AddNatives(g_natives))
        SOURCE2MOD_LOG("[CustomHud] Warning: one or more CustomHud SourcePawn natives failed to register\n");

    if (MenuType() == 0)
        SOURCE2MOD_LOG("[CustomHud] Warning: failed to register CustomHudMenu handle type\n");

    if (!g_pSource2ModNatives->RegisterLibrary("CustomHud"))
        SOURCE2MOD_LOG("[CustomHud] Warning: failed to register SourcePawn library 'CustomHud'\n");
}

void ShutdownCustomHudNatives()
{
    s_unloading = true;
    s_menuType = 0;
}
