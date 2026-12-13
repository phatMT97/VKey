# VKey v4.4.0 🚀

Bản cập nhật tập trung vào **gõ tắt**, **khả năng tương thích với phần mềm khác** và **độ ổn định khi gõ nhanh**. Cách dùng từng tùy chọn xem trong [Hướng dẫn sử dụng](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md).

## Tổng quan

### ✨ Tính năng mới

- **Hoàn tác gõ tắt bằng Backspace:** gõ `bbh` + Space → `bún bò Huế `. Backspace lần đầu xoá dấu cách (gõ nhầm dấu thì gõ lại dấu đúng là xong), Backspace lần hai trở về `bbh`, kể cả khi đã gõ tiếp vài từ rồi xoá ngược về. Bật trong phần **Gõ tắt**. ([#264](https://github.com/phatMT97/VKey/issues/264), [#287](https://github.com/phatMT97/VKey/issues/287))
- **Viết hoa theo từ gõ tắt:** `BBH` → `BÚN BÒ HUẾ`, `Bbh` → `Bún bò Huế`. Muốn ra `Bún Bò Huế` như bản cũ thì bật **Viết hoa đầu từng từ**. ([#265](https://github.com/phatMT97/VKey/issues/265))
- **Khởi động lại VKey** từ menu chuột phải ở khay hệ thống, dùng khi game hay phần mềm khác chiếm mất bàn phím. ([#274](https://github.com/phatMT97/VKey/issues/274))
- **Trì hoãn khởi động cùng Windows** (0–60 giây, nên dùng 3–5 giây) trong tab **Hệ thống**. ([#274](https://github.com/phatMT97/VKey/issues/274))
- **Kiểu gửi "Tương thích WebView App"** cho ứng dụng WebView2 / Tauri bị mất chữ khi gõ.
- **Biểu tượng VKey trên thanh tác vụ** thay cho chữ "ENG" khi dùng chế độ TSF.

### 🛠️ Cải thiện và sửa lỗi

- Gõ ổn định hơn khi gõ nhanh; sửa nhiều trường hợp đặt dấu sai, nuốt phím và thêm dấu nhầm vào từ tiếng Anh. ([#267](https://github.com/phatMT97/VKey/issues/267), [#272](https://github.com/phatMT97/VKey/issues/272), [#278](https://github.com/phatMT97/VKey/issues/278), [#281](https://github.com/phatMT97/VKey/issues/281))
- Gõ tắt bung đúng hơn khi dùng VNI, gõ tắt phụ âm và sau khi xoá sửa.
- Tương thích tốt hơn với Chrome, Edge, Excel, ứng dụng Electron, PhraseExpress/AutoText, AutoHotkey và FastStone Capture. ([#273](https://github.com/phatMT97/VKey/issues/273), [#274](https://github.com/phatMT97/VKey/issues/274), [#280](https://github.com/phatMT97/VKey/issues/280))
- Kiểu gửi Clipboard và chế độ game hoạt động ổn định hơn.
- Sửa lỗi không tự khởi động cùng Windows khi chạy quyền Administrator ([#261](https://github.com/phatMT97/VKey/issues/261)) và lỗi double-click icon khay làm đổi nhầm V/E ([#266](https://github.com/phatMT97/VKey/issues/266)).

## Riêng bản Sciter

- **Kiểm tra chính tả nâng cao** (engine `engine-v1.1.1`):
  - **Hiểu ngữ cảnh câu (thử nghiệm, mới áp dụng cho một số từ):** cùng gõ `ddieu`, bình thường ra `điều`, nhưng gõ sau chữ `nói` thì ra `nói điêu`.
  - Sửa nguyên âm gõ đảo thứ tự, không còn sửa nhầm tên miền như `draw.io`; engine nhanh và nhẹ hơn.
- **Tự chọn màu giao diện:** thêm **Màu nhấn** và **Màu tiêu đề** trong **Hệ thống → Icon & màu giao diện**. ([#286](https://github.com/phatMT97/VKey/issues/286))
- Giao diện sáng dễ nhìn hơn; cửa sổ phụ, trạng thái ghim và bảng chọn màu hoạt động ổn định hơn. ([#266](https://github.com/phatMT97/VKey/issues/266), [#286](https://github.com/phatMT97/VKey/issues/286))
- Cập nhật Sciter lên 6.0.5.6.

## Riêng bản Classic

- Sửa một số lỗi UI.

## Lưu ý khi nâng cấp

- Đang dùng TSF từ bản cũ: tắt rồi bật lại **Dùng TSF cho ứng dụng** một lần (cần quyền quản trị) để biểu tượng trên thanh tác vụ xuất hiện.
- Đã bật **Chạy với quyền Admin** mà VKey không tự khởi động, hoặc **Trì hoãn khởi động** không có tác dụng: tắt rồi bật lại **Chạy với quyền Admin** trong tab **Hệ thống**.
- Phím tắt "Tạm tắt / bật bộ gõ" đổi tên thành **Tạm tắt bộ gõ** và giờ giữ nguyên chữ đang hiện trên màn hình. ([#282](https://github.com/phatMT97/VKey/issues/282))
- Chế độ TSF trong Legcord: không còn lặp chữ khi gõ tiếp vào một từ đã gõ xong; đổi lại, trong Legcord không sửa dấu được cho từ đã gõ xong. ([#245](https://github.com/phatMT97/VKey/issues/245))

## Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

## 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
