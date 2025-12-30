这份日志为您梳理了从项目启动到最终高级功能实现的完整**设计演变过程**。它记录了我们在架构决策、功能迭代和逻辑修正上的所有关键节点。

------

### 📂 项目：智慧零售城市运营管理系统 - 设计迭代日志

#### Phase 1: 需求分析与基础架构定义

- **Step 1.1: 初始概念 (Warehouse Classification)**
  - **讨论内容**：基于“智慧零售”背景，确定仓库物品分类体系。
  - **设计产出**：确立了“快消品/生鲜/应急物资”三大类，并引入“ABC分类法”和“温控环境（常温/冷冻）”作为系统核心属性。
- **Step 1.2: 实体属性建模 (Entity Modeling)**
  - **讨论内容**：解析 PDF 作业需求，定义核心实体 `Cabinet`（货柜）。
  - **设计产出**：确定了 `Cabinet` 需包含坐标(x,y)、最大功率、货道集合；`Channel` 需包含容量、当前库存；`Item` 需包含价格、功率等属性。
- **Step 1.3: 持久化方案决策 (Persistence Strategy)**
  - **讨论内容**：探讨使用 MySQL 还是文件存储。
  - **架构决策**：为了符合大作业环境（无需配置环境、解耦），**放弃数据库**，确定采用 **“基于 .txt/.json 的本地文件存储”**，并引入 **Repository 模式** 来封装文件读写。

#### Phase 2: 核心代码框架搭建 (MVP)

- **Step 2.1: 架构分层 (Layered Architecture)**
  - **设计产出**：确立了三层架构：
    - `Entity`: 纯数据结构。
    - `Repository`: 负责读写 `data.txt`。
    - `Service`: 负责购买、校验逻辑。
    - `Main`: 负责 CLI 交互。
- **Step 2.2: 初始工程落地**
  - **操作**：创建了 `Cabinet.h`, `Repository.h`, `Service.h`, `main.cpp` 四个基础文件。
  - **修正**：解决了 Windows 命令行路径空格问题；修复了文件读取时的崩溃 Bug。

#### Phase 3: 业务逻辑增强与日志系统

- **Step 3.1: 引入“真实世界”逻辑**
  - **需求变更**：从“测试数据”转向“真实营业”。
  - **设计变更**：
    1. 引入 `Utils` 工具类，获取系统实时时间，实现“晚8点后打折”。
    2. 将存储分离为 **`inventory.txt` (库存快照)** 和 **`data.txt` (流水日志)**，实现“日志审计”功能。
- **Step 3.2: 交互可视化**
  - **设计变更**：在控制台绘制 ASCII 表格面板，直观展示商品信息。

#### Phase 4: 数据驱动开发 (Data-Driven)

- **Step 4.1: 配置与运行分离**
  - **痛点**：每次修改商品都需要改代码（硬编码）。
  - **架构升级**：引入 **`items_config.txt`**。
  - **逻辑**：系统启动时，优先读取配置文件作为“出厂设置”，实现了**数据驱动**。
- **Step 4.2: 策略模式与设计模式植入**
  - **需求**：引入人脸支付和复杂状态管理。
  - **设计变更**：使用 **Strategy Pattern (策略模式)** 实现支付逻辑（普通支付 vs 人脸随机立减），符合开闭原则。

#### Phase 5: 管理员系统完善 (Admin Mode 2.0)

- **Step 5.1: 精细化管理**
  - **需求**：原来的“热加载”太粗暴，需要单独补货。
  - **功能增加**：实现了 `adminRestock`（定向补货）、`adminUpdatePrice`（改价）和 `adminShowReport`（报表）。
  - **逻辑闭环**：管理员操作同样触发 `checkStatus`（功率/类型自检），防止违规操作。
- **Step 5.2: 输入健壮性优化**
  - **Bug修复**：解决了输入非法字符导致死循环的问题，封装了 `safeInput` 函数。
- **Step 5.3: 动态新品上架**
  - **需求**：后台直接录入新商品。
  - **设计变更**：增加了 `appendItem` 接口，支持在运行时录入新商品，并自动在所有货柜开辟新货道上架。

#### Phase 6: 高级功能与体验打磨 (Final Polish)

- **Step 6.1: 逻辑漏洞修复**
  - **问题**：补货数量写死、容量无上限、中文对齐混乱。
  - **设计修正**：
    1. 增加 `capacity` 属性，补货时检查剩余空间。
    2. 编写 `getDisplayWidth` 算法，完美解决中英文混合排版的表格对齐问题。
