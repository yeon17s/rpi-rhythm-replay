# 버튼 드라이버

기존 `button.c`와 `button.o`를 커널 모듈로 빌드하는 `Makefile`을 이 폴더에 둡니다. 결과물 `button.ko`는 라즈베리파이에서만 로드하고 커밋하지 않습니다.

외부 풀업을 사용하며, GPIO 양쪽 에지를 받아 마지막 에지 후 약 30 ms 뒤 상태를 확인합니다. 안정된 LOW만 누름으로 기록합니다. `/dev/button`에서 읽은 이벤트의 형식은 [인터페이스](../../docs/interfaces.md), 실행 절차는 [단독 테스트](../../tests/README.md)를 참고합니다.

[장치 설명서](../../docs/button.md)
