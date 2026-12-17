# SolForge 운영 사이트 도구별 검수 기록

2026년 12월 17일에 공개 목록의 한국어 도구 152개를 Chromium으로 열어 아래 항목을 검사했다. 대표 화면 폭은 390px이다. 각 행은 확인한 범위를 나타낸다. 모든 입력 조합이나 외부 제공처의 데이터 정확도를 보증하지 않는다.

## 배포 후 확인

- 코드 cf24f28을 메인 Worker에 배포했다. 로컬 브라우저 15개, 운영 주소의 한·영 모바일 시나리오 8개가 통과했다. 모바일 시나리오에서는 일부 외부 요청을 모의 처리했으며 아래 외부 데이터 조회는 별도로 실제 API에서 확인했다.
- PIP 6개는 Chromium에서 별도 창의 내용을 확인했다. GET URL 분석과 PIP 리사이즈 오류를 수정했고 QR 생성과 파일 인식을 연결해 검증했다. 스캐너는 외부 전송 없이 기기에서 실행된다.
- 세계 공휴일은 현재 연월로 열리고 연도 변경 후에도 조회된다. 시장 전체 및 카테고리 서버 경로는 제공처의 요청 제한으로 502를 반환했다. 브라우저가 같은 제공처의 공개 API에 직접 요청해 두 경로 모두 200 응답과 섹터 10개를 확인했다. 두 방식 모두 실패하면 화면에 누락 항목을 표시한다.
- 감도·FOV·TTK·화면비·PPI·화면 크기·다운로드 시간·대역폭·RAID·RAM 지연 계산기에서 0 입력 안내를 확인했다.
- 테스트 점수는 등록하지 않았다. 소리는 음소거 상태의 재생 처리만 확인했다. 실제 화면 결함, 물리 센서, 카메라 및 마이크 품질, 음성 인식 정확도, 진동·LED와 차량 펌웨어는 실기기 판정 대상이다.

## 확인 범위

