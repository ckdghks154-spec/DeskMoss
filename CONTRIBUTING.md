# 같이 작업하는 법

## 브랜치

`main` 은 **언제나 빌드되고 실행되는 상태**다. main 에 직접 푸시하지 않고 브랜치를 따서 PR 로 합친다.
무료 플랜이라 GitHub 가 강제하지 못하므로 **내 PC 의 git 훅이 지켜 준다** (`build.bat` 을 한 번 돌리면 자동으로 켜짐,
직접 켜려면 `git config core.hooksPath .githooks`):

- **main 에서 커밋하면** → 자동으로 `work/<이름>-<월일-시분>` 브랜치를 따서 거기에 커밋한다. main 은 그대로.
  이름을 바꾸려면 `git branch -m feat/하는일`.
- **main 으로 직접 푸시하면** → 막는다. 브랜치를 푸시하고 PR 을 연다.
- **브랜치를 푸시할 때 main 보다 뒤처져 있으면** → 몇 커밋 뒤인지 알려 준다.
- **`build.bat` 을 돌릴 때마다 최신화** (`tools/sync.cmake`): 최신 main 을 받아서
  main 이면 빨리감기, 작업 브랜치면 main 을 합쳐 넣는다. 충돌이 나면 **되돌리고** 알려 준다(코드는 그대로).
  커밋 안 한 변경이 있거나 오프라인이면 건드리지 않고 그냥 빌드한다. 끄려면 `set DM_NO_SYNC=1`.
  **단, 개인 버전(`ver/*`)은 main 을 자동으로 합치지 않는다.**

## 개인 버전 (`ver/<GitHub아이디>`)

각자 끝까지 따로 완성하고 비교하기 위한 오래 사는 브랜치다 (`ver/marvelousjerry`, `ver/sik8h`, `ver/ckdghks154-spec`).

- **시작:** `git fetch origin && git switch ver/<내아이디>` → 이후 이 브랜치에서 계속 커밋·푸시한다.
- **main 과 분리:** `main` 에 합치지 않아도 되고, `build.bat` 이나 `sync-prs` 가 `main` 을 자동으로 덮어쓰지 않는다.
- **필요한 것만 가져오기:** 다른 버전이나 `main` 에서 마음에 드는 변경만 골라 오려면 `git cherry-pick <커밋>` (전부 가져오려면 `git merge origin/main`).
- **버전별 exe 비교:** `ver/<아이디>` 에 푸시하면 GitHub 이 자동으로 빌드해 Releases 의 `ver-<아이디>` 에 `DeskMoss-<아이디>.exe` 로 올린다. 파일명이 달라 같은 폴더에 받아 나란히 실행해 볼 수 있다. 대시보드 "작업 내역" → 작업자 카드에서도 바로 받거나 `main` 과 비교할 수 있다.

**같은 일을 두 사람이 하지 않게:** 시작할 때 바로 브랜치를 푸시하고 **Draft PR** 을 연다 (`gh pr create --draft`).
열린 PR 목록 = 지금 누가 뭘 하는지. 시작 전에 `gh pr list` 로 확인한다.

**큰 기능은 구조와 상호작용을 나눈다:** 예) 상점 = `feat/m4-shop-core`(가격·구매·배치 로직 + 테스트, 화면 코드 없음)
→ `feat/m4-shop-ui`(화면·입력, core 위에 쌓음). 로직은 거의 안 겹쳐서 먼저 합치고, 충돌 나기 쉬운 화면 쪽을 작게 유지한다.
쌓은 PR 은 **위쪽 PR 의 기준을 먼저 main 으로 바꾼 뒤**(`gh pr edit <위쪽 번호> --base main`) 아래쪽을 합친다.
아래쪽 브랜치를 지우면 그 위에 쌓인 PR 이 자동으로 닫힌다.

| 접두어 | 용도 | 예 |
|---|---|---|
| `feat/` | 기능·마일스톤 | `feat/m3-input`, `feat/m4-shop` |
| `fix/` | 버그 수정 | `fix/taskbar-autohide` |
| `art/` | 그림·팔레트·애니메이션 | `art/mossling-face` |
| `docs/` | 기획안·조사·README | `docs/plan-r4` |
| `chore/` | 빌드·자동화·대시보드 | `chore/team-flow` |

1. `git switch -c feat/무엇` → 작업 → 커밋 → `git push -u origin feat/무엇`
2. GitHub 에서 PR 생성. **build 체크(빌드 + 테스트)가 초록이어야** 합친다
3. **다른 팀원 한 명이 검토**한다 (PR 의 Reviewers 에 지정). 대시보드 "작업 내역" → 작업자 카드 → "이 사람 PR 검토"
4. 합치기는 Squash merge. 합친 브랜치는 지운다

## 커밋 메시지

한국어. 앞에 종류를 붙인다: `feat:` `fix:` `art:` `docs:` `chore:` `test:`
예) `feat: 이슬 줍기 애니메이션` — 이 제목이 그대로 대시보드 "작업 내역"에 요약된다.

## 자동으로 되는 것

- **작업 내역 요약:** 누가 어느 브랜치에 푸시하든 `activity` 워크플로가 요약해서
  `dashboard/activity.js` 에 기록한다 → 대시보드 "작업 내역" 탭과 첫 화면. 작업자별로 골라 볼 수 있다 (푸시·커밋 수, 작업 브랜치, 바꾼 영역, PR·커밋 링크).
- **빌드·테스트:** 모든 브랜치와 PR 에서 돌아간다.
- **열린 PR 에 main 자동 반영:** main 이 바뀔 때마다 `sync-prs` 워크플로가 열린 PR 브랜치에 main 을 합쳐 넣고 빌드를 다시 돌린다.
  충돌이 나서 못 합치면 PR 에 **`충돌` 라벨과 안내 댓글**을 단다 → 직접 `git merge origin/main` 으로 풀고 푸시. 풀리면 라벨은 다음 반영 때 자동으로 떨어진다.
- **최신 exe:** main 에 합쳐지면 Releases → latest 의 `DeskMoss.exe` 가, 개인 버전(`ver/<아이디>`)에 푸시하면 Releases → `ver-<아이디>` 의 `DeskMoss-<아이디>.exe` 가 바뀐다.

## 진행 상황 (대시보드)

마일스톤·결정·피드백은 `dashboard/data.js` 가 기준이다. 고치면 PR 로 올린다.
고친 뒤에는 data.js 맨 아래 `updated` 값을 바꿔야 다른 사람 브라우저에서도 새로 읽힌다.

## 지키는 것

- 기획안(`docs/desk-moss-기획안.md`)과 다르게 하면 이유를 `NOTES.md` 에 적는다
- 파일 하나는 400줄을 넘기지 않는다
- 키 입력은 **횟수만** 센다. 어떤 키인지 저장·전송하는 코드는 절대 넣지 않는다
- 비밀값(Steam 키, 인증서)은 올리지 않는다
