# LAN Chat & File Sharing

Chương trình chat dòng lệnh ngang hàng (peer-to-peer) trên mạng LAN, viết bằng C++.
Mọi người cùng chạy một chương trình. Chương trình tự tìm người trong mạng, cho chọn người để chat và gửi file.

- **UDP**: tự tìm người và báo trạng thái (phát `HELLO` mỗi 3 giây, nghe trên cổng 9999).
- **TCP**: chat và gửi file (không được mất byte nào).

Bài tập môn Mạng máy tính: *Socket Programming Project – LAN Chat & File Sharing (TCP + UDP)*.

## Thành viên

| Người | Họ tên | MSSV | Phần việc |
|---|---|---|---|
| A | Lê Ngọc Vũ Nhất | 25120113 | Tìm người bằng UDP, trạng thái, gửi/nhận file |
| B | Phùng Đức Tâm | 25120135 | Gói tin TCP, framing, chat nhiều người |
| C | Trần Khánh Hoàng Nam | 25120106 | Giao diện, các lệnh, `main`, README, báo cáo |

## Yêu cầu

- Trình biên dịch g++ hỗ trợ C++17, có `std::thread`.
- Hệ điều hành đã thử: window, ubuntu.
- Phiên bản g++ đã thử: GCC 11.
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
| 9 | Tắt bên gửi giữa chừng khi đang gửi file | Không còn file dở trong `downloads/` |
| 10 | Tắt một bên khi đang chat | Bên còn lại báo `disconnected` và quay về dấu nhắc |
| 11 | `/chat` tới người đã offline | Báo lỗi, không crash |
| 12 | Gõ lệnh sai, ví dụ `/abc` | In `Unknown command. Type /help` |
| 13 | `--port abc` | In lỗi, không crash |

Kết quả kiểm thử thực tế: Đã ra kết quả đúng.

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
