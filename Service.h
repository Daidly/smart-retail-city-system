#ifndef SERVICE_H
#define SERVICE_H

#include "Repository.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

// 支付方式：0现金 / 1人脸
enum PaymentType { PAY_CASH = 0, PAY_FACE = 1 };

// 价格拆分
struct PriceBreakdown {
    int qty = 0;             // 实际出货数量
    int freeQty = 0;         // 买二赠一赠送数量
    int chargedQty = 0;      // 实际计费数量
    double base = 0.0;
    double offNight = 0.0;
    double offFace = 0.0;
    double finalPay = 0.0;
};

// 智能推荐
struct Suggestion {
    bool ok = false;
    int cabinetId = -1;
    double dist = 0.0;
};

// 购买结果
struct PurchaseResult {
    bool ok = false;
    std::string msg;
    PriceBreakdown price;
    double change = 0.0;
    Suggestion suggestion;
};

// 状态报告
struct StatusReport {
    bool ok = true;
    double totalPower = 0.0;
    std::string reason;
};

// 自动修复报告
struct AutoFixReport {
    bool fixed = false;
    bool nowOk = true;
    std::string message;
    StatusReport finalStatus;
};

// 功率信息
struct PowerInfo {
    bool ok = false;
    int cabinetId = -1;
    double totalPower = 0.0;
    double maxPower = 0.0;
    double remaining = 0.0;
    CabinetStatus status = STATUS_NORMAL;
    std::string pendingReason;
    std::vector<std::string> lines;
};

// 统计结果（销售额/盈利）
struct StatResult {
    bool ok = true;
    double revenue = 0.0; // 销售额（实付）
    double profit = 0.0;  // 盈利（实付 - 成本）
    int soldQty = 0;      // 出货数量（含赠送）
};

// 支付策略
class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;
    virtual std::string name() const = 0;
    virtual bool pay(double amount, double cashIn, double& changeOut) = 0;
};

class CashPayment final : public IPaymentStrategy {
public:
    std::string name() const override { return "现金"; }
    bool pay(double amount, double cashIn, double& changeOut) override {
        if (cashIn + 1e-9 < amount) return false;
        changeOut = cashIn - amount;
        return true;
    }
};

class FacePayment final : public IPaymentStrategy {
public:
    std::string name() const override { return "人脸"; }
    bool pay(double amount, double /*cashIn*/, double& changeOut) override {
        changeOut = 0.0;
        std::cout << ">>> [人脸支付] 正在扫描面部: ";
        for (int i = 0; i < 20; ++i) std::cout << "#";
        std::cout << " 完成\n";
        std::cout << ">>> [人脸支付] 已扣款: " << std::fixed << std::setprecision(2) << amount << " 元\n";
        return true;
    }
};

// “后进货物”记录（用于超功率自动回退）
struct RestockRecord {
    int cabinetId = -1;
    int channelId = -1;
    int added = 0;
};

// Undo 记录（当前进程内撤销）
enum UndoType { UNDO_NONE=0, UNDO_RESTOCK=1, UNDO_REBIND=2 };

struct UndoAction {
    UndoType type = UNDO_NONE;
    int cabinetId = -1;
    int channelId = -1;

    // restock: 记录原库存
    int beforeCount = 0;
    int afterCount = 0;

    // rebind: 记录原绑定和原库存
    int oldItemId = -1;
    int oldCount = 0;
    int newItemId = -1;
};

class RetailService {
private:
    FileRepository* repo_ = nullptr;

    std::map<int, Item> itemLibrary_;
    std::vector<Cabinet> cabinets_;

    std::map<int, std::vector<RestockRecord>> restockStacks_;
    std::mt19937 rng_{ std::random_device{}() };

    bool isReplaying_ = false;            // 回放时不重复写日志
    std::vector<UndoAction> undoStack_;   // 当前进程内撤销栈（管理员用）

    // 买二赠一适用商品（你可按需增减）
    std::vector<int> promoBuy2Get1Items_{2}; // 默认：商品#2 参与买二赠一

public:
    explicit RetailService(FileRepository* repo) : repo_(repo) {
        reloadItems();

        // 先初始化“货柜与货道结构”（相当于硬件设备结构）
        initCabinetsStructure();

        // 再做“安全初始库存”（保证不超功率）
        initInitialInventorySafe();

        // 最关键：回放日志，恢复“上次营业结束时的库存/绑定/购买影响”
        replayOperationLog();

        // 启动记录
        if (repo_) repo_->logOperation("系统", "启动");
    }

