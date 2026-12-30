# shorigins-nx-60

Bản port **Silent Hill: Origins** lên Nintendo Switch đời đầu, **do Ninh Trần tự làm**. Mã game lấy từ bản dịch ngược [JawsoTW/Silent-Hill-Origins-Native-Port](https://github.com/JawsoTW/Silent-Hill-Origins-Native-Port), vốn chỉ chạy trên Windows và Linux.

Người port và tối ưu: **Ninh Trần** · [English](README.md)

> Đây là mã nguồn để tham khảo, chưa phải bản cài sẵn. Chưa thử dựng lại từ kho này.

## Đã tối ưu và cải thiện

| Phần | Trước | Sau |
|---|---|---|
| Sảnh bệnh viện, fps thật | 12–14 | **30** |
| Nhà cháy, fps thật (PGO) | 21–28 | **29–30** |
| Đường sương, fps hiển thị | ~20 | **~60** |
| Khung chậm lúc quái ngã, mỗi 300 khung | 26–31 | **0–2** |
| Continue tới lúc vào game | ~18 s | **3 s** |

- **Rung HD:** rung theo từng cú đánh và theo tiếng động trong game, dùng cả hai motor ([hd-rumble-nx](https://github.com/galasat1/hd-rumble-nx)).
- Viết lại bộ giải vật lý và phép tính VU0 bằng NEON, đối chiếu khớp với cách cũ.
- 3D vẽ nhỏ rồi phóng bằng MAKO, chữ và HUD vẽ nét ở 720p.

GPU 614 MHz khi cầm tay. Tắt film grain, đổi cách khử răng cưa, dùng đèn pin và bóng kiểu PS2. Số đo trên một máy Switch V1, ở các cảnh đã ghi; chưa chơi trọn game.

fps hiển thị có tính khung do LSFG sinh ra. Độ trễ bấm nút vẫn theo fps thật.

## Trong kho có gì

- `src/`: script vá và mã viết thêm.

Kho này gồm phần mình viết để đưa game lên Switch: khởi động, đồ hoạ, âm thanh, luồng, sinh khung. Bạn cần mã của [JawsoTW/Silent-Hill-Origins-Native-Port](https://github.com/JawsoTW/Silent-Hill-Origins-Native-Port), bản game của riêng mình và thư viện [lsfg-nx-x3](https://github.com/galasat1/lsfg-nx-x3). Script lấy từ máy phát triển nên phải sửa lại đường dẫn.

**Không có file game, NRO hay `Lossless.dll`.**

## Ghi công

- Mã game dịch ngược và bản PC: [JawsoTW/Silent-Hill-Origins-Native-Port](https://github.com/JawsoTW/Silent-Hill-Origins-Native-Port) (GPL-3.0). Phần đưa lên Switch là của dự án này.
- LSFG là công nghệ của Lossless Scaling (THS); nguồn mã xem ở lsfg-nx-x3.

## Giấy phép

Copyright (C) 2026 Ninh Trần, cho phần mã viết thêm. GPL-3.0-or-later. Phần của bản PC giữ giấy phép GPL-3.0.

## Bản quyền và miễn trừ trách nhiệm

- Phần mã do dự án này viết thuộc bản quyền của Ninh Trần. **Ai dùng lại phần mã này đều phải ghi danh "Ninh Trần" kèm link https://github.com/galasat1/shorigins-nx-60**, giữ tệp [NOTICE](NOTICE) và tuân theo GPL-3.0 (điều khoản bổ sung theo mục 7b).
- Tên game, hình ảnh, âm thanh, nội dung và nhãn hiệu thuộc về chủ sở hữu tương ứng. Dự án không liên kết và không được bảo trợ bởi các hãng game, Nintendo hay Lossless Scaling.
- Kho này không cung cấp game và không ủng hộ vi phạm bản quyền. Chỉ dùng với bản game bạn sở hữu hợp pháp, và tự kiểm tra luật nơi bạn sống.
- Mã được cung cấp nguyên trạng, **không có bất kỳ bảo hành nào**. Chạy homebrew hoặc ép xung có thể gây treo máy, mất dữ liệu, hỏng máy hoặc bị khoá tài khoản. Bạn tự chịu rủi ro; trong phạm vi luật cho phép, tác giả không chịu trách nhiệm về thiệt hại phát sinh.
- Nếu bạn là chủ bản quyền và thấy nội dung cần gỡ, hãy mở Issue để được xem xét.
