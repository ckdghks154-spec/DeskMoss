# 같이 작업하는 법

## 브랜치

`main` 은 **언제나 빌드되고 실행되는 상태**다. main 에 직접 푸시하지 않고 브랜치를 따서 PR 로 합친다.
(무료 플랜이라 GitHub 가 강제하지는 못한다. 약속으로 지킨다.)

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
- **최신 exe:** main 에 합쳐지면 Releases → latest 의 `DeskMoss.exe` 가 바뀐다.

## 진행 상황 (대시보드)

마일스톤·결정·피드백은 `dashboard/data.js` 가 기준이다. 고치면 PR 로 올린다.
고친 뒤에는 data.js 맨 아래 `updated` 값을 바꿔야 다른 사람 브라우저에서도 새로 읽힌다.

## 지키는 것

- 기획안(`docs/desk-moss-기획안.md`)과 다르게 하면 이유를 `NOTES.md` 에 적는다
- 파일 하나는 400줄을 넘기지 않는다
- 키 입력은 **횟수만** 센다. 어떤 키인지 저장·전송하는 코드는 절대 넣지 않는다
- 비밀값(Steam 키, 인증서)은 올리지 않는다
