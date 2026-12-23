# 같이 작업하는 법 (협업 · 작업 영역 분리 · 버전관리)

> **GitHub 자동 작업(Actions) 7개는 모두 꺼 두었다 (2026-12-23 결정).** 자동 빌드, PR 검사, 작업 요약·대시보드 반영, 리뷰어 지정, PR 최신화, 최신 exe 릴리스가 돌지 않는다.
> 병합하기 전에 PC 에서 `build.bat` → `ctest --test-dir build` → `python tools/real_run_test.py` 를 직접 돌리고 결과를 PR 에 적는다. 이 문서들의 "CI" 는 이 과정으로 읽는다. 다시 켜기: `gh workflow enable <이름>`.

## 1. 작업 영역 분리 (충돌 방지)

파일을 5개 영역과 **공용 허브 파일**로 나눈다. 각자 맡은 영역의 전용 모듈에서 작업하고,
허브 파일(`src/main.cpp`, `CMakeLists.txt`)은 모듈 연결용 1~10줄만 최소 수정한다.
PR 을 열면 `review-assign` 워크플로가 `.github/CODEOWNERS` 의 영역 담당자를 리뷰어로 자동 지정하고, `pr-check` 가 수정된 영역을 요약한다.

| 작업 영역 | 담당 경로 | 작업 원칙 |
|---|---|---|
| **1. 코어 로직·테스트** | `src/econ.*`, `src/garden.*`, `src/world.*`, `src/mossling.*`, `tests/` | Win32·raylib 없이 순수 C++ 로직 + 단위 테스트로 먼저 완성 |
| **2. 아트·렌더링** | `src/art*`, `src/palette.h`, `src/sprites.h`, `src/scene.*`, `docs/art/` | `--snapshot` 오프스크린 이미지로 시각 확인 |
| **3. UI·시스템** | `src/shop.*`, `src/window_win32.*`, `src/input_counter.*`, `src/sound.*`, `src/strings.h` | Win32 API 는 `window_win32.cpp`·`input_counter.cpp` 에만 격리 |
| **4. 문서·대시보드** | `docs/`, `dashboard/`, `*.md` | 코드 PR 과 분리(`docs/`·`chore/`)해 충돌 방지 |
| **5. 빌드·CI·릴리스** | `build.bat`, `VERSION`, `CHANGELOG.md`, `tools/`, `.github/`, `.githooks/` | 규칙·자동화 변경은 별도 `chore/` PR 로 분리 |
| **공용 허브 (최소 수정)** | `src/main.cpp`, `CMakeLists.txt` | 기능 본체는 별도 파일에 두고 연결 코드만 최소한으로 추가 |

**큰 기능은 구조와 상호작용으로 2단계 분리:**
예) 상점 = `feat/m4-shop-core`(로직+테스트, 화면 없음) → `feat/m4-shop-ui`(화면·입력).
쌓은 PR 을 합칠 때는 **위쪽 PR 의 기준을 먼저 `main` 으로 바꾼 뒤**(`gh pr edit <번호> --base main`) 아래쪽을 합친다.

---

## 2. 표준 협업 흐름 (GitHub Flow)

`main` 은 **언제나 빌드되고 테스트를 통과하는 기준선**이다.

1. **작업 선언:** GitHub 이슈(Task 템플릿)를 만들거나 `gh pr list` 로 겹치는 작업이 없는지 확인한다.
2. **브랜치 생성:** `git switch -c feat/작업명` 후 바로 **Draft PR** 을 열어 누가 어느 영역을 작업 중인지 공유한다 (`gh pr create --draft`).
3. **커밋·푸시 (안전 게이트 통과 필수):** 로컬 훅(`.githooks`)과 GitHub CI 가 비밀키·충돌·테스트·400줄 제한을 자동 검사한다.
4. **리뷰 → Squash merge:** `build` 와 `pr-check` 가 모두 초록이고 팀원 1명이 검토하면 Squash merge 후 브랜치를 삭제한다.

**리뷰 약속 (3줄):**
- 작성자 외 **1명 승인**을 목표로 한다.
- 리뷰어는 `review-assign` 워크플로가 CODEOWNERS 대로 **자동 지정**한다 (무료 private 저장소라 GitHub 기본 기능 대신 워크플로로 처리). 담당자가 작성자 본인뿐이면 지정되지 않으니 직접 지정한다.
- 리뷰는 **1영업일 내 응답**하고, PR 은 **400줄 이내**를 목표로 한다.

