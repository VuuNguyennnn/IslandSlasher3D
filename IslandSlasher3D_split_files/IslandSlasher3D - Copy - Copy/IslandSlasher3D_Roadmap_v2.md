# IslandSlasher3D — Lộ Trình Phát Triển Chi Tiết (v2)

> Khung code (Character, Player, Enemy, Combat, SpatialGrid, CameraManager, Map, Game) đã dựng xong và build chạy được. Tài liệu này liệt kê **toàn bộ chức năng cần hoàn thiện**, chia theo tuần, kèm **kiến thức cụ thể** cần nắm cho từng phần và **file code liên quan**.
>
> **Trạng thái hiện tại:** ✅ Mục 1.1 (di chuyển & camera) đã hoàn thành.
>
> **Thay đổi trong v2:** Bổ sung **Hệ thống vũ khí + ô vũ khí trên HUD** (mục 3.5 mới), **thanh menu góc trên bên phải** (mở rộng mục 3.2), và một loạt **yếu tố "game feel"** (damage number, hit-stop, màn hình Thua/Thắng, vật phẩm nhặt, minimap...) để sản phẩm gần với 1 tựa game hoàn chỉnh hơn thay vì chỉ là bản demo kỹ thuật. Xem mục **"Bổ Sung: Danh Sách Điểm Nhấn Game Thật"** ở cuối file để biết cái nào bắt buộc, cái nào là điểm cộng.

---

## Tuần 1: Player & Combat Lõi

### 1.1. Hoàn thiện di chuyển & camera
**Việc cần làm**
- Player di chuyển mượt hơn (hiện đang di chuyển cứng theo trục world, chưa theo hướng camera).
- Camera lerp mượt thay vì bám cứng theo Player (đã đánh dấu TODO trong `CameraManager::Update`).
- Xử lý va chạm Player với biên đảo (không cho đi ra khỏi map).

**Kiến thức cần**
- Vector math cơ bản: normalize, dot product, cross product (dùng trong `raymath.h`).
- Nội suy tuyến tính (Lerp) để làm mượt chuyển động — công thức `a + (b-a)*t`.
- Khái niệm "camera-relative movement" vs "world-relative movement": WASD di chuyển theo hướng camera đang nhìn (game 3rd-person chuẩn) khác với theo trục cố định.

**File liên quan:** `src/Entities/Player.cpp`, `src/Core/CameraManager.cpp`

---

### 1.2. Hệ thống chém kiếm (Attack) — hoàn thiện phần khung đã có
**Việc cần làm**
- Đã có state machine Windup → Active → Recovery (`AttackPhase` trong `Player.h`). Cần:
  - Thay hitbox tạm (sphere quanh Player) bằng hitbox thật ở đầu kiếm, di chuyển theo animation.
  - Thêm combo 2-3 đòn liên tiếp nếu bấm đúng nhịp (input buffering).
  - Thêm cooldown giữa các đòn để tránh spam click.

**Kiến thức cần**
- **Finite State Machine (FSM)** cơ bản — đã áp dụng trong `AttackPhase`, cần hiểu rõ để mở rộng combo.
- **Active frames / hitbox timing** — khái niệm quan trọng trong thiết kế combat game (chỉ tổn thương địch khi hitbox "bật", không phải suốt animation).
- **Input buffering**: ghi nhận input người chơi bấm sớm 1 chút trước khi animation trước kết thúc, để combat "mượt tay" hơn.

**File liên quan:** `src/Entities/Player.h/.cpp`, `src/System/Combat.cpp`

---

### 1.3. Stamina & Dodge
**Việc cần làm**
- Hoàn thiện dodge: hiện chỉ set `isDodging = true` nhưng chưa có code di chuyển thực sự theo `dodgeDirection` (xem TODO trong `Player::Update`).
- Thêm **i-frame** (invincibility frame): trong lúc dodge, Player tạm miễn nhiễm sát thương.
- Cân bằng số liệu: bao nhiêu stamina cho 1 lần dodge, hồi bao nhiêu/giây (đã có hằng số `DODGE_STAMINA_COST`, `STAMINA_REGEN_PER_SEC` — chỉnh qua playtest).

**Kiến thức cần**
- Quản lý "resource" trong game (stamina như 1 dạng resource giới hạn, tương tự mana/HP).
- Time-based easing: dodge nên có đường di chuyển theo easing curve (nhanh dần rồi chậm dần) chứ không tuyến tính để cảm giác tốt hơn.

