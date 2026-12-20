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
#pragma once
#include "customhudmanager/ICustomhudManager.h"

#include <ehandle.h>
#include <playerslot.h>

#include <cstdint>
#include <functional>
#include <string>

class CCSCustomHudLayout;
class CCSPlayerController;

namespace hud
{
    enum class HudCategory : int
    {
        All = 0,
        Menus,
        Widgets,
        Toasts,
        Announce,
        Timers,
        Overlays,
        Chips,
        Feed,
        Stats,
        Tracker,
        Card,
        Reveal,
        Hit,
        Text,
        ServerStats,
        ServerCard,
        ActivityFeed,

        Count
    };

    struct HudConfig
    {
        bool enabled = true;
        bool menusEnabled = true;
        bool widgetsEnabled = true;
        bool toasts = true;
        bool announce = true;
        bool timers = true;
        bool overlays = true;
        bool chips = true;
        bool feed = true;
        bool stats = true;
        bool tracker = true;
        bool card = true;
        bool reveal = true;
        bool hit = true;
        bool text = true;
        bool builtInServerStats = false;
        bool builtInServerCard = false;
        bool builtInActivityFeed = true;
        float updateInterval = 1.0f;
    };

    struct HudPrefs
    {
        bool widgets = true;
        bool menus = true;
        bool toasts = true;
        bool timers = true;
        bool chips = true;
        bool stats = true;
        bool tracker = true;
        bool announce = true;
        bool feed = true;
        bool showServerStats = false;
        bool showServerCard = false;
        bool showActivityFeed = true;
        bool initialized = false;
    };

    /// One custom_hud_layout the plugin owns: created once a map is active,
    /// gone with the map, and retried with backoff after transient failures.
    struct OwnedLayout
    {
        std::string name;
        const char* targetName = nullptr;
        CHandle<CCSCustomHudLayout> handle;
        float nextRetryAt = 0.0f;
        float createdAt = -1.0f;
        int failCount = 0;
        bool loggedFailure = false;
        /// Runs right after a fresh entity spawned.
        std::function<void(CCSCustomHudLayout*)> onCreated;
    };

    class HudManager final : public ICustomhudManager
    {
    public:
        static constexpr int kMaxPlayers = 64;
        static constexpr int kBarSteps = 20;
        static constexpr int kToasts = 4;
        static constexpr int kChips = 4;
        static constexpr int kFeedRows = 5;
        /// How long the hit flash and its number stay.
        static constexpr float kHitSeconds = 0.9f;

        // ICustomhudManager
        bool IsAvailable() override;
        void ShowText(CPlayerSlot slot, HudSlot eHudSlot, const char* pszText, float flSeconds, HudTextStyle style) override;
        void HideText(CPlayerSlot slot, HudSlot eHudSlot) override;
        void ShowPrompt(CPlayerSlot slot, const char* pszKey, const char* pszText, float flProgress) override;
        void HidePrompt(CPlayerSlot slot) override;
        void HideAll(CPlayerSlot slot) override;
        const char* LayoutName() override;

        // ICustomhudManager002
        void ShowToast(CPlayerSlot slot, HudToastStyle eStyle, const char* pszTitle, const char* pszText, float flSeconds) override;
        void ClearToasts(CPlayerSlot slot) override;
        void ShowAnnounce(CPlayerSlot slot, const char* pszTitle, const char* pszSubtitle, float flSeconds, HudColor eColor) override;
        void HideAnnounce(CPlayerSlot slot) override;
        void ShowCountdown(CPlayerSlot slot, const char* pszText, float flSeconds, HudColor eColor) override;
        void HideCountdown(CPlayerSlot slot) override;
        void ShowStatus(CPlayerSlot slot, int iChip, const char* pszLabel, const char* pszValue, HudColor eColor) override;
        void HideStatus(CPlayerSlot slot, int iChip) override;
        void ShowProgress(CPlayerSlot slot, const char* pszLabel, const char* pszValue, float flProgress, HudColor eColor) override;
        void HideProgress(CPlayerSlot slot) override;
        void ShowHit(CPlayerSlot slot, int iDamage, bool bHeadshot, bool bKill) override;
        void AddFeed(CPlayerSlot slot, HudToastStyle eStyle, const char* pszTime, const char* pszText, float flSeconds) override;
        void ClearFeed(CPlayerSlot slot) override;
        void ShowOverlay(CPlayerSlot slot, HudOverlay eOverlay, const char* pszText, float flSeconds) override;
        void HideOverlay(CPlayerSlot slot) override;

