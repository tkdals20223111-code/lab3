# LAB3 — 쓰레드, 소켓 및 GUI 프로그래밍

오픈소스프로젝트 과목의 개인 실습 소스입니다. WSL Ubuntu에서 C와 GCC를 사용했으며, GUI 실습은 GTK 4로 구현했습니다.

## 실습 목록

| 폴더 | 실습 내용 |
|---|---|
| `02-thread-basic` | `pthread_create()`로 작업 쓰레드를 만들고 `pthread_join()`으로 종료 대기 |
| `03-bounded-buffer` | 생산자와 소비자가 뮤텍스와 조건변수로 제한 버퍼를 공유 |
| `04-thread-alternate` | 부모·자식 쓰레드가 `hello child`와 `hello parent`를 교대로 출력 |
| `05-tcp-echo` | TCP 서버가 클라이언트로부터 받은 메시지를 그대로 반환 |
| `06-select-chat` | `select()`를 이용한 다중 클라이언트 채팅 |
| `07-http-cgi` | HTTP GET·POST 요청 처리 및 CGI 실행 |
| `08-gtk-basic` | GTK 버튼의 클릭 이벤트로 라벨 문구 변경 |
| `09-gtk-editor` | GTK 텍스트 편집기의 파일 열기·수정·저장 |

## 실행 예시

### 기본 쓰레드

```bash
cd 02-thread-basic
gcc -std=c11 -Wall -Wextra -pthread thread_basic.c -o thread_basic
./thread_basic
```

### GTK 텍스트 편집기

Ubuntu에서 GTK 4 개발 패키지(`libgtk-4-dev`)와 `pkg-config`가 필요합니다. 저장소 루트에서 실행합니다.

```bash
cd 09-gtk-editor
gcc -std=c11 -Wall -Wextra text_editor.c -o text_editor $(pkg-config --cflags --libs gtk4)
./text_editor
```

창의 경로 입력칸에 텍스트 파일 경로를 입력하고 **열기**를 누릅니다. 내용을 수정한 뒤 경로를 `edited.txt`로 바꾸고 **저장**을 누르면 새 파일로 저장됩니다.