**File liên quan:** `src/Entities/Player.h/.cpp`

---

## Tuần 2: Trí Tuệ Nhân Tạo Quái Vật (Enemy AI)

### 2.1. Hoàn thiện các state còn thiếu trong FSM
**Việc cần làm** (đối chiếu `Enemy.cpp`, các hàm đang là TODO):
- `UpdateIdle`: đứng yên X giây rồi chuyển PATROL.
- `UpdatePatrol`: di chuyển tới `patrolTarget` (điểm ngẫu nhiên quanh spawn), kiểm tra khoảng cách tới Player để chuyển CHASE.
- `UpdateAttack`: enemy cần state machine tấn công riêng (tương tự Player: Windup/Active/Recovery), không nên tấn công tức thời.

**Kiến thức cần**
- **Finite State Machine nâng cao**: mỗi state có Enter/Update/Exit rõ ràng — có thể refactor sang dùng `switch` như hiện tại (đủ dùng cho scope đồ án) hoặc State pattern (class riêng cho mỗi state, nếu muốn thể hiện kiến thức OOP sâu hơn trong báo cáo).
- **Steering behaviors** cơ bản: Seek (đuổi theo mục tiêu), Wander (đi lang thang ngẫu nhiên) — 2 hành vi AI kinh điển, áp dụng trực tiếp cho Patrol/Chase.
- Random point generation trong 1 bán kính (dùng `GetRandomValue` của raylib).

**File liên quan:** `src/Entities/Enemy.h/.cpp`

---

### 2.2. Hitbox va chạm Player ↔ Enemy (2 chiều)
**Việc cần làm**
- Hiện `Combat::CheckPlayerAttackVsEnemies` mới xử lý 1 chiều (Player đánh Enemy). Cần thêm chiều ngược lại: Enemy tấn công gây damage cho Player khi `UpdateAttack` của Enemy vào "Active phase".
- Thêm hàm `Combat::CheckEnemyAttackVsPlayer`.

**Kiến thức cần**
- Bounding sphere collision (đã có sẵn `Combat::SphereCollision` — tái sử dụng).
- Tư duy tách biệt "ai gây sát thương cho ai" thành các hàm riêng, tránh code Combat rối khi thêm Boss sau này.

**File liên quan:** `src/System/Combat.h/.cpp`

---

### 2.3. Knockback thực tế (hiện chỉ set vận tốc, chưa áp dụng vào position)
**Việc cần làm**
- `Enemy::OnHurt` đã tính `knockbackVelocity` nhưng chưa có code cộng vào `position` mỗi frame và giảm dần (decay) trong `UpdateHurt`.

**Kiến thức cần**
- Exponential decay: `velocity *= decayFactor` mỗi frame để lực đẩy giảm dần tự nhiên thay vì dừng đột ngột.

**File liên quan:** `src/Entities/Enemy.cpp`

---

## Tuần 3: Boss, UI, Âm Thanh & Tối Ưu Spatial Grid

### 3.1. Boss Fight
**Việc cần làm**
- Tạo class `Boss` kế thừa `Enemy` (hoặc `Character` trực tiếp nếu muốn tách hẳn), HP cao hơn, kích thước lớn hơn (chỉnh `GetBoundingRadius()`).
- 2 chiêu đánh khác nhau — cần thêm 1 state `SpecialAttack` hoặc enum riêng để chọn ngẫu nhiên/luân phiên giữa 2 đòn khi vào Attack state.
- Đòn "đập đất" nên có AoE (area of effect) — kiểm tra khoảng cách tròn quanh Boss thay vì chỉ 1 hitbox điểm.

**Kiến thức cần**
- **Kế thừa (Inheritance) & override virtual function** trong C++ — `Boss : public Enemy`, override `UpdateAttack` để có logic riêng.
- Thiết kế "attack pattern" / "moveset" cơ bản của thể loại Action RPG — luân phiên đòn theo cooldown riêng từng đòn hoặc theo % HP còn lại (phase-based boss, nếu muốn nâng cao).
- AoE damage: kiểm tra tất cả entity trong bán kính R quanh 1 điểm (khác với single-target hitbox).

**File liên quan:** file mới `src/Entities/Boss.h/.cpp`, cập nhật `Game.h/.cpp` để spawn Boss.

---

