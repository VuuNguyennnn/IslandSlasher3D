# IslandSlasher3D

Đồ án game 3D Mini Action RPG (C++ / raylib) — chiến đấu chém kiếm trên đảo mở.

## Build (MinGW-w64, Windows)

```
mingw32-make
IslandSlasher3D.exe
```

Nếu không có `make`, build tay:

```
g++ -std=c++17 -O2 -Iinclude -c main.cpp src/Core/*.cpp src/Entities/*.cpp src/System/*.cpp
g++ *.o -o IslandSlasher3D.exe -Llib -lraylib -lopengl32 -lgdi32 -lwinmm
```

> Build tĩnh (link `libraylib.a`) — không cần copy `raylib.dll` theo file `.exe`.
> Muốn build động thì đổi `-lraylib` thành `-lraylibdll` trong Makefile và giữ `raylib.dll` cùng thư mục với file exe.

## Cấu trúc thư mục

```
IslandSlasher3D/
├── include/                     <- raylib.h, raymath.h, rlgl.h
├── lib/                         <- libraylib.a, libraylibdll.a, raylib.dll
├── src/
│   ├── Core/
│   │   ├── Game.h/.cpp          <- Vòng lặp chính, GameState (Menu/Playing/Win/Lose)
│   │   ├── Map.h/.cpp           <- Đảo, cây cối, địa hình
│   │   └── CameraManager.h/.cpp <- Camera bám sau lưng Player (third-person)
│   ├── Entities/
│   │   ├── Character.h          <- Class cơ sở: HP, position, speed, TakeDamage()
│   │   ├── Player.h/.cpp        <- Input, Stamina, Attack (Windup/Active/Recovery)
│   │   └── Enemy.h/.cpp         <- FSM: Idle/Patrol/Chase/Attack/Hurt/Dead
│   └── System/
│       ├── Combat.h/.cpp        <- Kiểm tra va chạm Hitbox (sword vs enemy)
│       └── SpatialGrid.h        <- Uniform grid tối ưu va chạm (Tuần 3-4)
└── main.cpp                     <- Chỉ chứa hàm main() khởi chạy Game
```

## Đã dựng khung, còn TODO

Mọi hàm quan trọng đã có chữ ký (signature) và logic khung, các chỗ cần code
tiếp được đánh dấu `// TODO:`. Ưu tiên theo lộ trình 5 tuần:

- **Tuần 1**: hoàn thiện `Player::HandleInput`/`TryAttack` (đã có state machine
  Windup/Active/Recovery, cần tinh chỉnh timing + animation), `Combat::CheckPlayerAttackVsEnemies`
  (thay sphere tạm bằng hitbox thật ở đầu kiếm).
- **Tuần 2**: hoàn thiện `Enemy::UpdatePatrol`/`UpdateAttack`, test hitbox player vs enemy.
- **Tuần 3**: Boss (kế thừa `Enemy` hoặc thêm class riêng), HUD đã có khung HP/Stamina
  trong `Game::DrawHUD`, âm thanh dùng `LoadSound`/`PlaySound` của raylib.
- **Tuần 4**: dùng phím `1`/`2`/`3` (đã gắn trong `Game::Update`) để spawn nhanh
  10/50/100 quái, phím `G` để bật/tắt `useSpatialGrid` — đo FPS/thời gian xử lý
  hai trường hợp để so sánh trong báo cáo.

## Ghi chú thiết kế

- `Character` dùng smart pointer (`std::unique_ptr`) trong `Game::enemies` để
  tránh leak khi enemy bị xóa sau khi chết.
- `Enemy` có thêm state `HURT`/`DEAD` (staggered khi trúng đòn, delay trước khi
  xóa khỏi vector) để combat có phản hồi rõ ràng hơn — chi tiết đã trao đổi
  trong buổi thảo luận kế hoạch.
- `SpatialGrid` là uniform grid đơn giản (không phải quadtree), phù hợp map
  không quá lớn và đủ để đo benchmark cho báo cáo thuật toán.
