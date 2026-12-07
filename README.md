# LAN Chat & File Sharing

Chương trình chat dòng lệnh ngang hàng (peer-to-peer) trên mạng LAN, viết bằng C++.
Mọi người cùng chạy một chương trình. Chương trình tự tìm người trong mạng, cho chọn người để chat và gửi file.

- **UDP**: tự tìm người và báo trạng thái (phát `HELLO` mỗi 3 giây, nghe trên cổng 9999).
- **TCP**: chat và gửi file (không được mất byte nào).

Bài tập môn Mạng máy tính: *Socket Programming Project – LAN Chat & File Sharing (TCP + UDP)*.

## Thành viên

| Người | Họ tên | MSSV | Phần việc |
|---|---|---|---|
| A | <tên thành viên> | <MSSV> | Tìm người bằng UDP, trạng thái, gửi/nhận file |
| B | <tên thành viên> | <MSSV> | Gói tin TCP, framing, chat nhiều người |
| C | <Trần Khánh Hoàng Nam> | <25120106> | Giao diện, các lệnh, `main`, README, báo cáo, demo |

## Yêu cầu

- Trình biên dịch g++ hỗ trợ C++17, có `std::thread`.
- Hệ điều hành đã thử: <hệ điều hành đã thử>.
- Phiên bản g++ đã thử: <phiên bản g++>.
- Windows: dùng MinGW bản **posix threads**, và cho phép chương trình đi qua Windows Firewall, nếu không sẽ không nhận được gói broadcast.

## Build

Từ thư mục gốc của dự án:

```
g++ -std=c++17 -pthread src/*.cpp -o lanchat                 # Linux, macOS
g++ -std=c++17 -pthread src/*.cpp -o lanchat -lws2_32        # Windows (MinGW)
```

## Chạy

```
./lanchat --name <tên> [--port <1-65535>] [--local]
```

| Tham số | Ý nghĩa |
|---|---|
| `--name` | Tên hiển thị. Bắt buộc, tối đa 32 ký tự, không có dấu cách hoặc `\|` |
| `--port` | Cổng TCP để nhận chat. Mặc định 5000 |
| `--local` | Chạy nhiều bản trên một máy: gói broadcast gửi vào `127.255.255.255` thay vì `255.255.255.255` |

Tham số sai (thiếu `--name`, cổng không phải số hoặc ngoài 1 đến 65535) thì chương trình in hướng dẫn rồi thoát.

## Kiểm thử

### Ba cửa sổ trên một máy

Mở ba cửa sổ terminal, mỗi cửa sổ chạy một dòng:

```
./lanchat --name A --port 5001 --local
./lanchat --name B --port 5002 --local
./lanchat --name C --port 5003 --local
```

### Hai máy thật

Bỏ `--local`. Hai máy cùng mạng Wi-Fi hoặc LAN, mỗi máy một `--name` khác nhau. Nhớ cho phép chương trình đi qua Firewall.

### Danh sách kiểm tra

| # | Việc kiểm tra | Kết quả đúng |
|---|---|---|
| 1 | Chạy 3 cửa sổ, gõ `/list` | Cả ba thấy nhau |
| 2 | Tắt một cửa sổ | Các cửa sổ còn lại báo offline sau khoảng 11 giây |
| 3 | `/status away` | Dòng của người đó trong `/list` của người khác đổi thành `away` sau tối đa 3 giây |
| 4 | `/chat B`, nhắn hai chiều | Cả hai nhận tin ngay |
| 5 | Gõ dở một câu, lúc đó có tin đến | Tin chèn lên trên, câu đang gõ vẫn còn, Backspace hoạt động |
| 6 | Người thứ ba nhắn khi đang chat với người khác | Hiện `New message from ... (N unread)`; `/chat <người đó>` thì hiện các tin chưa đọc |
| 7 | `/send` một file 2 MB khi đang chat | Hiện `10%`, `20%` ... `100%`; file mở được trong `downloads/`; chat vẫn chạy |
| 8 | `/send` file không tồn tại | Báo lỗi, không crash |
| 9 | Tắt bên nhận giữa chừng khi đang gửi file | Không còn file dở trong `downloads/` |
| 10 | Tắt một bên khi đang chat | Bên còn lại báo `disconnected` và quay về dấu nhắc |
| 11 | `/chat` tới người đã offline | Báo lỗi, không crash |
| 12 | Gõ lệnh sai, ví dụ `/abc` | In `Unknown command. Type /help` |
| 13 | `--port abc` | In lỗi, không crash |

Kết quả kiểm thử thực tế: <kết quả kiểm thử>.

## Các lệnh

Chữ thường là tin nhắn. Chữ bắt đầu bằng `/` là lệnh.

| Lệnh | Ý nghĩa |
|---|---|
| `/list` | Hiện người online: số thứ tự, tên, IP, trạng thái |
| `/chat <tên hoặc số>` | Mở chat với người đó (kết nối TCP) |
| `<chữ bất kỳ>` | Gửi tin nhắn cho người đang chat |
| `/send <file>` | Gửi file cho người đang chat (tên file được phép có dấu cách) |
| `/leave` | Đóng cuộc chat hiện tại |
| `/status <online\|away>` | Đổi trạng thái (gửi qua UDP) |
| `/help` | Hiện danh sách lệnh |
| `/quit` | Thoát (gửi `BYE` cho những người đang chat) |

### Ví dụ một phiên chat