    ~RetailService() {
        if (repo_) repo_->logOperation("系统", "关闭");
    }

    const std::vector<Cabinet>& getCabinets() const { return cabinets_; }
    const std::map<int, Item>& getLibrary() const { return itemLibrary_; }

    // 简洁易懂：重新读取商品配置（不用重启）
    bool reloadItems() {
        if (!repo_) return false;
        itemLibrary_ = repo_->loadItems();
        if (repo_ && !isReplaying_) repo_->logOperation("管理员", "重新读取商品配置（不用重启也能生效）");
        return true;
    }

    // 停运时间：02:00~04:00
    bool isOperatingHours() const {
        std::time_t now = std::time(nullptr);
        std::tm* ltm = std::localtime(&now);
        int hour = ltm->tm_hour;
        return !(hour >= 2 && hour < 4);
    }

    // ------------------ 管理员：功率/状态查询 ------------------
    PowerInfo queryPowerInfo(int cabinetId) {
        PowerInfo pi;
        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) return pi;

        StatusReport st = checkStatus(*cab);

        pi.ok = true;
        pi.cabinetId = cab->id;
        pi.totalPower = st.totalPower;
        pi.maxPower = cab->maxPower;
        pi.remaining = cab->maxPower - st.totalPower;
        pi.status = cab->status;
        pi.pendingReason = (cab->status == STATUS_PENDING) ? st.reason : "";