### 3.2. UI — HP Bar, Stamina Bar, Ô Vũ Khí, Menu Góc Phải
**Việc cần làm**
- Khung đã có sẵn trong `Game::DrawHUD` (2D overlay vẽ sau `EndMode3D`). Cần:
  - Thêm animation "giật" thanh máu khi mất HP (thanh máu trắng chạy chậm theo sau thanh đỏ — hiệu ứng quen thuộc trong game).
  - Thêm HP bar riêng cho Boss khi đang chiến đấu (thường hiện to ở giữa màn hình trên cùng).
  - Menu chính (Start/Quit) — hiện `Game::UpdateMenu` mới có khung rỗng.
  - **Ô vũ khí (Weapon Slot):** 1 ô vuông góc dưới trái hoặc dưới phải màn hình, hiển thị icon/tên vũ khí đang cầm + phím tắt đổi vũ khí (ví dụ số `1`/`2`/`3` hoặc phím `Q`). Nếu chưa có icon riêng, dùng hình chữ nhật màu + chữ tên vũ khí là đủ cho scope đồ án. Xem chi tiết ở mục **3.5 — Hệ thống vũ khí** bên dưới.
  - **Thanh menu góc trên bên phải:** cụm icon nhỏ (Pause/Setting, có thể thêm Inventory) ở góc trên-phải màn hình, bấm vào hoặc phím `ESC` để mở **Pause Menu** (Tiếp tục / Cài đặt / Thoát về Menu chính). Đây là chi tiết nhỏ nhưng giúp game "có tổ chức" hơn hẳn so với chỉ có HUD trần trụi.
  - **Màn hình Cài đặt (Settings) tối giản:** thanh trượt âm lượng nhạc nền / hiệu ứng âm thanh (dùng `SetMasterVolume` hoặc chỉnh volume riêng của `Music`/`Sound`), không cần rebind phím nếu không có thời gian.

**Kiến thức cần**
- Raylib 2D drawing API: `DrawRectangle`, `DrawText`, `DrawTextEx` (custom font).
- Khái niệm "Immediate Mode GUI" — raylib vẽ lại UI mỗi frame từ đầu (khác với retained-mode UI như trong web), cần hiểu để không lạm dụng logic phức tạp trong hàm Draw.
- Phát hiện click chuột trong vùng hình chữ nhật (`CheckCollisionPointRec` của raylib) để xử lý các icon bấm được ở góc phải.
- Quản lý thêm 1 `GameState` mới (`PAUSED`) trong state machine của `Game` — khi Paused thì dừng cập nhật gameplay (Player/Enemy/Combat) nhưng vẫn vẽ lại frame cuối cùng phía sau menu (freeze-frame background), là kỹ thuật pause phổ biến.

**File liên quan:** `src/Core/Game.h/.cpp` (hàm `DrawHUD`, `UpdateMenu`, thêm `DrawPauseMenu`, `UpdatePauseMenu`)

---

### 3.3. Âm thanh
**Việc cần làm**
- Load & phát: tiếng chém, tiếng quái gầm khi Chase/Attack, tiếng trúng đòn, nhạc nền loop.
- Quản lý tài nguyên âm thanh tập trung (tránh gọi `LoadSound` lặp lại nhiều lần gây leak).

**Kiến thức cần**
- Raylib Audio API: `InitAudioDevice()`, `LoadSound()`, `PlaySound()`, `LoadMusicStream()`, `UpdateMusicStream()` (nhạc nền cần gọi Update mỗi frame, khác với Sound hiệu ứng).
- Resource management pattern: tạo 1 class `AudioManager` hoặc struct static chứa tất cả `Sound`/`Music` load 1 lần lúc khởi động, tránh load lại mỗi lần dùng.

**File liên quan:** file mới `src/Core/AudioManager.h/.cpp`

---

### 3.4. Kích hoạt Spatial Grid thực sự trong gameplay
**Việc cần làm**
- Hiện `SpatialGrid` đã cài đặt đầy đủ (`Insert`, `QueryNearby`) nhưng **chưa được dùng để lọc** trong `Game::UpdatePlaying` — code hiện tại vẫn loop qua toàn bộ `enemies` mỗi frame (xem TODO trong `Game.cpp` và `Combat.cpp`). Đây là việc quan trọng nhất của tuần 3 vì nó là trọng tâm kỹ thuật của cả đồ án.
- Sửa `Combat::CheckPlayerAttackVsEnemies` để nhận thêm tham số `SpatialGrid&`, dùng `QueryNearby(player.GetPosition())` để chỉ lấy ID enemy gần, thay vì loop hết `enemies`.

