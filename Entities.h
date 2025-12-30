#ifndef ENTITIES_H
#define ENTITIES_H

#include <string>
#include <vector>

// 存储类型：0常温 / 1冷链
enum StorageType { NORMAL = 0, COLD = 1 };

// 货柜状态：正常 / 待调整（待调整拒绝购买）
enum CabinetStatus { STATUS_NORMAL = 0, STATUS_PENDING = 1 };

// 商品（纯数据实体）
struct Item {
    int id = 0;
    std::string name;
    double cost = 0.0;   // 成本
    double price = 0.0;  // 售价
    double power = 0.0;  // 单件功率（常温必须为0）
    StorageType type = NORMAL;
};

// 货道（纯数据实体）
struct Channel {
    int id = 0;
    int itemId = -1;      // 绑定商品ID
    int count = 0;        // 当前库存
    int capacity = 0;     // 容量上限
    StorageType type = NORMAL; // 货道类型（常温/冷链）
};

// 货柜（纯数据实体）
struct Cabinet {
    int id = 0;
    double x = 0.0, y = 0.0;

    // ✅ 默认不要为0，否则任何冷链库存都会导致“永远Pending”
    double maxPower = 600.0;

    CabinetStatus status = STATUS_NORMAL;
    std::vector<Channel> channels;

    Cabinet() = default;
    Cabinet(int _id, double _x, double _y, double _mp)
        : id(_id), x(_x), y(_y), maxPower(_mp), status(STATUS_NORMAL) {}
};

#endif
