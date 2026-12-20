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
#include "hud.h"

#include "hudmenu.h"
#include "plugin.h"

#include <engine2/gameshareddefs.h>
#include <source2mod/sdk/schema/classes/CBasePlayerController.h>
#include <source2mod/sdk/schema/classes/CCSCustomHudLayout.h>
#include <source2mod/sdk/schema/classes/CCSPlayerController.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <memory>

namespace hud
{
    HudManager hudManager;

    namespace
    {
        // The id contract of ICustomhudManager.h, in HudSlot order.
        constexpr const char* kSlotPanel[] = {
            "hud_top", "hud_topleft", "hud_topright", "hud_left", "hud_right", "hud_center", "hud_bottom", "hud_panel",
        };
        static_assert(sizeof(kSlotPanel) / sizeof(kSlotPanel[0]) == static_cast<size_t>(HudSlot::Count));

        constexpr const char* kSlotLabel[] = {
            "hud_top_text", "hud_topleft_text", "hud_topright_text", "hud_left_text", "hud_right_text", "hud_center_text",
            "hud_bottom_text", "hud_panel_text",
        };

        constexpr const char* kColorClass[] = {
            "c-white", "c-red", "c-green", "c-blue", "c-yellow", "c-orange", "c-purple", "c-cyan", "c-grey", "c-gold",
        };
        static_assert(sizeof(kColorClass) / sizeof(kColorClass[0]) == static_cast<size_t>(HudColor::Count));

        constexpr const char* kSizeClass[] = { "s-small", "s-normal", "s-large", "s-huge" };
        static_assert(sizeof(kSizeClass) / sizeof(kSizeClass[0]) == static_cast<size_t>(HudSize::Count));

        // HudTextStyle::offsetX/offsetY, -10..10, as classes on the slot panel.
        constexpr int kOffsetRange = 10;
        constexpr int kOffsetClasses = 2 * kOffsetRange + 1;
        constexpr const char* kOffXClass[kOffsetClasses] = {
            "xm10", "xm9", "xm8", "xm7", "xm6", "xm5", "xm4", "xm3", "xm2", "xm1", "x0",
            "xp1", "xp2", "xp3", "xp4", "xp5", "xp6", "xp7", "xp8", "xp9", "xp10",
        };
        constexpr const char* kOffYClass[kOffsetClasses] = {
            "ym10", "ym9", "ym8", "ym7", "ym6", "ym5", "ym4", "ym3", "ym2", "ym1", "y0",
            "yp1", "yp2", "yp3", "yp4", "yp5", "yp6", "yp7", "yp8", "yp9", "yp10",
        };

        int OffsetIndex(int iOffset)
        {
            return (std::max)(-kOffsetRange, (std::min)(kOffsetRange, iOffset)) + kOffsetRange;
        }

        constexpr const char* kToastClass[] = { "t-info", "t-success", "t-warning", "t-danger", "t-neutral" };
        static_assert(sizeof(kToastClass) / sizeof(kToastClass[0]) == static_cast<size_t>(HudToastStyle::Count));

        constexpr const char* kOverlayClass[] = { "o-poison", "o-burn", "o-freeze", "o-heal", "o-blind", "o-black", "o-blood" };
        static_assert(sizeof(kOverlayClass) / sizeof(kOverlayClass[0]) == static_cast<size_t>(HudOverlay::Count));

        // w0 .. w20: a bar's fill in 5 % steps, one class each (clip in the
        // stylesheet, which does not restart like a width transition would).
        constexpr const char* kBarClass[] = {
            "w0", "w1", "w2", "w3", "w4", "w5", "w6", "w7", "w8", "w9", "w10",
            "w11", "w12", "w13", "w14", "w15", "w16", "w17", "w18", "w19", "w20",
        };
        static_assert(sizeof(kBarClass) / sizeof(kBarClass[0]) == HudManager::kBarSteps + 1);

        constexpr const char* kToastPanel[] = { "hud_toast_0", "hud_toast_1", "hud_toast_2", "hud_toast_3" };
        constexpr const char* kToastTitle[] = { "hud_toast_0_title", "hud_toast_1_title", "hud_toast_2_title", "hud_toast_3_title" };
        constexpr const char* kToastText[] = { "hud_toast_0_text", "hud_toast_1_text", "hud_toast_2_text", "hud_toast_3_text" };
        static_assert(sizeof(kToastPanel) / sizeof(kToastPanel[0]) == HudManager::kToasts);

        constexpr const char* kChipPanel[] = { "hud_status_0", "hud_status_1", "hud_status_2", "hud_status_3" };
        constexpr const char* kChipLabel[] = { "hud_status_0_label", "hud_status_1_label", "hud_status_2_label", "hud_status_3_label" };
        constexpr const char* kChipValue[] = { "hud_status_0_value", "hud_status_1_value", "hud_status_2_value", "hud_status_3_value" };
        static_assert(sizeof(kChipPanel) / sizeof(kChipPanel[0]) == HudManager::kChips);

        constexpr const char* kFeedPanel[] = { "hud_feed_0", "hud_feed_1", "hud_feed_2", "hud_feed_3", "hud_feed_4" };
        constexpr const char* kFeedTime[] = { "hud_feed_0_time", "hud_feed_1_time", "hud_feed_2_time", "hud_feed_3_time", "hud_feed_4_time" };
        constexpr const char* kFeedText[] = { "hud_feed_0_text", "hud_feed_1_text", "hud_feed_2_text", "hud_feed_3_text", "hud_feed_4_text" };
        static_assert(sizeof(kFeedPanel) / sizeof(kFeedPanel[0]) == HudManager::kFeedRows);

        constexpr const char* kShow = "show";
        constexpr const char* kText = "text";

        // The engine's game time. Everything timed here is cleared with the
        // map (Clear() on level shutdown), so curtime starting again at every
        // map does not matter; while the globals are gone (level shutdown)
        // the last value holds.
        float Now()
        {
            static float last = 0.0f;
            if (CGlobalVars* globals = g_pSource2ModAPI ? g_pSource2ModAPI->GetGlobalVars() : nullptr)
                last = globals->curtime;
            return last;
        }

        float ExpireAt(float flSeconds)
        {
            return flSeconds > 0.0f ? Now() + flSeconds : -1.0f;
        }

        int SlotOf(CCSPlayerController* pPlayer)
        {
            if (!pPlayer)
                return -1;

            const int slot = pPlayer->GetPlayerSlot().Get();
            return slot >= 0 && slot < HudManager::kMaxPlayers ? slot : -1;
        }

        int BarStep(float flProgress)
        {
            return std::clamp(static_cast<int>(std::lround((std::min)(flProgress, 1.0f) * HudManager::kBarSteps)), 0, HudManager::kBarSteps);
        }

        const char* Safe(const char* pszText)
        {
            return pszText ? pszText : "";
        }
    }

    // ---- setup ---------------------------------------------------------------

    void HudManager::Init(bool bLate, bool bGameFrameHooked)
    {
        m_bGameFrameHooked = bGameFrameHooked;
        const bool hasGameRules = (g_pSource2ModEntities && g_pSource2ModEntities->GetGameRules() != nullptr);
        // Only treat the map as already running immediately on a late/hot load
        // or if the GameFrame hook itself failed; on startup waits for 2 ticked frames.
        m_bFrameTicked = hasGameRules && (bLate || !bGameFrameHooked);
        m_nMapFrames = m_bFrameTicked ? 2 : 0;

        m_text.name = "s2t_hud";
        m_text.targetName = "s2t_hud_text";

        m_menu.name = "s2t_menu";
        m_menu.targetName = "s2t_hud_menu";
        m_menu.onCreated = [](CCSCustomHudLayout* pLayout)
        {
            if (!pLayout || !g_pSource2ModCustomHud)
            {
                SOURCE2MOD_LOG("[CustomHud] Error: cannot hook menu layout clicks (layout=%p, customHud=%p)\n",
                               static_cast<void*>(pLayout), static_cast<void*>(g_pSource2ModCustomHud));
                return;
            }
            // Owned by this plugin: the core drops the callback when the
            // plugin unloads, and it goes with the entity otherwise.
            const Source2ModCustomHudHookId hookId = g_pSource2ModCustomHud->HookCustomHudClick(pLayout,
                [](CCSPlayerController* pPlayer, CCSCustomHudLayout*, const char* pszButtonId)
                {
                    hudmenu::OnLayoutClick(pPlayer, pszButtonId);
                });
            if (hookId == 0)
                SOURCE2MOD_LOG("[CustomHud] Warning: HookCustomHudClick returned 0 for '%s' (clicks will not work)\n", "s2t_menu");
        };
    }

