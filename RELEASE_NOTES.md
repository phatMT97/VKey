# VKey v4.4.1 🚀

Bản cập nhật giúp VKey **ít sửa nhầm từ tiếng Anh hơn**, sửa nhiều lỗi khi gõ và có thêm **bản cho Windows on ARM**. Cách dùng từng tùy chọn xem trong [Hướng dẫn sử dụng](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md).

## ✨ Tính năng mới

- **Windows on ARM:** máy dùng chip ARM như Snapdragon tải `VKey-arm64.zip` hoặc `VKeyClassic-arm64.zip`. Máy thường vẫn dùng bản `x64` như trước.
- **Cốc Cốc:** extension [VKey Browser](https://github.com/phatMT97/VKey-Browser) giờ dùng được trên Cốc Cốc. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/BROWSER_EXTENSION.md).

## 🛠️ Cải thiện và sửa lỗi

- **Gõ tắt:** gõ nhầm dấu câu thì Backspace một lần để xoá dấu, hai lần để trở về từ gõ tắt. ([#264](https://github.com/phatMT97/VKey/issues/264))
- **Chế độ V/E:** không còn tự đổi khi bấm khay hệ thống hoặc sau khi rời ứng dụng loại trừ. ([#40](https://github.com/phatMT97/VKey/issues/40))
- **Gõ đúng hơn:** `yen16` → `yến`, `tua26n` → `tuần`, `ngoaos` → `ngoáo`.
- **Sửa từ vừa gõ:** Backspace quay lại từ trước rồi thêm dấu không còn làm sai từ đó.
- **Hủy từ đang gõ bằng Esc:** gõ tắt không còn bung ra sau đó, và xoá đủ chữ ở mọi bảng mã.
- **Chế độ TSF:** dùng được kiểu gõ **Telex + VNI** và **Tự định nghĩa**; từ ngoại lệ có tác dụng cả khi không dùng engine Nâng cao.
- **Trình duyệt:** biểu tượng V/E trên extension đổi gần như ngay; VKey cập nhật được mà không cần đóng trình duyệt.
- **Chuyển mã nhanh:** nhận đúng phần bôi đen ở nhiều ứng dụng hơn, không làm mất ảnh hoặc file đã copy; đổi hoa/thường hay bỏ dấu với TCVN3, VNI không còn ra sai chữ. Phím tắt phải kèm Ctrl, Alt hoặc Win, trừ F1–F24.
- **Chuyển mã file:** file `.rtf` được chuyển thật và giữ nguyên định dạng, file lẫn nhiều font thì chỉ chuyển phần thuộc bảng mã nguồn, chọn nhầm bảng mã nguồn thì báo chứ không ghi file; chuyển xong bạn tự đổi font. Không còn hỏng dấu ngoặc kép và file UTF-16, hỏi lại trước khi ghi đè.
- **Bảng mã:** đổi xong không còn tự quay về bảng cũ; **Unicode tổ hợp** không còn sai chữ `ă`, `ơ`, `ư` có dấu.
- **Cài đặt:** các cửa sổ không còn ghi đè thay đổi của nhau.
- **Giao diện tiếng Anh:** đã dịch đủ mọi hộp và thông báo.
- **Chế độ mặc định:** bỏ mục **Ghi nhớ** vì nó chạy y hệt **Tiếng Việt**. Muốn nhớ V/E của từng ứng dụng thì bật **Lưu chế độ gõ theo app**.
- **Nhập danh sách từ file:** chọn rõ **Thêm vào / Thay thế / Hủy**; file không hợp lệ không còn làm mất danh sách đang có. ([#288](https://github.com/phatMT97/VKey/issues/288))
- **Thêm ứng dụng bằng đường dẫn:** dán đường dẫn dài, có dấu ngoặc kép hoặc kèm tham số vẫn nhận đúng tên.
- **Bảng gõ tắt:** từ có dấu `:`, `;`, `#` không còn mất khi xuất rồi nhập lại.
- **Chạy với quyền Admin:** mở VKey lần nữa sẽ hiện Cài đặt; bấm **Không** ở hộp hỏi quyền của Windows không còn làm mất tự khởi động.
- VKey không còn xoá nhầm file `..._old` của bạn nằm cạnh `VKey.exe`.
- Tùy chọn "BS giữ chữ khi có gợi ý" đổi tên thành **Không chèn ký tự mồi**. ([#277](https://github.com/phatMT97/VKey/discussions/277))

## Riêng bản Sciter

- **Kiểm tra chính tả nâng cao** ít sửa nhầm từ tiếng Anh hơn khi gõ Telex: `effort`, `chief`, `Manus`, `Regus`, `OKR` giữ nguyên.
- Tự động cài engine Nâng cao không còn thất bại ở một số thư mục cài đặt.
- Khung ghi phím trong hộp **Phím tắt** đọc được cả ở giao diện sáng.
- Nhập danh sách ứng dụng loại trừ hoặc TSF không còn làm cửa sổ tự đóng đột ngột.
- Nút bánh răng của kiểu gõ **Tự định nghĩa** không còn bị ẩn khi mở Cài đặt.
- Cập nhật Sciter lên 6.0.5.9.

## Riêng bản Classic

- Sửa chữ bị cắt chân và ô đánh dấu hiển thị sai. ([#266](https://github.com/phatMT97/VKey/issues/266))
- Sửa lỗi Cài đặt không mở lại được, và lỗi mất thay đổi khi thoát ngay sau khi chỉnh.
- Hộp **Phím tắt** không còn cao quá màn hình khi phóng to 150 %, và không còn giữ VKey lại khi thoát.
- Mở **Bảng gõ tắt** hai lần không còn làm mất mục vừa thêm.
- Nhãn và ô chọn trong hộp Cài đặt, Chuyển mã, Tuỳ chỉnh theo ứng dụng không còn bị cụt chữ, kể cả khi phóng to màn hình.

## Lưu ý khi nâng cấp

- **Đang dùng Kiểm tra chính tả nâng cao:** bản này dùng engine mới nên lần mở đầu tiên sau khi cập nhật, VKey sẽ hỏi cài lại engine. Chọn **Tải và cài đặt tự động** để giữ chế độ Nâng cao.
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