        for (const auto& ch : cab->channels) {
            auto it = itemLibrary_.find(ch.itemId);
            if (it == itemLibrary_.end()) continue;
            const Item& item = it->second;

            double chPower = item.power * ch.count;
            std::ostringstream oss;
            oss << "货道#" << ch.id
                << " | 商品#" << item.id << " " << item.name
                << " | 类型=" << (item.type == COLD ? "冷链" : "常温")
                << " | 库存=" << ch.count << "/" << ch.capacity
                << " | 单件功率=" << item.power << "W"
                << " | 货道功率=" << chPower << "W";
            pi.lines.push_back(oss.str());
        }
        return pi;
    }

    // ------------------ 用户购买 ------------------
    PurchaseResult purchase(int cabinetId, int itemId, int qty, PaymentType payType, double cashIn) {
        PurchaseResult res;

        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) { res.msg = "错误：货柜编号不存在"; return res; }

        if (!isOperatingHours()) {
            res.msg = "提示：当前停运(02:00~04:00)，暂不支持购买";
            return res;
        }

        // 购买前如果不合规，尝试自动修复（超功率回退/兜底清理）
        auto fix = checkAndAutoFix(*cab);
        if (fix.fixed && repo_) repo_->logOperation("自动回退", fix.message);
        if (!fix.finalStatus.ok) {
            res.msg = "提示：货柜处于【待调整】(Pending)，已锁定购买。原因：" + fix.finalStatus.reason;
            return res;
        }

        if (qty <= 0) { res.msg = "错误：购买数量必须大于0"; return res; }

        Channel* ch = findFirstChannelWithItem(*cab, itemId);
        if (!ch) { res.msg = "错误：该货柜未售卖此商品"; return res; }

        if (ch->count < qty) {
            res.msg = "缺货：当前货柜库存不足";
            res.suggestion = findNearestCabinetWithStock(cabinetId, itemId);
            return res;
        }

        // 计算价格（含买二赠一、晚8点8折、人脸随机立减）
        res.price = calculatePrice(itemId, qty, payType);

        std::unique_ptr<IPaymentStrategy> pay;
        if (payType == PAY_FACE) pay = std::make_unique<FacePayment>();
        else pay = std::make_unique<CashPayment>();

        double change = 0.0;

        // ✅ 事务性保证：支付失败 -> 不扣库存（相当于自动回滚）
        if (!pay->pay(res.price.finalPay, cashIn, change)) {
            res.msg = "支付失败：现金不足（本次不会扣库存）";
            return res;
        }

        // 支付成功后再扣库存
        ch->count -= qty;
        res.change = round2(change);

        // 更新状态
        (void)checkStatus(*cab);

        // 写购买日志：用于回放恢复、统计分析（关键字段都写进去）
        if (repo_ && !isReplaying_) {
            auto it = itemLibrary_.find(itemId);
            double unitCost = (it != itemLibrary_.end() ? it->second.cost : 0.0);
            double unitPrice = (it != itemLibrary_.end() ? it->second.price : 0.0);

            std::ostringstream oss;
            oss << "cabinetId=" << cabinetId
                << " channelId=" << ch->id
                << " itemId=" << itemId
                << " qty=" << qty
                << " freeQty=" << res.price.freeQty
                << " chargedQty=" << res.price.chargedQty
                << " pay=" << pay->name()
                << " unitPrice=" << unitPrice
                << " unitCost=" << unitCost
                << " base=" << res.price.base
                << " offNight=" << res.price.offNight
                << " offFace=" << res.price.offFace
                << " final=" << res.price.finalPay;
            repo_->logOperation("购买", oss.str());
        }

        res.ok = true;
        res.msg = "购买成功";
        return res;
    }

    // ------------------ 管理员：补货/减货（带超功率自动回退） ------------------
    AutoFixReport adminRestock(int cabinetId, int channelId, int delta) {
        AutoFixReport out;
        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) { out.nowOk = false; out.message = "补货失败：货柜编号不存在"; return out; }

        Channel* ch = findChannel(*cab, channelId);
        if (!ch) { out.nowOk = false; out.message = "补货失败：货道编号不存在"; return out; }

        int before = ch->count;
        int after = before + delta;

        if (after < 0) { out.nowOk = false; out.message = "补货失败：库存不能为负"; return out; }
        if (after > ch->capacity) { out.nowOk = false; out.message = "补货失败：超过货道容量"; return out; }

        ch->count = after;

        // 记录“后进货物”用于超功率自动回退（仅delta>0）
        if (delta > 0) restockStacks_[cabinetId].push_back(RestockRecord{cabinetId, channelId, delta});

        // 记录 Undo
        undoStack_.push_back(UndoAction{UNDO_RESTOCK, cabinetId, channelId, before, after, -1, 0, -1});

        // 写补货日志（回放需要）
        if (repo_ && !isReplaying_) {
            std::ostringstream oss;
            oss << "cabinetId=" << cabinetId
                << " channelId=" << channelId
                << " delta=" << delta
                << " newCount=" << after;
            repo_->logOperation("补货", oss.str());
        }

        // 检查并自动修复（核心回滚逻辑）
        out = checkAndAutoFix(*cab);

        // ✅ 自动回退如果发生了，必须写“明确的库存变化日志”，保证重启能恢复一致
        if (out.fixed && repo_ && !isReplaying_) {
            repo_->logOperation("自动回退", out.message);
            // out.message 中包含每次回退的 chId 和数量，回放时我们不靠解析 message，
            // 而是在 checkAndAutoFix 内部每次回退时都写一条“补货回退”日志（见内部实现）。
        }

        return out;
    }

    // ------------------ 管理员：改绑定（详细说明在 main） ------------------
    AutoFixReport adminRebind(int cabinetId, int channelId, int newItemId) {
        AutoFixReport out;

        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) { out.nowOk = false; out.message = "改绑定失败：货柜编号不存在"; return out; }

        Channel* ch = findChannel(*cab, channelId);
        if (!ch) { out.nowOk = false; out.message = "改绑定失败：货道编号不存在"; return out; }

        auto it = itemLibrary_.find(newItemId);
        if (it == itemLibrary_.end()) { out.nowOk = false; out.message = "改绑定失败：商品编号不存在"; return out; }

        const Item& item = it->second;

        // 类型强一致
        if ((item.type == COLD && ch->type != COLD) || (item.type == NORMAL && ch->type != NORMAL)) {
            out.nowOk = false;
            out.message = "改绑定失败：商品类型与货道类型不匹配（冷链/常温必须一致）";
            return out;
        }

        // Undo 记录
        UndoAction u;
        u.type = UNDO_REBIND;
        u.cabinetId = cabinetId;
        u.channelId = channelId;
        u.oldItemId = ch->itemId;
        u.oldCount = ch->count;
        u.newItemId = newItemId;
        undoStack_.push_back(u);

        // 改绑定：库存清零
        ch->itemId = newItemId;
        ch->count = 0;

        if (repo_ && !isReplaying_) {
            std::ostringstream oss;
            oss << "cabinetId=" << cabinetId
                << " channelId=" << channelId
                << " oldItemId=" << u.oldItemId
                << " oldCount=" << u.oldCount
                << " newItemId=" << newItemId;
            repo_->logOperation("改绑定", oss.str());
        }

        out = checkAndAutoFix(*cab);
        if (out.fixed && repo_ && !isReplaying_) repo_->logOperation("自动回退", out.message);

        return out;
    }

    // ------------------ 管理员：撤销上一条操作（Undo） ------------------
    bool adminUndoLast(std::string& outMsg) {
        if (undoStack_.empty()) { outMsg = "没有可撤销的操作"; return false; }

        UndoAction u = undoStack_.back();
        undoStack_.pop_back();

        Cabinet* cab = findCabinet(u.cabinetId);
        if (!cab) { outMsg = "撤销失败：货柜不存在"; return false; }
        Channel* ch = findChannel(*cab, u.channelId);
        if (!ch) { outMsg = "撤销失败：货道不存在"; return false; }

        if (u.type == UNDO_RESTOCK) {
            // 恢复原库存
            ch->count = u.beforeCount;
            (void)checkStatus(*cab);

            if (repo_ && !isReplaying_) {
                std::ostringstream oss;
                oss << "type=RESTOCK cabinetId=" << u.cabinetId
                    << " channelId=" << u.channelId
                    << " restoreCount=" << u.beforeCount;
                repo_->logOperation("撤销", oss.str());
            }
            outMsg = "已撤销：调整库存（恢复到原库存=" + std::to_string(u.beforeCount) + "）";
            return true;
        }

        if (u.type == UNDO_REBIND) {
            // 恢复原绑定与原库存（注意：可能类型不匹配，撤销也要保证一致）
            auto itOld = itemLibrary_.find(u.oldItemId);
            if (itOld == itemLibrary_.end()) {
                outMsg = "撤销失败：原商品不存在（可能被从配置中删除）";
                return false;
            }
            const Item& oldItem = itOld->second;
            if ((oldItem.type == COLD && ch->type != COLD) || (oldItem.type == NORMAL && ch->type != NORMAL)) {
                outMsg = "撤销失败：原商品类型与货道类型不匹配";
                return false;
            }
            ch->itemId = u.oldItemId;
            ch->count = std::min(u.oldCount, ch->capacity);
            (void)checkStatus(*cab);

            if (repo_ && !isReplaying_) {
                std::ostringstream oss;
                oss << "type=REBIND cabinetId=" << u.cabinetId
                    << " channelId=" << u.channelId
                    << " oldItemId=" << u.oldItemId
                    << " oldCount=" << u.oldCount;
                repo_->logOperation("撤销", oss.str());
            }
            outMsg = "已撤销：修改绑定（恢复原商品#" + std::to_string(u.oldItemId) + "，库存=" + std::to_string(ch->count) + "）";
            return true;
        }

        outMsg = "撤销失败：未知操作类型";
        return false;
    }

    // ------------------ 查询统计（销售额/盈利） ------------------
    // 时间段查询：start/end 格式 "YYYY-MM-DD HH:MM:SS"，空字符串表示不限制
    StatResult queryByCabinet(int cabinetId, const std::string& start, const std::string& end) const {
        return queryStat("cabinetId", std::to_string(cabinetId), start, end);
    }
    StatResult queryByChannel(int cabinetId, int channelId, const std::string& start, const std::string& end) const {
        // channel 查询同时限定 cabinetId + channelId
        StatResult r;
        if (!repo_) { r.ok = false; return r; }
        auto logs = repo_->readAllLogEntries();
        auto range = parseRange(start, end);
        for (const auto& e : logs) {
            if (e.tag != "购买") continue;
            if (!inRange(e.ts, range.first, range.second)) continue;
            auto kv = parseKV(e.message);

            if (kv["cabinetId"] != std::to_string(cabinetId)) continue;
            if (kv["channelId"] != std::to_string(channelId)) continue;

            addPurchaseToStat(kv, r);
        }
        return r;
    }
    StatResult queryByItem(int itemId, const std::string& start, const std::string& end) const {
        return queryStat("itemId", std::to_string(itemId), start, end);
    }
    StatResult queryByTimeRange(const std::string& start, const std::string& end) const {
        // 不限定维度，只按时间
        StatResult r;
        if (!repo_) { r.ok = false; return r; }
        auto logs = repo_->readAllLogEntries();
        auto range = parseRange(start, end);
        for (const auto& e : logs) {
            if (e.tag != "购买") continue;
            if (!inRange(e.ts, range.first, range.second)) continue;
            auto kv = parseKV(e.message);
            addPurchaseToStat(kv, r);
        }
        return r;
    }