    const char* HudManager::UnavailableReason() const
    {
        if (!g_pSource2ModEntities)
            return "ISource2ModEntities unavailable";
        if (!g_pSource2ModEntities->GetGameRules())
            return "no active map (GameRules is null)";
        if (m_bGameFrameHooked && !m_bFrameTicked)
            return "map still initializing (waiting for GameFrame)";
        if (!m_menu.handle.Get() && m_menu.failCount > 0)
            return "custom_hud_layout 's2t_menu' failed to spawn";
        if (!m_text.handle.Get() && m_text.failCount > 0)
            return "custom_hud_layout 's2t_hud' failed to spawn";
        return "layout entity not yet spawned";
    }

    CCSCustomHudLayout* HudManager::Ensure(OwnedLayout& layout)
    {
        if (CCSCustomHudLayout* existing = layout.handle.Get())
            return existing;

        if (layout.name.empty() || !g_pSource2ModEntities)
            return nullptr;

        // No entities before the map's game rules exist and frames have ticked
        // (GameInit creates GameRules before SpawnServer finishes).
        if (!g_pSource2ModEntities->GetGameRules())
            return nullptr;
        if (m_bGameFrameHooked && !m_bFrameTicked)
            return nullptr;

        const float now = Now();
        if (layout.failCount > 0 && now < layout.nextRetryAt && (layout.nextRetryAt - now) <= 10.0f)
            return nullptr;

        CCSCustomHudLayout* created = CCSCustomHudLayout::Create(layout.name.c_str(), layout.targetName);
        if (!created)
        {
            layout.failCount++;
            layout.nextRetryAt = now + 2.0f;
            if (!layout.loggedFailure)
            {
                layout.loggedFailure = true;
                SOURCE2MOD_LOG("[CustomHud] Error: custom_hud_layout '%s' (targetname='%s') could not be spawned; will retry automatically\n",
                               layout.name.c_str(), layout.targetName ? layout.targetName : "");
            }
            return nullptr;
        }

        const int prevFails = layout.failCount;
        layout.handle = created->GetHandle();
        layout.createdAt = now;
        layout.failCount = 0;
        layout.nextRetryAt = 0.0f;

        if (layout.loggedFailure)
        {
            layout.loggedFailure = false;
            SOURCE2MOD_LOG("[CustomHud] Recovered: custom_hud_layout '%s' spawned after %d failed attempt(s) (ent=%d)\n",
                           layout.name.c_str(), prevFails, created->GetIndex());
        }
        else
        {
            SOURCE2MOD_LOG("[CustomHud] Spawned custom_hud_layout '%s' (ent=%d)\n",
                           layout.name.c_str(), created->GetIndex());
        }

        if (layout.onCreated)
            layout.onCreated(created);

        return created;
    }

    CCSCustomHudLayout* HudManager::TextLayout()
    {
        return Ensure(m_text);
    }

    CCSCustomHudLayout* HudManager::MenuLayout()
    {
        return Ensure(m_menu);
    }

    CCSCustomHudLayout* HudManager::MenuLayoutIfAny()
    {
        return m_menu.handle.Get();
    }

    HudManager::PlayerState* HudManager::StateOf(CCSPlayerController* pPlayer)
    {
        const int slot = SlotOf(pPlayer);
        return slot < 0 ? nullptr : &m_players[slot];
    }

    void HudManager::ResetState(PlayerState& state)
    {
        state = PlayerState{};
    }

    void HudManager::SetVariant(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                                const char* const* ppszClasses, int iCount, int& iCurrent, int iWanted)
    {
        if (iWanted < 0 || iWanted >= iCount)
            iWanted = 0;

        if (iCurrent == iWanted)
            return;

        if (iCurrent >= 0 && iCurrent < iCount)
            pLayout->SetHasClass(pszPanel, ppszClasses[iCurrent], false, pPlayer);
        else
        {
            // Nothing is known about this panel for this player -- the slot
            // was reused or the state reset -- so whatever class is still on
            // it from before goes, or two of them would fight in the stylesheet.
            for (int i = 0; i < iCount; ++i)
                if (i != iWanted)
                    pLayout->SetHasClass(pszPanel, ppszClasses[i], false, pPlayer);
        }

        pLayout->SetHasClass(pszPanel, ppszClasses[iWanted], true, pPlayer);
        iCurrent = iWanted;
    }

    void HudManager::Restart(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                             const char* pszClassA, const char* pszClassB, bool& bFlag)
    {
        // Turning one class off and on in the same tick sends nothing; two
        // names used alternately do.
        bFlag = !bFlag;
        pLayout->SetHasClass(pszPanel, pszClassA, bFlag, pPlayer);
        pLayout->SetHasClass(pszPanel, pszClassB, !bFlag, pPlayer);
    }

    void HudManager::DrawCard(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                              const char* pszTitleLabel, const char* pszTextLabel, Card& card, bool bShow)
    {
        if (bShow)
        {
            pLayout->SetDialogVariableString(pszTitleLabel, kText, card.title.c_str(), pPlayer);
            pLayout->SetDialogVariableString(pszTextLabel, kText, card.text.c_str(), pPlayer);
        }

        // Always sent, not only on a change: a client still loading when the
        // class was first set never saw it.
        pLayout->SetHasClass(pszPanel, kShow, bShow, pPlayer);
        card.shown = bShow;
    }

    // ---- ICustomhudManager ---------------------------------------------------------

    bool HudManager::IsAvailable()
    {
        // Both layouts must exist so callers that gate HUD menus on IsAvailable()
        // cleanly fall back to CenterHtmlMenu whenever s2t_menu cannot spawn.
        return TextLayout() != nullptr && MenuLayout() != nullptr;
    }

    const char* HudManager::LayoutName()
    {
        return m_text.name.c_str();
    }

