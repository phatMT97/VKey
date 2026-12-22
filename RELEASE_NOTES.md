# VKey v4.4.1 🚀

Bản cập nhật cải thiện **gõ tắt**, sửa lỗi giao diện **Classic** và bổ sung **bản dựng cho Windows on ARM**. Cách dùng từng tùy chọn xem trong [Hướng dẫn sử dụng](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md).

## Tổng quan

### ✨ Tính năng mới

- **Bản dựng cho Windows on ARM (ARM64):** máy dùng chip ARM như Snapdragon tải `VKey-arm64.zip` (Sciter) hoặc `VKeyClassic-arm64.zip` (Classic) để chạy trực tiếp, không qua lớp giả lập x64. Cập nhật tự động, tiện ích kèm theo và engine kiểm tra chính tả nâng cao đều có bản ARM64 riêng, VKey tự tải đúng bản theo máy. Máy x64 vẫn dùng `VKey-x64.zip` / `VKeyClassic-x64.zip` như trước.

- **Hỗ trợ trình duyệt nhận thêm Cốc Cốc:** extension [VKey Browser](https://github.com/phatMT97/VKey-Browser) giờ hoạt động trên Cốc Cốc như trên Chrome, tự nhớ V/E theo website và áp dụng rule **English** / **TSF tương thích** theo tên miền. Cài extension tại `coccoc://extensions`; Cốc Cốc dùng chung đăng ký của Chrome nên chỉ cần bật **Hỗ trợ trình duyệt** trong menu **Tiện ích mở rộng**. Cần bản VKey Browser mới nhất. Xem [hướng dẫn extension](https://github.com/phatMT97/VKey/blob/Main/docs/BROWSER_EXTENSION.md).

### 🛠️ Cải thiện và sửa lỗi

- **Khôi phục từ gõ tắt bằng Backspace đi theo hai nấc:** sau `bbh` + Space → `bún bò Huế `, Backspace lần đầu chỉ xoá dấu cách hoặc dấu câu vừa gõ, Backspace lần hai mới trở về `bbh`. Nhờ vậy gõ nhầm dấu chỉ cần xoá rồi gõ lại: `bbh` + Space, Backspace, `,` → `bún bò Huế,` (trước đây ra `bbh,`). Từ gõ tắt có sẵn dấu ở cuối như `tks.` vẫn khôi phục bằng một lần Backspace. ([#264](https://github.com/phatMT97/VKey/issues/264))
- **Biểu tượng V/E không còn tự đổi khi bấm vào khay hệ thống:** mở menu ở khay của một ứng dụng nằm trong danh sách loại trừ hoặc danh sách TSF không còn làm đổi chế độ V/E của ứng dụng đang gõ, và bấm vào biểu tượng VKey ngay sau đó đổi V/E đúng ngay lần đầu. Icon chữ T (nếu bật) cũng không còn tắt/bật theo mỗi lần bấm vào khay. ([#40](https://github.com/phatMT97/VKey/issues/40))
- **Tùy chọn "BS giữ chữ khi có gợi ý" đổi tên thành "Không chèn ký tự mồi":** từ v4.4.0, ở chế độ Hook, Backspace trên thanh địa chỉ đang gợi ý luôn giữ chữ (gõ `face`, nhấn Backspace vẫn còn `face`) mà không cần bật gì. Tùy chọn này chỉ còn một việc: tránh mất ký tự trong ô Email, OTP, số điện thoại ở chế độ Hook, nên tên cũ gây hiểu nhầm. Chế độ TSF không còn đọc tùy chọn này. ([#277](https://github.com/phatMT97/VKey/discussions/277))
- **Nhập danh sách từ file hỏi rõ ràng hơn:** khi nhập bảng gõ tắt, danh sách ứng dụng, từ điển cá nhân hay ngoại lệ chính tả, VKey hỏi bằng ba nút **Thêm vào / Thay thế / Hủy** thay cho Yes/No. Mặc định là **Thêm vào**; Esc hoặc đóng hộp thoại thì không đổi gì. ([#288](https://github.com/phatMT97/VKey/issues/288))
- **Gõ đúng hơn:** kiểu VNI gõ dấu trước mũ trong vần `yê` đã ra đúng (`yen16` → `yến`, `yeu16` → `yếu`); `ngoaos` → `ngoáo`; gõ lại sau Backspace không còn mất phím cuối khi thoát dấu (`pins`, Backspace, gõ lại `ns` → `pins` thay vì `pin`); chuyển hoa/thường xử lý đúng `Ĩ` và `Ũ`.
- **Chế độ V/E sau ứng dụng loại trừ:** rời một ứng dụng trong danh sách loại trừ, VKey trả lại đúng chế độ đang dùng trước đó, không còn bị giữ ở E.
- **Chế độ TSF:** kiểu gõ **Telex + VNI** và **Tự định nghĩa** hoạt động đúng, trước đây bị chuyển về Telex; Backspace ngay sau khi gõ tắt không còn bị nuốt.
- **Ngoại lệ chính tả và từ điển cá nhân:** danh sách ngoại lệ quá dài hoặc có mục không hợp lệ không còn làm mất chữ khi gõ; từ điển cá nhân vẫn có tác dụng sau khi chuyển sang ứng dụng có kiểu gõ riêng.
- **Cài đặt không còn ghi đè lẫn nhau:** thay đổi trong bảng gõ tắt, phím tắt, ngoại lệ chính tả, kiểu gõ tự định nghĩa hay từ menu khay, cùng ô **Kiểm tra chính tả nâng cao** trong cửa sổ từ điển, được giữ nguyên khi cửa sổ Cài đặt đang mở.
- **Ít ghi ổ đĩa hơn:** VKey không còn ghi lại `config.toml` mỗi lần chuyển cửa sổ.
- **Chuyển mã:** Chuyển nhanh nhận đúng phần đang bôi đen trên trình duyệt và ứng dụng không dùng ô nhập chuẩn của Windows, đồng thời không xoá ảnh hoặc file trong clipboard khi chưa bôi đen gì; chuyển file sang **Unicode tổ hợp** không còn hỏng chữ.
- **Bảng gõ tắt:** từ gõ tắt có dấu `:` hoặc bắt đầu bằng `;`, `#` không còn mất khi xuất rồi nhập lại; nội dung tiếng Việt dài không còn bị bỏ qua do tính nhầm giới hạn.
- **Cập nhật khi trình duyệt đang mở:** từ bản này VKey cập nhật được mà không cần đóng trình duyệt có extension. Nếu cập nhật không tiếp tục được, VKey tự mở lại bản đang dùng. Sau khi cập nhật, nếu **Tự khởi động lại khi crash** hoặc **Hỗ trợ trình duyệt** cần tệp kèm theo mới, VKey hỏi để tải lại (chọn **Không** thì tính năng đó được tắt và không hỏi lại), và menu hiện đúng trạng thái thật.

## Riêng bản Classic

- Nhãn không còn bị cắt phần chân chữ (`g`, `y`) ở mọi mức phóng to màn hình. ([#266](https://github.com/phatMT97/VKey/issues/266))
- **Tiếng bíp khi chuyển** hiện đủ chữ.
- Ô đánh dấu của tùy chọn con giữ đúng kiểu giao diện VKey khi bật/tắt tùy chọn cha, không còn đổi sang ô mặc định của Windows. ([#266](https://github.com/phatMT97/VKey/issues/266))
- Đóng Cài đặt khi còn cửa sổ con đang mở không còn làm Cài đặt không mở lại được. Khi một cửa sổ con đang mở, cửa sổ Cài đặt tạm khoá.
- Thoát hoặc khởi động lại VKey ngay sau khi đổi cài đặt không còn mất thay đổi; nút khôi phục mặc định của phím tắt chế độ game đã hoạt động.
- Tab **Gõ tắt:** **Viết hoa đầu từng từ** nằm ngay dưới **Tự động viết hoa theo phím**; **Khôi phục bằng Backspace** không còn hiển thị như tùy chọn con của mục đó.

## Lưu ý khi nâng cấp

- **Đang dùng extension VKey Browser trên v4.4.0:** đóng hẳn trình duyệt trước khi bấm cập nhật. Trình cập nhật của v4.4.0 đợi trình duyệt đóng, quá 2 phút sẽ dừng và VKey không tự mở lại (mở lại thủ công là dùng tiếp được bản cũ). Từ v4.4.1 không còn hạn chế này.
- Đang dùng VKey Browser trên Cốc Cốc: cập nhật cả VKey lẫn extension. Extension mới trên VKey cũ sẽ báo **VKey từ chối context**, còn extension cũ thì không nhận ra Cốc Cốc.
- Đang bật **BS giữ chữ khi có gợi ý** từ bản cũ: nên tắt, trừ khi bạn bật vì ô Email/OTP bị mất ký tự. Tùy chọn này nay tên là **Không chèn ký tự mồi**; để bật thì đặt dấu trên thanh địa chỉ đang có gợi ý có thể sai (`naa` → `naâ`). Ở chế độ Hook, Backspace giữ chữ khi có gợi ý không cần tùy chọn nào. Xem [hướng dẫn](https://github.com/phatMT97/VKey/blob/Main/docs/GUIDE.md#backspace-suggest). ([#277](https://github.com/phatMT97/VKey/discussions/277))
- Đang bật **Khôi phục từ gõ tắt khi nhấn Backspace**: từ bản này cần nhấn Backspace thêm một lần (lần đầu xoá dấu cách hoặc dấu câu).
- Máy Windows on ARM đang chạy bản x64: VKey tiếp tục tự cập nhật bản x64. Muốn chuyển sang bản ARM64, tải gói `-arm64` và cài thủ công một lần: thoát VKey, giải nén vào thư mục riêng rồi chạy file trong thư mục đó.

## Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

## 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
