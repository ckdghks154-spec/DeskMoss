# Desk Moss

작업표시줄 위 320×48 투명 띠에서 이끼와 모스링을 키우는 Windows 데스크톱 컴패니언 게임.
C++17 + raylib 5.5 + Win32. 타이핑·클릭으로 이슬을 모아 정원을 넓힌다.

## 문서

| 파일 | 내용 |
|---|---|
| `docs/desk-moss-기획안.md` | 기획안 R3. 9장 마일스톤 M1~M6과 완료 기준 |
| `docs/desk-moss-조사목록.md` | 선행조사 질문 목록 |
| `docs/research/2026-12-21-선행조사-최신화.md` | 11개 항목 최종 판정, Steam 일정·규정, 시장, 기술 함정 |
| `docs/research/2026-12-21-마스터아카이브.md` | 원본 마스터 아카이브 (긴 버전) |
| `docs/research/research.html` | 선행조사 요약 화면 |
| `docs/art/` | 아트풍 레퍼런스 조사 |
| `dashboard/index.html` | 제작 관리 대시보드 (브라우저로 열기). 데이터는 `dashboard/data.js` |
| `docs/share/desk-moss-intro.html` | 공유용 소개 + 디자인 시안 |
| `NOTES.md` | 명세와 다르게 한 결정과 이유 |
| `CONTRIBUTING.md` | **같이 작업하는 법 — 작업 영역 분리, 안전 게이트, 버전관리·릴리스** |
| `docs/business/steam-onboarding.md` | Steam 판매자 등록 체크리스트 (계정 주인이 직접) |
| `docs/business/steam-store-page.md` | 상점 페이지 문구 초안 (한/영, 태그, 사양) |
| `CHANGELOG.md` | 버전별 변경 이력 (`VERSION` 파일이 현재 버전 기준) |

## 받아서 실행 (설치 필요 없음)

