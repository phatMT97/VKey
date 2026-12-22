# VKey v4.4.1 🚀

Bản cập nhật giúp VKey **ít sửa nhầm từ tiếng Anh hơn**, sửa nhiều lỗi khi gõ và có thêm **bản cho Windows on ARM**. Cách dùng từng tùy chọn xem trong [Hướng dẫn sử dụng](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md).

## ✨ Tính năng mới

- **Windows on ARM:** máy dùng chip ARM như Snapdragon tải `VKey-arm64.zip` hoặc `VKeyClassic-arm64.zip`. Máy thường vẫn dùng bản `x64` như trước.
- **Cốc Cốc:** extension [VKey Browser](https://github.com/phatMT97/VKey-Browser) giờ dùng được trên Cốc Cốc. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/BROWSER_EXTENSION.md).

## 🛠️ Cải thiện và sửa lỗi

- **Gõ tắt:** gõ nhầm dấu câu thì Backspace một lần để xoá dấu, hai lần để trở về từ gõ tắt. ([#264](https://github.com/phatMT97/VKey/issues/264))
- **Chế độ V/E:** không còn tự đổi khi bấm khay hệ thống hoặc sau khi rời ứng dụng loại trừ. ([#40](https://github.com/phatMT97/VKey/issues/40))
- **Gõ đúng hơn:** `yen16` → `yến`, `ngoaos` → `ngoáo`.
- **Chế độ TSF:** dùng được kiểu gõ **Telex + VNI** và **Tự định nghĩa**.
- **Trình duyệt:** biểu tượng V/E trên extension đổi gần như ngay; VKey cập nhật được mà không cần đóng trình duyệt.
- **Chuyển mã nhanh:** nhận đúng phần bôi đen ở nhiều ứng dụng hơn, không làm mất ảnh hoặc file đã copy.
- **Cài đặt:** các cửa sổ không còn ghi đè thay đổi của nhau.
- **Nhập danh sách từ file:** chọn rõ **Thêm vào / Thay thế / Hủy**. ([#288](https://github.com/phatMT97/VKey/issues/288))
- **Bảng gõ tắt:** từ có dấu `:`, `;`, `#` không còn mất khi xuất rồi nhập lại.
- Tùy chọn "BS giữ chữ khi có gợi ý" đổi tên thành **Không chèn ký tự mồi**. ([#277](https://github.com/phatMT97/VKey/discussions/277))

## Riêng bản Sciter

- **Kiểm tra chính tả nâng cao** ít sửa nhầm từ tiếng Anh hơn khi gõ Telex: `effort`, `chief`, `Manus`, `Regus`, `OKR` giữ nguyên.
- Cập nhật Sciter lên 6.0.5.9.

## Riêng bản Classic

- Sửa chữ bị cắt chân và ô đánh dấu hiển thị sai. ([#266](https://github.com/phatMT97/VKey/issues/266))
- Sửa lỗi Cài đặt không mở lại được, và lỗi mất thay đổi khi thoát ngay sau khi chỉnh.

## Lưu ý khi nâng cấp

- **Đang dùng extension VKey Browser:** đóng hẳn trình duyệt trước khi cập nhật từ v4.4.0. Từ bản này trở đi không cần nữa.
- **Dùng Cốc Cốc:** cập nhật cả VKey lẫn extension.
- **Đang bật "BS giữ chữ khi có gợi ý":** nên tắt, trừ khi bạn bật vì bị mất chữ ở ô Email hoặc OTP. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md#backspace-suggest).
- **Máy ARM đang chạy bản x64:** muốn chuyển sang bản ARM64 thì tải về và cài thủ công một lần.

## Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

## 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
