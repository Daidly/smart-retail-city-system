# Role

你是一位精通 C++11/17 标准与面向对象架构设计的资深软件架构师。我正在完成一个名为**“智慧零售城市运营管理系统”**的期末大作业。

# Goal

请依据以下详细的需求描述，为我设计系统的核心架构，并编写关键部分的 C++ 代码。重点在于展示**高内聚、低耦合**的设计思想，并严格遵守**Repository（仓储）、Service（服务）、Entity（实体）**的分层架构。

# 1. 核心架构与技术栈 (Core Architecture)

- **编程语言**：标准 C++ (推荐 C++17)，仅使用标准库 (STL)，不依赖非标准第三方库。
- **分层架构**：
  - **Entity Layer**：纯粹的数据实体（如 `Item`, `Channel`, `Cabinet`）。
  - **Repository Layer**：负责数据的持久化读写（文本文件解析与保存），对上层屏蔽文件 I/O 细节。
  - **Service Layer**：核心业务逻辑（购买、补货、校验、营销计算），不直接操作文件。
  - **Interface Layer (Main)**：负责与用户的 CLI 交互。
- **持久化机制 (Persistence)**：
  - **配置与数据分离**：系统需管理两个核心文本文件。
    1. `items_config.txt`：**基础商品库**。管理员手动编辑此文件来定义可售卖的商品（格式：`ID 名称 成本 单价 存储类型 功率`）。系统启动时载入。
    2. `operation_log.txt`：**营业日志**。记录所有的交易、库存调整、系统启动/关闭时间。系统通过重放或快照机制恢复状态。

# 2. 业务流程与功能需求 (Functional Requirements)

## Phase 1: 基础实体与库存控制

- **货柜 (Cabinet)**：拥有坐标 (x,y)、最大功率限制、多个货道。
- **货道 (Channel)**：需绑定特定商品 ID，有容量限制。
- **校验逻辑**：
  - **类型匹配**：冷藏商品（如冰淇淋）必须放入冷藏货道。
  - **功率校验**：常温商品制冷功率视为 0。货柜内所有商品总功率不得超过货柜最大功率。
  - **状态机**：货柜若不合规（如功率超标），状态自动转为`Pending (待调整)`，拒绝所有购买；合规后转为`Normal`。

## Phase 2: 交互与操作模式 (Interaction)

程序 (`main.exe`) 运行即代表“开始营业”。主界面需提供两种模式：

1. **用户模式 (User Mode)**：
   - **商品面板**：清晰展示当前货柜的商品名称、单价、剩余数量（格式化输出）。
   - **购买流程**：选择商品 -> 选择支付方式 -> 出货/找零。
   - **缺货智能提示**：若购买失败，计算并提示“距离最近”的有货货柜（需计算欧几里得距离）。
2. **管理员模式 (Admin Mode)**：
   - 需输入特定 **Key/密码** 进入。
   - **功能**：调整库存（补货）、修改货道绑定的商品种类、查看营业数据。
   - **热加载**：支持在不重启程序的情况下，重新读取 `items_config.txt` 以识别新上架的商品类型。

## Phase 3: 高级运营与营销 (Advanced Logic)

- **时间系统**：
  - **营业时长**：记录程序运行的 `Start Time` 和 `End Time`，写入日志。
  - **实时营销**：调用系统时间 (`std::chrono` 或 `ctime`)。若当前现实时间晚于 **20:00 (8 PM)**，触发全场 8 折优惠。
- **支付与人脸识别 (Face Pay Simulation)**：
  - **设计模式**：请使用 **Strategy Pattern (策略模式)** 实现支付逻辑（`IPaymentStrategy`）。
  - **人脸支付逻辑**：
    - 模拟“面部扫描”过程（控制台打印进度条）。
    - **随机立减**：若选择人脸支付，系统随机生成一个减免金额（例如 0.1 元至 5.0 元），但不能超过商品总价。
  - **买二赠一**：针对特定商品的促销逻辑。

# 3. Output Request (输出要求)

请分步骤输出以下内容：

1. **类结构设计 (Class Diagram Description)**：
   - 使用 Mermaid 代码或文字描述类之间的关系（继承、聚合、依赖）。
   - 重点解释 `CabinetService` 如何与 `Repository` 和 `Entity` 交互。
