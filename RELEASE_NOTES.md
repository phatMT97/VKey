# VKey v4.4.1 🚀

Bản cập nhật giúp VKey **ít sửa nhầm tiếng Anh hơn**, gõ ổn định hơn và có thêm **bản cho Windows on ARM**. Cách dùng từng tùy chọn xem trong [Hướng dẫn sử dụng](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md).

## ✨ Tính năng mới

- **Windows on ARM:** máy dùng chip ARM như Snapdragon tải `VKey-arm64.zip` hoặc `VKeyClassic-arm64.zip`. Máy thường vẫn dùng bản `x64` như trước.
- **Cốc Cốc:** extension [VKey Browser](https://github.com/phatMT97/VKey-Browser) giờ dùng được trên Cốc Cốc. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/BROWSER_EXTENSION.md).

## 🛠️ Cải thiện và sửa lỗi

- Gõ ổn định hơn, sửa một số trường hợp đặt dấu sai như `yen16` → `yến`.
- **Hoàn tác gõ tắt:** Backspace lần đầu chỉ xoá dấu cách hoặc dấu câu vừa gõ, lần thứ hai mới trở về từ gõ tắt. ([#264](https://github.com/phatMT97/VKey/issues/264))
- Chế độ V/E không còn tự đổi khi bấm khay hệ thống hoặc sau khi rời ứng dụng loại trừ. ([#40](https://github.com/phatMT97/VKey/issues/40))
- Chế độ TSF dùng được kiểu gõ **Telex + VNI** và **Tự định nghĩa**.
- **Chuyển mã nhanh** dùng được ở nhiều ứng dụng hơn và không làm mất ảnh hoặc file đang copy.
- Nhập danh sách từ file hỏi rõ **Thêm vào** hay **Thay thế**. ([#288](https://github.com/phatMT97/VKey/issues/288))
- Biểu tượng V/E của extension trên trình duyệt đổi nhanh hơn.
- Cải thiện giao diện và sửa nhiều lỗi nhỏ.

## Riêng bản Sciter

- **Kiểm tra chính tả nâng cao** không còn sửa nhầm nhiều từ tiếng Anh khi gõ Telex: `error`, `issue`, `office`, `current`, `things`, `OKR` giờ giữ nguyên.
- Cũng ở chế độ này, đặt dấu đúng hơn, như `ro26i` → `rồi`, `tha16y` → `thấy`; xoá vài chữ cuối rồi gõ lại ít bị mất dấu hơn.

## Riêng bản Classic

- Sửa một số lỗi giao diện. ([#266](https://github.com/phatMT97/VKey/issues/266))

## Lưu ý khi nâng cấp

- **Đang dùng Kiểm tra chính tả nâng cao:** lần đầu mở VKey sau khi cập nhật sẽ có hộp hỏi cài lại engine, chọn **Tải và cài đặt tự động**.
- **Đang dùng extension VKey Browser:** đóng hẳn trình duyệt trước khi cập nhật lần này. Các lần sau không cần nữa.
- **Dùng Cốc Cốc:** cập nhật cả VKey lẫn extension.
- **BS giữ chữ khi có gợi ý** đổi tên thành **Không chèn ký tự mồi**. Nên tắt, trừ khi bạn bị mất chữ ở ô Email hoặc OTP. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md#backspace-suggest). ([#277](https://github.com/phatMT97/VKey/discussions/277))
- **Máy ARM đang chạy bản x64:** muốn chuyển sang bản ARM64 thì tải về và cài thủ công một lần.

## Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

## 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