        // ICustomhudManager004
        void OpenMenu(ISource2ModPlugin* pOwner, CPlayerSlot slot, HudMenu* pMenu) override;
        void ShowTimer(CPlayerSlot slot, const char* pszTag, const char* pszTime, const char* pszSub, HudColor eColor) override;
        void HideTimer(CPlayerSlot slot) override;
        void ShowCard(CPlayerSlot slot, const char* pszTag, const char* pszTitle, const char* pszSub, HudColor eColor) override;
        void HideCard(CPlayerSlot slot) override;

        // ICustomhudManager002
        void ShowReveal(CPlayerSlot slot, const HudReveal& reveal) override;
        void HideReveal(CPlayerSlot slot) override;
        void ShowStats(CPlayerSlot slot, const HudStats& stats) override;
        void HideStats(CPlayerSlot slot) override;

        // ICustomhudManager003
        void ShowTracker(CPlayerSlot slot, const HudTracker& tracker) override;
        void HideTracker(CPlayerSlot slot) override;

        // plugin
        void Init(bool bLate = false, bool bGameFrameHooked = true);

        /// The text layout, spawned if it can be; null without a map or after
        /// a failed spawn.
        CCSCustomHudLayout* TextLayout();

        /// The menu layout ("s2t_menu"), same rules. Clicks on it go to
        /// hudmenu::OnLayoutClick.
        CCSCustomHudLayout* MenuLayout();

        /// The menu layout only if it already exists -- for closing.
        CCSCustomHudLayout* MenuLayoutIfAny();

        /// Engine curtime when the current menu layout entity was spawned, or < 0.
        float MenuLayoutCreatedAt() const { return m_menu.createdAt; }

        /// Explains briefly why layouts are currently unavailable (for diagnostics).
        const char* UnavailableReason() const;

        /// Once a frame: whatever has a time is hidden when it is up.
        void Tick();

        /// Client entered the server: initialize prefs and optional activity feed entry.
        void OnClientPutInServer(CPlayerSlot slot, const char* pszName);

        /// The slot's state is reset so the next occupant does not inherit it.
        void OnClientDisconnect(CPlayerSlot slot);

        /// Plugin unload: hides HUD/menu panels, removes owned entities, and clears state.
        void Shutdown();

        /// Level shutdown: the entities are gone, forget them and every state.
        void Clear();

        // Configuration, toggles, built-in widgets, and control menu
        void ApplyConfig(const HudConfig& cfg);
        const HudConfig& Config() const { return m_cfg; }
        bool SetGlobalCategory(HudCategory cat, bool bEnabled);
        bool GetGlobalCategory(HudCategory cat) const;
        static bool ParseCategory(const char* pszName, HudCategory& out);
        static const char* CategoryName(HudCategory cat);

        bool IsCategoryEnabledFor(CPlayerSlot slot, HudCategory cat) const;
        bool TogglePlayerBuiltIn(CPlayerSlot slot, HudCategory cat, bool& outNow);
        void OpenControlMenu(ISource2ModPlugin* pOwner, CPlayerSlot slot);
        void DumpDiagnostics(char* pszBuf, size_t uMaxlen) const;
        void LogActivityEvent(HudToastStyle eStyle, const char* pszText);

    private:
        /// Something shown for a while: the text of a slot, a toast, the
        /// announcement, ... `variant` is the index of the class currently on
        /// the panel out of a family (colour, style), -1 for none.
        struct Timed
        {
            bool shown = false;
            float expire = -1.0f;
            int variant = -1;
        };

        struct SlotState : Timed
        {
            int size = -1;
            /// Index into the offset class tables (0 = -10 steps), -1 unknown.
            int offX = -1;
            int offY = -1;
        };

        /// A toast or a feed row keeps its texts, so the stack can shift
        /// when a new one comes in.
        struct Card : Timed
        {
            std::string title;
            std::string text;
        };