2. **文件格式定义**：
   - 给出 `items_config.txt` 和 `operation_log.txt` 的示例文本内容和解析规则。
3. **核心代码实现 (Core Implementation)**：
   - **Entity**：`Item`, `Channel`, `Cabinet` 的头文件定义。
   - **Repository**：读取 `items_config.txt` 的解析器代码。
   - **Service**：
     - `checkStatus()`：检查功率和类型匹配并更新货柜状态的逻辑。
     - `calculatePrice()`：包含“晚八点打折”和“人脸随机立减”的混合计算逻辑。
4. **主程序框架 (Main Loop)**：
   - 展示 `main.cpp` 的 `while(true)` 循环。
   - 实现用户/管理员模式切换。
   - 演示如何捕捉系统时间并调用 Service 层处理业务。

**特别提醒**：代码注释中请详细说明你是如何实现“解耦”的，以及状态机模式是如何工作的。







---

# Role

你是一位高级 C++ 软件工程师，擅长代码重构和功能扩展。

# Context

我目前已经完成了“智慧零售系统”的基础版本，项目包含以下 6 个文件：

1. `entities.h` (数据实体)
2. `repository.h` (文件读写)
3. `service.h` (业务逻辑)
4. `main.cpp` (用户交互与程序入口)
5. `items_config.txt` (商品库)
6. `log.txt` (日志文件)

# Goal

请在**保留现有文件结构**的基础上，修改相关代码以实现以下 5 个新增的高级功能。请明确指出每个功能需要修改哪个文件中的哪部分代码。

# Feature Requirements (增量需求)

## 1. 多货柜管理与智能缺货提示 (Smart Suggestion)

- **现状**：目前可能只支持单个货柜。
- **修改目标**：
  - **Entities**：在 `Cabinet` 类中增加 `id` 和坐标 `x, y` 属性。
  - **Service**：将管理的货柜从单个对象改为 `std::vector<Cabinet>` 或 `std::map`。
  - **Logic**：在 `Service::purchase` 中，如果当前货柜缺货：
    1. 先检查**本货柜**其他货道是否有同名商品。
    2. 若无，遍历所有货柜，计算欧几里得距离，返回**距离最近且有货**的货柜 ID 和位置提示。

## 2. 货柜状态机与运营时间 (Status & Time)

- **修改目标**：
  - **Entities**：`Cabinet` 增加枚举状态 `Status { Normal, Pending }`。
  - **Service**：
    - 新增 `checkOperatingHours()`：定义非运营时间（如 22:00-06:00），在此期间 `Status::Normal` 也要拒绝购买。
    - 逻辑更新：`Pending` 状态下拒绝所有购买，直到通过 Admin 调整库存合规后自动恢复。

## 3. 功率防护机制 (Power Protection)

- **现状**：目前没有功率检查。
- **修改目标**：
  - **Entities**：`Cabinet` 增加 `maxPower` 属性。
  - **Service**：在 `modifyStock`（调整库存）函数中增加校验逻辑。
  - **Logic**：计算 `sum(item_power)`。如果超过 `maxPower`，强制将货柜状态置为 `Pending` 并发出警告，或者直接在 Service 层拦截该操作（抛出异常或返回 false）。

## 4. 事务回滚机制 (Rollback Simulation)

- **修改目标 (Service 层)**：
  - **购买回滚**：在 `purchase` 函数中增加一个模拟故障率（例如 5% 概率）。如果“付款成功”但“出货失败”，执行 `rollbackPurchase()`：退还库存，并在 `log.txt` 记录 "REFUND"。
  - **调整回滚**：在 Admin 模式下，记录上一次的库存修改操作（Command 模式或简单的 Memento）。新增 `undoLastModification()` 函数，用于恢复上一次的库存状态。

## 5. 管理端报表增强 (Advanced Analytics)

- **修改目标**：
  - **Service**：增强 `analyzeLog()` 或类似函数。
  - **功能**：
    - 支持按 **Time Range** (开始时间-结束时间) 过滤计算销售额。
    - 支持按 **ID** (货柜/货道/商品) 分组统计盈利和销量。

# Output Request

对每个修改的文件，标清并全文件给我。