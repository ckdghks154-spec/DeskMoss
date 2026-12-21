# 아트풍 레퍼런스 조사 (1차, 2026-12-21)

> **v2 (2026-12-21):** 사용자 피드백 "너무 허접, 매력이 없다" → 시안 A/B/C 폐기, `art-board.html` 을 v2 로 교체.
> 바꾼 것: 모스링 8×8 → 약 14×13(20×20 칸), 3~4단 명암, 부위별 색 외곽선, 반짝이는 큰 눈·볼터치,
> 눌림·늘어남 걷기, 깜빡임, 점프→하트, 잠→Zz, 질감 있는 이끼 바닥, 고사리·꽃·버섯, 밤 반딧불이.
> **기획안과 달라지는 것 (확정 시 기획안·NOTES.md 반영):**
> - 모스링 크기 8×8 → 20×20 칸 (띠 높이 48 안)
> - 팔레트 16색 → 약 40색. 문자열 한 글자 = 팔레트 번호 방식은 유지 가능 (0-9a-z)
> - 모스링은 문자열 대신 수식(타원+명암)으로 생성 → 눌림·늘어남 프레임을 그릴 필요가 없음. 시작 시 한 번 만들어 Texture 로 캐시
>
> 아래 1~7절은 v1 조사 기록이다.

목표: **12-26 까지 아트 방향 1개 확정.** M2 스프라이트와 상점 캡슐 이미지가 여기에 걸려 있다.
시안 비교 화면: `docs/art/art-board.html` (브라우저로 열기)

## 1. 기획안이 이미 못 박은 제약 (바꾸지 않는다)

| 제약 | 출처 | 아트에 주는 의미 |
|---|---|---|
| 내부 해상도 320×48, 정수배(기본 3배), nearest | 기획안 2장 | 한 픽셀이 화면에서 3×3 이상. 안티앨리어싱 없음 |
| 팔레트 16색 고정, 낮·밤 두 벌 (`palette.h`) | 6장 | 16색 안에서 이끼 명암·모스링·이슬·UI 를 다 해결해야 함 |
| 스프라이트는 코드 속 문자열 격자, 한 글자 = 팔레트 번호 | 6장 | 외부 그림 파일 0개. 도구 없이 손으로 고칠 수 있는 단순함이 필요 |
| 모스링 8×8, 색 4종 | 5장 | 디테일 불가. 실루엣 하나로 읽혀야 함 |
| 숫자 3×5 비트맵 글꼴 | 6장 | UI 도 같은 픽셀 그리드 |
| 투명 띠가 **아무 배경화면 위에나** 뜬다 | 3장 | 밝은·어두운·복잡한 배경 모두에서 읽혀야 함 → **외곽선 필수** |
| 마젠타 컬러키 폴백 | 선행조사 2-8 | 팔레트에 마젠타 계열 금지. 반투명 픽셀 금지 (폴백 시 사라짐) |

## 2. 경쟁작 아트 관찰

| 게임 | 화면 형태 | 아트 | Desk Moss 에 주는 시사점 |
|---|---|---|---|
| Rusty's Retirement | 하단/측면 스트립 | 아늑한 픽셀아트, 세로 약 320px | 스트립 장르의 표준. 우리는 48px 라 훨씬 작다 |
| Tiny Pasture | 하단 가로 스트립 (크기 조절) | "gorgeous pixel art" (GamesRadar) | 가장 가까운 레이아웃. 동물이 띠 위를 걷는 구성 |
| Ropuka's Idle Island | 바탕화면 스티커형 섬 | 픽셀아트 아님, 부드러운 동화풍 | 작고 귀엽고 부담 없는 인상이 리뷰에서 반복 칭찬 |
| Bongo Cat | 작은 캐릭터 1마리 | 단순 선화 | 캐릭터 하나의 실루엣이 브랜드가 됨 |

모스/테라리움 소재 인디작(itch.io): Tiny Terrarium, Moss(val-hutchins), Florarium, Microforest Designer.
**데스크톱 스트립 + 이끼 소재 조합은 찾지 못함** → 소재 자체가 차별점.

## 3. 8×8 캐릭터 원칙 (조사 종합)

1. **실루엣 테스트**: 한 색으로 칠해도 알아볼 수 있어야 한다.
2. **특징 하나만 과장**: 모스링은 머리 위 **이끼 새싹(2px)** 하나로 정체성을 만든다.
3. **디테일은 버린다**: 눈 1px 두 개 + 볼 1px. 입은 감정 표현이 필요할 때만.
4. **바깥쪽만 외곽선**: 캐릭터·이슬·장식은 1px 어두운 외곽선. 이끼 바닥은 윗면만.
5. **눈 1px 이동 = 표정 변화**: 쉬기/잠 프레임은 눈 위치·모양만 바꾼다.

## 4. 팔레트 후보

| 후보 | 성격 | 라이선스 |
|---|---|---|
| Paleto Nature Vol.03 (16색 ×5) | 자연 계열, 색끼리 공유 | **CC0** — 상업용·표기 불필요. 가장 안전 |
| Fading 16 (Lospec, 약 5만 다운로드) | 차분한 범용 | Lospec 공개 팔레트 |
| Miyazaki 풍 풍경 16색 (Lospec) | 채도 낮춘 초록·하늘 | Lospec 공개 팔레트 |

시안 화면의 색은 위 성격을 참고해 **직접 고른 값**이다 (원본 팔레트 복제 아님). 확정 후 `palette.h` 로 옮긴다.

