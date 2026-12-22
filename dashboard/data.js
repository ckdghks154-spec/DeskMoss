// Desk Moss 대시보드 데이터 — 저장소에 있는 이 파일이 기준이다.
// 진행이 바뀌면 이 파일을 고치고 커밋·푸시한다. 브라우저에서 고친 건 그 브라우저에만 남는다.
window.DESKMOSS_DATA = {
 "milestones": [
  {
   "id": "M0",
   "title": "M1 착수 전 실기 시험",
   "due": "2026-12-22",
   "status": "doing",
   "goal": "아카이브 zip의 m1_spike_blueprint/platform_win32.* 로 1~2시간 확인",
   "done": "5개 항목 결과를 NOTES.md 에 기록",
   "tasks": [
    "메모리: 960×144 투명 창, 직후·30분 후 Private Working Set (내장 GPU / NVIDIA) — M1·M2 실행에서 Private 68~69MB (GPU 종류 미확인)",
    "포커스·한글 IME: \"모스ㄹ\" 조합 중 클릭·드래그·우클릭해도 유지",
    "히트마스크: 투명 영역 클릭 통과, 고속 드래그에도 안 놓침",
    "Raw Input·UIPI: 키 뗄 때만 1회, 관리자 PowerShell 앞에서 차단",
    "전체화면·GPU: 바탕화면, 자동 숨김 작업표시줄, 유튜브 전체화면(주/보조), Optimus·RDP, 마젠타 폴백"
   ]
  },
  {
   "id": "M1",
   "title": "뼈대와 투명 띠 창",
   "due": "2026-12-24",
   "status": "done",
   "goal": "CMake 뼈대, raylib 투명 띠 창, 작업표시줄 위 배치, 작업표시줄·Alt+Tab에서 숨김",
   "done": "실행하면 작업표시줄 위에 반투명 테스트 사각형이 뜨고, 빈 곳 클릭은 바탕화면으로 간다",
   "tasks": [
    "CMake + raylib 5.5 빌드",
    "투명 320×48 창, 작업표시줄 위 배치",
    "WS_EX_TOOLWINDOW | NOACTIVATE | TOPMOST, APPWINDOW 제거",
    "SetWindowSubclass 로 WM_MOUSEACTIVATE → MA_NOACTIVATE",
    "Win32 파일에 raylib.h 미포함, NOUSER 미정의 (WIN32_LEAN_AND_MEAN만)",
    "검은 배경 시 마젠타 LWA_COLORKEY 폴백 — 미구현 (검은 배경이 나오는 PC 를 아직 못 봄)"
   ]
  },
  {
   "id": "A",
   "title": "아트 방향 확정",
   "due": "2026-12-26",
   "status": "done",
   "goal": "시안 A(맑은 아침, 픽셀) 확정 2026-12-21. 기준 화면: docs/art/art-board.html",
   "done": "docs/art/ 에 방향 1개 확정 + 팔레트 + 모스링 시안 3종",
   "tasks": [
    "레퍼런스 조사 (경쟁작 · 픽셀아트 · 이끼/테라리움 무드)",
    "48px 높이에서 읽히는 픽셀 크기 결정",
    "팔레트 (낮·밤)",
    "모스링 실루엣 시안 3종 → 1종 선택",
    "상점 캡슐 이미지 방향 (헤더 920×430 등)",
    "팀 의견 \"디자인이 좀 아쉽다\" → 어디가 아쉬운지 구체화 후 다듬기",
    "$3.99 품질 기준 12/12 통과 (quality-bar.md)"
   ]
  },
  {
   "id": "S",
   "title": "상점 페이지",
   "due": "2026-12-31",
   "status": "todo",
   "goal": "Coming Soon 상점 페이지를 1월 Fest 전에 공개",
   "done": "상점 페이지 심사 제출 완료 (늦어도 01-04)",
   "tasks": [
    "캡슐 이미지 세트 — 초안 7종 docs/art/capsules (#60·#62), 아트 확정 대기",
    "스크린샷 5장 이상 — 초안 docs/art/store-shots (#61, CI 가 매 빌드 다시 찍음). 제출본은 실제 바탕화면 캡처 권장",
    "짧은·긴 설명 (한/영) — 초안 docs/business/steam-store-page.md (뽑기·도감 반영 #59)",
    "✅ \"관리자 창 입력은 수집하지 않음\" 문구 (README · 상점 초안)",
    "태그: Desktop Companion, Idle, Casual, Relaxing",
    "Desktop Companion Fest opt-in (Coming Soon 트랙)",
    "가격 $3.99 입력 + 출시 할인 25% 설정 (출시 전에만 가능) · 원화는 권장가"
   ]
  },
  {
   "id": "M2",
   "title": "스프라이트와 모스링",
   "due": "2026-12-29",
   "status": "done",
   "goal": "스프라이트 시스템, 이끼 타일, 모스링 걷기·쉬기·잠, 낮밤 팔레트",
   "done": "모스링 1마리가 띠 위를 걸어 다니고, 8 FPS에서 CPU 0.5% 이하",
   "tasks": [
    "스프라이트 시스템 (문자열 굽기 + 모스링 수식 생성, 텍스처 캐시)",
    "이끼 바닥 생성 (물결 윗면·깊이별 명암)",
    "모스링 걷기·쉬기·잠",
    "낮밤 팔레트",
    "동적 CPU 히트마스크 매 프레임 갱신",
    "유휴 8 FPS, 저전력 슬립 대기"
   ]
  },
  {
   "id": "M3",
   "title": "입력 집계와 경제",
   "due": "2027-01-02",
   "status": "done",
   "goal": "Raw Input 집계, 이슬 생성·줍기, 경제 상수, 화면 숫자 표시",
   "done": "타이핑하면 이슬이 떨어지고 수가 오른다. 분당 상한이 지켜진다",
   "tasks": [
    "Raw Input 횟수 집계 (키 뗌·마우스 버튼 누름, 키 값은 버림)",
    "50입력당 1개 + 90초당 1개 (econ.h 상수)",
    "분당 인정 입력 300회 상한",
    "일 800개 초과 소프트캡 (R4 확정)",
    "경제 단위 테스트 22개 통과 (8h·분당60 = 967개)",
    "이슬 낙하·줍기 연출·하트, 이슬 개수 표시",
    "이슬 직접 클릭 +1 (쿨다운 2초)"
   ]
  },
  {
   "id": "M4",
   "title": "상점과 메뉴",
   "due": "2027-01-07",
   "status": "done",
   "goal": "상점 UI, 구매, 장식 배치, 우클릭 메뉴, 시작 프로그램 등록",
   "done": "모든 품목을 살 수 있고 가격 공식대로 오른다",
   "tasks": [
    "✅ 상점 구조·구매 (PR #13) · 상호작용 — 버튼·패널·툴팁 (PR #16)",
    "✅ 장식 배치 (PR #16)",
    "✅ 우클릭 메뉴 (PR #8, ckdghks154-spec) — 배율·항상 위·소리·종료",
    "✅ 시작 프로그램 등록 (HKCU Run)",
    "✅ 한글 고유 코드포인트만 LoadFontEx (shop.cpp)",
    "✅ 띠 가로 위치 드래그 손잡이 (PR #31). 위치 저장은 M5",
    "✅ MAX 표시 (#36) · 장식 효과 (#38) · 꾸미기 키트 (#40) · 모스링 뽑기 (#43) · 함께 자라기 (#47) · 일반 13~20 장식 (#57) · 밸런스 회귀 테스트 (#58) — 기획안 범위 밖 추가",
    "사람 확인: 메뉴·상점·툴팁·배치·드래그 화면 동작 (README 인수인계 목록)"
   ]
  },
  {
   "id": "M5",
   "title": "저장과 Steam",
   "due": "2027-01-12",
   "status": "doing",
   "goal": "저장·불러오기·백업·손상 복구, 업적 로직, Steam 어댑터",
   "done": "강제 종료 뒤 다시 켜도 진행이 남아 있다. 세이브를 깨뜨려도 .bak 으로 복구된다",
   "tasks": [
    "✅ save.json / settings.local.json 분리 (PR #23, sik8h) — 뽑기·키트·장식·성장·띠 위치까지 저장",
    "✅ 손상 시 .bak 복구, 깨진 파일은 save.corrupt-<시각>.json 보관 (PR #23). 미검증: 실제 강제 종료",
    "업적 10개 — 진행 중 PR #27 (sik8h)",
    "✅ Steam 어댑터 (PR #46, STEAM=ON 빌드는 SDK 받은 뒤 확인). Auto-Cloud 패턴은 save.json 단일",
    "DisableOverlay: Yes"
   ]
  },
  {
   "id": "M6",
   "title": "최적화·검수·README",
   "due": "2027-01-18",
   "status": "todo",
   "goal": "자원 최적화 점검, 전체화면 감지, 2장 표 측정, README",
   "done": "2장 표의 모든 목표를 실측값과 함께 README에 기록",
   "tasks": [
    "전체화면 감지 (Progman/WorkerW/TrayWnd 제외, 같은 모니터, DWM 프레임, 캡션 없음)",
    "✅ 자동 숨김 작업표시줄 4px 이격 (window_win32.cpp dm_strip_rect)",
    "잠금·RDP 시 0 FPS (WTSRegisterSessionNotification)",
    "자원 목표 실측 → 자원 목표 탭 기록",
    "✅ README에 \"관리자 창 입력은 수집하지 않음\" 명시"
   ]
  }
 ],
 "resources": [
  {
   "k": "CPU (평상시)",
   "goal": "≤ 0.5%",
   "max": 0.5,
   "unit": "%",
   "how": "작업 관리자 5분 평균",
   "v": "0.14"
  },
  {
   "k": "CPU (마우스 올림)",
   "goal": "≤ 2%",
   "max": 2,
   "unit": "%",
   "how": "작업 관리자 5분 평균",
   "v": ""
  },
  {
   "k": "메모리",
   "goal": "≤ 80MB (2026-12-22 재설정)",
   "max": 80,
   "unit": "MB",
   "how": "Private Working Set · Commit 분리",
   "v": "69"
  },
  {
   "k": "GPU",
   "goal": "≈ 1%",
   "max": 1.5,
   "unit": "%",
   "how": "작업 관리자 GPU 열",
   "v": ""
  },
  {
   "k": "설치 용량",
   "goal": "≤ 15MB",
   "max": 15,
   "unit": "MB",
   "how": "빌드 폴더 크기",
   "v": ""
  },
  {
   "k": "전체화면 중 CPU",
   "goal": "≤ 0.1%, 렌더링 0",
   "max": 0.1,
   "unit": "%",
   "how": "전체화면 게임 켜고 확인",
   "v": ""
  }
 ],
 "schedule": [
  {
   "d": "2026-12-21",
   "t": "선행조사 11개 항목 판정 완료",
   "kind": "done"
  },
  {
   "d": "2026-12-22",
   "t": "[직접] Steamworks 가입 · 신원·은행·세무(W-8BEN) 제출 · $100 결제 — 모든 일정의 출발점",
   "kind": "key"
  },
  {
   "d": "2026-12-26",
   "t": "아트 방향 확정 (캡슐 이미지·M2 스프라이트가 여기에 걸림)",
   "kind": "step"
  },
  {
   "d": "2026-12-31",
   "t": "상점 페이지 심사 제출 목표 (늦어도 01-04, 연말 Valve 휴무 감안)",
   "kind": "key"
  },
  {
   "d": "2027-01-12",
   "t": "결제 후 21일 대기 끝 (12-22 결제 기준)",
   "kind": "step"
  },
  {
   "d": "2027-01-13",
   "t": "Coming Soon 공개 + Desktop Companion Fest opt-in (01-14 10:00 PST 전)",
   "kind": "key"
  },
  {
   "d": "2027-01-14",
   "t": "Desktop Companion Fest (~01-18) — Coming Soon 트랙으로 위시리스트 모으기",
   "kind": "key"
  },
  {
   "d": "2027-01-19",
   "t": "출시 빌드 심사 제출 (통상 3~5영업일, 최대 12영업일)",
   "kind": "key"
  },
  {
   "d": "2027-01-21",
   "t": "세무 검증 최대 30일 끝",
   "kind": "step"
  },
  {
   "d": "2027-01-28",
   "t": "정식 출시 목표 (Coming Soon 14일 충족 다음 날)",
   "kind": "key"
  },
  {
   "d": "2027-02-09",
   "t": "지연 시 마지노선 (빌드 심사 12영업일 최악 02-04 + 여유)",
   "kind": "step"
  }
 ],
 "decisions": [
  {
   "q": "Q1 출시 시점",
   "a": "Next Fest 폐기 → 1월 Fest에 Coming Soon 참가 → 2027-01-28 출시 (MVP, 코드 내장 스프라이트)",
   "s": "done"
  },
  {
   "q": "아트 방향",
   "a": "A 맑은 아침(픽셀) 확정 — 다듬기는 피드백 탭에서 관리",
   "s": "done"
  },
  {
   "q": "Q2 경제 수식",
   "a": "50입력당 1개 + 90초당 1개, ×1.08",
   "s": "done"
  },
  {
   "q": "Q2 분당 상한",
   "a": "분당 6개(300입력) — R4 확정, M3 구현",
   "s": "done"
  },
  {
   "q": "Q2 일일 상한",
   "a": "하루 800개 초과분 100입력당 1개 — R4 확정, M3 구현",
   "s": "done"
  },
  {
   "q": "Q3 히트마스크",
   "a": "동적 CPU 히트마스크",
   "s": "done"
  },
  {
   "q": "Q4 우선순위",
   "a": "P0 포커스·저전력·Raw Input / P1 전체화면·작업표시줄·멀티모니터·DPI·트레이",
   "s": "done"
  },
  {
   "q": "메모리 60MB 목표",
   "a": "확정 (2026-12-22): 80MB 이하로 재설정. 실측 68~69MB 는 OpenGL 드라이버 몸집 — 기획안 2장·15장 #7 반영",
   "s": "done"
  },
  {
   "q": "가격",
   "a": "확정: 정가 $3.99 + 출시 할인 25% (첫 구매가 $2.99) — docs/business/pricing.md",
   "s": "done"
  },
  {
   "q": "\"온라인 게임 집중 모드\" 트레이 메뉴",
   "a": "미정 — 안티치트 불안 대응용 (조사 권장)",
   "s": "todo"
  },
  {
   "q": "코드 서명",
   "a": "미정 — 출시 시 적용 권장 (Azure Artifact Signing)",
   "s": "todo"
  },
  {
   "q": "브랜치 규칙",
   "a": "feat/ fix/ art/ docs/ chore/ → PR → Squash merge (CONTRIBUTING.md)",
   "s": "done"
  }
 ],
 "risks": [
  {
   "r": "투명 창이 일부 GPU에서 검게 보임 (Optimus)",
   "lv": "high",
   "m": "마젠타 LWA_COLORKEY 폴백, 툴팁은 불투명 박스",
   "s": "todo"
  },
  {
   "r": "메모리 목표 80MB 초과 (OpenGL ICD 60~120MB, 드라이버마다 다름)",
   "lv": "high",
   "m": "M0 실측, 오디오 지연 초기화, 창 크기 고정",
   "s": "todo"
  },
  {
   "r": "클릭 시 포커스 탈취 → 한글 조합 깨짐",
   "lv": "high",
   "m": "MA_NOACTIVATE 서브클래스",
   "s": "todo"
  },
  {
   "r": "Steamworks 계정·결제가 늦어지면 전 일정이 그만큼 밀림",
   "lv": "high",
   "m": "12-22 직접 처리. 하루 늦을 때마다 출시일도 하루 밀림",
   "s": "todo"
  },
  {
   "r": "연말 Valve 휴무로 상점 페이지 심사 지연 → Fest 놓침",
   "lv": "high",
   "m": "12-31 제출 목표, 놓치면 Fest 없이 출시일만 유지",
   "s": "todo"
  },
  {
   "r": "Steam 빌드 심사 최대 12영업일 지연",
   "lv": "mid",
   "m": "01-19 제출, 최악 02-04 승인 → 02-09 마지노선",
   "s": "todo"
  },
  {
   "r": "개발 기간 4주 — 범위 초과",
   "lv": "high",
   "m": "기획안 범위 고정, 새 기능은 출시 후 업데이트로",
   "s": "todo"
  },
  {
   "r": "백신·SmartScreen 오탐",
   "lv": "mid",
   "m": "asInvoker, UPX 금지, 코드 서명",
   "s": "todo"
  },
  {
   "r": "관리자 창 앞에서 입력 미집계 (UIPI)",
   "lv": "low",
   "m": "우회 금지, 스토어·README에 명시",
   "s": "todo"
  },
  {
   "r": "경쟁 심화 (2026 출시작 중앙값 약 1k 판매)",
   "lv": "mid",
   "m": "1월 Fest Coming Soon 위시리스트 + 출시 할인",
   "s": "todo"
  }
 ],
 "checks": {
  "M0:0": true,
  "M1:0": true,
  "M1:1": true,
  "M1:2": true,
  "M1:3": true,
  "M1:4": true,
  "A:0": true,
  "A:1": true,
  "A:2": true,
  "A:3": true,
  "M2:0": true,
  "M2:1": true,
  "M2:2": true,
  "M2:3": true,
  "M2:4": true,
  "M2:5": true,
  "M3:0": true,
  "M3:1": true,
  "M3:2": true,
  "M3:3": true,
  "M3:4": true,
  "M3:5": true,
  "M3:6": true,
  "M4:0": true,
  "M4:1": true,
  "M4:2": true,
  "M4:3": true,
  "A:6": true
 },
 "feedback": [
  {
   "d": "2026-12-21",
   "who": "팀",
   "t": "디자인이 좀 아쉽다",
   "next": "$3.99 품질 기준 12항목 개선 전 2/12 → 12/12 (docs/art/quality-bar.md, 전후 스냅샷). 추가 제안 11개는 docs/art/graphics-proposals.md — 팀이 보고 의견 주기",
   "s": "doing"
  },
  {
   "d": "2026-12-22",
   "who": "CI",
   "t": "실제 게임 렌더를 CI 에서 확인 가능 (Mesa 소프트웨어 OpenGL)",
   "next": "PR 마다 store-shots 아티팩트(1920×1080 5장). 화면 바꾼 PR 은 아티팩트로 전후 확인",
   "s": "done"
  },
  {
   "d": "2026-12-21",
   "who": "실행 확인",
   "t": "전체화면 게임(메이플스토리) 스킬바 위에 띠가 겹침",
   "next": "M6 전체화면 감지로 숨김. 그 전엔 게임할 때 끄기",
   "s": "todo"
  },
  {
   "d": "2026-12-21",
   "who": "실행 확인",
   "t": "메모리 68~69MB — 목표 60MB 초과",
   "next": "목표를 80MB 이하로 재설정 (2026-12-22 결정). M6 에서 다른 GPU 실측",
   "s": "done"
  },
  {
   "d": "2026-12-21",
   "who": "실행 확인",
   "t": "반투명 픽셀이 화면에 안 보임 (M1 테스트 사각형)",
   "next": "아트 A 는 불투명 픽셀만 써서 당장 영향 없음. 반투명 효과가 필요해지면 프리멀티플라이 알파로",
   "s": "hold"
  },
  {
   "d": "2026-12-21",
   "who": "실행 확인",
   "t": "입력 집계 실측: 20초에 17번 (화면 없는 --count-test)",
   "next": "관리자 창 앞에서 0 이 되는지 손으로 확인",
   "s": "doing"
  }
 ],
 "updated": "2026-12-22T22:45"
};