        /// What the stats panel last sent this player, so a call every second
        /// only sends what changed. -1 / kUnset: unknown, always sent.
        struct StatsState
        {
            static constexpr int kTexts = 2 + 2 * HudStats::kRows + 4;
            bool shown = false;
            std::string text[kTexts];
            bool textKnown[kTexts] = {};
            int titleVariant = -1;
            int rowShown[HudStats::kRows] = { -1, -1, -1, -1, -1 };
            int rowVariant[HudStats::kRows] = { -1, -1, -1, -1, -1 };
            int barShown = -1;
            int barStep = -1;
            int barVariant = -1;
            int footShown = -1;
            int footSideShown[2] = { -1, -1 };
            int footSideVariant[2] = { -1, -1 };
        };

        /// What the tracker last sent, like StatsState.
        struct TrackerState
        {
            static constexpr int kTexts = 3 + 3 * HudTracker::kRows;
            bool shown = false;
            std::string text[kTexts];
            bool textKnown[kTexts] = {};
            int variant = -1;
            int hasTag = -1;
            int hasFooter = -1;
            int rowShown[HudTracker::kRows] = { -1, -1, -1, -1 };
            int rowDone[HudTracker::kRows] = { -1, -1, -1, -1 };
            int rowHasSub[HudTracker::kRows] = { -1, -1, -1, -1 };
            int rowHasBar[HudTracker::kRows] = { -1, -1, -1, -1 };
            int rowBar[HudTracker::kRows] = { -1, -1, -1, -1 };
        };

        struct PlayerState
        {
            SlotState slots[static_cast<int>(HudSlot::Count)];
            bool prompt = false;
            bool bar = false;
            int barStep = -1;

            Card toasts[kToasts];
            bool toastAnim = false;
            Timed announce;
            bool announceAnim = false;
            Timed countdown;
            bool countdownAnim = false;
            Timed chips[kChips];
            bool statusShown = false;
            Timed progress;
            int progressStep = -1;
            Timed hit;
            bool hitAnim = false;
            bool hitHeadshot = false;
            bool hitKill = false;
            bool damageShown = false;
            Card feed[kFeedRows];
            bool feedShown = false;
            Timed overlay;
            Timed timer;
            bool timerAnim = false;
            Timed card;
            /// What the card last sent, so a call every second sends only changes.
            std::string cardText[3];
            bool cardKnown = false;
            Timed reveal;
            bool revealAnim = false;
            StatsState stats;
            TrackerState tracker;
        };

        CCSCustomHudLayout* Ensure(OwnedLayout& layout);
        PlayerState* StateOf(CCSPlayerController* pPlayer);
        void ResetState(PlayerState& state);

        /// Swaps one class of a family (c-*, s-*, t-*, o-*, w*) on a panel:
        /// the old one off, the new one on. `current` remembers which is on.
        void SetVariant(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                        const char* const* ppszClasses, int iCount, int& iCurrent, int iWanted);

        /// Flips the a/b pair that restarts an entrance animation.
        void Restart(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                     const char* pszClassA, const char* pszClassB, bool& bFlag);

        /// Draws a toast or feed card into its panel from what the state holds.
        void DrawCard(CCSCustomHudLayout* pLayout, CCSPlayerController* pPlayer, const char* pszPanel,
                      const char* pszTitleLabel, const char* pszTextLabel, Card& card, bool bShow);

        void EnsurePrefs(int iSlot);
        void UpdateBuiltInWidgets(float flNow);
        void ApplyCategoryVisibility(CPlayerSlot slot, HudCategory cat, bool bVisible);

        OwnedLayout m_text;
        OwnedLayout m_menu;
        PlayerState m_players[kMaxPlayers];
        HudPrefs m_prefs[kMaxPlayers];
        HudConfig m_cfg;
        bool m_bFrameTicked = false;
        bool m_bGameFrameHooked = true;
        int m_nMapFrames = 0;
        float m_flLastOpenErrLog = -10.0f;
        float m_flNextBuiltInUpdate = 0.0f;
        float m_flMapStartTime = -1.0f;
        bool m_bLoggedMapStart = false;
    };

    extern HudManager hudManager;
}