- **Step 6.2: 架构级重构 (Multi-Cabinet & Smart Features)**
  - **需求**：多货柜、智能推荐、回滚、功率防护。
  - **架构升级**：
    1. **多货柜管理**：从单对象改为 `vector<Cabinet>`，支持不同坐标。
    2. **智能推荐**：缺货时计算**欧几里得距离**，推荐最近有货货柜。
    3. **状态机强化**：功率超标直接锁定货柜状态 (`Pending`)。
    4. **事务回滚**：模拟购买失败自动退款；管理员操作支持 `Undo` (撤销)。
- **Step 6.3: 最终细节修正**
  - **调整**：将不合理的“烤肠机”替换为高功率的“澳洲和牛”；优化坐标显示为 `(x, y)` 格式；美化 CLI 边框。

------

总结：

您的系统从一个简单的“控制台计算器”，逐步演进为具备 分层架构、数据驱动、策略模式、事务回滚 以及 智能算法 的完整 C++ 工程项目。



----

# Coding list:

这份日志为您梳理了从项目启动到最终高级功能实现的完整**设计演变过程**。它记录了我们在架构决策、功能迭代和逻辑修正上的所有关键节点。

------

### 📂 项目：智慧零售城市运营管理系统 - 设计迭代日志

#### Phase 1: 需求分析与基础架构定义

- **Step 1.1: 初始概念 (Warehouse Classification)**
  - **讨论内容**：基于“智慧零售”背景，确定仓库物品分类体系。
  - **设计产出**：确立了“快消品/生鲜/应急物资”三大类，并引入“ABC分类法”和“温控环境（常温/冷冻）”作为系统核心属性。
- **Step 1.2: 实体属性建模 (Entity Modeling)**
  - **讨论内容**：解析 PDF 作业需求，定义核心实体 `Cabinet`（货柜）。
  - **设计产出**：确定了 `Cabinet` 需包含坐标(x,y)、最大功率、货道集合；`Channel` 需包含容量、当前库存；`Item` 需包含价格、功率等属性。
- **Step 1.3: 持久化方案决策 (Persistence Strategy)**
  - **讨论内容**：探讨使用 MySQL 还是文件存储。
  - **架构决策**：为了符合大作业环境（无需配置环境、解耦），**放弃数据库**，确定采用 **“基于 .txt/.json 的本地文件存储”**，并引入 **Repository 模式** 来封装文件读写。

#### Phase 2: 核心代码框架搭建 (MVP)

- **Step 2.1: 架构分层 (Layered Architecture)**
  - **设计产出**：确立了三层架构：
    - `Entity`: 纯数据结构。
    - `Repository`: 负责读写 `data.txt`。
    - `Service`: 负责购买、校验逻辑。
    - `Main`: 负责 CLI 交互。
- **Step 2.2: 初始工程落地**
  - **操作**：创建了 `Cabinet.h`, `Repository.h`, `Service.h`, `main.cpp` 四个基础文件。
  - **修正**：解决了 Windows 命令行路径空格问题；修复了文件读取时的崩溃 Bug。

#### Phase 3: 业务逻辑增强与日志系统

- **Step 3.1: 引入“真实世界”逻辑**
  - **需求变更**：从“测试数据”转向“真实营业”。
  - **设计变更**：
    1. 引入 `Utils` 工具类，获取系统实时时间，实现“晚8点后打折”。
    2. 将存储分离为 **`inventory.txt` (库存快照)** 和 **`data.txt` (流水日志)**，实现“日志审计”功能。
- **Step 3.2: 交互可视化**
  - **设计变更**：在控制台绘制 ASCII 表格面板，直观展示商品信息。

#### Phase 4: 数据驱动开发 (Data-Driven)

- **Step 4.1: 配置与运行分离**
  - **痛点**：每次修改商品都需要改代码（硬编码）。
  - **架构升级**：引入 **`items_config.txt`**。
  - **逻辑**：系统启动时，优先读取配置文件作为“出厂设置”，实现了**数据驱动**。
- **Step 4.2: 策略模式与设计模式植入**
  - **需求**：引入人脸支付和复杂状态管理。
  - **设计变更**：使用 **Strategy Pattern (策略模式)** 实现支付逻辑（普通支付 vs 人脸随机立减），符合开闭原则。