    void HudManager::ShowText(CPlayerSlot slot, HudSlot eHudSlot, const char* pszText, float flSeconds, HudTextStyle style)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Text))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        const int index = static_cast<int>(eHudSlot);
        if (index < 0 || index >= static_cast<int>(HudSlot::Count) || !pszText)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        SlotState& s = state->slots[index];

        SetVariant(layout, player, kSlotPanel[index], kColorClass, static_cast<int>(HudColor::Count), s.variant, static_cast<int>(style.color));
        SetVariant(layout, player, kSlotPanel[index], kSizeClass, static_cast<int>(HudSize::Count), s.size, static_cast<int>(style.size));
        SetVariant(layout, player, kSlotPanel[index], kOffXClass, kOffsetClasses, s.offX, OffsetIndex(style.offsetX));
        SetVariant(layout, player, kSlotPanel[index], kOffYClass, kOffsetClasses, s.offY, OffsetIndex(style.offsetY));

        layout->SetDialogVariableString(kSlotLabel[index], kText, pszText, player);
        layout->SetHasClass(kSlotPanel[index], kShow, true, player);
        s.shown = true;
        s.expire = ExpireAt(flSeconds);
    }

    void HudManager::HideText(CPlayerSlot slot, HudSlot eHudSlot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        const int index = static_cast<int>(eHudSlot);
        if (index < 0 || index >= static_cast<int>(HudSlot::Count))
            return;

        PlayerState* state = StateOf(player);
        if (!state)
            return;

        SlotState& s = state->slots[index];
        if (!s.shown)
            return;

        s.shown = false;
        s.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass(kSlotPanel[index], kShow, false, player);
    }

    void HudManager::ShowPrompt(CPlayerSlot slot, const char* pszKey, const char* pszText, float flProgress)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Text))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_prompt_key", kText, Safe(pszKey), player);
        layout->SetDialogVariableString("hud_prompt_text", kText, Safe(pszText), player);

        if (flProgress >= 0.0f)
        {
            SetVariant(layout, player, "hud_prompt_bar", kBarClass, kBarSteps + 1, state->barStep, BarStep(flProgress));

            if (!state->bar)
            {
                layout->SetHasClass("hud_prompt_barwrap", kShow, true, player);
                state->bar = true;
            }
        }
        else if (state->bar)
        {
            layout->SetHasClass("hud_prompt_barwrap", kShow, false, player);
            state->bar = false;
        }

        layout->SetHasClass("hud_prompt", kShow, true, player);
        state->prompt = true;
    }

    void HudManager::HidePrompt(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->prompt)
            return;

        state->prompt = false;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
        {
            layout->SetHasClass("hud_prompt", kShow, false, player);

            if (state->bar)
                layout->SetHasClass("hud_prompt_barwrap", kShow, false, player);
        }

        state->bar = false;
    }

    void HudManager::HideAll(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        for (int i = 0; i < static_cast<int>(HudSlot::Count); ++i)
            HideText(slot, static_cast<HudSlot>(i));

        HidePrompt(slot);
        ClearToasts(slot);
        HideAnnounce(slot);
        HideCountdown(slot);
        HideStatus(slot, -1);
        HideProgress(slot);
        ClearFeed(slot);
        HideOverlay(slot);
        HideTimer(slot);
        HideCard(slot);
        HideReveal(slot);
        HideStats(slot);
        HideTracker(slot);

        if (PlayerState* state = StateOf(player))
        {
            if (state->hit.shown)
            {
                if (CCSCustomHudLayout* layout = m_text.handle.Get())
                {
                    layout->SetHasClass("hud_hitmarker", kShow, false, player);
                    layout->SetHasClass("hud_damage", kShow, false, player);
                }
                state->hit.shown = false;
                state->damageShown = false;
            }
        }
    }

    // ---- ICustomhudManager002 ------------------------------------------------------

    void HudManager::ShowToast(CPlayerSlot slot, HudToastStyle eStyle, const char* pszTitle, const char* pszText, float flSeconds)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Toasts))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        // The stack shifts down: every card takes the one above it, and the
        // newest goes to the top. Texts and styles are redrawn for the cards
        // that moved.
        for (int i = kToasts - 1; i > 0; --i)
        {
            Card& below = state->toasts[i];
            Card& above = state->toasts[i - 1];

            const int wasVariant = below.variant;
            below.title = above.title;
            below.text = above.text;
            below.expire = above.expire;
            below.variant = wasVariant;

            if (above.shown)
                SetVariant(layout, player, kToastPanel[i], kToastClass, static_cast<int>(HudToastStyle::Count), below.variant, above.variant);

            DrawCard(layout, player, kToastPanel[i], kToastTitle[i], kToastText[i], below, above.shown);
        }

        Card& top = state->toasts[0];
        top.title = Safe(pszTitle);
        top.text = Safe(pszText);
        top.expire = ExpireAt(flSeconds);
        SetVariant(layout, player, kToastPanel[0], kToastClass, static_cast<int>(HudToastStyle::Count), top.variant, static_cast<int>(eStyle));
        DrawCard(layout, player, kToastPanel[0], kToastTitle[0], kToastText[0], top, true);
        Restart(layout, player, kToastPanel[0], "in-a", "in-b", state->toastAnim);
    }

    void HudManager::ClearToasts(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state)
            return;

        CCSCustomHudLayout* layout = m_text.handle.Get();

        for (int i = 0; i < kToasts; ++i)
        {
            Card& card = state->toasts[i];
            if (card.shown && layout)
                layout->SetHasClass(kToastPanel[i], kShow, false, player);

            card.shown = false;
            card.expire = -1.0f;
        }
    }

    void HudManager::ShowAnnounce(CPlayerSlot slot, const char* pszTitle, const char* pszSubtitle, float flSeconds, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Announce))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_announce_title", kText, Safe(pszTitle), player);
        layout->SetDialogVariableString("hud_announce_sub", kText, Safe(pszSubtitle), player);
        SetVariant(layout, player, "hud_announce", kColorClass, static_cast<int>(HudColor::Count), state->announce.variant, static_cast<int>(eColor));
        layout->SetHasClass("hud_announce", kShow, true, player);
        Restart(layout, player, "hud_announce", "in-a", "in-b", state->announceAnim);

        state->announce.shown = true;
        state->announce.expire = ExpireAt(flSeconds);
    }

    void HudManager::HideAnnounce(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->announce.shown)
            return;

        state->announce.shown = false;
        state->announce.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_announce", kShow, false, player);
    }

    void HudManager::ShowCountdown(CPlayerSlot slot, const char* pszText, float flSeconds, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Timers))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_countdown_text", kText, Safe(pszText), player);
        SetVariant(layout, player, "hud_countdown", kColorClass, static_cast<int>(HudColor::Count), state->countdown.variant, static_cast<int>(eColor));
        layout->SetHasClass("hud_countdown", kShow, true, player);
        Restart(layout, player, "hud_countdown", "pop-a", "pop-b", state->countdownAnim);

        state->countdown.shown = true;
        state->countdown.expire = ExpireAt(flSeconds);
    }

    void HudManager::HideCountdown(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->countdown.shown)
            return;

        state->countdown.shown = false;
        state->countdown.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_countdown", kShow, false, player);
    }

    void HudManager::ShowStatus(CPlayerSlot slot, int iChip, const char* pszLabel, const char* pszValue, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Chips))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        if (iChip < 0 || iChip >= kChips)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        Timed& c = state->chips[iChip];
        layout->SetDialogVariableString(kChipLabel[iChip], kText, Safe(pszLabel), player);
        layout->SetDialogVariableString(kChipValue[iChip], kText, Safe(pszValue), player);
        SetVariant(layout, player, kChipPanel[iChip], kColorClass, static_cast<int>(HudColor::Count), c.variant, static_cast<int>(eColor));
        layout->SetHasClass(kChipPanel[iChip], kShow, true, player);
        c.shown = true;

        if (!state->statusShown)
        {
            layout->SetHasClass("hud_status", kShow, true, player);
            state->statusShown = true;
        }
    }

    void HudManager::HideStatus(CPlayerSlot slot, int iChip)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state)
            return;

        CCSCustomHudLayout* layout = m_text.handle.Get();
        bool any = false;

        for (int i = 0; i < kChips; ++i)
        {
            Timed& c = state->chips[i];
            if (iChip >= 0 && i != iChip)
            {
                any = any || c.shown;
                continue;
            }

            if (c.shown && layout)
                layout->SetHasClass(kChipPanel[i], kShow, false, player);
            c.shown = false;
        }

        if (!any && state->statusShown)
        {
            if (layout)
                layout->SetHasClass("hud_status", kShow, false, player);
            state->statusShown = false;
        }
    }

    void HudManager::ShowProgress(CPlayerSlot slot, const char* pszLabel, const char* pszValue, float flProgress, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Text))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_progress_label", kText, Safe(pszLabel), player);
        layout->SetDialogVariableString("hud_progress_value", kText, Safe(pszValue), player);
        SetVariant(layout, player, "hud_progress", kColorClass, static_cast<int>(HudColor::Count), state->progress.variant, static_cast<int>(eColor));
        SetVariant(layout, player, "hud_progress_bar", kBarClass, kBarSteps + 1, state->progressStep, BarStep((std::max)(flProgress, 0.0f)));
        layout->SetHasClass("hud_progress", kShow, true, player);
        state->progress.shown = true;
    }

    void HudManager::HideProgress(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->progress.shown)
            return;

        state->progress.shown = false;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_progress", kShow, false, player);
    }

    void HudManager::ShowHit(CPlayerSlot slot, int iDamage, bool bHeadshot, bool bKill)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Hit))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        if (state->hitHeadshot != bHeadshot)
        {
            layout->SetHasClass("hud_hitmarker", "headshot", bHeadshot, player);
            layout->SetHasClass("hud_damage", "headshot", bHeadshot, player);
            state->hitHeadshot = bHeadshot;
        }
        if (state->hitKill != bKill)
        {
            layout->SetHasClass("hud_hitmarker", "kill", bKill, player);
            layout->SetHasClass("hud_damage", "kill", bKill, player);
            state->hitKill = bKill;
        }

        layout->SetHasClass("hud_hitmarker", kShow, true, player);
        Restart(layout, player, "hud_hitmarker", "hit-a", "hit-b", state->hitAnim);

        const bool number = iDamage > 0;
        if (number)
        {
            layout->SetDialogVariableString("hud_damage_text", kText, std::to_string(iDamage).c_str(), player);
            layout->SetHasClass("hud_damage", kShow, true, player);
            // The same flag: the number and the flash restart together.
            layout->SetHasClass("hud_damage", "dmg-a", state->hitAnim, player);
            layout->SetHasClass("hud_damage", "dmg-b", !state->hitAnim, player);
        }
        else if (state->damageShown)
        {
            layout->SetHasClass("hud_damage", kShow, false, player);
        }

        state->damageShown = number;
        state->hit.shown = true;
        state->hit.expire = Now() + kHitSeconds;
    }

    void HudManager::AddFeed(CPlayerSlot slot, HudToastStyle eStyle, const char* pszTime, const char* pszText, float flSeconds)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Feed))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        for (int i = kFeedRows - 1; i > 0; --i)
        {
            Card& below = state->feed[i];
            Card& above = state->feed[i - 1];

            const int wasVariant = below.variant;
            below.title = above.title;
            below.text = above.text;
            below.expire = above.expire;
            below.variant = wasVariant;

            if (above.shown)
                SetVariant(layout, player, kFeedPanel[i], kToastClass, static_cast<int>(HudToastStyle::Count), below.variant, above.variant);

            DrawCard(layout, player, kFeedPanel[i], kFeedTime[i], kFeedText[i], below, above.shown);
        }

        Card& top = state->feed[0];
        top.title = Safe(pszTime);
        top.text = Safe(pszText);
        top.expire = ExpireAt(flSeconds);
        SetVariant(layout, player, kFeedPanel[0], kToastClass, static_cast<int>(HudToastStyle::Count), top.variant, static_cast<int>(eStyle));
        DrawCard(layout, player, kFeedPanel[0], kFeedTime[0], kFeedText[0], top, true);

        if (!state->feedShown)
        {
            layout->SetHasClass("hud_feed", kShow, true, player);
            state->feedShown = true;
        }
    }

    void HudManager::ClearFeed(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state)
            return;

        CCSCustomHudLayout* layout = m_text.handle.Get();

        for (int i = 0; i < kFeedRows; ++i)
        {
            Card& row = state->feed[i];
            if (row.shown && layout)
                layout->SetHasClass(kFeedPanel[i], kShow, false, player);

            row.shown = false;
            row.expire = -1.0f;
        }

        if (state->feedShown)
        {
            if (layout)
                layout->SetHasClass("hud_feed", kShow, false, player);
            state->feedShown = false;
        }
    }

    void HudManager::ShowOverlay(CPlayerSlot slot, HudOverlay eOverlay, const char* pszText, float flSeconds)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Overlays))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_overlay_text", kText, Safe(pszText), player);
        SetVariant(layout, player, "hud_overlay", kOverlayClass, static_cast<int>(HudOverlay::Count), state->overlay.variant, static_cast<int>(eOverlay));
        layout->SetHasClass("hud_overlay", kShow, true, player);

        state->overlay.shown = true;
        state->overlay.expire = ExpireAt(flSeconds);
    }

    void HudManager::HideOverlay(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->overlay.shown)
            return;

        state->overlay.shown = false;
        state->overlay.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_overlay", kShow, false, player);
    }

    // ---- ICustomhudManager004 ------------------------------------------------------

    void HudManager::OpenMenu(ISource2ModPlugin* pOwner, CPlayerSlot slot, HudMenu* pMenu)
    {
        const int idx = slot.Get();
        if (!slot.IsValid() || idx < 0 || idx >= kMaxPlayers)
        {
            const float now = Now();
            if (now < m_flLastOpenErrLog || now - m_flLastOpenErrLog >= 2.0f)
            {
                m_flLastOpenErrLog = now;
                SOURCE2MOD_LOG("[CustomHud] OpenMenu rejected: invalid player slot %d\n", idx);
            }
            return;
        }

        if (!pMenu)
        {
            const float now = Now();
            if (now < m_flLastOpenErrLog || now - m_flLastOpenErrLog >= 2.0f)
            {
                m_flLastOpenErrLog = now;
                SOURCE2MOD_LOG("[CustomHud] OpenMenu rejected (slot %d): null HudMenu pointer\n", idx);
            }
            return;
        }

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
        {
            const float now = Now();
            if (now < m_flLastOpenErrLog || now - m_flLastOpenErrLog >= 2.0f)
            {
                m_flLastOpenErrLog = now;
                SOURCE2MOD_LOG("[CustomHud] OpenMenu rejected (slot %d, title='%s'): player controller not found\n",
                               idx, pMenu->Title().c_str());
            }
            return;
        }

        if (!IsCategoryEnabledFor(slot, HudCategory::Menus))
        {
            const float now = Now();
            if (now < m_flLastOpenErrLog || now - m_flLastOpenErrLog >= 4.0f)
            {
                m_flLastOpenErrLog = now;
                SOURCE2MOD_LOG("[CustomHud] OpenMenu skipped for slot %d (title='%s'): HUD menus disabled by config or player preference\n",
                               idx, pMenu->Title().c_str());
            }
            return;
        }

        hudmenu::Open(pOwner, player, pMenu);
    }

    void HudManager::ShowTimer(CPlayerSlot slot, const char* pszTag, const char* pszTime, const char* pszSub, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Timers))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_timer_tag", kText, Safe(pszTag), player);
        layout->SetDialogVariableString("hud_timer_num", kText, Safe(pszTime), player);
        layout->SetDialogVariableString("hud_timer_sub", kText, Safe(pszSub), player);
        layout->SetHasClass("hud_timer", "has-tag", pszTag && *pszTag, player);
        layout->SetHasClass("hud_timer", "has-sub", pszSub && *pszSub, player);
        SetVariant(layout, player, "hud_timer", kColorClass, static_cast<int>(HudColor::Count), state->timer.variant, static_cast<int>(eColor));
        layout->SetHasClass("hud_timer", kShow, true, player);
        Restart(layout, player, "hud_timer", "tick-a", "tick-b", state->timerAnim);

        state->timer.shown = true;
        state->timer.expire = -1.0f;
    }

    void HudManager::HideTimer(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->timer.shown)
            return;

        state->timer.shown = false;
        state->timer.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_timer", kShow, false, player);
    }

    void HudManager::ShowCard(CPlayerSlot slot, const char* pszTag, const char* pszTitle, const char* pszSub, HudColor eColor)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Card))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        // A client still loading when the card was last sent never saw it, and
        // only `show` would follow -- an empty box in the default colour. So
        // coming back from hidden sends everything again.
        if (!state->card.shown)
        {
            state->cardKnown = false;
            state->card.variant = -1;
        }

        // Meant to be called every second with the same texts: only what
        // changed goes to the player.
        const char* texts[3] = { Safe(pszTag), Safe(pszTitle), Safe(pszSub) };
        static constexpr const char* kCardLabel[3] = { "hud_card_tag", "hud_card_title", "hud_card_sub" };
        for (int i = 0; i < 3; ++i)
        {
            if (!state->cardKnown || state->cardText[i] != texts[i])
            {
                layout->SetDialogVariableString(kCardLabel[i], kText, texts[i], player);
                if (i != 1)
                    layout->SetHasClass("hud_card", i == 0 ? "has-tag" : "has-sub", *texts[i] != 0, player);
                state->cardText[i] = texts[i];
            }
        }
        state->cardKnown = true;
        SetVariant(layout, player, "hud_card", kColorClass, static_cast<int>(HudColor::Count), state->card.variant, static_cast<int>(eColor));

        if (!state->card.shown)
            layout->SetHasClass("hud_card", kShow, true, player);

        state->card.shown = true;
        state->card.expire = -1.0f;
    }

    void HudManager::HideCard(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->card.shown)
            return;

        state->card.shown = false;
        state->card.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_card", kShow, false, player);
    }

    // ---- ICustomhudManager002 ---------------------------------------------------

    namespace
    {
        const char* Or(const char* s) { return s ? s : ""; }
        bool Has(const char* s) { return s && *s; }

        void Toggle(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel, const char* pszCls, bool bOn, int& iKnown)
        {
            if (iKnown == static_cast<int>(bOn))
                return;
            pLayout->SetHasClass(pszPanel, pszCls, bOn, pPlayer);
            iKnown = bOn;
        }

        constexpr const char* kStatsRowPanel[HudStats::kRows] = {
            "hud_stats_row_0", "hud_stats_row_1", "hud_stats_row_2", "hud_stats_row_3", "hud_stats_row_4",
        };
        constexpr const char* kStatsRowLabel[HudStats::kRows] = {
            "hud_stats_row_0_label", "hud_stats_row_1_label", "hud_stats_row_2_label", "hud_stats_row_3_label", "hud_stats_row_4_label",
        };
        constexpr const char* kStatsRowValue[HudStats::kRows] = {
            "hud_stats_row_0_value", "hud_stats_row_1_value", "hud_stats_row_2_value", "hud_stats_row_3_value", "hud_stats_row_4_value",
        };
    }

    void HudManager::ShowReveal(CPlayerSlot slot, const HudReveal& reveal)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Reveal))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        layout->SetDialogVariableString("hud_reveal_tag", kText, Or(reveal.tag), player);
        layout->SetDialogVariableString("hud_reveal_title", kText, Or(reveal.title), player);
        layout->SetDialogVariableString("hud_reveal_sub", kText, Or(reveal.sub), player);
        layout->SetDialogVariableString("hud_reveal_info", kText, Or(reveal.info), player);
        layout->SetDialogVariableString("hud_reveal_extra_label", kText, Or(reveal.extraLabel), player);
        layout->SetDialogVariableString("hud_reveal_extra", kText, Or(reveal.extra), player);
        layout->SetHasClass("hud_reveal", "has-tag", Has(reveal.tag), player);
        layout->SetHasClass("hud_reveal", "has-sub", Has(reveal.sub), player);
        layout->SetHasClass("hud_reveal", "has-info", Has(reveal.info), player);
        layout->SetHasClass("hud_reveal", "has-extra", Has(reveal.extra), player);
        SetVariant(layout, player, "hud_reveal", kColorClass, static_cast<int>(HudColor::Count), state->reveal.variant, static_cast<int>(reveal.color));
        layout->SetHasClass("hud_reveal", kShow, true, player);
        Restart(layout, player, "hud_reveal", "in-a", "in-b", state->revealAnim);

        state->reveal.shown = true;
        state->reveal.expire = ExpireAt(reveal.seconds);
    }

    void HudManager::HideReveal(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->reveal.shown)
            return;

        state->reveal.shown = false;
        state->reveal.expire = -1.0f;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_reveal", kShow, false, player);
    }

    void HudManager::ShowStats(CPlayerSlot slot, const HudStats& stats)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Stats))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        StatsState& s = state->stats;
        if (!s.shown)
            s = StatsState{};
        int t = 0;
        const auto text = [&](const char* pszId, const char* pszValue)
        {
            const char* v = Or(pszValue);
            if (!s.textKnown[t] || s.text[t] != v)
            {
                layout->SetDialogVariableString(pszId, kText, v, player);
                s.text[t] = v;
                s.textKnown[t] = true;
            }
            ++t;
        };

        text("hud_stats_title", stats.title);
        SetVariant(layout, player, "hud_stats", kColorClass, static_cast<int>(HudColor::Count), s.titleVariant, static_cast<int>(stats.color));

        for (int i = 0; i < HudStats::kRows; ++i)
        {
            const HudStatRow& row = stats.rows[i];
            text(kStatsRowLabel[i], row.label);
            text(kStatsRowValue[i], row.value);
            SetVariant(layout, player, kStatsRowPanel[i], kColorClass, static_cast<int>(HudColor::Count), s.rowVariant[i], static_cast<int>(row.color));
            Toggle(layout, player, kStatsRowPanel[i], kShow, Has(row.label), s.rowShown[i]);
        }

        const bool bar = stats.bar >= 0.0f;
        if (bar)
        {
            SetVariant(layout, player, "hud_stats_bar", kBarClass, kBarSteps + 1, s.barStep, BarStep(stats.bar));
            SetVariant(layout, player, "hud_stats_barwrap", kColorClass, static_cast<int>(HudColor::Count), s.barVariant, static_cast<int>(stats.barColor));
        }
        Toggle(layout, player, "hud_stats_barwrap", kShow, bar, s.barShown);

        const bool left = Has(stats.footLeftLabel), right = Has(stats.footRightLabel);
        text("hud_stats_foot_l_label", stats.footLeftLabel);
        text("hud_stats_foot_l_value", stats.footLeftValue);
        text("hud_stats_foot_r_label", stats.footRightLabel);
        text("hud_stats_foot_r_value", stats.footRightValue);
        SetVariant(layout, player, "hud_stats_foot_l", kColorClass, static_cast<int>(HudColor::Count), s.footSideVariant[0], static_cast<int>(stats.footLeftColor));
        SetVariant(layout, player, "hud_stats_foot_r", kColorClass, static_cast<int>(HudColor::Count), s.footSideVariant[1], static_cast<int>(stats.footRightColor));
        Toggle(layout, player, "hud_stats_foot_l", kShow, left, s.footSideShown[0]);
        Toggle(layout, player, "hud_stats_foot_r", kShow, right, s.footSideShown[1]);
        Toggle(layout, player, "hud_stats_foot", kShow, left || right, s.footShown);

        if (!s.shown)
        {
            layout->SetHasClass("hud_stats", kShow, true, player);
            s.shown = true;
        }
    }

    void HudManager::HideStats(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->stats.shown)
            return;

        state->stats.shown = false;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_stats", kShow, false, player);
    }

    // ---- ICustomhudManager003 ---------------------------------------------------

    namespace
    {
        constexpr const char* kTrackerRow[HudTracker::kRows] = { "hud_tracker_row_0", "hud_tracker_row_1", "hud_tracker_row_2", "hud_tracker_row_3" };
        constexpr const char* kTrackerRowTitle[HudTracker::kRows] = { "hud_tracker_row_0_title", "hud_tracker_row_1_title", "hud_tracker_row_2_title", "hud_tracker_row_3_title" };
        constexpr const char* kTrackerRowSub[HudTracker::kRows] = { "hud_tracker_row_0_sub", "hud_tracker_row_1_sub", "hud_tracker_row_2_sub", "hud_tracker_row_3_sub" };
        constexpr const char* kTrackerRowValue[HudTracker::kRows] = { "hud_tracker_row_0_value", "hud_tracker_row_1_value", "hud_tracker_row_2_value", "hud_tracker_row_3_value" };
        constexpr const char* kTrackerRowBar[HudTracker::kRows] = { "hud_tracker_row_0_bar", "hud_tracker_row_1_bar", "hud_tracker_row_2_bar", "hud_tracker_row_3_bar" };
    }

    void HudManager::ShowTracker(CPlayerSlot slot, const HudTracker& tracker)
    {
        if (!IsCategoryEnabledFor(slot, HudCategory::Tracker))
            return;

        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        CCSCustomHudLayout* layout = TextLayout();
        if (!state || !layout)
            return;

        TrackerState& s = state->tracker;
        if (!s.shown)
            s = TrackerState{};
        int t = 0;
        const auto text = [&](const char* pszId, const char* pszValue)
        {
            const char* v = pszValue ? pszValue : "";
            if (!s.textKnown[t] || s.text[t] != v)
            {
                layout->SetDialogVariableString(pszId, kText, v, player);
                s.text[t] = v;
                s.textKnown[t] = true;
            }
            ++t;
        };
        const auto toggle = [&](const char* pszPanel, const char* pszCls, bool bOn, int& iKnown)
        {
            if (iKnown == static_cast<int>(bOn))
                return;
            layout->SetHasClass(pszPanel, pszCls, bOn, player);
            iKnown = bOn;
        };
        const auto has = [](const char* s) { return s && *s; };

        text("hud_tracker_title", tracker.title);
        text("hud_tracker_tag", tracker.tag);
        text("hud_tracker_footer", tracker.footer);
        toggle("hud_tracker", "has-tag", has(tracker.tag), s.hasTag);
        toggle("hud_tracker", "has-footer", has(tracker.footer), s.hasFooter);
        SetVariant(layout, player, "hud_tracker", kColorClass, static_cast<int>(HudColor::Count), s.variant, static_cast<int>(tracker.color));

        for (int i = 0; i < HudTracker::kRows; ++i)
        {
            const HudTrackerRow& row = tracker.rows[i];
            text(kTrackerRowTitle[i], row.title);
            text(kTrackerRowSub[i], row.sub);
            text(kTrackerRowValue[i], row.value);
            toggle(kTrackerRow[i], "has-sub", has(row.sub), s.rowHasSub[i]);
            toggle(kTrackerRow[i], "done", row.done, s.rowDone[i]);

            const bool bar = row.progress >= 0.0f;
            if (bar)
                SetVariant(layout, player, kTrackerRowBar[i], kBarClass, kBarSteps + 1, s.rowBar[i], BarStep(row.progress));
            toggle(kTrackerRow[i], "has-bar", bar, s.rowHasBar[i]);
            toggle(kTrackerRow[i], kShow, has(row.title), s.rowShown[i]);
        }

        if (!s.shown)
        {
            layout->SetHasClass("hud_tracker", kShow, true, player);
            s.shown = true;
        }
    }

    void HudManager::HideTracker(CPlayerSlot slot)
    {
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player)
            return;

        PlayerState* state = StateOf(player);
        if (!state || !state->tracker.shown)
            return;

        state->tracker.shown = false;

        if (CCSCustomHudLayout* layout = m_text.handle.Get())
            layout->SetHasClass("hud_tracker", kShow, false, player);
    }

    // ---- plugin ----------------------------------------------------------------

    void HudManager::Tick()
    {
        if (g_pSource2ModEntities && g_pSource2ModEntities->GetGameRules())
        {
            if (!m_bFrameTicked)
            {
                if (++m_nMapFrames >= 2)
                    m_bFrameTicked = true;
            }

            // Pre-spawn both layouts once the map is settled so clients already
            // have s2t_hud and s2t_menu replicated before the first menu open.
            if (m_bFrameTicked)
            {
                if (!m_text.handle.Get())
                    Ensure(m_text);
                if (!m_menu.handle.Get())
                    Ensure(m_menu);
                if (!m_bLoggedMapStart)
                {
                    m_bLoggedMapStart = true;
                    m_flMapStartTime = Now();
                    if (m_cfg.builtInActivityFeed && g_pSource2ModMaps)
                    {
                        const char* mapName = g_pSource2ModMaps->GetCurrentMap();
                        if (mapName && *mapName)
                        {
                            char msg[128];
                            g_pSource2ModAPI->Format(msg, sizeof(msg), "Map loaded: %s", mapName);
                            LogActivityEvent(HudToastStyle::Info, msg);
                        }
                    }
                }
            }
        }

        if (!m_text.handle.Get())
            return;

        const float now = Now();
        if (now >= m_flNextBuiltInUpdate)
        {
            m_flNextBuiltInUpdate = now + m_cfg.updateInterval;
            UpdateBuiltInWidgets(now);
        }

        for (int slot = 0; slot < kMaxPlayers; ++slot)
        {
            PlayerState& state = m_players[slot];
            CCSPlayerController* player = nullptr;

            const auto due = [now](const Timed& t) { return t.shown && t.expire >= 0.0f && now >= t.expire; };
            const auto controller = [&]() -> CCSPlayerController*
            {
                if (!player)
                    player = CBasePlayerController::FromSlot(slot);
                return player;
            };

            for (int i = 0; i < static_cast<int>(HudSlot::Count); ++i)
            {
                if (!due(state.slots[i]))
                    continue;

                if (controller())
                    HideText(CPlayerSlot(slot), static_cast<HudSlot>(i));
                else
                    state.slots[i] = SlotState{};
            }

            for (int i = 0; i < kToasts; ++i)
            {
                Card& card = state.toasts[i];
                if (!due(card))
                    continue;

                if (CCSCustomHudLayout* layout = controller() ? m_text.handle.Get() : nullptr)
                    layout->SetHasClass(kToastPanel[i], kShow, false, player);
                card.shown = false;
                card.expire = -1.0f;
            }

            for (int i = 0; i < kFeedRows; ++i)
            {
                Card& row = state.feed[i];
                if (!due(row))
                    continue;

                if (CCSCustomHudLayout* layout = controller() ? m_text.handle.Get() : nullptr)
                    layout->SetHasClass(kFeedPanel[i], kShow, false, player);
                row.shown = false;
                row.expire = -1.0f;
            }

            if (due(state.announce))
                controller() ? HideAnnounce(CPlayerSlot(slot)) : (void)(state.announce = Timed{});
            if (due(state.countdown))
                controller() ? HideCountdown(CPlayerSlot(slot)) : (void)(state.countdown = Timed{});
            if (due(state.overlay))
                controller() ? HideOverlay(CPlayerSlot(slot)) : (void)(state.overlay = Timed{});
            if (due(state.reveal))
                controller() ? HideReveal(CPlayerSlot(slot)) : (void)(state.reveal = Timed{});

            if (due(state.hit))
            {
                if (CCSCustomHudLayout* layout = controller() ? m_text.handle.Get() : nullptr)
                {
                    layout->SetHasClass("hud_hitmarker", kShow, false, player);
                    if (state.damageShown)
                        layout->SetHasClass("hud_damage", kShow, false, player);
                }
                state.hit.shown = false;
                state.hit.expire = -1.0f;
                state.damageShown = false;
            }
        }
    }

        // ---- Config, toggles, diagnostics, built-in widgets & !hud menu ---------

    namespace
    {
        std::unique_ptr<HudMenu> s_controlMenus[HudManager::kMaxPlayers];

        void ToLower(const char* pszSrc, char* pszDst, size_t uMax)
        {
            size_t i = 0;
            for (; pszSrc && pszSrc[i] && i + 1 < uMax; ++i)
                pszDst[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(pszSrc[i])));
            pszDst[i] = '\0';
        }

        const char* OnOff(bool b) { return b ? "ON" : "OFF"; }
        const char* OnOffMark(bool b) { return b ? "\xe2\x9c\x93" : "\xe2\x9c\x95"; }
    }

    const char* HudManager::CategoryName(HudCategory cat)
    {
        switch (cat)
        {
        case HudCategory::All: return "all";
        case HudCategory::Menus: return "menus";
        case HudCategory::Widgets: return "widgets";
        case HudCategory::Toasts: return "toasts";
        case HudCategory::Announce: return "announce";
        case HudCategory::Timers: return "timers";
        case HudCategory::Overlays: return "overlays";
        case HudCategory::Chips: return "chips";
        case HudCategory::Feed: return "feed";
        case HudCategory::Stats: return "stats";
        case HudCategory::Tracker: return "tracker";
        case HudCategory::Card: return "card";
        case HudCategory::Reveal: return "reveal";
        case HudCategory::Hit: return "hit";
        case HudCategory::Text: return "text";
        case HudCategory::ServerStats: return "serverstats";
        case HudCategory::ServerCard: return "servercard";
        case HudCategory::ActivityFeed: return "activityfeed";
        default: return "unknown";
        }
    }

    bool HudManager::ParseCategory(const char* pszName, HudCategory& out)
    {
        if (!pszName || !*pszName)
            return false;
        char lower[32];
        ToLower(pszName, lower, sizeof(lower));
        for (int i = 0; i < static_cast<int>(HudCategory::Count); ++i)
        {
            const HudCategory c = static_cast<HudCategory>(i);
            if (!std::strcmp(lower, CategoryName(c)))
            {
                out = c;
                return true;
            }
        }
        return false;
    }

    bool HudManager::GetGlobalCategory(HudCategory cat) const
    {
        switch (cat)
        {
        case HudCategory::All: return m_cfg.enabled;
        case HudCategory::Menus: return m_cfg.menusEnabled;
        case HudCategory::Widgets: return m_cfg.widgetsEnabled;
        case HudCategory::Toasts: return m_cfg.toasts;
        case HudCategory::Announce: return m_cfg.announce;
        case HudCategory::Timers: return m_cfg.timers;
        case HudCategory::Overlays: return m_cfg.overlays;
        case HudCategory::Chips: return m_cfg.chips;
        case HudCategory::Feed: return m_cfg.feed;
        case HudCategory::Stats: return m_cfg.stats;
        case HudCategory::Tracker: return m_cfg.tracker;
        case HudCategory::Card: return m_cfg.card;
        case HudCategory::Reveal: return m_cfg.reveal;
        case HudCategory::Hit: return m_cfg.hit;
        case HudCategory::Text: return m_cfg.text;
        case HudCategory::ServerStats: return m_cfg.builtInServerStats;
        case HudCategory::ServerCard: return m_cfg.builtInServerCard;
        case HudCategory::ActivityFeed: return m_cfg.builtInActivityFeed;
        default: return false;
        }
    }

    void HudManager::ApplyCategoryVisibility(CPlayerSlot slot, HudCategory cat, bool bVisible)
    {
        if (bVisible)
            return;

        switch (cat)
        {
        case HudCategory::All:
        case HudCategory::Widgets:
            HideAll(slot);
            break;
        case HudCategory::Toasts: ClearToasts(slot); break;
        case HudCategory::Announce: HideAnnounce(slot); break;
        case HudCategory::Timers:
            HideTimer(slot);
            HideCountdown(slot);
            break;
        case HudCategory::Overlays: HideOverlay(slot); break;
        case HudCategory::Chips: HideStatus(slot, -1); break;
        case HudCategory::Feed:
        case HudCategory::ActivityFeed:
            ClearFeed(slot);
            break;
        case HudCategory::Stats:
        case HudCategory::ServerStats:
            HideStats(slot);
            break;
        case HudCategory::Tracker: HideTracker(slot); break;
        case HudCategory::Card:
        case HudCategory::ServerCard:
            HideCard(slot);
            break;
        case HudCategory::Reveal: HideReveal(slot); break;
        case HudCategory::Text:
            for (int i = 0; i < static_cast<int>(HudSlot::Count); ++i)
                HideText(slot, static_cast<HudSlot>(i));
            HidePrompt(slot);
            HideProgress(slot);
            break;
        default:
            break;
        }
    }

    bool HudManager::SetGlobalCategory(HudCategory cat, bool bEnabled)
    {
        switch (cat)
        {
        case HudCategory::All: m_cfg.enabled = bEnabled; break;
        case HudCategory::Menus: m_cfg.menusEnabled = bEnabled; break;
        case HudCategory::Widgets: m_cfg.widgetsEnabled = bEnabled; break;
        case HudCategory::Toasts: m_cfg.toasts = bEnabled; break;
        case HudCategory::Announce: m_cfg.announce = bEnabled; break;
        case HudCategory::Timers: m_cfg.timers = bEnabled; break;
        case HudCategory::Overlays: m_cfg.overlays = bEnabled; break;
        case HudCategory::Chips: m_cfg.chips = bEnabled; break;
        case HudCategory::Feed: m_cfg.feed = bEnabled; break;
        case HudCategory::Stats: m_cfg.stats = bEnabled; break;
        case HudCategory::Tracker: m_cfg.tracker = bEnabled; break;
        case HudCategory::Card: m_cfg.card = bEnabled; break;
        case HudCategory::Reveal: m_cfg.reveal = bEnabled; break;
        case HudCategory::Hit: m_cfg.hit = bEnabled; break;
        case HudCategory::Text: m_cfg.text = bEnabled; break;
        case HudCategory::ServerStats: m_cfg.builtInServerStats = bEnabled; break;
        case HudCategory::ServerCard: m_cfg.builtInServerCard = bEnabled; break;
        case HudCategory::ActivityFeed: m_cfg.builtInActivityFeed = bEnabled; break;
        default: return false;
        }

        if (!bEnabled)
        {
            if (cat == HudCategory::Menus || cat == HudCategory::All)
                hudmenu::CloseAll();
            for (int i = 0; i < kMaxPlayers; ++i)
                ApplyCategoryVisibility(CPlayerSlot(i), cat, false);
        }
        return true;
    }

    void HudManager::ApplyConfig(const HudConfig& cfg)
    {
        m_cfg = cfg;
        for (int i = 0; i < kMaxPlayers; ++i)
        {
            if (!m_prefs[i].initialized)
            {
                m_prefs[i].showServerStats = cfg.builtInServerStats;
                m_prefs[i].showServerCard = cfg.builtInServerCard;
                m_prefs[i].showActivityFeed = cfg.builtInActivityFeed;
            }
            if (!cfg.enabled || !cfg.widgetsEnabled)
                HideAll(CPlayerSlot(i));
            else
            {
                if (!cfg.builtInServerStats && !m_prefs[i].showServerStats) HideStats(CPlayerSlot(i));
                if (!cfg.builtInServerCard && !m_prefs[i].showServerCard) HideCard(CPlayerSlot(i));
            }
        }
        if (!cfg.enabled || !cfg.menusEnabled)
            hudmenu::CloseAll();
    }

    void HudManager::EnsurePrefs(int iSlot)
    {
        if (iSlot < 0 || iSlot >= kMaxPlayers)
            return;
        if (!m_prefs[iSlot].initialized)
        {
            m_prefs[iSlot] = HudPrefs{};
            m_prefs[iSlot].showServerStats = m_cfg.builtInServerStats;
            m_prefs[iSlot].showServerCard = m_cfg.builtInServerCard;
            m_prefs[iSlot].showActivityFeed = m_cfg.builtInActivityFeed;
            m_prefs[iSlot].initialized = true;
        }
    }

    bool HudManager::IsCategoryEnabledFor(CPlayerSlot slot, HudCategory cat) const
    {
        if (!m_cfg.enabled)
            return false;

        if (cat == HudCategory::All)
            return true;

        const int idx = slot.Get();
        const HudPrefs* p = (idx >= 0 && idx < kMaxPlayers && m_prefs[idx].initialized) ? &m_prefs[idx] : nullptr;

        if (cat == HudCategory::Menus)
            return m_cfg.menusEnabled && (!p || p->menus);

        if (!m_cfg.widgetsEnabled || (p && !p->widgets))
            return false;

        switch (cat)
        {
        case HudCategory::Widgets: return true;
        case HudCategory::Toasts: return m_cfg.toasts && (!p || p->toasts);
        case HudCategory::Announce: return m_cfg.announce && (!p || p->announce);
        case HudCategory::Timers: return m_cfg.timers && (!p || p->timers);
        case HudCategory::Overlays: return m_cfg.overlays;
        case HudCategory::Chips: return m_cfg.chips && (!p || p->chips);
        case HudCategory::Feed: return m_cfg.feed && (!p || p->feed);
        case HudCategory::Stats: return m_cfg.stats && (!p || p->stats);
        case HudCategory::Tracker: return m_cfg.tracker && (!p || p->tracker);
        case HudCategory::Card: return m_cfg.card;
        case HudCategory::Reveal: return m_cfg.reveal;
        case HudCategory::Hit: return m_cfg.hit;
        case HudCategory::Text: return m_cfg.text;
        case HudCategory::ServerStats: return m_cfg.stats && m_cfg.builtInServerStats && (!p || p->showServerStats);
        case HudCategory::ServerCard: return m_cfg.card && m_cfg.builtInServerCard && (!p || p->showServerCard);
        case HudCategory::ActivityFeed: return m_cfg.feed && m_cfg.builtInActivityFeed && (!p || p->showActivityFeed);
        default: return true;
        }
    }

    bool HudManager::TogglePlayerBuiltIn(CPlayerSlot slot, HudCategory cat, bool& outNow)
    {
        const int idx = slot.Get();
        if (!slot.IsValid() || idx < 0 || idx >= kMaxPlayers)
            return false;
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player || player->IsBot())
            return false;

        EnsurePrefs(idx);
        HudPrefs& p = m_prefs[idx];

        switch (cat)
        {
        case HudCategory::ServerStats:
            p.showServerStats = !p.showServerStats;
            outNow = p.showServerStats;
            if (!outNow) HideStats(slot);
            break;
        case HudCategory::ServerCard:
            p.showServerCard = !p.showServerCard;
            outNow = p.showServerCard;
            if (!outNow) HideCard(slot);
            break;
        case HudCategory::ActivityFeed:
            p.showActivityFeed = !p.showActivityFeed;
            outNow = p.showActivityFeed;
            if (!outNow) ClearFeed(slot);
            break;
        default:
            return false;
        }
        return true;
    }

    void HudManager::LogActivityEvent(HudToastStyle eStyle, const char* pszText)
    {
        if (!m_cfg.enabled || !m_cfg.widgetsEnabled || !m_cfg.feed || !m_cfg.builtInActivityFeed || !pszText || !*pszText)
            return;

        const float elapsed = m_flMapStartTime >= 0.0f ? (std::max)(0.0f, Now() - m_flMapStartTime) : 0.0f;
        const int totalSec = static_cast<int>(elapsed);
        char timeBuf[16];
        g_pSource2ModAPI->Format(timeBuf, sizeof(timeBuf), "%02d:%02d", (totalSec / 60) % 100, totalSec % 60);

        for (int i = 0; i < kMaxPlayers; ++i)
        {
            const CPlayerSlot slot(i);
            CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
            if (!player || !player->IsConnected() || player->IsBot())
                continue;
            const HudPrefs* p = m_prefs[i].initialized ? &m_prefs[i] : nullptr;
            if (p && (!p->widgets || !p->feed || !p->showActivityFeed))
                continue;
            AddFeed(slot, eStyle, timeBuf, pszText, 7.0f);
        }
    }

    void HudManager::UpdateBuiltInWidgets(float flNow)
    {
        const bool anyStats = m_cfg.enabled && m_cfg.widgetsEnabled && m_cfg.stats;
        const bool anyCard = m_cfg.enabled && m_cfg.widgetsEnabled && m_cfg.card;
        if (!anyStats && !anyCard)
            return;

        int totalHumans = 0, aliveHumans = 0, ctAlive = 0, tAlive = 0, ctTotal = 0, tTotal = 0;
        for (int i = 0; i < kMaxPlayers; ++i)
        {
            CCSPlayerController* p = CBasePlayerController::FromSlot(CPlayerSlot(i));
            if (!p || !p->IsConnected() || p->IsBot())
                continue;
            ++totalHumans;
            const int team = p->m_iTeamNum();
            const bool alive = p->m_bPawnIsAlive();
            if (alive) ++aliveHumans;
            if (team == 3) { ++ctTotal; if (alive) ++ctAlive; }
            else if (team == 2) { ++tTotal; if (alive) ++tAlive; }
        }

        const char* mapName = (g_pSource2ModMaps && g_pSource2ModMaps->GetCurrentMap() && *g_pSource2ModMaps->GetCurrentMap())
            ? g_pSource2ModMaps->GetCurrentMap()
            : "unknown";
        const int upSec = m_flMapStartTime >= 0.0f ? static_cast<int>((std::max)(0.0f, flNow - m_flMapStartTime)) : 0;
        char uptimeBuf[24], playersBuf[24], ctBuf[16], tBuf[16], cardSub[64];
        g_pSource2ModAPI->Format(uptimeBuf, sizeof(uptimeBuf), "%02d:%02d", (upSec / 60) % 1000, upSec % 60);
        g_pSource2ModAPI->Format(playersBuf, sizeof(playersBuf), "%d / %d", aliveHumans, totalHumans);
        g_pSource2ModAPI->Format(ctBuf, sizeof(ctBuf), "%d/%d", ctAlive, ctTotal);
        g_pSource2ModAPI->Format(tBuf, sizeof(tBuf), "%d/%d", tAlive, tTotal);
        g_pSource2ModAPI->Format(cardSub, sizeof(cardSub), "ONLINE: %d  |  %s", totalHumans, uptimeBuf);

        for (int i = 0; i < kMaxPlayers; ++i)
        {
            const CPlayerSlot slot(i);
            CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
            if (!player || !player->IsConnected() || player->IsBot())
                continue;

            const HudPrefs& pref = m_prefs[i];
            const bool wantStats = anyStats && (pref.initialized ? (pref.widgets && pref.stats && pref.showServerStats) : m_cfg.builtInServerStats);
            const bool wantCard = anyCard && (pref.initialized ? (pref.widgets && pref.showServerCard) : m_cfg.builtInServerCard);

            if (wantStats)
            {
                HudStats stats;
                stats.title = "SERVER STATUS";
                stats.color = HudColor::Gold;
                stats.rows[0] = { "MAP", mapName, HudColor::White };
                stats.rows[1] = { "ALIVE", playersBuf, HudColor::Green };
                stats.rows[2] = { "TIME", uptimeBuf, HudColor::Cyan };
                stats.bar = totalHumans > 0 ? static_cast<float>(aliveHumans) / static_cast<float>(totalHumans) : 0.0f;
                stats.barColor = HudColor::Gold;
                stats.footLeftLabel = "CT";
                stats.footLeftValue = ctBuf;
                stats.footLeftColor = HudColor::Blue;
                stats.footRightLabel = "T";
                stats.footRightValue = tBuf;
                stats.footRightColor = HudColor::Orange;
                ShowStats(slot, stats);
            }

            if (wantCard)
            {
                ShowCard(slot, "LIVE MAP", mapName, cardSub, HudColor::Gold);
            }
        }
    }

    void HudManager::OpenControlMenu(ISource2ModPlugin* pOwner, CPlayerSlot slot)
    {
        const int idx = slot.Get();
        if (!slot.IsValid() || idx < 0 || idx >= kMaxPlayers)
            return;
        CCSPlayerController* player = CBasePlayerController::FromSlot(slot);
        if (!player || !player->IsConnected() || player->IsBot())
            return;

        EnsurePrefs(idx);
        HudPrefs& pref = m_prefs[idx];

        auto menu = std::make_unique<HudMenu>("HUD SETTINGS");
        menu->Position = HudMenuPosition::Right;
        menu->DimBackground = false;
        menu->CaptureInput = false;
        menu->CaptureWhenDead = true;
        menu->PrevText = "Prev";
        menu->NextText = "Next";
        menu->CloseText = "Close";

        auto addToggle = [&](const char* label, bool* field, HudCategory cat)
        {
            const std::string text = std::string(label) + "\n" + OnOffMark(*field);
            menu->AddMenuOption(text, [this, idx, field, cat](CCSPlayerController* p, ChatMenuOption& opt)
            {
                *field = !*field;
                if (!*field)
                    ApplyCategoryVisibility(CPlayerSlot(idx), cat, false);
                std::string updated = opt.Text;
                const size_t nl = updated.find('\n');
                if (nl != std::string::npos)
                    updated = updated.substr(0, nl);
                opt.Text = updated + "\n" + OnOffMark(*field);
                (void)p;
            });
        };

        addToggle("HUD Widgets", &pref.widgets, HudCategory::Widgets);
        addToggle("HUD Menus", &pref.menus, HudCategory::Menus);
        addToggle("Toasts", &pref.toasts, HudCategory::Toasts);
        addToggle("Timers & Countdown", &pref.timers, HudCategory::Timers);
        addToggle("Status Chips", &pref.chips, HudCategory::Chips);
        addToggle("Announcements", &pref.announce, HudCategory::Announce);
        addToggle("Server Stats Widget", &pref.showServerStats, HudCategory::ServerStats);
        addToggle("Map Corner Card", &pref.showServerCard, HudCategory::ServerCard);
        addToggle("Activity Feed", &pref.showActivityFeed, HudCategory::ActivityFeed);
        menu->AddMenuOption("Hide All Now\nCLEAR", [this, idx](CCSPlayerController*, ChatMenuOption&)
        {
            HideAll(CPlayerSlot(idx));
        });

        s_controlMenus[idx] = std::move(menu);
        // Bypass HudManager::OpenMenu menu-pref gate so players can always re-enable HUD menus!
        hudmenu::Open(pOwner ? pOwner : &g_Plugin, player, s_controlMenus[idx].get());
    }

    void HudManager::DumpDiagnostics(char* pszBuf, size_t uMaxlen) const
    {
        if (!pszBuf || uMaxlen == 0)
            return;
        g_pSource2ModAPI->Format(
            pszBuf, uMaxlen,
            "[CustomHud] enabled=%s menus=%s widgets=%s | s2t_hud=%s(fails=%d) s2t_menu=%s(fails=%d) | frameTicked=%d | builtIn(stats=%s,card=%s,feed=%s) | status=%s",
            OnOff(m_cfg.enabled), OnOff(m_cfg.menusEnabled), OnOff(m_cfg.widgetsEnabled),
            m_text.handle.Get() ? "OK" : "NONE", m_text.failCount,
            m_menu.handle.Get() ? "OK" : "NONE", m_menu.failCount,
            m_bFrameTicked ? 1 : 0,
            OnOff(m_cfg.builtInServerStats), OnOff(m_cfg.builtInServerCard), OnOff(m_cfg.builtInActivityFeed),
            UnavailableReason());
    }

    void HudManager::OnClientPutInServer(CPlayerSlot slot, const char* pszName)
    {
        const int idx = slot.Get();
        if (idx < 0 || idx >= kMaxPlayers)
            return;
        EnsurePrefs(idx);
        if (pszName && *pszName)
        {
            char msg[128];
            g_pSource2ModAPI->Format(msg, sizeof(msg), "%s joined", pszName);
            LogActivityEvent(HudToastStyle::Success, msg);
        }
    }

    void HudManager::OnClientDisconnect(CPlayerSlot slot)
    {
        const int index = slot.Get();
        if (index < 0 || index >= kMaxPlayers)
            return;

        if (CCSPlayerController* p = CBasePlayerController::FromSlot(slot))
        {
            if (!p->IsBot())
            {
                const char* name = p->GetPlayerName();
                if (name && *name)
                {
                    char msg[128];
                    g_pSource2ModAPI->Format(msg, sizeof(msg), "%s left", name);
                    LogActivityEvent(HudToastStyle::Neutral, msg);
                }
            }
        }

        // The controller is still there on the disconnect callback, so the
        // entity's per-slot state can be cleared for the next occupant.
        HideAll(slot);
        s_controlMenus[index].reset();
        m_prefs[index] = HudPrefs{};
        ResetState(m_players[index]);
    }

    void HudManager::Shutdown()
    {
        for (auto& m : s_controlMenus)
            m.reset();

        if (m_text.handle.Get())
        {
            for (int slot = 0; slot < kMaxPlayers; ++slot)
                HideAll(CPlayerSlot(slot));
        }

        if (CCSCustomHudLayout* menu = m_menu.handle.Get())
        {
            for (int slot = 0; slot < kMaxPlayers; ++slot)
            {
                if (CCSPlayerController* player = CBasePlayerController::FromSlot(slot))
                {
                    menu->SetHasClass("menu_root", kShow, false, player);
                    menu->SetHasClass("menu_dim", kShow, false, player);
                    menu->SetInputCaptureEnabled(false, player);
                }
            }
            if (g_pSource2ModCustomHud)
                menu->UnhookClicks();
            menu->Remove();
        }

        if (CCSCustomHudLayout* text = m_text.handle.Get())
            text->Remove();

        Clear();
    }

    void HudManager::Clear()
    {
        for (auto& m : s_controlMenus)
            m.reset();

        m_bFrameTicked = false;
        m_nMapFrames = 0;
        m_flLastOpenErrLog = -10.0f;
        m_flNextBuiltInUpdate = 0.0f;
        m_flMapStartTime = -1.0f;
        m_bLoggedMapStart = false;

        m_text.handle = nullptr;
        m_text.nextRetryAt = 0.0f;
        m_text.createdAt = -1.0f;
        m_text.failCount = 0;
        m_text.loggedFailure = false;

        m_menu.handle = nullptr;
        m_menu.nextRetryAt = 0.0f;
        m_menu.createdAt = -1.0f;
        m_menu.failCount = 0;
        m_menu.loggedFailure = false;

        for (PlayerState& state : m_players)
            ResetState(state);
    }
}