## 5. 방향 시안 3개

| | A. 또렷한 이끼 (추천) | B. 수채 동화 | C. 밤의 테라리움 |
|---|---|---|---|
| 인상 | 선명한 초록, 진한 외곽선 | 채도 낮은 파스텔, 외곽선 옅게 | 어두운 이끼, 이슬이 빛남 |
| 밝은 배경화면 | 잘 읽힘 | 흐려질 위험 | 잘 읽힘 |
| 어두운 배경화면 | 잘 읽힘 | 잘 읽힘 | 묻힐 위험 |
| 레퍼런스 | Tiny Pasture, 레트로 픽셀 | Ropuka, Miyazaki 팔레트 | 테라리움 무드 |
| 위험 | 평범해 보일 수 있음 | 작업표시줄 위에서 존재감 약함 | 낮 시간 대부분이 어두운 톤 |

**추천: A 를 기본으로, 밤 팔레트에 C 의 "이슬이 빛나는" 요소만 가져온다.**
이유: 아무 배경 위에서나 읽혀야 한다는 제약이 가장 크다. 낮/밤 두 벌이라 C 의 분위기는 밤에 쓸 수 있다.

### 시안 화면으로 확인한 것 (headless Chrome 스크린샷)

- A: 밝은·복잡한 배경에서 가장 또렷함. **어두운 배경에선 어두운 외곽선이 사라진다** — 몸 색 대비로 읽히긴 함.
  보완안: 이끼 윗면 1줄을 밝은 색으로 두거나, 밤 팔레트 외곽선을 한 단계 밝게.
- B: 밝은 배경 + 라이트 작업표시줄에서 이끼가 거의 배경에 녹는다. 예상대로.
- 버섯·돌 장식은 8×8 이하에선 무엇인지 애매함 → 장식은 실루엣 과장 필요.

## 6. 상점 캡슐 이미지 (상점 페이지 12-31 제출에 필요)

| 에셋 | 크기 | 출처 |
|---|---|---|
| Header capsule | 920×430 | Steamworks 공식 |
| Small capsule | 462×174 (120×45·184×69 자동 생성) | Steamworks 공식 |
| Main capsule | 1232×706 | 2차 자료 — 제출 전 공식 문서 확인 |
| Vertical capsule | 748×896 | 2차 자료 |
| Library capsule | 600×900 | 2차 자료 |

- 기본 캡슐에는 **게임 그림 · 게임 이름 · 공식 부제**만 넣을 수 있다 (2022-09 규정, 2차 자료).
- 작은 캡슐에서도 로고가 읽혀야 한다 (공식).
- 게임 안 스프라이트를 정수배로 키워 장면을 구성하면 별도 일러스트 없이 만들 수 있다.
  게임 실행 파일은 외부 에셋 0개 원칙 그대로, 캡슐 PNG 는 상점용이라 별개.

## 7. 다음 할 일

- [ ] 사용자: 시안 A/B/C 중 선택 (art-board.html)
- [ ] 선택안으로 16색 낮·밤 팔레트 확정 → `palette.h` 초안
- [ ] 모스링 4색 변형, 걷기 2프레임 / 쉬기 / 잠 / 줍기
- [ ] 캡슐 공식 크기를 Steamworks 에서 재확인

## 출처

- [Tiny Pasture — GamesRadar](https://www.gamesradar.com/games/simulation/tiny-pasture-is-the-perfect-idle-game-for-people-who-cant-keep-their-tamagotchi-alive)
- [Tiny Pasture — Steam](https://store.steampowered.com/app/3167550/Tiny_Pasture/)
- [Ropuka's Idle Island — GamesRadar](https://gamesradar.com/games/simulation/this-cozy-farming-sim-is-just-a-sleepy-frog-that-idly-grinds-on-your-desktop-all-day-and-its-the-best-usd4-ive-spent-in-ages)
- [Ropuka's Idle Island — gamebrain](https://gamebrain.co/game/ropukas-idle-island)
- [Rusty's Retirement 리뷰 (비공식)](https://hanifnaoh.github.io/posts/rusty-and-the-reborn-of-widget)
- [Tiny Terrarium](https://whereisgrace.itch.io/tiny-terrarium) · [Moss](https://val-hutchins.itch.io/moss) · [Florarium](https://farbeyondstudios.itch.io/florarium) · [Microforest Designer](https://hat-tap.itch.io/microforest-designer)
- [Pixelblog 47 — Tiny Pixels (Slynyrd)](https://www.slynyrd.com/blog/2023/11/26/pixelblog-47-tiny-pixels)
- [Pixel art outlines (Lospec)](https://lospec.com/articles/pixel-art-outlines)
- [Eight Ways to Improve Your Pixel Art Characters](https://www.moddb.com/games/innkeep/tutorials/eight-ways-to-improve-your-pixel-art-characters)
- [Art of 8-pixel game design](https://pixelartnerds.pages.dev/content/art-of-8-pixel-game-design)
- [Paleto Nature Vol.03 (CC0)](https://paleto.itch.io/paleto-vol03) · [Lospec moss 태그](https://lospec.com/palette-list/tag/moss) · [Lospec earthy 태그](https://lospec.com/palette-list/tag/earthy)
- [Steamworks 그래픽 에셋](https://partner.steamgames.com/doc/store/assets) · [Steam Capsule Asset Browser](https://impress.games/steam-capsule-asset-browser)