**Kiến thức cần**
- **Spatial partitioning** (đã cài) — hiểu rõ đánh đổi giữa cell size nhỏ (nhiều cell, tra cứu nhanh nhưng tốn bộ nhớ) và cell size lớn (ít cell, tra cứu chậm hơn) để chọn `cellSize` hợp lý, đây là điểm hay được hỏi phản biện.
- Độ phức tạp thuật toán: naive O(n) mỗi truy vấn × n truy vấn = O(n²) toàn cục, vs Grid ~O(1) trung bình mỗi truy vấn nếu mật độ entity phân bố đều.

**File liên quan:** `src/Core/Game.cpp`, `src/System/Combat.h/.cpp`, `src/System/SpatialGrid.h`

---

### 3.5. Hệ thống vũ khí (Weapon System & Ô vũ khí)
**Việc cần làm**
- Định nghĩa `struct WeaponData` (hoặc `class Weapon`) chứa: tên, damage, tầm đánh (reach), tốc độ vung (ảnh hưởng thời lượng Windup/Active/Recovery), icon/màu hiển thị.
- Cho Player cầm sẵn 1-2 vũ khí cơ bản (VD: Kiếm ngắn — nhanh, damage thấp; Kiếm dài/Rìu — chậm, damage cao) để đổi qua lại bằng phím số hoặc scroll chuột.
- **Vật phẩm vũ khí trên map:** đặt 1-2 vũ khí nhặt được rải quanh đảo (dùng lại logic collision dạng sphere đã có), khi Player đi qua thì nhặt và tự trang bị (hoặc hiện prompt "Nhấn E để nhặt").
- Đồng bộ `WeaponData` đang cầm với hitbox thật của mục 1.2 (tầm đánh, damage) — tức là khi đổi vũ khí thì cả animation timing lẫn sát thương đều thay đổi theo, không chỉ đổi hình vẽ.
- Cập nhật ô vũ khí trên HUD (mục 3.2) mỗi khi đổi vũ khí, có thể thêm hiệu ứng highlight nhẹ khi vừa đổi.

**Kiến thức cần**
- Data-driven design cơ bản: tách số liệu vũ khí ra khỏi logic Combat (dùng `struct`/mảng `WeaponData` thay vì hard-code if/else theo tên), giúp thêm vũ khí mới không phải sửa code Combat.
- Ôn lại FSM của mục 1.2 — vì đổi vũ khí nghĩa là đổi tham số đầu vào cho cùng 1 state machine Windup/Active/Recovery, không phải viết FSM mới cho mỗi vũ khí.
- Enum hoặc con trỏ để Player biết đang cầm vũ khí nào (`WeaponType currentWeapon` hoặc `Weapon* equippedWeapon`).

**File liên quan:** file mới `src/Entities/Weapon.h/.cpp`, cập nhật `src/Entities/Player.h/.cpp`, `src/System/Combat.cpp`, `src/Core/Game.cpp` (spawn vật phẩm vũ khí trên map)

---

### 3.6. Game Feel & Vật phẩm hồi phục (Polish)
**Việc cần làm** — các chi tiết nhỏ nhưng ảnh hưởng lớn tới cảm giác "đây là 1 game thật" thay vì demo kỹ thuật:
- **Damage number:** hiện số sát thương bay lên tại vị trí bị đánh trúng (Player hoặc Enemy), fade dần rồi biến mất — chỉ cần 1 struct `FloatingText { position, value, timer }` và vẽ bằng `DrawText3D`/chuyển sang tọa độ màn hình.
- **Screen shake / hit-stop nhẹ:** rung camera 1 chút hoặc "đứng hình" 1-2 frame khi đòn đánh trúng (đặc biệt là đòn trúng Boss), tăng cảm giác "nặng tay" cho combat mà không tốn nhiều code (chỉ là offset ngẫu nhiên nhỏ, giảm dần theo thời gian trên `CameraManager`).
- **Vật phẩm hồi máu/stamina:** vài bình thuốc rải trên map, nhặt là hồi ngay hoặc hồi dần theo thời gian — tận dụng lại logic va chạm sphere như vũ khí ở mục 3.5.
- **Màn hình Thua (Game Over) và Thắng (Victory):** hiện tại state machine của `Game` chưa có 2 state này — cần thêm, hiện thống kê ngắn (thời gian sống sót, số quái đã hạ) và nút "Chơi lại"/"Về Menu".
- **(Tùy chọn, điểm cộng) Minimap góc trên trái:** vòng tròn nhỏ hiển thị vị trí Player, Enemy gần, Boss dưới dạng chấm — có thể tái sử dụng trực tiếp dữ liệu từ `SpatialGrid::QueryNearby` đã làm ở mục 3.4, vừa đẹp vừa "tận dụng lại" kỹ thuật trọng tâm của đồ án, rất hợp khi trình bày báo cáo.

