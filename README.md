# 화면·소리 리듬 복제기

라즈베리파이 4B에서 화면과 소리로 제시한 리듬을 버튼으로 재현하는 임베디드시스템 기말 프로젝트입니다. 최종 목표는 화면·소리·화면·소리 순서로 네 신호를 제시한 뒤, 버튼 네 번의 입력에서 구한 세 간격을 비교해 결과를 표시하는 것입니다.

## 현재 단계

- **버튼:** 드라이버와 C 테스트 앱으로 Pi에서 단독 동작을 확인했습니다. 최종 조립 배선에서는 재시험합니다.
- **매트릭스·버저:** 첨부 설명서에는 장치별 단독 동작 확인이 기록되어 있습니다. 이 레포에 올릴 소스와 테스트는 담당 팀원이 추후 추가합니다.
- **통합 앱:** 아직 개발하지 않았습니다. 현재 범위는 장치별 소스 커밋과 단독 검증입니다.

## 폴더 구성

```text
rpi-rhythm-replay/
├── README.md
├── .gitignore
├── drivers/
│   ├── button/    # button.c + 기존 커널 모듈용 Makefile을 배치
│   ├── matrix/    # 팀원 추가 예정
│   └── buzzer/    # 팀원 추가 예정
├── tests/         # buttontest.c 배치; 나머지 테스트는 팀원이 추가
├── app/           # 통합 앱 개발 전: 안내 문서만 유지
└── docs/
    ├── wiring.md
    ├── interfaces.md
    ├── design-memo.md
    └── button.md / matrix.md / buzzer.md
```

드라이버는 `drivers/<장치>/`, 사용자 공간의 **단독 테스트**는 `tests/`에 둡니다. 현재 버튼만 개별 빌드하며, 루트에서 `make`로 전체를 빌드하는 절차는 없습니다.

- [단독 테스트와 빌드](tests/README.md)
- [팀원별 파일 추가 및 커밋](CONTRIBUTING.md)
- [배선](docs/wiring.md) · [장치 인터페이스](docs/interfaces.md) · [통합 앱 범위](app/README.md)

## 설계 및 드라이버 설명서

[1차 면담 설계 메모](docs/design-memo.md) · [버튼](docs/button.md) · [도트 매트릭스](docs/matrix.md) · [액티브 버저](docs/buzzer.md)

설계 메모는 초기 계획입니다. 핀 배치와 장치별 동작은 각 드라이버 설명서를 우선 참고하고, 통합 시 실제 소스와 대조합니다.
