# VKey v4.4.0 🚀

Bản cập nhật tập trung vào **gõ tắt**, **khả năng tương thích với phần mềm khác** và **độ ổn định khi gõ nhanh**.

Các tùy chọn mới có ở cả bản Sciter và Classic. Riêng **Kiểm tra chính tả nâng cao** và **Màu giao diện** chỉ có ở bản Sciter.

### ✨ Tính năng mới

#### Gõ tắt linh hoạt hơn

- **Hoàn tác gõ tắt bằng Backspace:** gõ `bbh` → `bún bò Huế`, nhấn Backspace ngay sau nội dung vừa bung để trở về `bbh` rồi sửa tiếp, không giới hạn thời gian. Bật trong **Gõ tắt → Khôi phục từ gõ tắt khi nhấn Backspace**. ([#264](https://github.com/phatMT97/VKey/issues/264))
- **Hoàn tác gõ tắt cả khi đã gõ tiếp:** gõ thêm vài từ sau nội dung vừa bung (tối đa 12 từ, có thể có dấu `,` và `.`), rồi xoá ngược từng phím về đúng chỗ đó thì lần Backspace kế tiếp vẫn khôi phục từ gõ tắt, ở cả chế độ Hook lẫn TSF. Giữ phím Backspace thì không khôi phục, chỉ xoá như bình thường. ([#287](https://github.com/phatMT97/VKey/issues/287))
- **Sửa từ gõ tắt sau khi xoá:** xoá lùi vào một từ vừa gõ, sửa lại thành từ gõ tắt khác thì vẫn bung đúng, ở cả chế độ Hook lẫn TSF. ([#264](https://github.com/phatMT97/VKey/issues/264))
- **Viết hoa theo từ gõ tắt** (khi bật **Tự động viết hoa theo phím tắt**):
  - `BBH` → `BÚN BÒ HUẾ`, kể cả khi nội dung gõ tắt đã có sẵn chữ hoa.
  - `Bbh` giờ ra `Bún bò Huế` thay vì `Bún Bò Huế` như bản cũ. Muốn giữ cách cũ thì bật **Viết hoa đầu từng từ**.
  - Từ gõ tắt ở đầu câu được viết hoa chữ đầu khi bật **Viết hoa chữ cái đầu câu**.
  ([#265](https://github.com/phatMT97/VKey/issues/265))
- Từ gõ tắt vẫn bung đúng khi dùng kiểu gõ VNI, khi bật gõ tắt phụ âm (ví dụ từ gõ tắt `fag` đang hiện trên màn hình là `fang`) và khi có chứa phím `[` `]` của Telex.

#### Hệ thống

- **Khởi động lại VKey từ khay hệ thống:** chọn **Khởi động lại** trong menu chuột phải. Khi game, AutoText hay RDP chiếm mất hook bàn phím, chỉ cần một lần bấm để VKey lấy lại quyền xử lý phím. ([#274](https://github.com/phatMT97/VKey/issues/274))
- **Trì hoãn khởi động cùng Windows:** chọn 0, 3, 5, 10, 15, 30 hoặc 60 giây trong **Hệ thống → Trì hoãn khởi động** (nên dùng 3–5 giây) để VKey khởi động sau các phần mềm chạy nền khác. ([#274](https://github.com/phatMT97/VKey/issues/274))
- **Kiểu gửi "Tương thích WebView App":** dành cho ứng dụng WebView2 / Tauri. Sửa lỗi mất chữ trong terminal nhúng như Mooring (gõ `nhâ` ra `nâ`). Chọn trong **Cấu hình từng app/Clipboard → Kiểu gửi**.
- **Biểu tượng VKey trên thanh tác vụ khi dùng TSF:** trong ứng dụng chạy chế độ TSF, chỗ chữ `ENG` trên thanh tác vụ giờ là biểu tượng VKey (hình tròn có chữ V), bên cạnh là biểu tượng **V**/**E** cho biết đang gõ tiếng Việt hay tiếng Anh; bấm vào biểu tượng V/E để chuyển. Nếu đang dùng TSF từ bản cũ, hãy tắt rồi bật lại **Dùng TSF cho ứng dụng** một lần (cần quyền quản trị) để biểu tượng xuất hiện.
- Cập nhật Sciter lên 6.0.5.6; tab **Thông tin** hiển thị phiên bản Sciter đang dùng.

#### Giao diện

- **Tự chọn màu giao diện:** trong **Hệ thống → Icon & màu giao diện** có thêm **Màu nhấn** (màu của nút, công tắc, thanh trượt) và **Màu tiêu đề** (màu chữ tiêu đề cửa sổ). Bấm **Mặc định** để trở về màu gốc. Bảng điều khiển đổi màu ngay; các cửa sổ phụ đang mở nhận màu mới ở lần mở sau. ([#286](https://github.com/phatMT97/VKey/issues/286))

#### Kiểm tra chính tả nâng cao (engine `engine-v1.1.1`)

- **Hiểu ngữ cảnh câu (thử nghiệm, mới áp dụng cho một số từ):** gõ `ddieu` rồi kết thúc từ thì ra `điều`, nhưng gõ sau chữ `nói` thì ra `nói điêu`.
- Tự sửa các nguyên âm gõ đảo thứ tự dựa trên từ điển khi kết thúc từ.
- Không còn tự sửa nhầm tên miền, tên tệp sau dấu chấm như `draw.io`. Gõ tiếng Việt ngay sau dấu chấm (`TP.Hồ`) vẫn bình thường.
- Nhận diện nhanh hơn, file `vkey_engine.dll` nhỏ hơn (từ ~1 MB xuống 650 KB).

### 🛠️ Sửa lỗi

#### Tương thích với phần mềm khác

- Phần mềm gõ tắt khác (PhraseExpress, AutoText…) bung nội dung không còn bị cụt chữ: VKey không can thiệp vào phím Backspace/Delete do phần mềm khác gửi. Phím chữ do AutoHotkey hay auto keyboard gửi vẫn được bỏ dấu tiếng Việt như bình thường. ([#274](https://github.com/phatMT97/VKey/issues/274))
- FastStone Capture (và các công cụ chạy nền tương tự) không còn làm ngắt từ đang gõ khiến không bỏ được dấu. ([#273](https://github.com/phatMT97/VKey/issues/273))
- Sửa lỗi Backspace xoá hai lần trên Chrome. ([#280](https://github.com/phatMT97/VKey/issues/280)) Lưu ý: trong ô có gợi ý tự hoàn thành (như thanh địa chỉ), Backspace giờ chỉ xoá phần gợi ý; nếu gõ tiếp ngay chữ đó, dấu có thể đặt sai cho tới từ sau.
- Gõ trong Excel không còn bị gợi ý tự hoàn thành ăn mất chữ.
- Giữ Ctrl+Shift rồi bấm chuột không còn vô tình chuyển V/E.
- Chế độ TSF trên Chrome, Edge và ứng dụng Electron: gõ tiếp ngay sau một từ vừa kết thúc không còn bị lặp chữ. Đổi lại, ở các ứng dụng này không sửa dấu được cho từ đã gõ xong (Backspace vào lại từ đó).

#### Gõ phím

- Cải thiện độ ổn định: gõ rất nhanh (trên 120 từ/phút) ở chế độ Hook không còn bị lặp hoặc lẫn thứ tự ký tự.
- Nhấn Ctrl, Alt hoặc Win ngay sau khi gõ một từ không còn làm VKey xoá nhầm cả từ hoặc nhiều dòng phía trên. ([#267](https://github.com/phatMT97/VKey/issues/267))
- Đặt lại dấu thanh được sau khi gõ dấu câu. ([#281](https://github.com/phatMT97/VKey/issues/281))
- **Tạm tắt bộ gõ** giữ nguyên chữ đang hiện trên màn hình, không còn khôi phục về phím gốc như **Hủy từ đang gõ**. Phím tắt này được đổi tên từ "Tạm tắt / bật bộ gõ". ([#282](https://github.com/phatMT97/VKey/issues/282))
- Sửa lỗi đặt `đ` sai chỗ; các chữ viết tắt như `hdsd` được giữ nguyên. ([#272](https://github.com/phatMT97/VKey/issues/272))
- Từ tiếng Anh bắt đầu bằng `per-`, `use-` (`perfect`, `person`, `user`) không còn bị thêm dấu nhầm.
- Gõ dấu thanh trước dấu mũ/móc vẫn ra đúng chữ: `luujw` → `lựu`, `buofom` → `buồm`, `yense` → `yến`.
- Sửa lỗi không gõ được `thoắng` ([#278](https://github.com/phatMT97/VKey/issues/278)) và lỗi nuốt phím khi gõ lặp nguyên âm sau nguyên âm ba.
- Chế độ game: nhấn Shift+phím (ví dụ `Shift+W`) không còn bị mất Shift.

#### Hệ thống và giao diện

- Sửa lỗi không tự khởi động cùng Windows khi chạy với quyền Administrator. ([#261](https://github.com/phatMT97/VKey/issues/261)) Nếu đã bật **Chạy với quyền Admin** từ bản cũ mà VKey vẫn không tự khởi động, hoặc **Trì hoãn khởi động** không có tác dụng, hãy tắt rồi bật lại **Chạy với quyền Admin** trong tab **Hệ thống**.
- Double-click vào icon khay để mở bảng cài đặt không còn làm đổi nhầm V/E. ([#266](https://github.com/phatMT97/VKey/issues/266))
- Giao diện sáng dùng màu nền mới dễ nhìn hơn thay cho trắng tinh; cải thiện độ tương phản, bố cục, cuộn trang và trạng thái E/V. ([#266](https://github.com/phatMT97/VKey/issues/266))
- Cửa sổ phụ không còn luôn nằm trên cùng, không còn mở trùng nhiều cửa sổ; trạng thái ghim được đồng bộ; thu nhỏ và khôi phục từ thanh tác vụ hoạt động bình thường.
- Hướng dẫn tải engine thủ công mở đúng trang phát hành và nhắc tải kèm file chữ ký.
- **Công cụ chuyển mã** nhớ trạng thái ghim: đã ghim thì lần mở sau vẫn ghim. ([#286](https://github.com/phatMT97/VKey/issues/286))
- Bảng chọn màu (icon V/E, màu nhấn, màu tiêu đề) tự điền hàng **Custom colors** bằng các màu đang dùng và màu vừa chọn, không còn chỉ giữ được một màu. ([#286](https://github.com/phatMT97/VKey/issues/286))
- Hai ô **Chế độ mặc định** và **Trì hoãn khởi động** rộng bằng nhau; lựa chọn "Không trễ (0s)" đổi thành "0 giây" cho đồng bộ, kèm chú thích trong tooltip. ([#286](https://github.com/phatMT97/VKey/issues/286))
- **Bật debug log** giờ ghi cả hoạt động của Bảng điều khiển và các cửa sổ phụ vào file riêng `VKey_Modern-UI_*.log`, có hiệu lực ngay khi bật. Nếu gặp lỗi cửa sổ đã ghim bị mất ghim sau khi bấm Show Desktop (Win + D), hãy bật debug log, làm lại thao tác rồi gửi kèm file này. ([#286](https://github.com/phatMT97/VKey/issues/286))

### Chữ ký số

Cả Sciter và Classic đều **chưa được ký Authenticode**, nên Windows SmartScreen hoặc phần mềm diệt virus có thể cảnh báo. Các gói cập nhật vẫn được xác minh bằng chữ ký gói của dự án trước khi cài.

### 🛡️ VirusTotal

Kết quả quét theo SHA-256 sẽ được cập nhật sau khi phát hành. Xem [hướng dẫn kiểm tra bản tải](https://github.com/phatMT97/VKey/blob/Main/docs/ANTIVIRUS.md).

---

*Cảm ơn bạn đã tin tưởng và lựa chọn VKey! Mọi đóng góp của bạn đều là nguồn động lực lớn giúp bộ gõ ngày càng hoàn thiện hơn.* ❤️