**Kiến thức cần**
- Danh sách entity tạm thời có thời gian sống (timer) — pattern giống hệt `knockbackVelocity` decay ở mục 2.3, áp dụng lại cho damage number và screen shake.
- Chuyển tọa độ 3D sang tọa độ màn hình 2D bằng `GetWorldToScreen` của raylib (cần cho damage number và minimap).
- Thêm 2 `GameState` mới: `GAME_OVER`, `VICTORY` vào state machine chính của `Game` (cùng nhóm với `PAUSED` ở mục 3.2).

**File liên quan:** `src/Core/Game.h/.cpp`, `src/Core/CameraManager.cpp` (shake), file mới `src/System/FloatingText.h/.cpp` (tùy chọn)

---

## Tuần 4: Benchmark & Video Demo

### 4.1. Đo hiệu năng có/không Spatial Grid
**Việc cần làm**
- Dùng phím `G` (đã gắn sẵn trong `Game::Update`) để toggle `useSpatialGrid`.
- Dùng phím `1`/`2`/`3` (đã gắn sẵn) để spawn 10/50/100 quái.
- Ghi lại FPS (`GetFPS()` của raylib) hoặc thời gian xử lý va chạm (đo bằng `GetTime()` trước/sau đoạn code kiểm tra va chạm) ở từng mốc, xuất ra file CSV để vẽ biểu đồ.

**Kiến thức cần**
- Kỹ thuật profiling thủ công: bọc đoạn code cần đo bằng `double start = GetTime(); ... double elapsedMs = (GetTime() - start) * 1000.0;`.
- Thống kê cơ bản: lấy trung bình nhiều frame (không đo 1 frame vì nhiễu), có thể vẽ thêm min/max/độ lệch chuẩn nếu muốn báo cáo chỉn chu.
- Xuất dữ liệu ra CSV bằng `fprintf`/`std::ofstream` — dùng ngay kiến thức file I/O đã học.

**File liên quan:** file mới `src/System/Benchmark.h/.cpp` (ghi log ra file), hoặc thêm trực tiếp vào `Game::Update`.

---

### 4.2. Video Demo
**Việc cần làm**
- Kịch bản 2-3 phút: Menu → đánh quái nhỏ → gặp Boss → Thắng/Thua.
- Dùng phần mềm quay màn hình (OBS Studio — miễn phí) quay đúng gameplay, không cần chỉnh sửa phức tạp.

**Kiến thức cần**
- Không cần kiến thức lập trình thêm — đây là phần kỹ năng trình bày, tập trung dựng kịch bản mạch lạc.

---

## Tuần 5: Báo Cáo & Slide

Không phát sinh thêm kỹ thuật code mới, tập trung viết theo khung Chương 1-5 đã có sẵn trong file kế hoạch gốc, đối chiếu đúng những gì đã code (đặc biệt Chương 3 — Spatial Grid — và Chương 4 — số liệu benchmark từ Tuần 4).

---

## Tổng Hợp Kiến Thức Nền Cần Ôn Lại (theo mức độ ưu tiên)

| Mức độ | Kiến thức | Dùng ở đâu |
|---|---|---|
| Bắt buộc | OOP: kế thừa, virtual function, con trỏ thông minh (`unique_ptr`) | Toàn bộ `Character`/`Player`/`Enemy`/`Boss` |
| Bắt buộc | Finite State Machine | `AttackPhase`, `EnemyState` |
| Bắt buộc | Vector math 3D (normalize, distance, dot/cross) | Movement, Combat, Camera |
| Bắt buộc | Spatial partitioning (grid) | `SpatialGrid`, trọng tâm Chương 3 báo cáo |
| Nên có | Steering behavior (Seek/Wander) | Enemy AI |
| Nên có | Raylib Audio API | Âm thanh |
| Nên có | Profiling/đo thời gian thủ công | Benchmark Tuần 4 |
| Nâng cao (điểm cộng) | Input buffering, combo system | Combat nâng cao |
| Nâng cao (điểm cộng) | Phase-based boss (đổi chiêu theo % HP) | Boss Tuần 3 |
| Nên có | Data-driven design (tách số liệu khỏi logic) | Hệ thống vũ khí (3.5) |
| Nên có | `GetWorldToScreen`, quản lý state UI (Pause/Game Over) | UI & Game Feel (3.2, 3.6) |
| Nâng cao (điểm cộng) | Minimap dựa trên SpatialGrid | Game Feel (3.6) |

