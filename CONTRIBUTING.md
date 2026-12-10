# 파일 추가 및 커밋

장치별로 소스, 빌드 방법, 단독 테스트를 독립적으로 올립니다. 통합 앱이나 다른 팀원 파일이 없어도 자기 장치의 테스트 방법을 재현할 수 있게 작성합니다.

1. `drivers/<장치>/`에 드라이버 소스와 해당 모듈용 `Makefile`을 추가합니다. 개인 PC의 커널 경로를 팀 공통 경로로 고정하지 않습니다.
2. `tests/`에 해당 장치의 C 테스트 소스를 추가하고, [테스트 안내](tests/README.md)에 빌드·실행 방법과 실제로 확인한 결과를 기록합니다.
3. [배선표](docs/wiring.md)에 BCM 번호와 물리 핀을, [인터페이스](docs/interfaces.md)에 장치 경로와 호출 형식을 채웁니다. 다른 장치의 핀과 겹치지 않는지 확인합니다.
4. `git status --short`와 `git diff --cached`로 커밋 범위를 확인합니다. `.ko`, 실행 파일, 커널 빌드 중간 파일은 제외합니다.

## 첫 커밋 예시

문서와 버튼 소스는 나누어 커밋할 수 있습니다. 아래는 Git 레포 안에서 파일을 배치한 뒤 실행하는 예시입니다.

```bash
git add -- '*.md' .gitignore
git diff --cached
git commit -m "docs: 레포 구조와 장치별 테스트 절차 정리"

git add drivers/button/button.c drivers/button/Makefile tests/buttontest.c
git diff --cached
git commit -m "feat(button): 버튼 드라이버와 단독 테스트 추가"
```

추후 팀원 커밋 예시: `feat(matrix): 도트 매트릭스 드라이버와 단독 테스트 추가`, `feat(buzzer): 버저 드라이버와 단독 테스트 추가`.
