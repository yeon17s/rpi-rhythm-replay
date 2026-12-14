# 화면·소리 리듬 복제기

Raspberry Pi 4B에서 화면(도트 매트릭스)과 소리(액티브 버저)로 제시한 리듬을 버튼으로 재현하는 임베디드시스템 기말 프로젝트입니다. 화면·소리·화면·소리 순서로 네 신호를 제시하고, 입력 시작 표시 뒤에 버튼을 네 번 눌러 얻은 세 간격을 정답과 비교해 성공(O)·실패(X)를 표시합니다. 첫 시연은 패턴 2개(`500/1000/500 ms`, `1000/500/500 ms`)로 제한합니다.

장치마다 리눅스 커널 모듈(드라이버)과 `/dev/*` 장치 파일을 만들고, 사용자 공간의 통합 앱 하나가 세 장치 파일을 열어 사용합니다.

## 팀원별 담당

| 담당 | 장치·역할 | 소스 | 설명서 |
|------|-----------|------|--------|
| 박서연 | 버튼 드라이버: 접점 떨림 제거, 입력 시각 기록 | `drivers/button/`, `tests/buttontest.c` | [button.md](docs%20/button.md) |
| 김도현 | 액티브 버저 드라이버, 화면·소리 재생 일정, 앱 최종 통합 | `drivers/buzzer/`, `tests/buzzertest.c`, `app/rhythm.c` | [buzzer.md](docs%20/buzzer.md) |
| 김정국 | 8×8 도트 매트릭스 드라이버: 시각 단서, 입력 시작·결과 표시 | `drivers/matrix/`, `tests/matrixtest.c` | [matrix.md](docs%20/matrix.md) |

역할은 [1차 면담 설계 메모](docs%20/design-memo.md) 기준입니다. 각자 단독 테스트까지 맡고, 최종 타이밍 검증은 함께 합니다.

## 핀 배치도

| 장치 | 신호 | BCM GPIO | 물리 핀 |
|------|------|----------|---------|
| 푸시버튼 | 신호 (외부 10 kΩ으로 3.3 V 풀업, 누르면 GND) | 19 | 35 |
| 액티브 버저 | 1 kΩ → S8050 베이스 (버저 전원 5 V, 물리 4번) | 13 | 33 |
| 8×8 매트릭스 (788BS) | ROW 1~8 | 4, 17, 27, 22, 10, 9, 11, 5 | 7, 11, 13, 15, 19, 21, 23, 29 |
| 8×8 매트릭스 (788BS) | COL 1~8 (각 1 kΩ 직렬) | 18, 23, 24, 25, 8, 7, 12, 16 | 12, 16, 18, 22, 24, 26, 32, 36 |

세 장치의 신호 GPIO는 겹치지 않습니다. 버튼은 3.3 V(물리 1번)와 GND(물리 39번)를 함께 씁니다. 자세한 연결은 [배선](docs%20/wiring.md)과 각 장치 설명서를 봅니다.

## 폴더 구성

```text
rpi-rhythm-replay/
├── README.md
├── CONTRIBUTING.md
├── drivers/
│   ├── button/    # button.c, Makefile
│   ├── buzzer/    # buzzer.c, Makefile
│   └── matrix/    # matrix.c, Makefile
├── tests/         # 장치별 단독 테스트: buttontest.c, buzzertest.c, matrixtest.c, Makefile
├── app/           # 통합 앱: rhythm.c, Makefile
└── docs/          # wiring, interfaces, design-memo, button, buzzer, matrix
```

## 빌드 및 실행

빌드 VM에서 대상 Pi의 커널과 일치하는 커널 빌드 트리를 준비한 뒤 빌드하고, 결과물을 Pi로 옮겨 실행합니다. 버튼·버저의 `Makefile`은 `KDIR`이 비어 있으므로 명령줄로 지정합니다. `CROSS_COMPILE`은 Pi가 아닌 PC에서 교차 빌드할 때 지정합니다.

```bash
# 1. 드라이버 (button·buzzer Makefile은 ARCH, CROSS_COMPILE을 내부에서 지정)
make -C drivers/button KDIR=<커널 빌드 트리>
make -C drivers/buzzer KDIR=<커널 빌드 트리>
make -C drivers/matrix KDIR=<커널 빌드 트리> ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

# 2. 단독 테스트와 통합 앱 (정적 링크)
make -C tests CROSS_COMPILE=aarch64-linux-gnu-
make -C app   CROSS_COMPILE=aarch64-linux-gnu-
```

Pi에서 `.ko`와 실행 파일을 같은 폴더에 두고 실행합니다.

```bash
sudo insmod ./button.ko
sudo insmod ./buzzer.ko
sudo insmod ./matrix.ko
ls -l /dev/button /dev/buzzer /dev/matrix

sudo ./rhythm 1          # 통합 앱: 패턴 1 또는 2
```

장치별 단독 테스트 방법과 결과는 [tests/README.md](tests/README.md), 통합 앱은 [app/README.md](app/README.md)에 있습니다. 모듈을 교체할 때는 실행 중인 프로그램을 종료한 뒤 `sudo rmmod <이름>`으로 내립니다.


## 문서

[1차 면담 설계 메모](docs%20/design-memo.md) · [배선](docs%20/wiring.md) · [장치 인터페이스](docs%20/interfaces.md) · [버튼](docs%20/button.md) · [도트 매트릭스](docs%20/matrix.md) · [액티브 버저](docs%20/buzzer.md) 

설계 메모는 초기 계획입니다. 핀 배치와 장치별 동작은 각 드라이버 설명서와 실제 소스를 우선합니다.
