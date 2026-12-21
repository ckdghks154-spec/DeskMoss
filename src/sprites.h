#pragma once
// 문자열 스프라이트 — 한 글자 = 아래 색 표의 키, '.' = 투명. 외곽선은 굽는 단계에서 자동으로 넣는다.
// 원본: docs/art/art-board.html (시안 A)

namespace spr {
inline const char* const DEW[] = {".A..", ".AA.", "AWAA", "AAAa", ".aa."};
inline const char* const DEW_T[] = {".A..", ".AA.", "AAAA", "AAAa", ".aa."}; // 반짝임 꺼진 프레임
inline const char* const FERN[] = {"...h...", "..lhl..", ".l.m.l.", "ll.m.ll", ".l.m.l.",
                                   "ll.m.ll", "...m...", "...m...", "...d..."};
inline const char* const FLOWER[] = {".p.p.", "ppcpp", ".qpq.", "..m..", ".lm..", "..m.."};
inline const char* const DAISY[] = {".w.", "wcw", ".w.", ".m.", "lm."};
inline const char* const MUSH[] = {"..RRR..", ".RSRRR.", "RRRRSRR", "rrrrrrr", "..ttT..", "..ttT..", "..tTT.."};
inline const char* const MUSH2[] = {".RR.", "RSRR", "rrrr", ".tT."};
inline const char* const STONE[] = {"..ss..", ".sssS.", "ssssSS", "SSSSSS"};
inline const char* const HEART[] = {"HW.HH", "HHHHH", ".HHH.", "..H.."};
inline const char* const ZZ[] = {"zzz", ".z.", "zzz"};

// 숫자 3×5 (M3 이슬 개수 표시용)
inline const char* const DIGITS[10] = {
    "111101101101111", "010110010010111", "111001111100111", "111001111001111", "101101111001001",
    "111100111001111", "111100111101111", "111001001010010", "111101111101111", "111101111001111",
};
} // namespace spr
