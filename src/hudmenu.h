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
#include <string>
#include <vector>

class CCSCustomHudLayout;
class CCSPlayerController;

namespace hudmenu
{
    /// A HudMenu on the plugin's menu layout: six rows, the navigation
    /// buttons, per-player state on one entity. Built by HudManager::OpenMenu
    /// and handed to the core (ISource2ModMenus::OpenMenu), which feeds it the
    /// keys and destroys it -- through Destroy(), so here.
    ///
    /// The options work as on the center HTML menu: per-player text, disabled
    /// and visible evaluators, hidden options, text lines (no number, never
    /// picked), submenus (Back returns), CloseOnSelect, StayOnPage, the
    /// PostSelectAction, the timeout and OnMenuEnd with the reason. A page has
    /// six rows whatever the menu's ItemsPerPage: the layout has six.
    class HudMenuInstance final : public IMenuInstance
    {
    public:
        static constexpr int kRows = 6;

        HudMenuInstance(CCSPlayerController* pPlayer, HudMenu* pMenu);
        ~HudMenuInstance() override;

        void Display() override;
        void OnKeyPress(CCSPlayerController* pPlayer, int iKey) override;
        void Close() override;
        void Reset() override;

        /// Once a frame. A HUD menu does not fade, so it is not redrawn every
        /// frame like the center HTML one; this runs the evaluators and
        /// redraws only when what would be drawn changed -- which also covers
        /// a menu rebuilt in place from one of its handlers, and the player
        /// dying (CaptureWhenDead). Ends the menu when its timeout ran out.
        void OnFrame() override;

        /// The keys are dropped only in the mode the player chose the mouse
        /// for. A dead player's temporary cursor keeps them.
        bool AcceptsKeys() const override { return !hudMenu_->CaptureInput; }

        /// The keys the page shown takes: its numbered rows, Back, Next, Close.
        uint32_t KeyMask() const override { return keyMask_; }

        /// Calls the root menu's OnMenuEnd, with the reason this instance
        /// ended for (Selected, Exit, Timeout) when it closed itself.
        void OnEnd(MenuEndReason eReason) override;

        /// A click on the menu layout for this player: the button id becomes
        /// the key the row or navigation button stands for.
        void OnClick(const char* pszButtonId);

    protected:
        int NumPerPage() const override { return kRows; }

    private:
        struct Level
        {
            IBaseMenu* menu;
            int page;
        };

        struct Row
        {
            int index = -1;  // in the level's Options()
            int key = 0;     // 1-6, 0 for a text line
            bool enabled = false;
            bool submenu = false;
            std::string text;
            std::string sub;
        };

        /// One page as it would be drawn, with every evaluator run.
        struct Page
        {
            std::string title;
            std::vector<Row> rows;
            int page = 0;
            int pages = 1;
            bool back = false;
            bool next = false;
            bool close = false;
        };

        IBaseMenu* Current() const { return path_.empty() ? nullptr : path_.back().menu; }

        /// Validates that the owning player controller is still live and connected.
        CCSPlayerController* ResolvePlayer() const;

        /// Marks this instance as the active HUD menu for its slot in the click/serial maps.
        void RegisterActive();

        /// Runs the evaluators for the current page. False when one of them
        /// closed this menu (this instance is gone then: touch nothing).
        bool Build(Page& page);

        /// Computes rowKeys_ and keyMask_ from a built page so input masks stay
        /// valid regardless of layout draw state.
        void UpdateKeys(const Page& page);

        void Draw(const Page& page);

        /// Closes the menu, reporting @p reason to OnMenuEnd.
        void End(MenuEndReason eReason);

        /// Whether the layout takes the mouse right now: the menu's own
        /// setting, or the player being dead with CaptureWhenDead.
        bool EffectiveCapture() const;

        /// Hides the layout for the player; the destructor's job, so a
        /// closed, replaced or unloaded menu never stays on screen.
        void Hide();

        /// What Draw() would put on screen, hashed.
        size_t Signature(const Page& page) const;

        int Position() const
        {
            const int pos = static_cast<int>(hudMenu_->Position);
            return pos < 0 ? 0 : (pos > 2 ? 2 : pos);
        }

        HudMenu* hudMenu_;
        CHandle<CCSPlayerController> playerHandle_;
        CHandle<CCSCustomHudLayout> drawnLayout_;
        std::vector<Level> path_;
        uint64_t serial_;
        int slot_;
        float openedAt_;
        size_t drawn_ = 0;
        bool hasDrawn_ = false;
        bool freshRefreshQueued_ = false;
        int pendingRefreshFrames_ = 0;
        /// The pos-* class last put on menu_root for this player; -1 for none yet.
        int drawnPos_ = -1;
        /// The key of each row drawn, 0 for a text line or an empty row.
        int rowKeys_[kRows] = {};
        uint32_t keyMask_ = 0;
        MenuEndReason endReason_ = MenuEndReason::Closed;
    };

    /// Opens `menu` for the player through the core's menu system.
    void Open(ISource2ModPlugin* pOwner, CCSPlayerController* pPlayer, HudMenu* pMenu);

    /// The click callback of the menu layout: routes to the player's instance.
    void OnLayoutClick(CCSPlayerController* pPlayer, const char* pszButtonId);

    /// Cleans up menu state and clears any stuck cursor/panel when a player leaves.
    void OnClientDisconnect(CPlayerSlot slot);

    /// Whether the menu opened under this serial is still the one the player
    /// has open -- after an option handler ran, which may have closed it.
    bool IsOpen(int iSlot, uint64_t uSerial);

    /// Closes every HUD menu that is open: the plugin is unloading and the
    /// instances' code goes with it.
    void CloseAll();
}