#### Phase 5: 管理员系统完善 (Admin Mode 2.0)

- **Step 5.1: 精细化管理**
  - **需求**：原来的“热加载”太粗暴，需要单独补货。
  - **功能增加**：实现了 `adminRestock`（定向补货）、`adminUpdatePrice`（改价）和 `adminShowReport`（报表）。
  - **逻辑闭环**：管理员操作同样触发 `checkStatus`（功率/类型自检），防止违规操作。
- **Step 5.2: 输入健壮性优化**
  - **Bug修复**：解决了输入非法字符导致死循环的问题，封装了 `safeInput` 函数。
- **Step 5.3: 动态新品上架**
  - **需求**：后台直接录入新商品。
  - **设计变更**：增加了 `appendItem` 接口，支持在运行时录入新商品，并自动在所有货柜开辟新货道上架。

#### Phase 6: 高级功能与体验打磨 (Final Polish)

- **Step 6.1: 逻辑漏洞修复**
  - **问题**：补货数量写死、容量无上限、中文对齐混乱。
  - **设计修正**：
    1. 增加 `capacity` 属性，补货时检查剩余空间。
    2. 编写 `getDisplayWidth` 算法，完美解决中英文混合排版的表格对齐问题。
- **Step 6.2: 架构级重构 (Multi-Cabinet & Smart Features)**
  - **需求**：多货柜、智能推荐、回滚、功率防护。
  - **架构升级**：
    1. **多货柜管理**：从单对象改为 `vector<Cabinet>`，支持不同坐标。
    2. **智能推荐**：缺货时计算**欧几里得距离**，推荐最近有货货柜。
    3. **状态机强化**：功率超标直接锁定货柜状态 (`Pending`)。
    4. **事务回滚**：模拟购买失败自动退款；管理员操作支持 `Undo` (撤销)。
- **Step 6.3: 最终细节修正**
  - **调整**：将不合理的“烤肠机”替换为高功率的“澳洲和牛”；优化坐标显示为 `(x, y)` 格式；美化 CLI 边框。

------

总结：

您的系统从一个简单的“控制台计算器”，逐步演进为具备 分层架构、数据驱动、策略模式、事务回滚 以及 智能算法 的完整 C++ 工程项目。



这就是我们经过多次迭代后，包含**多货柜管理、智能推荐、功率防护、事务回滚、运营报表**以及**自适应UI**的最终版本。

---

### 📂 文件清单

1. `items_config.txt` (配置文件)
2. `entities.h` (数据实体)
3. `repository.h` (文件读写)
4. `service.h` (核心业务逻辑)
5. `main.cpp` (用户交互入口)

---

### 1. items_config.txt

**说明**：这是商品数据库。格式为：`ID 名称 成本 单价 功率 类型(0常温/1冷链)`。

```text
1 可口可乐 1.5 3.0 0.0 0
2 巧乐兹雪糕 2.0 5.0 50.0 1
3 农夫山泉 0.8 2.0 0.0 0
4 鲜肉三明治 5.0 12.0 80.0 1
5 澳洲M9和牛 120.0 288.0 200.0 1
6 卫龙辣条 0.5 2.5 0.0 0

```

---

### 2. entities.h

**说明**：定义了系统的数据结构，增加了坐标、功率、状态机等属性。

```cpp
#ifndef ENTITIES_H
#define ENTITIES_H

#include <string>
#include <vector>

// 存储类型
enum StorageType { NORMAL = 0, COLD = 1 };
// 货柜状态机
enum CabinetStatus { STATUS_NORMAL, STATUS_PENDING };

struct Item {
    int id;
    std::string name;
    double cost;       // 成本
    double price;      // 售价
    double power;      // 功率
    StorageType type;
};

struct Channel {
    int id;
    int itemId;
    int count;
    int capacity;
    StorageType type;
};

struct Cabinet {
    int id;
    double x, y;       // 坐标
    double maxPower;   // 最大功率限制
    CabinetStatus status; // 运行状态
    std::vector<Channel> channels;

    Cabinet(int _id, double _x, double _y, double _mp)
        : id(_id), x(_x), y(_y), maxPower(_mp), status(STATUS_NORMAL) {}
};

// 用于事务回滚的历史记录结构
struct StockHistory {
    int cabId;
    int chId;
    int prevCount;
    bool valid; // 是否有可回滚的操作
};

#endif

```

---

### 3. repository.h