---

## Bổ Sung: Danh Sách Điểm Nhấn Game Thật

Đây là các mục vừa thêm ở v2, xếp theo mức độ ưu tiên để bạn linh hoạt cắt bớt nếu thiếu thời gian — không nhất thiết phải làm hết mới đủ điểm, nhưng nhóm "Nên có" nên cố gắng hoàn thành vì chi phí code thấp mà hiệu quả cảm nhận cao.

| Ưu tiên | Hạng mục | Vì sao đáng làm | Chi phí công sức |
|---|---|---|---|
| **Nên có** | Ô vũ khí + đổi vũ khí (3.5) | Không có thì Player mãi chỉ "cầm 1 que", khó gọi là game hoàn chỉnh | Trung bình |
| **Nên có** | Thanh menu góc trên phải + Pause menu (3.2) | Game nào cũng cần pause được — thiếu sẽ rất "lộ" là demo | Thấp |
| **Nên có** | Màn hình Thua/Thắng (3.6) | Hiện chưa có kết thúc rõ ràng cho 1 lượt chơi, thiếu thì gameplay loop chưa khép kín | Thấp |
| **Nên có** | Damage number khi trúng đòn (3.6) | Feedback trực quan, chi phí code rất thấp so với hiệu quả | Thấp |
| Điểm cộng | Vật phẩm hồi máu/stamina trên map (3.5, 3.6) | Tạo lý do để Player di chuyển khám phá đảo thay vì đứng 1 chỗ đánh quái | Thấp–Trung bình |
| Điểm cộng | Screen shake / hit-stop khi đánh trúng (3.6) | "Game feel" chuyên nghiệp, dân trong ngành hay dùng để đánh giá combat có "đã tay" không | Thấp |
| Điểm cộng | Minimap dùng lại SpatialGrid (3.6) | Vừa đẹp vừa tận dụng lại đúng phần kỹ thuật trọng tâm của báo cáo Chương 3 | Trung bình |
| Điểm cộng | Cài đặt âm lượng (3.2) | Chi tiết nhỏ nhưng cho thấy sản phẩm nghĩ tới người chơi | Thấp |

**Gợi ý sắp lịch:** vì Tuần 3 đã khá nặng (Boss + Spatial Grid + Audio), nên dồn nhóm "Nên có" (ô vũ khí, pause menu, Thua/Thắng, damage number) sang làm xen kẽ trong lúc chờ playtest ở Tuần 2, hoặc đẩy xuống đầu Tuần 4 trước khi bắt tay vào benchmark — vì bản thân chúng không đụng vào logic Spatial Grid nên không sợ đá nhau với phần đo hiệu năng.

---

## Thứ Tự Làm Việc Đề Xuất (ưu tiên trong từng tuần)

1. Luôn hoàn thiện phần **TODO có sẵn trong code khung trước**, vì các hàm đã có chữ ký và logic sườn — code nhanh hơn viết từ đầu.
2. Test bằng mắt sau mỗi tính năng nhỏ (không dồn lại test 1 lần cuối tuần) — đặc biệt với combat, cảm giác chơi (game feel) chỉ tinh chỉnh được qua thử nhiều lần.
3. Ưu tiên Spatial Grid (mục 3.4) sớm hơn nếu có thời gian rảnh ở Tuần 2, vì đây là phần dễ bị dồn cục vào cuối và là trọng tâm điểm số kỹ thuật.
4. Nhóm hạng mục "game thật" (vũ khí, pause menu, Thua/Thắng, damage number ở mục 3.5-3.6) không phụ thuộc vào Spatial Grid hay Boss — có thể làm bất cứ lúc nào rảnh tay giữa các tuần, không nhất thiết phải chờ đúng thứ tự Tuần 3.