| 접두어 | 용도 | 예 |
|---|---|---|
| `feat/` | 기능·마일스톤 | `feat/m5-save`, `feat/m4-shop-ui` |
| `fix/` | 버그 수정 | `fix/taskbar-autohide` |
| `art/` | 그림·팔레트·애니메이션 | `art/mossling-face` |
| `docs/` | 기획안·조사·문서 | `docs/plan-r4` |
| `chore/` | 빌드·자동화·대시보드 | `chore/collab-versioning` |
| `release/` | 정식 버전 준비 | `release/v0.5.0` |
| `ver/` | 개인 독립 버전 (아래 5장) | `ver/sik8h` |

---

## 3. 자동 안전 게이트 (로컬 훅 & 선택형 자동 푸시)

`build.bat` 을 한 번 돌리면 `.githooks` 가 자동으로 켜진다 (직접 켜기: `git config core.hooksPath .githooks`).

- **커밋 전 검사 (`pre-commit`):**
  - `.env`, `.pem`, `.key`, `id_rsa`, `secrets.*`, Steam `config.vdf` 등 민감 파일과 10MB 초과 파일 **차단** (`app_build_*.vdf` 는 허용)
  - GitHub 토큰·API 키·개인키 패턴 및 병합 충돌 표시(`<<<<<<<`, `=======`, `>>>>>>>`) **차단**
  - `main` 에서 실수로 커밋하면 자동으로 `work/<이름>-<월일-시분>` 브랜치로 분리 (`main` 보호)
- **커밋 메시지 검사 (`commit-msg`):**
  - `feat:` `fix:` `art:` `docs:` `chore:` `test:` `refactor:` `release:` 접두어 강제 (예: `feat(save): 저장 파일 백업 추가`)
  - 이 제목이 대시보드 "작업 내역"과 `CHANGELOG.md` 에 그대로 요약된다.
- **푸시 전 검사 (`pre-push`):**
  - `main` 직접 푸시 **차단**
  - `src/`·`tests/`·`CMakeLists.txt` 변경 시 로컬 빌드 단위 테스트(`test_econ`, `test_garden`) 실행 → **실패 시 푸시 차단**
  - 엄격 모드(빌드 없이 코드 푸시까지 차단): `git config deskmoss.strictpush true`
- **선택형 안전 자동 푸시 (`post-commit`, 기본값: 꺼짐):**
  - 기본은 **사람이 확인한 뒤 직접 `git push`** 한다.
  - 여러 PC 동기화·즉시 백업이 필요하면 작업 브랜치에서 켤 수 있다: `git config deskmoss.autopush true` (끄기: `false`).
  - 켜져 있어도 `main` 에서는 동작하지 않으며, **`pre-commit`(비밀키 차단)과 `pre-push`(단위 테스트) 검사를 모두 통과해야만** 원격으로 올라간다.
- **빌드 전 최신화 (`tools/sync.cmake`):**
  - `build.bat` 실행 시 최신 `main` 을 받아 반영한다 (충돌 시 자동 되돌림, 커밋 안 한 파일이 있으면 건너뜀, `set DM_NO_SYNC=1` 로 비활성화).
  - 단, 개인 버전(`ver/*`)은 `main` 을 자동으로 합치지 않는다.
- **Steam 비밀값:** Steam `config.vdf` 는 Git 은 물론 GitHub Secrets 에도 올리지 않는다. Steam 업로드는 지정 PC 에서 `steamcmd` 로만 한다 (키·계정 정보도 커밋 금지).

---

## 4. 정식 버전관리 (Semantic Versioning & 릴리스)

- **기준 파일:** 루트의 `VERSION` (예: `0.4.0`) 과 `CHANGELOG.md`.
- **앱 내 표기:** CMake 가 `VERSION` 과 Git 커밋 해시를 자동 주입해 우클릭 메뉴 맨 위(`Desk Moss v0.4.0 (abc1234)`)에 표시한다.
- **버전 규칙:** `0.4.0`(M4 완료) → `0.5.0`(M5 완료) → `0.6.0`(M6 완료) → `1.0.0`(정식 출시). 버그 패치는 마지막 자리 증가(`0.4.1`).
- **정식 릴리스 절차:**
  1. `.\tools\release.ps1 0.5.0` 실행 → `VERSION`·`CHANGELOG.md` 갱신된 `release/v0.5.0` 브랜치 생성
  2. PR 생성·CI 통과 후 `main` 에 병합
  3. `git switch main && git pull --ff-only && git tag -a v0.5.0 -m "v0.5.0" && git push origin v0.5.0`
  4. `release.yml` 이 태그·`VERSION` 일치 확인 → 빌드·테스트 통과 → `DeskMoss-v0.5.0.exe` + `SHA256SUMS.txt` + 자동 릴리스 노트로 **정식 GitHub Release** 발행