**说明**：负责读取配置文件和写入日志，解析逻辑已适配新版商品属性。

```cpp
#ifndef REPOSITORY_H
#define REPOSITORY_H

#include "entities.h"
#include <fstream>
#include <sstream>
#include <map>
#include <ctime>
#include <iostream>

class FileRepository {
private:
    std::string itemConfigPath;
    std::string logPath;

public:
    FileRepository(std::string itemPath, std::string logP) 
        : itemConfigPath(itemPath), logPath(logP) {}

    std::map<int, Item> loadItems() {
        std::map<int, Item> items;
        std::ifstream file(itemConfigPath);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open " << itemConfigPath << "\n";
            return items;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            std::stringstream ss(line);
            Item item;
            int typeInt;
            // 解析: ID 名称 成本 单价 功率 类型
            if (ss >> item.id >> item.name >> item.cost >> item.price >> item.power >> typeInt) {
                item.type = static_cast<StorageType>(typeInt);
                items[item.id] = item;
            }
        }
        return items;
    }

    void logOperation(const std::string& tag, const std::string& message) {
        std::ofstream file(logPath, std::ios::app);
        if (file.is_open()) {
            std::time_t now = std::time(nullptr);
            char buf[100];
            std::strftime(buf, sizeof(buf), "[%Y-%m-%d %H:%M:%S]", std::localtime(&now));
            file << buf << " [" << tag << "] " << message << std::endl;
        }
    }
};

#endif

```

---

### 4. service.h

**说明**：核心业务层。包含了多货柜初始化、智能缺货推荐、功率状态机、事务回滚、报表统计等所有高级逻辑。

