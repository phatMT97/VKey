# VKey Browser extension

> [!WARNING]
> **Experimental feature:** the extension is not yet distributed through the
> Chrome Web Store or Firefox AMO. Enable **Hỗ trợ trình duyệt** in VKey's
> **Tiện ích mở rộng** menu; VKey can download the matching `VKeyBrowserHost.exe`.

Popup báo chưa kết nối được VKey? Xem [Xử lý lỗi kết nối](#xử-lý-lỗi-kết-nối).

VKey can restore a per-domain V/E mode for the current browser session and
accept persistent hard routes from the companion
[VKey Browser](https://github.com/phatMT97/VKey-Browser) extension.

The extension offers three routes:

- **Remember V/E from hotkey:** after an accepted V/E toggle, the native host
  returns only the resulting mode and active hostname. The extension remembers
  that pair for the current browser session and restores it on tab focus. V or E
  can also be picked in the popup.
- **English (hard):** force English for the configured domain and block V/E
  toggles while the rule is active.
- **TSF compatibility (hard):** route the configured domain through VKey TSF.
  This is intended for
  browser editors that duplicate or attach replacement text after emoji, such
  as the XenForo cases reported in issue #92. VKey's TSF application support
  must be enabled; otherwise this route safely falls back to the normal hook.

Learned V/E state lives in extension `storage.session` and is cleared when the
browser closes/restarts, unless the user turns on
**Giữ trạng thái V/E đã học sau khi restart**, which keeps it in `storage.local`.
Hard rules live in extension `storage.local` and remain until the user removes
them. VKey does not write learned browser domains into its TOML config. While
browser context routing is active, the same hotkey is not also persisted as a
browser-wide Smart Switch entry such as `chrome.exe`; when the extension is
paused, normal app-level Smart Switch behavior resumes.

## Yêu cầu

- Windows 10/11 và VKey từ bản 4.4.0 (Cốc Cốc cần từ bản 4.4.1), đã bật mục
  **Hỗ trợ trình duyệt** trong menu **Tiện ích mở rộng**. VKey sẽ hỏi tải
  `VKeyBrowserHost.exe` nếu chưa có.
- File `vkey-browser-chrome-<version>.zip` từ trang
  [Releases](https://github.com/phatMT97/VKey-Browser/releases/latest) của
  VKey-Browser, đã giải nén; thư mục được chọn khi cài phải chứa `manifest.json`.
  Riêng Firefox cần mã nguồn của repo
  [VKey-Browser](https://github.com/phatMT97/VKey-Browser).
- Muốn dùng route **TSF tương thích**, bật **Dùng TSF cho ứng dụng** trong cài đặt
  VKey (bản Classic ghi là **Dùng TSF cho danh sách**).

Khi bật Hỗ trợ trình duyệt, VKey tạo native-messaging manifest theo user tại
`%APPDATA%\VKey\native-messaging` và đăng ký cho Chrome, Edge, Brave, Vivaldi,
Opera và Firefox sau khi xác thực file. VKey đăng ký lại khi khởi động nếu tùy
chọn đang bật và file vẫn hợp lệ. Manifest trỏ tới ứng dụng VKey; mỗi lần trình
duyệt kết nối, VKey kiểm tra `VKeyBrowserHost.exe` rồi chuyển tiếp kết nối tới
file đã xác thực.

## Cài trên Chrome, Edge, Brave, Vivaldi, Opera hoặc Cốc Cốc

1. Bật **Hỗ trợ trình duyệt** trong menu **Tiện ích mở rộng** của VKey; chấp
   nhận tải file nếu được hỏi.
2. Mở trang quản lý extension:
   - Chrome: `chrome://extensions`
   - Edge: `edge://extensions`
   - Brave: `brave://extensions`
   - Vivaldi: `vivaldi://extensions`
   - Opera: `opera://extensions`
   - Cốc Cốc: `coccoc://extensions` (Cốc Cốc dùng chung đăng ký native
     messaging của Chrome nên không cần đăng ký riêng)
3. Bật **Developer mode**.
4. Chọn **Load unpacked** và chọn thư mục vừa giải nén, nơi có `manifest.json`.
5. Ghim VKey Browser lên toolbar để đổi route của trang hiện tại.

## Cài tạm trên Firefox

1. Chạy VKey một lần như bước 1 phía trên.
2. Trong thư mục VKey-Browser, chạy `npm run build:firefox` để tạo manifest
   dùng `background.scripts` riêng cho Firefox.
3. Mở `about:debugging#/runtime/this-firefox`.
4. Chọn **Load Temporary Add-on** rồi chọn `dist/firefox/manifest.json`.

Không chọn `manifest.json` ở thư mục gốc cho Firefox; file đó là gói Chromium
Manifest V3 và chỉ khai báo `background.service_worker`.

Firefox sẽ gỡ temporary add-on khi khởi động lại; cần load lại cho đến khi có
bản XPI được ký qua AMO.

## Sử dụng

Extension có ba lựa chọn:

- **Tự nhớ V/E theo hotkey:** hostname chưa biết kế thừa trạng thái hiện tại.
  Sau khi người dùng đổi V/E bằng hotkey hoặc chọn thẳng trong popup, extension
  nhớ kết quả trong phiên và khôi phục khi quay lại hostname đó.
- **Luôn gõ English (hard):** khóa E và chặn hotkey đổi V/E trên hostname.
- **TSF tương thích (hard):** cố định TSF cho editor/forum bị lỗi với hook; V/E
  vẫn được nhớ theo hotkey độc lập với lựa chọn engine.

Công tắc **Bật điều hướng theo website** được bật mặc định và có ở cả popup lẫn
trang quản lý tên miền. Khi tắt, extension giữ nguyên cả session mode lẫn hard
rule nhưng xóa context hiệu lực khỏi NexusKey; bật lại sẽ áp dụng chúng ngay.

Rule được áp dụng cho hostname và các subdomain của nó. Extension theo dõi đổi
tab, navigation và focus cửa sổ, nên không cần mở popup lại sau mỗi lần chuyển.

Tab mới và các trang riêng của trình duyệt dùng chung một mục; mặc định extension
không can thiệp ở đó. Nếu hay gõ địa chỉ ở tab mới, bấm
**Khóa English cho tab mới** trong trang quản lý tên miền: các trang này sẽ luôn ở
E, còn V/E của từng website vẫn giữ nguyên.

Ví dụ:

1. Trên `google.com`, nhấn hotkey để chuyển sang V.
2. Trên `github.com`, nhấn hotkey để chuyển sang E.
3. Chuyển tab Google → GitHub → Google: VKey tự đổi V → E → V trong phiên.
4. Đặt `facebook.com` thành **Luôn gõ English (hard)** nếu muốn hostname đó luôn ở E
   và hotkey không thay đổi rule.

## Xử lý lỗi kết nối

Khi extension chưa làm việc được với VKey, icon của nó hiện dấu `!`. Mở popup để
xem trạng thái, lý do và cách xử lý (từ extension 0.3.0):

- **Chưa kết nối VKey:** trình duyệt chưa mở được phần hỗ trợ của VKey.
  - Trong menu VKey, bật **Tiện ích mở rộng → Hỗ trợ trình duyệt** và đồng ý nếu
    VKey hỏi tải `VKeyBrowserHost.exe`. Nếu mục này đang bật, tắt rồi bật lại.
  - File đó phải đúng phiên bản và nằm cạnh file VKey đang chạy, nên mục trên có
    thể tự tắt sau khi cập nhật VKey. Khi đó chỉ cần bật lại.
  - Nếu vừa chuyển VKey sang thư mục khác, mở VKey một lần từ thư mục mới.
- **VKey từ chối kết nối:** thường do VKey đang cài cũ hơn extension. Hãy cập
  nhật VKey; Cốc Cốc cần từ bản 4.4.1.
- **Extension không phản hồi:** bấm **Reload** ở VKey Browser trong trang quản lý
  extension của trình duyệt.

Không cần khởi động lại trình duyệt: extension tự thử lại, và thử lại ngay khi mở
popup hoặc quay lại cửa sổ trình duyệt.

Nếu popup báo **Đã kết nối VKey** mà V/E không đổi theo website:

- Kiểm tra VKey có đang chạy không (icon ở khay hệ thống). Khi VKey đã thoát,
  popup vẫn có thể báo đã kết nối.
- Xem dấu trên icon của extension: `OFF` là công tắc
  **Bật điều hướng theo website** đang tắt, `EN` là website đang bị một rule
  English (hard) khóa ở E.
- Nếu trình duyệt nằm trong danh sách khóa E/V theo ứng dụng của VKey, V/E đã nhớ
  cho website không có tác dụng.
- Rule **TSF tương thích** cần bật TSF trong VKey như ở [Yêu cầu](#yêu-cầu); nếu
  chưa bật, route TSF sẽ an toàn quay về hook bình thường.

Extension từ 0.2.0 trở về trước ghi **Chưa kết nối VKeyBrowserHost** và không nói
lý do. Hãy tải bản mới từ trang
[Releases](https://github.com/phatMT97/VKey-Browser/releases/latest), chép đè lên
thư mục đã cài rồi bấm **Reload**.

## Privacy and failure behavior

Only these values cross the extension/native boundary: protocol version,
browser executable name, focused state, hard route, session V/E mode, and
hostname. After an accepted toggle, VKey returns the resulting V/E mode and the
hostname captured with that toggle; it never returns the pressed key. Full URLs,
paths, query strings, page contents, and keystrokes are neither requested nor
transmitted. The native host rejects messages over 8 KiB, unknown fields,
unsupported executable names, and non-hostname characters.

The host publishes a fixed-size versioned seqlock mapping. HookEngine normally
checks one 32-bit generation value per key; JSON parsing and browser APIs stay
outside the keyboard hook. State expires after five seconds if a browser or
extension crashes. Blur/EOF clears only state owned by that native connection,
so an unfocused browser's heartbeat cannot erase the currently focused
browser's route/mode. An app-level hard lock still has higher precedence than a
domain preference.

## Native messaging protocol

Protocol 2 separates the persistent hard `route` from the session `mode`:

```json
{"protocol":2,"browser":"chrome.exe","hostname":"example.com","route":"default","mode":"vietnamese","focused":true}
```

`route` accepts `default`, `english`, or `tsf`. `mode` accepts `default`,
`vietnamese`, or `english`. A hard-English route wins over `mode`.

New tabs and the browser's own pages share one entry. Once the user has set a
mode or rule for it, extension 0.3.0 and later sends `browser:internal` as their
`hostname`. The colon keeps that name from matching a real site, so the host must
keep accepting colons.

An accepted V/E toggle is sent to the owning browser connection within about
50 ms while the browser is focused:

```json
{"ok":true,"protocol":2,"event":"mode-changed","hostname":"example.com","mode":"english","push":true}
```

`push` marks a frame that is not the reply to a context message. When a context
message arrives first, the same event is returned as its reply, without `push`.

The event stores the hostname captured at toggle time, so a quick tab switch
cannot attribute it to the next tab. Protocol 1 remains accepted for older
extensions and keeps the original route-only behavior.

## Address-bar limitation (#100)

Browser extension APIs do not expose text typed in the normal address bar.
Consequently the extension can apply a hostname route after navigation or tab
focus, but cannot detect `google.com` while the user is still typing it into the
omnibox. Implementations based on UI Automation were deliberately rejected:
they are browser-specific, fragile, and too expensive to place near the input
hook.

For addresses typed in a new tab, extension 0.3.0 and later can lock English just
for new tabs and the browser's own pages (**Khóa English cho tab mới**). On an
open website the address bar follows that site's mode.

## TSF visual behavior

VKey registers its `ITfDisplayAttributeProvider` and applies its
`TF_LS_NONE` GUID atom to every live composition range. Supported hosts should
therefore not draw the usual composition underline/highlight. A host that
ignores TSF display attributes may still impose its own visual treatment.