---

## 5. 개인 버전 (`ver/<GitHub아이디>`)

팀 공통 `main` 과 별개로 각자 끝까지 독립 버전을 완성·비교·실험할 때 쓰는 장기 브랜치다
(`ver/marvelousjerry`, `ver/sik8h`, `ver/ckdghks154-spec`).
**`ver/*` 는 비교·실험 전용이며 통째로 `main` 에 병합하지 않는다.**
공통 기능은 `ver/*` 가 아니라 2일 이내의 수명 짧은 브랜치(`feat/`·`fix/`·`art/`·`docs/`·`chore/`)로 `main` 에 올린다.

- **시작:** `git fetch origin && git switch ver/<내아이디>` → 이 브랜치에서 계속 커밋·푸시한다.
- **분리 원칙:** `build.bat`·`sync-prs` 가 `main` 을 자동으로 덮어쓰지 않는다.
- **좋은 부분만 `main` 으로:** `ver/*` 에서 쓸 만한 변경은 작은 `feat/` PR 로 다시 올리거나 `git cherry-pick <커밋>` 으로 `main` 에 옮긴다.
- **`main` 쪽 변경 받기:** `ver/*` 에 `main` 의 변경을 반영할 때만 `git merge origin/main` (또는 원하는 커밋만 `git cherry-pick`).
- **버전별 exe 비교:** 푸시할 때마다 Releases 의 `ver-<아이디>` 에 `DeskMoss-<아이디>.exe` 가 따로 빌드된다.

---

## 6. 자동으로 돌아가는 GitHub 워크플로

- **`build.yml`:** `main`·`ver/**` 푸시와 모든 PR 에서 빌드·테스트. `main` → `latest`, `ver/<아이디>` → `ver-<아이디>` exe 업로드. `build/_deps`(raylib)를 캐시하고, 같은 브랜치의 이전 실행은 새 커밋 시 취소하며, PR 빌드는 `DeskMoss-pr` 아티팩트로 7일간 받을 수 있다.
  - **CI·토큰 절감:** 로컬 테스트를 한 번 돌린 뒤 푸시하고, 사소한 WIP 커밋을 매번 푸시하지 않는다. 빌드·테스트 로그는 `--output-on-failure` 로 마지막 실패 줄만 확인한다.
- **`release.yml`:** `vX.Y.Z` 태그 푸시 시 빌드·테스트·체크섬 포함 정식 릴리스 발행.
- **`review-assign.yml`:** PR 을 열거나 Draft 를 Ready 로 바꾸면 CODEOWNERS 영역 담당자(작성자 제외)를 리뷰어로 지정.
- **`main-guard.yml`:** `main` 에 PR 을 거치지 않은 커밋이나 강제 푸시가 들어오면 이슈를 만들어 알린다 (서버에서 막지는 못함 — 활동 기록 봇 커밋은 제외).
- **`pr-check.yml`:** PR 제목·브랜치·비밀키·충돌 표시·`src/` 400줄 제한 검사 및 수정된 작업 영역 요약.
- **`sync-prs.yml`:** `main` 갱신 시 열린 PR 자동 반영, 충돌 시 `충돌` 라벨·안내 댓글 (`ver/*` 제외).
- **`activity.yml`:** 모든 푸시 요약을 `dashboard/activity.js` 에 기록 → 대시보드 "작업 내역" 탭에서 작업자별 조회.

## 7. 기본 원칙

- 기획안(`docs/desk-moss-기획안.md`)과 다르게 하면 이유를 `NOTES.md` 에 적는다.
- `src/` 파일 하나는 400줄을 넘기지 않는다.
- 키 입력은 **횟수만** 센다. 어떤 키인지 저장·전송하는 코드는 절대 넣지 않는다.
- 비밀값(Steam 키·계정 정보·`config.vdf`, 인증서, 토큰)은 절대 커밋하지 않는다.
- AI 세션은 `CLAUDE.md` 빠른 참조만 읽고 바로 시작한다 (`CONTRIBUTING.md` 전체를 매번 읽지 않는다).