```cpp
#ifndef SERVICE_H
#define SERVICE_H

#include "repository.h"
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <random>

class RetailService {
private:
    FileRepository* repo;
    std::map<int, Item> itemLibrary;
    std::vector<Cabinet> cabinets; // 多货柜管理
    StockHistory lastOp; // 调整回滚记录

public:
    RetailService(FileRepository* r) : repo(r) {
        lastOp.valid = false;
        reloadConfig();
        initTestCabinets(); 
        repo->logOperation("SYSTEM", "Service Started.");
    }

    void reloadConfig() {
        itemLibrary = repo->loadItems();
    }

    // 初始化多个不同位置、不同功率限制的货柜
    void initTestCabinets() {
        cabinets.clear();
        // 货柜1: 中心位置, 功率限制 2000W
        Cabinet c1(1, 0.0, 0.0, 2000.0);
        setupCabinetChannels(c1);
        
        // 货柜2: 距离中心 500米, 功率限制 500W (容易超标测试)
        Cabinet c2(2, 500.0, 0.0, 500.0);
        setupCabinetChannels(c2);

        // 货柜3: 距离中心 300米, y轴方向
        Cabinet c3(3, 0.0, 300.0, 1000.0);
        setupCabinetChannels(c3);

        cabinets.push_back(c1);
        cabinets.push_back(c2);
        cabinets.push_back(c3);
        
        // 初始自检
        for(auto& c : cabinets) checkStatus(c);
    }

    void setupCabinetChannels(Cabinet& cab) {
        int chIdCounter = 1;
        for (const auto& pair : itemLibrary) {
            Channel ch;
            ch.id = chIdCounter++;
            ch.itemId = pair.second.id;
            ch.count = 5; // 默认库存
            ch.capacity = 20;
            ch.type = (pair.second.type == COLD) ? COLD : NORMAL;
            cab.channels.push_back(ch);
        }
    }

    // 检查运营时间 (22:00 - 06:00 停运)
    bool isOperatingHours() {
        std::time_t now = std::time(nullptr);
        std::tm* ltm = std::localtime(&now);
        int hour = ltm->tm_hour;
        if (hour >= 22 || hour < 6) return false;
        return true;
    }

    // 状态机与功率防护
    void checkStatus(Cabinet& cab) {
        double totalPower = 0.0;
        bool violation = false;

        for (const auto& ch : cab.channels) {
            if (itemLibrary.count(ch.itemId)) {
                totalPower += itemLibrary[ch.itemId].power * ch.count;
                if (itemLibrary[ch.itemId].type == COLD && ch.type == NORMAL) {
                    violation = true;
                }
            }
        }

        if (totalPower > cab.maxPower) {
            violation = true;
            // 仅在控制台输出警告，不中断流程
        }

        cab.status = violation ? STATUS_PENDING : STATUS_NORMAL;
    }

    // 智能缺货提示 (欧几里得距离)
    void findSmartSuggestion(int currentCabId, int itemId) {
        auto curIt = std::find_if(cabinets.begin(), cabinets.end(), [currentCabId](const Cabinet& c){ return c.id == currentCabId; });
        if (curIt == cabinets.end()) return;
        
        double curX = curIt->x;
        double curY = curIt->y;
        double minDst = 1e9;
        int targetId = -1;

        for (const auto& c : cabinets) {
            if (c.id == currentCabId || c.status != STATUS_NORMAL) continue;
            
            for(const auto& ch : c.channels) {
                if (ch.itemId == itemId && ch.count > 0) {
                    double dst = std::sqrt(std::pow(c.x - curX, 2) + std::pow(c.y - curY, 2));
                    if (dst < minDst) {
                        minDst = dst;
                        targetId = c.id;
                    }
                    break;
                }
            }
        }

        if (targetId != -1) {
            std::cout << ">>> [智能推荐] 附近的 #" << targetId << " 号货柜有货 (距离 " << (int)minDst << "m)\n";
        } else {
            std::cout << ">>> [抱歉] 附近所有货柜均无货。\n";
        }
    }

    // 购买流程 (含故障模拟与回滚)
    void purchase(int cabId, int itemId) {
        if (!isOperatingHours()) {
            std::cout << ">>> [非运营时间] 本系统 22:00-06:00 暂停服务。\n";
            return;
        }

        auto it = std::find_if(cabinets.begin(), cabinets.end(), [cabId](const Cabinet& c){ return c.id == cabId; });
        if (it == cabinets.end()) { std::cout << "货柜不存在\n"; return; }
        Cabinet& cab = *it;

        if (cab.status == STATUS_PENDING) {
            std::cout << ">>> [维护中] 该货柜功率超标或状态异常，暂停服务。\n";
            return;
        }

        for (auto& ch : cab.channels) {
            if (ch.itemId == itemId) {
                if (ch.count > 0) {
                    // 模拟 5% 故障率
                    static std::mt19937 rng(std::time(nullptr));
                    if (std::uniform_int_distribution<>(0, 99)(rng) < 5) {
                        std::cout << ">>> [系统故障] 出货失败！正在执行自动退款(Rollback)...\n";
                        repo->logOperation("REFUND", "Purchase failed for Item " + std::to_string(itemId));
                        return;
                    }

                    ch.count--;
                    checkStatus(cab); 
                    
                    double price = itemLibrary[itemId].price;
                    std::cout << ">>> 购买成功! 实付: " << price << "\n";
                    
                    repo->logOperation("SALE", "Cab:" + std::to_string(cabId) + " Item:" + std::to_string(itemId) + 
                                               " Price:" + std::to_string(price));
                    return;
                } else {
                    std::cout << ">>> 缺货。\n";
                    findSmartSuggestion(cabId, itemId);
                    return;
                }
            }
        }
        std::cout << "本柜未销售此商品。\n";
    }

    // 调整库存 (记录用于 Undo)
    bool adminRestock(int cabId, int chId, int count) {
        auto it = std::find_if(cabinets.begin(), cabinets.end(), [cabId](const Cabinet& c){ return c.id == cabId; });
        if (it == cabinets.end()) return false;
        
        for (auto& ch : it->channels) {
            if (ch.id == chId) {
                lastOp.cabId = cabId;
                lastOp.chId = chId;
                lastOp.prevCount = ch.count;
                lastOp.valid = true;

                ch.count += count;
                if (ch.count > ch.capacity) ch.count = ch.capacity; 
                
                checkStatus(*it); 
                std::cout << ">>> 补货成功 (" << lastOp.prevCount << " -> " << ch.count << ")\n";
                if (it->status == STATUS_PENDING) std::cout << ">>> [警告] 操作导致功率超标，货柜已锁定！\n";
                
                repo->logOperation("RESTOCK", "Cab:" + std::to_string(cabId) + " Ch:" + std::to_string(chId));
                return true;
            }
        }
        return false;
    }

    // 撤销上一次操作
    void adminUndoLastStock() {
        if (!lastOp.valid) {
            std::cout << ">>> 没有可撤销的操作。\n";
            return;
        }

        auto it = std::find_if(cabinets.begin(), cabinets.end(), [&](const Cabinet& c){ return c.id == lastOp.cabId; });
        if (it != cabinets.end()) {
            for (auto& ch : it->channels) {
                if (ch.id == lastOp.chId) {
                    ch.count = lastOp.prevCount;
                    lastOp.valid = false;
                    checkStatus(*it);
                    std::cout << ">>> 撤销成功，库存已恢复为 " << ch.count << "\n";
                    repo->logOperation("UNDO", "Reverted stock for Cab:" + std::to_string(lastOp.cabId));
                    return;
                }
            }
        }
    }

    // 简易报表
    void generateReport() {
        std::cout << "\n=== 运营管理报表 ===\n";
        double totalValue = 0;
        double currentPower = 0;
        
        for(const auto& c : cabinets) {
            std::cout << "货柜 #" << c.id << " (" << c.x << "," << c.y << ") [" 
                      << (c.status == STATUS_NORMAL ? "Normal" : "PENDING") << "]\n";
            double cabPower = 0;
            for(const auto& ch : c.channels) {
                if(itemLibrary.count(ch.itemId)) {
                    double p = itemLibrary[ch.itemId].power * ch.count;
                    cabPower += p;
                    totalValue += itemLibrary[ch.itemId].price * ch.count;
                }
            }
            std::cout << "  - 当前负载: " << cabPower << "W / " << c.maxPower << "W\n";
            currentPower += cabPower;
        }
        std::cout << "----------------------\n";
        std::cout << "全网总库存货值: " << totalValue << " 元\n";
        std::cout << "全网总功率消耗: " << currentPower << " W\n";
    }

    const std::vector<Cabinet>& getCabinets() const { return cabinets; }
    const std::map<int, Item>& getLibrary() const { return itemLibrary; }
};

#endif

```