```
$ ./lanchat --name Quan
[*] Listening on TCP port 5000
[*] Broadcasting presence on UDP port 9999
[*] Welcome Quan. Type /help
> /list
1. Minh (192.168.1.12) online
2. Lan (192.168.1.15) away
> /chat Minh
[*] Connected to Minh (192.168.1.12:6000)       Minh chạy --port 6000
> Hi Minh, are you ready for the demo?
[Quan] Hi Minh, are you ready for the demo?
[Minh] Yes! Send me the slides
> /send slides.pdf
[*] Sending slides.pdf ... 100%
[*] Done sending slides.pdf
> /quit
```

Dòng `[*]` là thông báo của hệ thống. Dòng `[Tên]` là tin chat.

## Cấu trúc thư mục

```
lanchat/
├─ README.md
├─ src/
│  ├─ network.h/             bọc hàm socket (dùng chung)
│  ├─ common.h/              kiểu Peer, hằng số, hàm tách chuỗi (dùng chung)
│  ├─ discovery.h/.cpp       A: UDP broadcast, danh sách người online, trạng thái
│  ├─ file_transfer.h/.cpp   A: gửi và nhận file
│  ├─ protocol.h/            B: đọc/ghi đủ byte, định dạng gói tin TCP
│  ├─ chat.h/.cpp            B: kết nối chat, tin chưa đọc
│  ├─ ui.h/.cpp              C: dòng nhập, chèn tin đến mà không phá chữ đang gõ
│  ├─ commands.h/.cpp        C: đọc và chạy các lệnh
│  └─ main.cpp               C: đọc tham số, khởi động, vòng lặp chính
└─ downloads/                file nhận được (tự tạo)
```

## Mô hình thread

| Thread | Chờ gì | Việc | Người |
|---|---|---|---|
| Main | Bàn phím | Đọc phím, chạy lệnh, gửi tin | C |
| UDP broadcaster | Đồng hồ (3 giây) | Phát `HELLO`; xóa người im quá 10 giây | A |
| UDP listener | Gói UDP | Cập nhật danh sách người online | A |
| TCP acceptor | Kết nối mới | Tạo một receiver cho mỗi kết nối | B |
| TCP receiver (mỗi kết nối một thread) | Socket của kết nối đó | Chat: hiện tin. File: lưu file | B |
| File sender (mỗi lần gửi một thread) | Không | Gửi file mà chat không bị chặn | A |

Dữ liệu dùng chung (danh sách người online, kết nối chat, tin chưa đọc, màn hình) đều được bảo vệ bằng khóa (`std::mutex`).

### Giao diện

Dòng cuối của màn hình luôn là dòng nhập. Khi có tin đến, `ui_print` làm đúng ba bước:

1. Xóa dòng đang gõ (`\r` rồi `\033[K`).
2. In tin, xuống dòng.
3. Vẽ lại `> ` cùng chữ đã gõ dở.

Mọi thread chỉ in qua `ui_print` hoặc `ui_notify`. Một khóa (`g_screen_lock`) bảo đảm mỗi lúc chỉ một thread in.

## Giao thức

| Gói | Dạng | Dùng ở đâu |
|---|---|---|
| Hiện diện | `HELLO\|<tên>\|<cổng TCP>\|<trạng thái>` (ví dụ `HELLO\|Quan\|5000\|online`) | UDP, cổng 9999, 3 giây một lần |
| Giới thiệu | `HI\|<tên>\|` | TCP, gói đầu tiên của mỗi kết nối |
| Tin nhắn | `MSG\|<độ dài tính bằng byte>\|<nội dung>` | TCP |
| File | `FILE\|<tên file>\|<kích thước>\|<byte dữ liệu>` | TCP, kết nối riêng cho mỗi lần gửi |
| Kết thúc | `BYE\|` | TCP |

TCP là dòng byte liên tục, không có ranh giới giữa các tin. Vì vậy mỗi gói bắt đầu bằng phần đầu cho biết loại và độ dài, và bên nhận đọc lặp đến khi đủ đúng số byte đó.

Chi tiết cài đặt gói tin và xử lý lỗi: <mô tả của B>.

## Xử lý lỗi

| Tình huống | Hành vi |
|---|---|
| Bên kia đóng hoặc sập khi đang chat | Báo lên màn hình và quay về dấu nhắc |
| `/chat` tới người đã offline | Báo lỗi, không crash |
| File không tồn tại, hoặc truyền giữa chừng bị đứt | Báo lỗi và xóa file dở |
| Lệnh sai | In `Unknown command. Type /help` |
| Gói UDP hoặc TCP sai định dạng | Bỏ qua, không crash |

## Giới hạn đã biết

- Chỉ nhập được ký tự ASCII (không gõ được tiếng Việt có dấu), vì phần đọc phím kế thừa từ file mẫu của đề.
- Nếu hai người cùng `/chat` nhau đúng một lúc thì sinh hai kết nối. Khi dùng chỉ cần một bên mở trước.
- Mạng Wi-Fi bật chế độ cách ly thiết bị (AP isolation) hoặc Firewall chặn broadcast thì không thấy nhau.
- Phần `#ifdef _WIN32` của `network.cpp` và `ui.cpp` viết theo cú pháp Windows, đã kiểm thử trên Linux; Windows: <kết quả thử trên Windows>.
- Giới hạn khác của A: <giới hạn của A>.
- Giới hạn khác của B: <giới hạn của B>.

## Tài liệu kèm theo

- Báo cáo: <đường dẫn báo cáo>.
- Ảnh Wireshark (gói UDP broadcast, bắt tay 3 bước TCP): <đường dẫn thư mục ảnh>.
- Video hoặc kịch bản demo: <đường dẫn demo>.