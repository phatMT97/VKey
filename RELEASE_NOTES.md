# VKey v4.4.2 🚀

Bản cập nhật giúp VKey chạy nhẹ hơn và gõ chính xác hơn.

## 🛠️ Cải thiện và sửa lỗi

- Tối ưu cách VKey tương tác với Windows khi chuyển qua lại giữa các ứng dụng.
- Sửa một số lỗi liên quan tới khởi động VKey.
- Cải tiến hook giúp mượt mà hơn.
- Icon nổi và thông báo của VKey hiện đúng cỡ trên màn hình 2K, 4K.
- Phần giải thích của các mục trong Cài đặt được viết lại cho rõ và dễ hiểu hơn.
- Cải thiện khả năng gõ kết hợp với tiếng Anh: gõ Telex các từ như `results`, `designs`, `tasks`, `writer` không còn mất chữ.
- Kiểu VNI không còn làm mất số trong các mã như `A1B1`.
- Đặt dấu đúng ở `moóc`, `goòng`, `voọc` kể cả khi gõ dấu giữa chừng.

## Riêng bản Sciter

- **Kiểm tra chính tả nâng cao** không còn đổi nhầm nhiều từ đã gõ đúng, như `ngắn ngủi`, `trồng trọt`, `ngại ngùng`, `le lói`. Gõ Telex `const`, `config` cũng được giữ nguyên.
- Gõ sót một dấu được sửa đúng nhiều hơn, như `nươc` → `nước`, `viêc` → `việc`, `đén` → `đến`.
- VKey nhìn cả từ đứng trước để chọn chữ: `chủ nhât` → `chủ nhật`, nhưng `duy nhât` → `duy nhất`.
- **Tự ghi nhớ từ bạn muốn giữ nguyên:** VKey sửa `Adam` thành `Dâm`? Xóa đi, gõ lại `Adam` rồi viết tiếp, từ đó về sau VKey giữ nguyên từ này. Xem lại, xóa bớt từ đã nhớ hoặc tắt tính năng trong **Từ điển & Loại trừ chính tả**.
- Ở mức Nâng cao, thêm `hđ` vào **Loại trừ chính tả** không còn làm `hđlđ`, `hđnd` ra `hdlđ`, `hdnd`.
- Fix một số bug UI.

## Lưu ý khi nâng cấp

- **Đang dùng Kiểm tra chính tả nâng cao:** lần đầu mở VKey sau khi cập nhật sẽ có hộp hỏi cài lại engine, chọn **Tải và cài đặt tự động**.

## Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

## 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
