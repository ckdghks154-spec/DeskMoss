#include "strip_window.h"

#include "window_win32.h"

bool strip_window_update(StripWindow& s, void* hwnd, double now, int w, int h, StripDrag& drag, int savedX, bool topmost) {
    if (dm_take_summon()) { // 단축키·알림 영역 아이콘: 숨어 있었어도 꺼내서 맨 위로, 20초 동안은 전체화면이어도 안 숨는다
        s.forceUntil = now + 20;
        s.fullscreenHits = 0;
        if (s.hidden) dm_show_window(hwnd, true);
        s.hidden = false;
        dm_bring_front(hwnd, topmost);
        s.summoned = true;
    }
    if (now >= s.nextCheck) {
        s.nextCheck = now + 1.0;
        // 작업표시줄은 신호보다 조금 늦게 움직인다 → 몇 초 동안 다시 잰다
        if (dm_take_layout_changed()) s.relayout = 3;
        s.fullscreenHits = now >= s.forceUntil && dm_fullscreen_over(hwnd) ? s.fullscreenHits + 1 : 0;
        const bool hide = s.fullscreenHits >= 2;
        const bool back = s.hidden && !hide;
        if ((back || s.relayout > 0) && !hide && !drag.active) { // 게임이 해상도를 바꿨을 수 있어 돌아올 때도 다시 잡는다
            if (s.relayout > 0) --s.relayout;
            drag.offset = savedX;
            const DmRect r = dm_strip_rect(w, h, &drag.offset);
            dm_move_window(hwnd, r, topmost);
        }
        if (hide != s.hidden) dm_show_window(hwnd, !hide);
        else if (!hide) dm_keep_on_desktop(hwnd, topmost); // 바탕화면 보기로 내려가지 않게
        s.hidden = hide;
    }
    return s.hidden || dm_session_locked();
}