| 번호 | 도구 | 실행한 작업 또는 관찰한 결과 |
| --- | --- | --- |
| 1 | [PIP 시계](https://solforge.cloud/ko/tools/pip-clock) | 시각과 초 표시, 별도 창 |
| 2 | [PIP 타이머](https://solforge.cloud/ko/tools/pip-timer) | 5초 시작과 남은 시간 감소, 별도 창 |
| 3 | [PIP 뽀모도로 타이머](https://solforge.cloud/ko/tools/pip-pomodoro) | 집중 시간 시작과 카운트다운, 별도 창 |
| 4 | [PIP 색상 선택](https://solforge.cloud/ko/tools/pip-color) | #ff00aa 입력과 HEX 표시, 별도 창 |
| 5 | [PIP 이미지 리사이즈](https://solforge.cloud/ko/tools/pip-image) | QR 이미지 100px 리사이즈와 다운로드 링크 갱신, 별도 창 |
| 6 | [PIP 메모](https://solforge.cloud/ko/tools/pip-memo) | 메모 저장과 새로고침 후 복원, 별도 창 |
| 7 | [메이플랜드 보스타이머](https://solforge.cloud/ko/tools/mapleland-boss-timer) | 프리셋 선택 |
| 8 | [제우스 보스타이머](https://solforge.cloud/ko/tools/zeus-boss-timer) | 균열 포함 설정 변경 |
| 9 | [MySQL Query Prettier](https://solforge.cloud/ko/tools/mysql-query-prettier) | SELECT 문 입력 |
| 10 | [MySQL EXPLAIN Visual](https://solforge.cloud/ko/tools/mysql-explain-visual) | 실행 계획 샘플 불러오기 |
| 11 | [MySQL 버전별 설정·변수 비교](https://solforge.cloud/ko/tools/mysql-parameter-compare) | 버전 비교 완료 후 차이 필터 전환 |
| 12 | [DB 임시·더미 데이터 생성기](https://solforge.cloud/ko/tempdb) | 예제 스키마 분석 |
| 13 | [npm 패키지 정보 조회](https://solforge.cloud/ko/tools/npm-package-info) | axios 패키지 조회 |
| 14 | [Arena AI 모델 순위](https://solforge.cloud/ko/tools/arena-leaderboard) | 순위 목록 새로고침 |
| 15 | [그랑 콜레오스 터치 키보드](https://solforge.cloud/ko/tools/grand-koleos-touch-keyboard) | 화면 키 선택만 확인, 보드 연결 및 플래싱 제외 |
| 16 | [뽈뽈](https://solforge.cloud/ko/tools/google-timeline) | 합성 위치 JSON 불러오기 |
| 17 | [나와 생일이 같은 유명인](https://solforge.cloud/ko/tools/birthday-celebrities) | 월·일 지정 후 Wikidata 결과 44건 |
| 18 | [나이·만나이 계산기](https://solforge.cloud/ko/tools/age-calculator) | 2000년 1월 31일생의 2025년 3월 1일 나이 |
| 19 | [연도별 나이표](https://solforge.cloud/ko/tools/age-table) | 2024년 나이표 생성 |
| 20 | [띠·띠동갑 찾기](https://solforge.cloud/ko/tools/zodiac-year-finder) | 2000년생 용띠 |
| 21 | [띠궁합·삼재](https://solforge.cloud/ko/tools/zodiac-compatibility-samjae) | 궁합 선택 변경과 삼재 표시 |
| 22 | [날짜 정보](https://solforge.cloud/ko/tools/date-info) | 윤일이 60번째 날인지 확인 |
| 23 | [D-Day·날짜 차이](https://solforge.cloud/ko/tools/date-difference) | 윤년 2월 28일에서 3월 1일까지 2일 |
| 24 | [기간 날짜 목록·평일](https://solforge.cloud/ko/tools/date-range-list) | 윤일 포함 3개 날짜 |
| 25 | [날짜 더하기·빼기](https://solforge.cloud/ko/tools/date-move) | 1월 31일에서 1주 더하기 |
| 26 | [기념일·아기 100일](https://solforge.cloud/ko/tools/anniversary) | 1월 1일부터 100일째 4월 10일 |
| 27 | [양력 → 음력](https://solforge.cloud/ko/tools/solar-to-lunar) | 2024년 2월 10일을 음력 1월 1일로 변환 |
| 28 | [음력 → 양력](https://solforge.cloud/ko/tools/lunar-to-solar) | 음력 2024년 1월 1일 역변환 |
| 29 | [음력 기념일 변환](https://solforge.cloud/ko/tools/lunar-anniversary) | 2025년부터 10년치 변환 |
| 30 | [우리나라 공휴일](https://solforge.cloud/ko/tools/holidays) | 2025년 목록 생성 |
| 31 | [세계 공휴일 달력](https://solforge.cloud/ko/tools/world-holidays) | 기본 연월과 다음 달 조회, 12월에서 1월 전환 |
| 32 | [환율 계산기](https://solforge.cloud/ko/tools/exchange-rates) | 금액 변경과 실제 API 응답 |
| 33 | [국내 주식 조회](https://solforge.cloud/ko/tools/korea-stocks) | 005930 종목 조회 |
| 34 | [해외 주식 조회](https://solforge.cloud/ko/tools/global-stocks) | MSFT 종목 조회 |
| 35 | [코인 공포탐욕 지표](https://solforge.cloud/ko/tools/crypto-sentiment) | 평가 계산과 전체 시장 및 섹터 재조회 |
| 36 | [손없는 날](https://solforge.cloud/ko/tools/no-hand-days) | 2025년 2월 목록 생성 |
| 37 | [입학·졸업 연도](https://solforge.cloud/ko/tools/school-years) | 2005년생 입학 연도 |
| 38 | [수능 D-Day](https://solforge.cloud/ko/tools/csat-dday) | 예상 시험일과 D-Day 출력만 확인 |
| 39 | [재미 이름짓기](https://solforge.cloud/ko/tools/fun-names) | 생년월일 변경 후 이름 생성 |
| 40 | [글자수 세기](https://solforge.cloud/ko/tools/text-counter) | abc한글 5자와 9바이트 |
| 41 | [텍스트 정리기](https://solforge.cloud/ko/tools/text-cleaner) | 공백 정리와 한 줄 합치기 |
| 42 | [한영타 변환](https://solforge.cloud/ko/tools/keyboard-converter) | dkssudgktpdy를 안녕하세요로 변환 |
| 43 | [개인정보 마스킹](https://solforge.cloud/ko/tools/privacy-mask) | 가상 전화번호 마스킹 |
| 44 | [숫자 포맷](https://solforge.cloud/ko/tools/number-format) | 18자리 정수 서식 |
| 45 | [한글 금액 변환](https://solforge.cloud/ko/tools/money-korean) | 123456789원 한글 변환 |
| 46 | [JSON 포매터](https://solforge.cloud/ko/tools/json-tool) | 객체 들여쓰기 |
| 47 | [Base64 변환](https://solforge.cloud/ko/tools/base64-tool) | 한글 인코딩 |
| 48 | [URL 인코더](https://solforge.cloud/ko/tools/url-codec) | 한글 퍼센트 인코딩 |
| 49 | [GET URL 분석기](https://solforge.cloud/ko/tools/url-parser) | 중복 키 2개와 한글 값의 표 및 JSON |
| 50 | [Unix Timestamp](https://solforge.cloud/ko/tools/timestamp-tool) | Unix 0의 UTC 표시 |
| 51 | [서버 시간대 추정](https://solforge.cloud/ko/tools/server-timezone) | 표시 시간대 변경 |
| 52 | [UUID 생성기](https://solforge.cloud/ko/tools/uuid-tool) | 3개 생성 요청 |
| 53 | [chmod 계산기](https://solforge.cloud/ko/tools/chmod-tool) | 755 권한 변환 |
| 54 | [비밀번호 생성기](https://solforge.cloud/ko/tools/password-tool) | 새 비밀번호 생성 |
| 55 | [단위 변환기](https://solforge.cloud/ko/tools/unit-tool) | 25mm에서 2.5cm |
| 56 | [근·관·돈 변환](https://solforge.cloud/ko/tools/traditional-weight) | 2근에서 1200g |
| 57 | [BMI·WHR 계산](https://solforge.cloud/ko/tools/bmi-tool) | 체중 변경 후 BMI 표시 |
| 58 | [로또 번호 생성](https://solforge.cloud/ko/tools/lotto-tool) | 번호 생성과 기록 |
| 59 | [특수문자·이모지](https://solforge.cloud/ko/tools/character-map) | 별 문자 검색 |
| 60 | [ASCII·HTML 코드표](https://solforge.cloud/ko/tools/code-table) | 65 검색 |
| 61 | [색상 선택·변환](https://solforge.cloud/ko/tools/color-tool) | 빨강의 RGB 값 |
| 62 | [텍스트 비교](https://solforge.cloud/ko/tools/text-diff) | 한 줄 삭제 및 추가 |
| 63 | [SMI → SRT 변환](https://solforge.cloud/ko/tools/subtitle-tool) | SMI 두 시점 변환 |
| 64 | [HTML 미리보기](https://solforge.cloud/ko/tools/html-editor) | 샌드박스에 테스트 HTML 실행 |
| 65 | [파일 체크섬](https://solforge.cloud/ko/tools/checksum-tool) | 합성 파일 해시와 선택 해제 |
| 66 | [이미지 압축·리사이즈](https://solforge.cloud/ko/tools/image-tool) | PNG 크기 및 다운로드와 Data URL 일치 |
| 67 | [문자 음성 변환](https://solforge.cloud/ko/tools/tts-tool) | 합성 시작 및 중지, 출력 음질 제외 |
| 68 | [음성 문자 변환](https://solforge.cloud/ko/tools/stt-tool) | 가상 입력으로 시작 및 종료, 받아쓰기 정확도 제외 |
| 69 | [EML 뷰어](https://solforge.cloud/ko/tools/eml-tool) | 테스트 메일 제목·본문 |
| 70 | [키보드 이벤트](https://solforge.cloud/ko/tools/key-event-tool) | 포커스 후 KeyA 입력 |
| 71 | [시간 계산기](https://solforge.cloud/ko/tools/time-tool) | 시간 차이 및 4개 영역의 빈 입력 |
| 72 | [코드 정렬·압축](https://solforge.cloud/ko/tools/code-tool) | JSON 정렬 |
| 73 | [암호화 도구](https://solforge.cloud/ko/tools/crypto-tool) | abc 해시 실행 |
| 74 | [QR·바코드 생성](https://solforge.cloud/ko/tools/qr-barcode-tool) | 생성한 QR을 스캐너로 역검증 |
| 75 | [ASCII 아트](https://solforge.cloud/ko/tools/ascii-art-tool) | ABC 텍스트 아트 |
| 76 | [GIF 생성기](https://solforge.cloud/ko/tools/gif-tool) | 합성 PNG 두 장으로 GIF 생성 |
| 77 | [매직아이 생성기](https://solforge.cloud/ko/tools/magic-eye-tool) | 깊이맵과 결과 캔버스 |
| 78 | [숫자야구](https://solforge.cloud/ko/tools/baseball-tool) | 서로 다른 4자리 추측 |
| 79 | [바코드 스캐너](https://solforge.cloud/ko/tools/scanner-tool) | 내장 인식 기능 없이 생성된 QR 읽기 |
| 80 | [손전등](https://solforge.cloud/ko/tools/flashlight-tool) | 화면 조명 전환, 실제 LED 제외 |
| 81 | [클릭 속도 테스트](https://solforge.cloud/ko/tools/cps-test) | 도전 시작과 1클릭 집계 |
| 82 | [우클릭 CPS 테스트](https://solforge.cloud/ko/tools/right-cps-test) | 오른쪽 버튼 입력 |
| 83 | [더블클릭 테스트](https://solforge.cloud/ko/tools/double-click-test) | 두 번 클릭 간격과 감지 |
| 84 | [스크롤 테스트](https://solforge.cloud/ko/tools/scroll-test) | 휠 이동량 |
| 85 | [마우스 폴링레이트](https://solforge.cloud/ko/tools/polling-test) | 포인터 이동 표본 |
| 86 | [DPI·감도 계산기](https://solforge.cloud/ko/tools/dpi-tool) | DPI 변경 후 eDPI |
| 87 | [스페이스바 테스트](https://solforge.cloud/ko/tools/spacebar-test) | 스페이스 입력 |
| 88 | [키보드 입력 테스트](https://solforge.cloud/ko/tools/keyboard-test) | 포커스 후 키 누름과 해제 |
| 89 | [키 입력 속도](https://solforge.cloud/ko/tools/key-speed-test) | 문자 입력과 KPM |
| 90 | [반응속도 테스트](https://solforge.cloud/ko/tools/reaction-test) | 도전 첫 반응 기록 |
| 91 | [에임 트레이너](https://solforge.cloud/ko/tools/aim-trainer) | 도전 표적 명중 집계 |
| 92 | [화면 테스트 패턴](https://solforge.cloud/ko/tools/display-test) | 빨강 패턴 선택 |
| 93 | [감도 변환](https://solforge.cloud/ko/tools/sensitivity-converter) | 감도 2에서 1로 변환 |
| 94 | [FOV 계산기](https://solforge.cloud/ko/tools/fov-calculator) | 수평 90도에서 수직 시야각 |
| 95 | [TTK 계산기](https://solforge.cloud/ko/tools/ttk-calculator) | 피해량 25로 필요 탄 수 |
| 96 | [크로스헤어 생성기](https://solforge.cloud/ko/tools/crosshair-generator) | 길이 변경과 그리기 |
| 97 | [게이머태그·한글 아이디 생성기](https://solforge.cloud/ko/tools/gamertag-generator) | 이름 목록 생성 |
| 98 | [마인크래프트 원 생성기](https://solforge.cloud/ko/tools/minecraft-circle) | 지름 9 원 그리기 |
| 99 | [화면 비율 계산](https://solforge.cloud/ko/tools/aspect-ratio) | 1920×1080에서 1280×720 |
| 100 | [PPI 계산기](https://solforge.cloud/ko/tools/ppi-calculator) | 24인치 PPI |
| 101 | [화면 크기·시청거리](https://solforge.cloud/ko/tools/screen-size) | 32인치 화면 크기 |
| 102 | [다운로드 시간](https://solforge.cloud/ko/tools/download-time) | 용량과 회선 속도 변경 |
| 103 | [RAID 용량 계산기](https://solforge.cloud/ko/tools/raid-calculator) | 디스크 수 변경, RAID 10 홀수 안내 |
| 104 | [RAM 지연시간](https://solforge.cloud/ko/tools/ram-latency) | 3200 MT/s CL16에서 10ns |
| 105 | [사운드 테스트](https://solforge.cloud/ko/tools/sound-test) | 왼쪽 채널 재생 요청 |
| 106 | [저음 테스트](https://solforge.cloud/ko/tools/bass-test) | 80Hz 재생 요청 |
| 107 | [주파수 응답](https://solforge.cloud/ko/tools/frequency-test) | 1000Hz 재생 요청 |
| 108 | [헤드폰 채널](https://solforge.cloud/ko/tools/headphone-test) | 좌우 교차 재생 요청 |
| 109 | [서라운드 이동감](https://solforge.cloud/ko/tools/surround-test) | 좌우 이동 재생 요청 |
| 110 | [마이크·데시벨](https://solforge.cloud/ko/tools/microphone-test) | 가상 마이크 입력 레벨 |
| 111 | [웹캠 테스트](https://solforge.cloud/ko/tools/webcam-test) | 가상 카메라 미리보기와 캡처 |
| 112 | [게임패드 테스트](https://solforge.cloud/ko/tools/gamepad-test) | 미연결 안내만 확인 |
| 113 | [터치스크린 테스트](https://solforge.cloud/ko/tools/touchscreen-test) | 포인터 좌표 10개 기록 |
| 114 | [가속도계 테스트](https://solforge.cloud/ko/tools/accelerometer-test) | 시작과 센서 이벤트 대기 |
| 115 | [자이로스코프 테스트](https://solforge.cloud/ko/tools/gyroscope-test) | 시작과 방향 이벤트 대기 |
| 116 | [진동 테스트](https://solforge.cloud/ko/tools/vibration-test) | 진동 요청 전송만 확인 |
| 117 | [불량화소 테스트](https://solforge.cloud/ko/tools/dead-pixel) | 단색 전환 |
| 118 | [백라이트 블리드](https://solforge.cloud/ko/tools/backlight-bleed) | 검정 픽셀 확인 |
| 119 | [블랙 레벨](https://solforge.cloud/ko/tools/black-level) | 어두운 단계 픽셀 |
| 120 | [화이트 레벨](https://solforge.cloud/ko/tools/white-level) | 밝은 단계 픽셀 |
| 121 | [밝기 테스트](https://solforge.cloud/ko/tools/brightness-test) | 회색 단계 픽셀 |
| 122 | [명암비 테스트](https://solforge.cloud/ko/tools/contrast-test) | 체커 패턴 픽셀 |
| 123 | [감마 테스트](https://solforge.cloud/ko/tools/gamma-test) | 줄무늬 패턴 픽셀 |
| 124 | [색상 범위](https://solforge.cloud/ko/tools/color-range) | 색상 램프 픽셀 |
| 125 | [화면 균일도](https://solforge.cloud/ko/tools/uniformity-test) | 균일도 영역별 픽셀 |
| 126 | [고스팅 테스트](https://solforge.cloud/ko/tools/ghosting-test) | 움직임 전환 |
| 127 | [프레임 스키핑](https://solforge.cloud/ko/tools/frame-skipping) | 점 이동 시작 |
| 128 | [FPS·Hz·해상도](https://solforge.cloud/ko/tools/fps-hz) | FPS 측정 결과 |
| 129 | [청각 반응 테스트](https://solforge.cloud/ko/tools/auditory-reaction) | 신호 후 입력 시간 |
| 130 | [기억력 테스트](https://solforge.cloud/ko/tools/memory-test) | 첫 단계 재생과 입력 대기 |
| 131 | [타자 연습](https://solforge.cloud/ko/tools/typing-practice) | 타자 입력 통계 |
| 132 | [WASD 트레이너](https://solforge.cloud/ko/tools/wasd-trainer) | W 입력 판정 |
| 133 | [키보드 클리커](https://solforge.cloud/ko/tools/keyboard-clicker) | 포커스 후 입력 집계 |
| 134 | [키보드 더블클릭](https://solforge.cloud/ko/tools/keyboard-double) | 같은 키 반복 감지 |
| 135 | [키보드 고스팅](https://solforge.cloud/ko/tools/keyboard-ghosting) | A와 S 동시 입력 |
| 136 | [키보드 지연](https://solforge.cloud/ko/tools/keyboard-latency) | 신호 후 키보드 입력 |
| 137 | [키보드 폴링 추정](https://solforge.cloud/ko/tools/keyboard-polling) | 세 키 입력과 간격 |
| 138 | [마우스 정확도](https://solforge.cloud/ko/tools/mouse-accuracy) | 표적 1회 명중 |
| 139 | [마우스 드래그](https://solforge.cloud/ko/tools/mouse-drag) | 드래그 경로 |
| 140 | [마우스 드리프트](https://solforge.cloud/ko/tools/mouse-drift) | 드리프트 측정 시작 |
| 141 | [마우스 속도·가속](https://solforge.cloud/ko/tools/mouse-speed) | 이동 속도 |
| 142 | [마우스 지연](https://solforge.cloud/ko/tools/mouse-latency) | 신호 후 마우스 입력 |
| 143 | [마우스 스핀](https://solforge.cloud/ko/tools/mouse-spin) | 회전 각도 |
| 144 | [마우스 종합 테스트](https://solforge.cloud/ko/tools/mouse-tester) | 버튼과 이동 좌표 |
| 145 | [CPU 짧은 벤치](https://solforge.cloud/ko/tools/cpu-test) | 연산 진행률과 완료 |
| 146 | [GPU·Canvas 부하](https://solforge.cloud/ko/tools/gpu-test) | 캔버스 프레임 측정 완료 |
| 147 | [RAM 메모리 테스트](https://solforge.cloud/ko/tools/ram-test) | 4MB 쓰기 검증 오류 0건 |
| 148 | [대역폭 계산기](https://solforge.cloud/ko/tools/bandwidth-calculator) | 전송량과 속도 입력 |
| 149 | [마우스 DPI 실측](https://solforge.cloud/ko/tools/mouse-dpi-test) | 가상 포인터 거리로 DPI 추정 |
| 150 | [번인 패턴](https://solforge.cloud/ko/tools/burn-in-test) | 패턴 시작 후 페이지 종료 |
| 151 | [해상도 테스트](https://solforge.cloud/ko/tools/resolution-test) | 화면 정보 새로고침 |
| 152 | [WebRTC 후보 확인](https://solforge.cloud/ko/tools/webrtc-test) | 로컬 ICE 결과 생성, 내용 미수집 |