private:
    // ------------------ 初始化：货柜结构（设备结构） ------------------
    void initCabinetsStructure() {
        cabinets_.clear();
        cabinets_.push_back(Cabinet(1, 0, 0, 600));
        cabinets_.push_back(Cabinet(2, 80, 20, 300));
        cabinets_.push_back(Cabinet(3, 120, 80, 500));

        // 货道结构：按商品库生成货道（常温/冷链货道类型与商品一致）
        // 现实里货道是固定数，这里为作业演示使用“每种商品一个货道”
        for (auto& cab : cabinets_) {
            cab.channels.clear();
            int chId = 1;
            for (const auto& kv : itemLibrary_) {
                const Item& item = kv.second;
                Channel ch;
                ch.id = chId++;
                ch.itemId = item.id;
                ch.capacity = 20;
                ch.count = 0;
                ch.type = item.type;
                cab.channels.push_back(ch);
            }
            (void)checkStatus(cab);
        }
    }

    // 初始库存：保证不超功率
    void initInitialInventorySafe() {
        // 常温默认5；冷链按功率预算放 0/1 件（且优先功率小的冷链）
        std::vector<Item> items;
        for (const auto& kv : itemLibrary_) items.push_back(kv.second);

        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b){
            if (a.type != b.type) return a.type < b.type; // 常温优先
            return a.power < b.power; // 冷链功率小优先
        });

        for (auto& cab : cabinets_) {
            double remaining = cab.maxPower;

            for (auto& ch : cab.channels) {
                ch.count = 0;
            }

            for (const auto& item : items) {
                Channel* ch = findFirstChannelWithItem(cab, item.id);
                if (!ch) continue;

                if (item.type == NORMAL) {
                    ch->count = 5;
                } else {
                    if (item.power > 0.0 && remaining >= item.power) {
                        ch->count = 1;
                        remaining -= item.power;
                    } else {
                        ch->count = 0;
                    }
                }
            }
            (void)checkStatus(cab);
        }
    }

    // ------------------ 持久化：回放 operation_log 恢复状态 ------------------
    void replayOperationLog() {
        if (!repo_) return;
        auto logs = repo_->readAllLogEntries();
        if (logs.empty()) return;

        isReplaying_ = true;

        // 回放原则：只应用“会改变状态”的日志：购买/补货/补货回退/改绑定/撤销(可选)
        // 购买：扣库存；补货：加减库存；改绑定：换item并清零；补货回退：就是补货delta为负
        for (const auto& e : logs) {
            if (e.tag == "购买") {
                auto kv = parseKV(e.message);
                applyPurchaseKV(kv);
            } else if (e.tag == "补货" || e.tag == "补货回退") {
                auto kv = parseKV(e.message);
                applyRestockKV(kv);
            } else if (e.tag == "改绑定") {
                auto kv = parseKV(e.message);
                applyRebindKV(kv);
            } else {
                // 其他日志不影响库存状态
            }
        }

        // 回放后校验一次状态
        for (auto& cab : cabinets_) {
            (void)checkStatus(cab);
        }

        isReplaying_ = false;
    }

    void applyPurchaseKV(const std::map<std::string, std::string>& kv) {
        // 必须字段：cabinetId channelId itemId qty
        int cabinetId = toInt(kv, "cabinetId");
        int channelId = toInt(kv, "channelId");
        int itemId = toInt(kv, "itemId");
        int qty = toInt(kv, "qty");

        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) return;
        Channel* ch = findChannel(*cab, channelId);
        if (!ch) return;
        if (ch->itemId != itemId) {
            // 如果历史改绑定导致 ch.itemId 不同，则尝试按 itemId 找货道
            ch = findFirstChannelWithItem(*cab, itemId);
            if (!ch) return;
        }
        ch->count = std::max(0, ch->count - qty);
    }

    void applyRestockKV(const std::map<std::string, std::string>& kv) {
        int cabinetId = toInt(kv, "cabinetId");
        int channelId = toInt(kv, "channelId");
        int delta = toInt(kv, "delta");

        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) return;
        Channel* ch = findChannel(*cab, channelId);
        if (!ch) return;

        int after = ch->count + delta;
        after = std::max(0, after);
        after = std::min(after, ch->capacity);
        ch->count = after;
    }

    void applyRebindKV(const std::map<std::string, std::string>& kv) {
        int cabinetId = toInt(kv, "cabinetId");
        int channelId = toInt(kv, "channelId");
        int newItemId = toInt(kv, "newItemId");

        Cabinet* cab = findCabinet(cabinetId);
        if (!cab) return;
        Channel* ch = findChannel(*cab, channelId);
        if (!ch) return;

        auto it = itemLibrary_.find(newItemId);
        if (it == itemLibrary_.end()) return;

        // 类型必须一致，不一致就忽略该条日志（避免把系统弄坏）
        const Item& item = it->second;
        if ((item.type == COLD && ch->type != COLD) || (item.type == NORMAL && ch->type != NORMAL)) return;

        ch->itemId = newItemId;
        ch->count = 0;
    }

    static int toInt(const std::map<std::string, std::string>& kv, const std::string& key) {
        auto it = kv.find(key);
        if (it == kv.end()) return 0;
        try { return std::stoi(it->second); } catch (...) { return 0; }
    }

    static double toDouble(const std::map<std::string, std::string>& kv, const std::string& key) {
        auto it = kv.find(key);
        if (it == kv.end()) return 0.0;
        try { return std::stod(it->second); } catch (...) { return 0.0; }
    }

    // ------------------ 状态机校验 ------------------
    StatusReport checkStatus(Cabinet& cab) const {
        StatusReport rep;
        rep.ok = true;
        rep.totalPower = 0.0;

        for (const auto& ch : cab.channels) {
            auto it = itemLibrary_.find(ch.itemId);
            if (it == itemLibrary_.end()) continue;
            const Item& item = it->second;

            if (ch.count < 0 || ch.count > ch.capacity) {
                rep.ok = false;
                rep.reason = "库存/容量非法：货道#" + std::to_string(ch.id);
                break;
            }

            if ((item.type == COLD && ch.type != COLD) || (item.type == NORMAL && ch.type != NORMAL)) {
                rep.ok = false;
                rep.reason = "类型不匹配：货道#" + std::to_string(ch.id) + " 绑定商品#" + std::to_string(item.id);
                break;
            }

            rep.totalPower += item.power * static_cast<double>(ch.count);
        }

        if (rep.ok && rep.totalPower > cab.maxPower) {
            rep.ok = false;
            std::ostringstream oss;
            oss << "功率超上限：当前总功率" << rep.totalPower << "W > 上限" << cab.maxPower << "W";
            rep.reason = oss.str();
        }

        cab.status = rep.ok ? STATUS_NORMAL : STATUS_PENDING;
        return rep;
    }

    static bool isPowerOverReason(const std::string& reason) {
        return reason.find("功率超上限") != std::string::npos;
    }

    // ------------------ 自动回退：超功率 -> 回退后进补货 ------------------
    AutoFixReport checkAndAutoFix(Cabinet& cab) {
        AutoFixReport out;
        out.finalStatus = checkStatus(cab);
        if (out.finalStatus.ok) {
            out.fixed = false;
            out.nowOk = true;
            return out;
        }

        bool did = false;
        std::ostringstream msg;
        msg << "检测到不合规，自动处理：原因=" << out.finalStatus.reason << "。";

        // 1) 功率超标：优先回退“后进货物”（LIFO）
        while (!out.finalStatus.ok && isPowerOverReason(out.finalStatus.reason)) {
            auto& stk = restockStacks_[cab.id];
            if (stk.empty()) break;

            RestockRecord rec = stk.back();
            stk.pop_back();

            Channel* ch = findChannel(cab, rec.channelId);
            if (!ch) continue;

            int removeCnt = std::min(rec.added, ch->count);
            if (removeCnt <= 0) continue;

            ch->count -= removeCnt;
            did = true;

            // ✅ 写一条“补货回退”日志：保证重启回放一致
            if (repo_ && !isReplaying_) {
                std::ostringstream oss;
                oss << "cabinetId=" << cab.id
                    << " channelId=" << rec.channelId
                    << " delta=" << (-removeCnt)
                    << " reason=power_over_limit";
                repo_->logOperation("补货回退", oss.str());
            }

            msg << " 回退货道#" << rec.channelId << " 数量=" << removeCnt << "；";
            out.finalStatus = checkStatus(cab);
        }

        // 2) 兜底：仍超功率且没有可回退记录 -> 清理最耗功率冷链库存
        if (!out.finalStatus.ok && isPowerOverReason(out.finalStatus.reason)) {
            did = true;
            msg << "（没有可回退的补货记录，执行兜底清理冷链库存）";

            struct P { double p; int chId; };
            std::vector<P> coldChs;
            for (const auto& ch : cab.channels) {
                auto it = itemLibrary_.find(ch.itemId);
                if (it == itemLibrary_.end()) continue;
                const Item& item = it->second;
                if (item.type == COLD && ch.count > 0) coldChs.push_back(P{item.power, ch.id});
            }
            std::sort(coldChs.begin(), coldChs.end(), [](const P& a, const P& b){ return a.p > b.p; });

            for (const auto& p : coldChs) {
                if (out.finalStatus.ok) break;
                Channel* ch = findChannel(cab, p.chId);
                if (!ch) continue;
                if (ch->count > 0) {
                    int removed = ch->count;
                    msg << " 清空货道#" << ch->id << "（" << removed << "件）";

                    ch->count = 0;

                    if (repo_ && !isReplaying_) {
                        std::ostringstream oss;
                        oss << "cabinetId=" << cab.id
                            << " channelId=" << ch->id
                            << " delta=" << (-removed)
                            << " reason=power_over_limit_fallback";
                        repo_->logOperation("补货回退", oss.str());
                    }

                    out.finalStatus = checkStatus(cab);
                }
            }
        }

        out.fixed = did;
        out.nowOk = out.finalStatus.ok;
        out.message = msg.str();
        return out;
    }

    // ------------------ 计价：买二赠一 + 晚8点8折 + 人脸随机立减 ------------------
    PriceBreakdown calculatePrice(int itemId, int qty, PaymentType payType) {
        PriceBreakdown pb;
        pb.qty = qty;

        auto it = itemLibrary_.find(itemId);
        if (it == itemLibrary_.end()) return pb;

        const Item& item = it->second;

        // 买二赠一：本次购买每满3件赠1件（赠送数量=qty/3）
        bool enableBuy2Get1 = (std::find(promoBuy2Get1Items_.begin(), promoBuy2Get1Items_.end(), itemId) != promoBuy2Get1Items_.end());
        pb.freeQty = enableBuy2Get1 ? (qty / 3) : 0;
        pb.chargedQty = qty - pb.freeQty;

        pb.base = item.price * pb.chargedQty;

        // 晚8点后 8 折：相当于 20% off
        if (isAfter20()) pb.offNight = pb.base * 0.20;

        double afterNight = pb.base - pb.offNight;

        // 人脸随机立减：避免“截断偏置”，并避免频繁免单（至少付0.01）
        if (payType == PAY_FACE) pb.offFace = randomDiscount(afterNight);

        pb.finalPay = round2(std::max(0.0, afterNight - pb.offFace));
        pb.base = round2(pb.base);
        pb.offNight = round2(pb.offNight);
        pb.offFace = round2(pb.offFace);
        return pb;
    }

    bool isAfter20() const {
        std::time_t now = std::time(nullptr);
        std::tm* ltm = std::localtime(&now);
        return (ltm->tm_hour >= 20);
    }

    double randomDiscount(double upper) {
        if (upper <= 0.0) return 0.0;

        const double minD = 0.10;
        double maxD = std::min(5.0, upper);

        if (maxD < minD) return round2(std::max(0.0, upper));

        std::uniform_real_distribution<double> dist(minD, maxD);
        double d = dist(rng_);

        // 至少支付 0.01 元（避免频繁免单）
        if (upper > 0.01) d = std::min(d, upper - 0.01);

        if (d < 0.0) d = 0.0;
        return round2(d);
    }

    static double round2(double v) {
        return std::round(v * 100.0) / 100.0;
    }

    // ------------------ 智能推荐：最近有货货柜 ------------------
    Suggestion findNearestCabinetWithStock(int currentCabinetId, int itemId) const {
        Suggestion sug;
        const Cabinet* cur = nullptr;
        for (const auto& c : cabinets_) if (c.id == currentCabinetId) { cur = &c; break; }
        if (!cur) return sug;

        double minDst = 1e100;
        int targetId = -1;

        for (const auto& c : cabinets_) {
            if (c.id == currentCabinetId) continue;
            if (c.status != STATUS_NORMAL) continue;

            for (const auto& ch : c.channels) {
                if (ch.itemId == itemId && ch.count > 0) {
                    double dst = std::sqrt((c.x - cur->x) * (c.x - cur->x) + (c.y - cur->y) * (c.y - cur->y));
                    if (dst < minDst) { minDst = dst; targetId = c.id; }
                    break;
                }
            }
        }

        if (targetId != -1) { sug.ok = true; sug.cabinetId = targetId; sug.dist = minDst; }
        return sug;
    }

    // ------------------ 统计：内部公共实现 ------------------
    std::pair<std::time_t, std::time_t> parseRange(const std::string& start, const std::string& end) const {
        std::time_t s = 0, e = 0;
        if (repo_) {
            if (!start.empty()) FileRepository::parseTime(start, s);
            if (!end.empty()) FileRepository::parseTime(end, e);
        }
        // e==0 表示无上限
        return {s, e};
    }

    static bool inRange(std::time_t t, std::time_t s, std::time_t e) {
        if (s != 0 && t < s) return false;
        if (e != 0 && t > e) return false;
        return true;
    }

    StatResult queryStat(const std::string& key, const std::string& val,
                         const std::string& start, const std::string& end) const {
        StatResult r;
        if (!repo_) { r.ok = false; return r; }
        auto logs = repo_->readAllLogEntries();
        auto range = parseRange(start, end);
        for (const auto& e : logs) {
            if (e.tag != "购买") continue;
            if (!inRange(e.ts, range.first, range.second)) continue;
            auto kv = parseKV(e.message);

            auto it = kv.find(key);
            if (it == kv.end()) continue;
            if (it->second != val) continue;

            addPurchaseToStat(kv, r);
        }
        return r;
    }

    static void addPurchaseToStat(const std::map<std::string, std::string>& kv, StatResult& r) {
        // 以日志中记录的 final/unitCost/qty 为准，保证历史统计不受后续改价影响
        int qty = 0;
        double finalPay = 0.0;
        double unitCost = 0.0;

        try { qty = std::stoi(kv.at("qty")); } catch (...) { qty = 0; }
        try { finalPay = std::stod(kv.at("final")); } catch (...) { finalPay = 0.0; }
        try { unitCost = std::stod(kv.at("unitCost")); } catch (...) { unitCost = 0.0; }

        r.soldQty += qty;                         // 出货数量（含赠送）
        r.revenue += finalPay;                    // 销售额（实付）
        r.profit += (finalPay - unitCost * qty);  // 盈利（实付 - 成本*出货数量）
    }

    // ------------------ 查找 ------------------
    Cabinet* findCabinet(int cabinetId) {
        for (auto& c : cabinets_) if (c.id == cabinetId) return &c;
        return nullptr;
    }

    Channel* findChannel(Cabinet& cab, int channelId) {
        for (auto& ch : cab.channels) if (ch.id == channelId) return &ch;
        return nullptr;
    }

    Channel* findFirstChannelWithItem(Cabinet& cab, int itemId) {
        for (auto& ch : cab.channels) if (ch.itemId == itemId) return &ch;
        return nullptr;
    }

    Channel* findFirstChannelWithItem(const Cabinet& cab, int itemId) const {
        for (const auto& ch : cab.channels) if (ch.itemId == itemId) return const_cast<Channel*>(&ch);
        return nullptr;
    }
};

#endif