main 에 푸시될 때마다 GitHub 이 자동으로 빌드한다. **Releases → latest → `DeskMoss.exe`** 를 받아 실행하면 끝.
(https://github.com/marvelousjerry/desk-moss/releases/tag/latest)
개인 버전(`ver/<GitHub아이디>`)에 푸시하면 **Releases → `ver-<아이디>` → `DeskMoss-<아이디>.exe`** 로 따로 빌드된다.

- 입력은 **횟수만** 센다 (어떤 키인지 저장·전송하지 않음). 관리자 권한으로 실행한 창이 앞에 있을 때의 입력은 Windows 보안 규칙(UIPI) 때문에 세지 못한다 — 그동안은 기본 흐름 이슬만 생긴다.
- 끄기·설정: 이끼나 모스링을 **우클릭** → 메뉴에서 종료 · 배율(2·3·4배) · 항상 위 · 소리 · Windows 시작 시 실행 (M4)
- 전체화면 게임·영상이 켜지면 1~2초 안에 스스로 숨고, 끝나면 돌아온다. 그동안에도 입력은 세어 이슬이 쌓인다
- 개발용 인자: `DeskMoss.exe --garden=320 --mosslings=4 --day` (넓은 정원·4마리·낮 고정), `--night`, `--sleep`, `--demo`(2초마다 이슬), `--grow=20`(함께 자라기 꽃 단계로 시작), `--gacha-demo`(4초마다 뽑기 연출), `--species=20,30,35`(그 종류로 시작 — 희귀 이상 그림 확인), `--count-test=20`(화면 없이 입력 횟수만 세서 %TEMP%\deskmoss-count.txt)

## 코드를 고치는 사람만

게임 엔진은 쓰지 않는다(기획안 3장). 다만 C++ 를 exe 로 만드는 **컴파일러**는 필요하다.

- 방법 1 — 설치 없이: 코드를 고쳐 푸시하면 GitHub 이 빌드해서 latest 에 올린다 (3~4분).
- 방법 2 — 내 PC 에서 바로 확인: Visual Studio 2022 Build Tools("C++ 데스크톱 개발") 설치 후 `build.bat`.
  처음엔 raylib 5.5 소스를 자동으로 받는다. 결과는 `buildDeskMoss.exe`.

## Steam 빌드 (App ID·SDK 가 생긴 뒤)

- 기본 빌드는 Steam 없이 돈다. Steam 연동: `cmake -S . -B build -DSTEAM=ON -DSTEAMWORKS_SDK=C:/steamworks_sdk/sdk` → 빌드하면 `steam_api64.dll` 이 exe 옆에 복사된다.
- 개발 중에는 exe 옆에 `steam_appid.txt`(내용 `480`, 테스트 앱)를 둔다 — Git 에 올리지 않음.
- 등록 절차·Steamworks 설정값: `docs/business/steam-onboarding.md`.

## 일정 (가장 빠른 출시 경로)

Next Fest(6월)를 기다리지 않고 바로 출시한다.

| 날짜 | 할 일 |
|---|---|
| 12-22 | **[직접]** Steamworks 가입, 신원·은행·세무 제출, $100 결제 — 모든 일정의 출발점 (본인 할 일 모음: `docs/business/owner-todo.md`) |
| 12-26 | 아트 방향 확정 |
| 12-31 | 상점 페이지 심사 제출 (늦어도 01-04) |
| 01-13 | Coming Soon 공개 + Desktop Companion Fest opt-in |
| 01-14~18 | Desktop Companion Fest — Coming Soon 트랙으로 위시리스트 |
| 01-19 | 출시 빌드 심사 제출 |
| **01-28** | **정식 출시 목표** (마지노선 02-09) |

개발: M0 실기 시험 12-22 → M1 12-24 → M2 12-29 → M3 01-02 → M4 01-07 → M5 01-12 → M6 01-18.

## 인수인계

- **진행 상황은 대시보드가 기준.** `dashboard/data.js` 를 고치고 커밋하면 팀 모두의 대시보드가 바뀐다.
  브라우저에서 고친 건 그 브라우저에만 남는다.
- **실제로 돌려본 것 (2026-12-21~22, 개발 PC: 24코어, 1440p, 작업표시줄 아래):**
  - M1: 작업표시줄 바로 위 배치, 작업표시줄·Alt+Tab 숨김, 빈 곳 클릭 통과, 띄워도 앞 창 포커스 유지 — Win32 로 확인.
  - M2: 모스링 걷기·쉬기·잠, 낮·밤, 반딧불이, Zz. CPU 0.04~0.14% (작업 관리자 기준), 메모리 Private 67~69MB.
  - M3: 경제 테스트 22개 통과 (`build\test_econ.exe`, 8h·분당60 = 967개). `--count-test=20` 으로 실제 입력 20초에 17번 집계.
    `--demo` 화면 캡처로 이슬 낙하 → 모스링 점프·하트 → 개수 2→6 증가 확인.
- **사람이 손으로 아직 안 해본 것:** 모스링을 클릭했을 때 메모장 한글 조합이 안 깨지는지, 고속 드래그(드래그는 M4),
  관리자 창 앞 입력(M3), 자동 숨김 작업표시줄, 멀티모니터, NVIDIA Optimus 검은 배경.
- **알려진 문제:** 피드백·이슈 탭 참고 (반투명 픽셀 안 보임). 메모리 목표는 80MB 이하로 재설정(실측 68~69MB).
- **깨지면 먼저 볼 곳:** 띠가 안 보임 → `window_win32.cpp` dm_strip_rect (작업표시줄 위치 계산).
  클릭이 안 통과함 → `main.cpp` 클릭 통과 전환 + `art.cpp` 마스크. 검은 사각형 → GPU 투명 창 문제(선행조사 2-8).
- **Steamworks 문서로 확인함:** 21일 대기는 출시에만, 미출시 게임도 테마 축제 참가 가능, 결제 먼저·세무 검증 최대 30일,
  Coming Soon 심사 요청은 7영업일 전 권장 → 12-31 제출이면 01-12 전후 승인 (빠듯함).
- **미확인:** Steamworks 계정 상태(사용자가 직접 처리), 신원 검증 기간, 연말 Valve 휴무 영향.
- **M4 진행 (PR #8 메뉴, 상점은 PR #13 구조 → PR #16 상호작용, 2026-12-21~):** 우클릭 메뉴(TrackPopupMenuEx) · 배율 2·3·4배 · 항상 위 · 소리 토글(0.05초 사인파, 켤 때만 오디오 지연 초기화) ·
  Windows 시작 시 실행(HKCU Run). 상점: 띠 위에 마우스를 올리면 오른쪽 위 **상점 버튼** → 48px 띠 전체를 덮는 가로 패널(넓히기·입양·장식 8종, 아이콘+가격).
  클릭으로 구매, 장식은 산 뒤 정원 칸(16px)을 클릭해 배치, 상점에서 다시 눌러 옮기기, 우클릭으로 취소. 품목 이름은 OS 글꼴 툴팁(한국어면 Malgun Gothic).
  가격·구매·배치는 `tests/test_garden.cpp` 로 검사(모든 품목 구매, 가격 공식, 상한, 첫날 목표 656개).
  **사람이 직접 확인해야 함:** 메뉴 표시·항목 적용·바깥 클릭 닫힘, 배율 변경 후 클릭 판정, 시작 프로그램 레지스트리 반영,
  상점 버튼·패널 모양, 툴팁 한글 표시, 구매 후 이슬 차감·모스링 추가·정원 확장이 화면에 반영되는지, 장식 배치 칸 위치, 등불의 밤 빛.
- **상점 PR 정리 (2026-12-22):** 팀원 PR #12 는 구조(#13, 병합됨 — garden 로직·테스트 117건)와 상호작용(#16 — 버튼·패널·툴팁·배치)으로 나뉘어 최신 main 위에 다시 올라왔고, #12 는 닫았다.
  **#16 병합 후 사람 확인:** 상점 버튼·패널 모양, 한글 툴팁, 구매 후 이슬 차감·입양·확장, 장식 배치 칸.
- **팀 협업·버전관리 체계 (#15, #17, #19, #20~):**
  - **작업 영역 분리:** 5개 영역 + 공용 허브(`src/main.cpp`, `CMakeLists.txt`) 분리, `.github/CODEOWNERS` 자동 리뷰어, PR/이슈 템플릿, `pr-check.yml`(제목·보안·400줄·영역 요약).
  - **안전 게이트(`.githooks`):** `pre-commit`(비밀키·민감파일·충돌 표시·10MB 차단 + `main` 커밋 자동 분리), `commit-msg`(커밋 형식 강제), `pre-push`(`main` 직접 푸시 차단 + 단위 테스트 통과 확인), `post-commit`(선택형 안전 자동 푸시, 기본 꺼짐, `git config deskmoss.autopush true` 로 활성화).
  - **정식 버전 릴리스:** `VERSION` + `CHANGELOG.md` + 우클릭 메뉴 버전 표기(`Desk Moss vX.Y.Z (sha)`) + `vX.Y.Z` 태그 푸시 시 `release.yml` 이 테스트 통과 후 `DeskMoss-vX.Y.Z.exe` + `SHA256SUMS.txt` 발행 (`tools/release.ps1` 지원).
  - **개인 버전 (`ver/<아이디>`):** `ver/marvelousjerry`, `ver/sik8h`, `ver/ckdghks154-spec` 장기 브랜치 — `main` 자동 덮어쓰기 제외 및 `ver-<아이디>` 별도 exe 빌드.
- **M6 전체화면 감지 (`feat/m6-fullscreen`, sik8h):** 전체화면 앱이 같은 모니터를 덮으면 띠를 숨기고, 화면 잠금 때와 함께 그리기를 멈춘다 (로직은 1초 간격).
  **검증:** 실제 exe 로 시험용 전체화면 창 → 숨김·CPU 0.00%, 닫으면 복귀. 잠금 신호 → CPU 0.00%, 풀림 신호 → 복귀.
  **미검증:** 실제 게임·유튜브 전체화면, 진짜 화면 잠금, 원격 데스크톱, 모니터 두 대. 깨지면 `window_win32.cpp` 의 `dm_fullscreen_over` 부터.
- **출시 홍보 조사 (2026-12-22):** `docs/research/2026-12-22-성공작-출시홍보-장기유지.md` — 성공작 7개의 찜 모으기·장기 유지 방법과
  Coming Soon 15일 일정에 맞춘 할 일 표. 미검증: Ropuka 출시 때 팔로워 수(인터뷰 본문 접속 실패), 각 게임 출시 때 찜 수 대부분.
- **M4 드래그 손잡이 (PR #31, 2026-12-22):** 정원 왼쪽 끝 4px 를 잡고 끌면 띠가 가로로 이동, 화면 밖으로 안 나감, 배율 바꿔도 유지.
  검증: CI 빌드·`test_strip_drag` 통과. 미검증: 실제 화면에서 끌기·놓기(회사 PC 에 C++ 빌드 도구 없음 — PR 아티팩트 `DeskMoss-pr` 로 확인). 위치 저장은 #23 에 넣음(`stripX`).
  깨지면: 커서가 안 바뀜/안 잡힘 → `main.cpp` onHandle, 놓아도 따라옴 → GLFW 마우스 캡처(IsMouseButtonDown).
- **M5-1 저장 (PR #23 `feat/m5-save`, sik8h):** `%APPDATA%\DeskMoss\save.json`·`settings.local.json`, 60초·구매·종료 때 저장, 깨지면 `.bak` 복구.
  **검증:** `ctest` 통과(`test_save`), `build.bat` exe 빌드. 결정 이유는 `NOTES.md` 「M5-1 저장」.
  실제 exe 재시작·강제 종료 뒤 유지는 `tools/real_run_test.py` 로 확인. 개발용 인자로 띄우면 저장 안 함.
  깨지면 `src/save.cpp` 의 `load_slot`·`store_text` 부터.
- **M5-2 업적 판정 (`feat/m5-achievements`, sik8h, #23 위에 쌓음):** `src/achievements.*` 순수 함수 + 달성 비트·등불 시간·쓰다듬기 횟수를 `save.json` 에 저장.
  **검증:** `ctest` 4개 통과(achievements 54건, save 78건), exe 빌드·숨김 실행 5초.
  **미검증:** 실제 플레이로 업적이 쌓이는지. **다음:** Steam 어댑터(M5-3).
- **쓰다듬기 (`feat/m5-petting`, sik8h, 업적 PR #27 위에 쌓음):** 모스링 위에서 마우스를 좌우로 움직이면 하트, `eco.pets` +1 (`src/petting.*`).
  **검증:** `ctest` 5개 통과(petting 13건), exe 빌드·숨김 실행 5초.
  **미검증:** 실제 마우스로 문지르는 느낌(사람이 확인). 너무 쉽거나 어려우면 `src/petting.h` 의 상수 4개를 조정.
- **상점·장식·꾸미기 (2026-12-22, PR #36 · #38 · #40):** 다 산 품목은 가격 대신 MAX(#36).
  장식 8종은 클릭 반응 + 정원에 놓여 있을 때만 켜지는 효과(#38, 표는 PR 본문). 우클릭 → 꾸미기: 색 테마 4종·모스링 액세서리 6종, 누적 이슬로 해금(#40).
  검증: CI 빌드 · `test_decor` · `test_kit`. 전부 사는 날 16일 → 14일(Python 재현 시뮬). 미검증: 화면 전부(이 PC 에 C++ 빌드 도구 없음).
  저장은 #23 에 넣음(`lanternLit`·`puddle`·`puddleAcc`·`theme`·`accessory`, 뽑기는 `stars`·`moss`·`sinceRare`·`rng`).
  깨지면: 테마 색 이상 → `palette.h` themed, 액세서리 위치 → `art_kit.cpp` neckY(-4), 장식 클릭 안 됨 → `decor_fx.cpp` decor_at.
  깨지면: 테마 색 이상 → `palette.h` themed, 액세서리 위치 → `art_kit.cpp` headTop(-12), 장식 클릭 안 됨 → `decor_fx.cpp` decor_at.
- **모스링 뽑기 (2026-12-22, PR #43, 기획 `docs/design/mossling-gacha-growth.md`):** 40종(일반 20 · 희귀 10 · 전설 5 · 히든 5).
  입양 = 뽑기, 12마리 뒤 입양 칸 → 씨앗 주머니(250). 확률 80/16/4 + 일반 4연속이면 희귀 이상. 중복은 ★(최대 3) 뒤 이슬 100. 우클릭 → 도감.
  외형: 일반 1~12 완성(#35, `moss_styles.h`)·13~20 임시 머리 장식(코드), 희귀 이상은 임시 표식 — **아트 대기**. 검증: CI `test_gacha`. 미검증: 화면 전부.
  깨지면: 머리 장식 위치 → `art_species.cpp` bodyTop(-12+sq), 교체 규칙 → `world.cpp` world_receive.
- **함께 자라기 (2026-12-22):** 모스링이 깨어 있던 시간 5시간 → 발밑 새잎, 20시간 → 꽃 (`growth.h`). 저장은 #23 에 넣음(`mossSec`). 미검증: 화면.
- **M5·M6 통합 (2026-12-22):** sik8h PR 9개(#27 #29 #30 #32 #33 #34 #39 #41 #65)를 한 브랜치에 합치고 출시 막는 문제를 고쳤다
  (VC++ 런타임 내장, 영어 메뉴, 전체화면·해상도 변경 뒤 띠 자리 복구, Steam 업적 전달, Windows 종료 때 저장, 아이콘). 이유는 `NOTES.md`.
  **검증:** 테스트 14종, `python tools/real_run_test.py --measure 60` 11/11 (보이지 않는 데스크톱에서 실제 exe: 저장·강제 종료·.bak 복구·자리 복귀·업적, CPU 0.04%·68MB).
  **미검증:** 마우스 조작 전부(메뉴·상점·쓰다듬기·끌기), 실제 전체화면 게임, 모니터 두 대, `-DSTEAM=ON` 빌드(SDK 필요).
- **꾹 눌러 연속 구매 (2026-12-23):** 넓히기·입양·씨앗 주머니, 결과는 상점 아래 줄에 등급 색으로. 판정 `src/shop_input.cpp`, 시간 `src/shop_hold.h`.
  **검증:** `test_shop`(30FPS 로 누르는 상황 모의), 결과 줄 스냅샷(`--shop=1 --pulls=N`), `real_run_test` 9/9. **미검증:** 실제 마우스로 누르는 느낌.
- **경제 개편 v0.5.0 (2026-12-23, `docs/design/economy-v2.md`):** 시작 이슬·수급 상향, 성장 업그레이드 5종, 꾸미기 구매(테마 8·액세서리 10), 상점 탭 4개.
  **검증:** 테스트 15종, `real_run_test` 9/9, 4탭 스냅샷. **미검증:** 며칠 실제로 써 본 체감(수치는 `tools/econ_sim.py` 기준).
  **겹침:** sik8h #76(도감으로 테마 해금)·#72(세이브 형식)와 `kit.h`·`save.cpp` 가 겹친다 — 병합 전 맞춰야 함.
- **개발자 전용:** `tools\play_dev.bat` (`build.bat dev` → `build-dev\DeskMoss-dev.exe`). 이슬 늘 가득, `save.dev.json` 에 따로 저장, 진짜 세이브 안 건드림.
  CI·릴리스 exe 에는 안 들어간다(`DESKMOSS_DEV` 기본 OFF). `play_rich.bat` 은 같은 것을 부르는 옛 이름.
- **다음:** 사람 손 확인(`docs/business/owner-todo.md`) → App ID 받으면 Steam 빌드 → 1.0 태그.
  메모리 목표 80MB·가격 $3.99 는 확정(대시보드 결정 탭). 디자인 다듬기는 "어디가 아쉬운지" 구체화 대기.