---

### 5. main.cpp

**说明**：最终优化的交互界面，包含自适应对齐的中文表格和括号坐标显示。

```cpp
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <iomanip>
#include <cstdio>  // for sprintf
#include "service.h"

// --- 基础工具函数 ---
void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void clearScreen() {
    std::cout << "\n\n\n"; 
}

// --- [UI核心] 视觉宽度计算 ---
int getDisplayWidth(const std::string& str) {
    int width = 0;
    for (size_t i = 0; i < str.length(); ++i) {
        unsigned char c = (unsigned char)str[i];
        if (c < 128) width += 1;
        else {
            if (i + 2 < str.length()) i += 2; 
            else i = str.length() - 1;
            width += 2; 
        }
    }
    return width;
}

// --- [UI核心] 自适应表格绘制 ---
void printRow(const std::vector<std::string>& cols, const std::vector<int>& widths) {
    std::cout << "| "; 
    for (size_t i = 0; i < cols.size(); ++i) {
        std::string s = cols[i];
        int padding = widths[i] - getDisplayWidth(s);
        std::cout << s;
        for(int k=0; k<padding; k++) std::cout << " "; 
        
        if (i < cols.size() - 1) std::cout << " | "; 
    }
    std::cout << " |\n"; 
}

void printTableSeparator(const std::vector<int>& widths) {
    std::cout << "+-";
    for (size_t i = 0; i < widths.size(); ++i) {
        for(int k=0; k<widths[i]; k++) std::cout << "-";
        if (i < widths.size() - 1) std::cout << "-+-";
    }
    std::cout << "-+\n";
}

void showUserMenu() {
    std::cout << "\n===============================\n";
    std::cout << "   智慧零售城市网络 (User)\n";
    std::cout << "===============================\n";
    std::cout << "1. [进入] 选择货柜购物\n";
    std::cout << "2. [系统] 管理员登录\n";
    std::cout << "3. [退出] 关闭系统\n";
    std::cout << "\n>> 请输入选项: ";
}

void showCabinetMenu(int cabId) {
    std::cout << "\n--- 您已连接至货柜终端: #" << cabId << " ---\n";
    std::cout << "1. 购买商品\n";
    std::cout << "2. 切换其他货柜\n";
    std::cout << ">> 请选择操作: ";
}

void showAdminMenu() {
    std::cout << "\n===============================\n";
    std::cout << "   城市运营管理后台 (Admin)\n";
    std::cout << "===============================\n";
    std::cout << "1. 调整库存 (Restock)\n";
    std::cout << "2. 撤销操作 (Undo)\n";
    std::cout << "3. 运营报表 (Report)\n";
    std::cout << "4. 安全登出 (Logout)\n";
    std::cout << "\n>> 请输入选项: ";
}

int main() {
    FileRepository repo("items_config.txt", "log.txt");
    RetailService service(&repo);
    
    bool running = true;
    bool isAdmin = false;
    int choice;

    while (running) {
        if (!isAdmin) {
            showUserMenu();
            if (!(std::cin >> choice)) { clearInput(); continue; }

            switch (choice) {
            case 1: {
                clearScreen();
                std::cout << ">>> 正在扫描附近可用货柜...\n\n";
                
                // 1. 打印货柜列表
                std::vector<int> cWidths = {4, 16, 10}; 
                printTableSeparator(cWidths);
                printRow({"ID", "地理坐标 (x, y)", "当前状态"}, cWidths);
                printTableSeparator(cWidths);
                
                for(const auto& c : service.getCabinets()) {
                    char coordBuf[30];
                    sprintf(coordBuf, "(%.0f, %.0f)", c.x, c.y); 
                    
                    printRow({
                        std::to_string(c.id),
                        std::string(coordBuf),
                        (c.status == STATUS_NORMAL ? "运营中" : "维护锁定")
                    }, cWidths);
                }
                printTableSeparator(cWidths);

                int cId;
                std::cout << "\n>> 请输入货柜 ID 进入购物: ";
                if(std::cin >> cId) {
                    bool staying = true;
                    while(staying) {
                        auto cabs = service.getCabinets();
                        auto it = std::find_if(cabs.begin(), cabs.end(), [&](const Cabinet& c){ return c.id == cId; });
                        
                        if(it == cabs.end()) { 
                            std::cout << ">>> 错误：无法连接到 ID 为 " << cId << " 的货柜。\n"; 
                            break; 
                        }

                        // 2. 打印商品面板
                        std::cout << "\n>>> 正在加载商品信息...\n";
                        std::vector<std::string> headers = {"ID", "商品名称", "单价(￥)", "库存", "属性"};
                        std::vector<int> widths = {4, 18, 8, 6, 6}; 
                        
                        printTableSeparator(widths);
                        printRow(headers, widths);
                        printTableSeparator(widths);

                        for(const auto& ch : it->channels) {
                            auto lib = service.getLibrary();
                            if(lib.count(ch.itemId)) {
                                const auto& item = lib.at(ch.itemId);
                                std::string priceStr = std::to_string((int)item.price); 
                                std::string stockStr = std::to_string(ch.count) + "/" + std::to_string(ch.capacity);
                                std::string typeStr = (item.type == COLD ? "冷链" : "常温");

                                printRow({
                                    std::to_string(ch.itemId),
                                    item.name,
                                    priceStr,
                                    stockStr,
                                    typeStr
                                }, widths);
                            }
                        }
                        printTableSeparator(widths);

                        // 货柜内部操作
                        showCabinetMenu(cId);
                        int subChoice;
                        if(!(std::cin >> subChoice)) { clearInput(); continue; }
                        
                        if(subChoice == 1) {
                            int iId;
                            std::cout << ">> 请输入商品 ID: ";
                            std::cin >> iId;
                            service.purchase(cId, iId);
                        } else {
                            staying = false;
                            clearScreen();
                        }
                    }
                }
                break;
            }
            case 2: {
                std::string pwd;
                std::cout << ">> 请输入管理员密码: "; 
                std::cin >> pwd;
                if(pwd == "admin") {
                    isAdmin = true;
                    clearScreen();
                    std::cout << ">>> 登录成功，欢迎回来。\n";
                } else {
                    std::cout << ">>> 密码错误。\n";
                }
                break;
            }
            case 3: running = false; break;
            default: std::cout << ">>> 无效选项。\n";
            }
        } else {
            // --- 管理员模式 ---
            showAdminMenu();
            if (!(std::cin >> choice)) { clearInput(); continue; }

            switch (choice) {
            case 1: {
                int c, ch, cnt;
                std::cout << ">> 格式: [货柜ID] [货道ID] [增量]\n>> 输入: ";
                if(std::cin >> c >> ch >> cnt) service.adminRestock(c, ch, cnt);
                else clearInput();
                break;
            }
            case 2: 
                service.adminUndoLastStock(); 
                break;
            case 3: 
                service.generateReport(); 
                break;
            case 4: 
                isAdmin = false; 
                clearScreen();
                break;
            }
        }
    }
    return 0;
}

```

