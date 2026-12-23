# 이 저장소에서 지킬 것 (AI 세션용 빠른 참조)

세부 절차는 `CONTRIBUTING.md` 에 있다. 이 요약으로 충분하면 `CONTRIBUTING.md` 전체를 매번 읽지 않는다.

## 브랜치·병합
- 공통 작업은 수명 짧은 브랜치로: `feat/`·`fix/`·`art/`·`docs/`·`chore/` → `main` (2일 이내, Squash merge, PR 변경 400줄 이내 목표).
- `ver/<GitHub아이디>` 는 독립 비교·실험 전용이다. **통째로 `main` 에 합치지 않는다.** 좋은 변경은 작은 `feat/` PR 이나 `git cherry-pick` 으로 `main` 에 올린다.
- `main` 에 직접 커밋·푸시 금지 (pre-commit 이 새 브랜치로 옮기고, pre-push 가 차단). 작업이 끝나면 묻지 말고 커밋하고 `git push` 까지 (feature/ver 브랜치에서).
- 시작 시 `gh pr list` 로 겹치는 작업 확인 → Draft PR 로 어느 영역인지 공유. `build`·`pr-check` 가 초록이고 리뷰를 받으면 Squash merge.
- 리뷰: 작성자 외 1명 승인 · 리뷰어는 `review-assign` 이 CODEOWNERS 대로 자동 지정 (Draft 는 Ready 로 바꿀 때) · 1영업일 내 응답.

## 작업 영역
- 맡은 영역의 파일만 수정한다. 공용 허브(`src/main.cpp`, `CMakeLists.txt`)는 연결용 1~10줄만 최소 수정.
- 영역: 코어 로직·테스트 / 아트·렌더링 / UI·시스템 / 문서·대시보드 / 빌드·CI·릴리스 (표: `CONTRIBUTING.md` 1장).
- 커밋 메시지 접두어: `feat:` `fix:` `art:` `docs:` `chore:` `test:` `refactor:` `release:` (예: `feat(save): 저장 백업 추가`).

## 자동 작업은 꺼져 있다

**GitHub 자동 작업(Actions) 7개는 모두 꺼 두었다 (2026-12-23 결정).** 자동 빌드, PR 검사, 작업 요약·대시보드 반영, 리뷰어 지정, PR 최신화, 최신 exe 릴리스가 돌지 않는다.
병합하기 전에 PC 에서 `build.bat` → `ctest --test-dir build` → `python tools/real_run_test.py` 를 직접 돌리고 결과를 PR 에 적는다. 이 문서들의 "CI" 는 이 과정으로 읽는다. 다시 켜기: `gh workflow enable <이름>`.

## 토큰·CI 절감
- 할당된 영역의 파일만 읽는다. `src/`·`docs/` 전체를 훑지 않는다.
- 빌드·테스트 실패는 `--output-on-failure` 출력의 마지막 실패 줄만 확인한다.
- 로컬 테스트를 한 번 돌린 뒤 푸시한다. 사소한 WIP 커밋을 매번 푸시하지 않는다 (CI 절약). `build.yml` 은 `main`·`ver/**` 푸시와 PR 에서만 돈다.
- 큰 기능은 로직 PR → UI PR 로 나눈다. 한 세션에 PR 하나.
- 다른 PC 세션과 이어서 하려면 README 「인수인계」에 5줄 이내로: 한 일 · 검증 · 미검증 · 다음 할 일.

## 일정·안전
- 출시 목표 2027-01-28. 기획안 범위를 넘는 기능은 출시 후로 미룬다. 일정이 바뀌면 `dashboard/index.html` seed 와 README 일정 표를 같이 고친다.
- 올리면 안 되는 것: Steamworks 키·계정 정보, Steam `config.vdf`(지정 PC 에서 steamcmd 로만 업로드), 코드 서명 인증서, `.omc/`. 푸시 전에 `git status` 로 확인.
- 문서·주석·커밋 메시지 모두 한국어.
