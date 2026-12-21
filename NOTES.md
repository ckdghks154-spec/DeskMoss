# NOTES — 명세와 다르게 한 결정과 이유

## 2026-12-21 · M1~M2

- **raylib 은 URL 타르볼로 받는다** (기획안은 FetchContent 만 지정). Git 없이도 받아지고 얕은 복제보다 빠르다.
  `SUPPORT_WINMM_HIGHRES_TIMER` 를 꺼서 1ms 타이머를 쓰지 않는다 (선행조사 함정 #2, 노트북 전력).
- **클릭 통과 전환은 raylib `SetWindowState(FLAG_WINDOW_MOUSE_PASSTHROUGH)` 로 한다.** GLFW 가
  `WS_EX_TRANSPARENT | WS_EX_LAYERED` 를 알아서 처리한다. 커서 위치만 Win32 `GetCursorPos` 로 읽는다
  (통과 중에는 raylib 이 마우스 이동을 못 받으므로).
- **포커스 비탈취:** `WS_EX_NOACTIVATE` + `SetWindowSubclass` 로 `WM_MOUSEACTIVATE → MA_NOACTIVATE`.
  실행 확인: 띄우기 전후로 앞 창이 바뀌지 않음 (메이플스토리·원격 데스크톱 앞에서 확인).
- **`build.bat` 은 영어(ASCII)로만 쓴다.** cmd.exe 가 UTF-8 한글 .bat 을 잘못 읽어 명령이 깨진다.
- **반투명 픽셀이 화면에 안 보인다** (M1 테스트 사각형 알파 170 → 외곽선만 보임). 원인은 투명 창 합성이
  프리멀티플라이 알파를 기대하는 것으로 추정, 미확인. 아트 A 는 완전 불투명 픽셀만 쓰므로 미룬다.
  색상 키(마젠타) 대체 모드에서도 반투명은 못 쓰니 계속 불투명만 쓰는 게 맞다.
- **메모리 68~69MB (Private).** 60MB 목표 초과. 선행조사 2-4 예상(OpenGL 드라이버만으로 60~120MB)과 같다.
  M6 에서 목표를 실측 기준으로 다시 정할지 결정.
- **모스링 텍스처는 모양 조합마다 처음 쓸 때 만들고 캐시한다** (기획안 R3 "시작할 때 한 번"과 조금 다름).
  조합이 288개라 시작 때 전부 만들면 쓰지 않는 것까지 만든다. 한 번 만든 건 다시 만들지 않으므로
  "매 프레임 할당 금지"는 지킨다.
- **8Hz 로직 고정.** 마우스를 올리면 30 FPS 로 그리지만 애니메이션·이동 속도는 같다.
- **잠들기는 `GetLastInputInfo` 로 5분 무입력 판정.** Raw Input 집계(M3)와 별개. 입력 내용은 보지 않는다.
- **개발용 인자:** `--garden=N` `--night` `--day` `--sleep` `--mosslings=N`. 출시 빌드에서 뺄지는 M6 에서.
