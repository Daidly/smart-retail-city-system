#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <iomanip>
#include <cmath>
#include <algorithm>

#include "Service.h"

static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}
template<typename T>
static bool safeInput(T& out) {
    if (!(std::cin >> out)) { clearInput(); return false; }
    return true;
}

static void showUserMenu() {
    std::cout << "\n===============================\n";
    std::cout << "   智慧零售城市运营系统（用户端）\n";
    std::cout << "===============================\n";
    std::cout << "1. 进入购物（选择货柜）\n";
    std::cout << "2. 进入后台（管理员）\n";
    std::cout << "3. 退出系统\n";
    std::cout << ">> 请输入选项：";
}

static void showAdminMenu() {
    std::cout << "\n===============================\n";
    std::cout << "   城市运营管理后台（管理员）\n";
    std::cout << "===============================\n";
    std::cout << "1. 调整库存（补货/减货）\n";
    std::cout << "2. 修改绑定（更换某货道卖什么商品）\n";
    std::cout << "3. 重新读取商品配置（改了 items_config.txt 后点这里生效）\n";
    std::cout << "4. 查看功率与状态（总功率/剩余功率/待调整原因）\n";
    std::cout << "5. 查询统计（销售额/盈利）\n";
    std::cout << "6. 撤销上一条后台操作（Undo，仅本次运行有效）\n";
    std::cout << "7. 退出后台\n";
    std::cout << ">> 请输入选项：";
}

static void printCabinetList(const RetailService& service) {
    std::cout << "\n--- 货柜列表 ---\n";
    for (const auto& c : service.getCabinets()) {
        std::cout << "货柜#" << c.id
                  << " 坐标(" << (int)std::round(c.x) << "," << (int)std::round(c.y) << ")"
                  << " 功率上限=" << (int)std::round(c.maxPower) << "W"
                  << " 状态=" << (c.status == STATUS_NORMAL ? "正常" : "待调整")
                  << "\n";
    }
}

static void printItemPanel(const RetailService& service, int cabinetId) {
    const auto& libs = service.getLibrary();
    const auto& cabs = service.getCabinets();

    auto it = std::find_if(cabs.begin(), cabs.end(), [&](const Cabinet& c) { return c.id == cabinetId; });
    if (it == cabs.end()) return;

    std::cout << "\n+------+----------+------------------+----------+--------+------+\n";
    std::cout << "| 货道 | 商品编号 | 商品名称         | 单价(元) | 库存   | 类型 |\n";
    std::cout << "+------+----------+------------------+----------+--------+------+\n";

    for (const auto& ch : it->channels) {
        auto f = libs.find(ch.itemId);
        if (f == libs.end()) continue;
        const Item& item = f->second;

        std::cout << "| " << std::setw(4) << ch.id
                  << " | " << std::setw(8) << item.id
                  << " | " << std::setw(16) << item.name
                  << " | " << std::setw(8) << std::fixed << std::setprecision(2) << item.price
                  << " | " << std::setw(2) << ch.count << "/" << std::setw(2) << ch.capacity
                  << " | " << std::setw(4) << (item.type == COLD ? "冷链" : "常温")
                  << " |\n";
    }
    std::cout << "+------+----------+------------------+----------+--------+------+\n";
}

int main() {
    FileRepository repo("items_config.txt", "operation_log.txt");
    RetailService service(&repo);

    bool running = true;
    bool isAdmin = false;

    while (running) {
        if (!isAdmin) {
            showUserMenu();
            int choice;
            if (!safeInput(choice)) continue;

            if (choice == 1) {
                printCabinetList(service);

                int cabinetId;
                std::cout << ">> 请输入要进入的货柜编号（cabinetId）：";
                if (!safeInput(cabinetId)) continue;

                bool inCab = true;
                while (inCab) {
                    printItemPanel(service, cabinetId);

                    std::cout << "\n--- 当前货柜编号（cabinetId）：#" << cabinetId << " ---\n";
                    std::cout << "1. 购买商品\n";
                    std::cout << "2. 切换货柜\n";
                    std::cout << ">> 请选择操作：";
                    int sub;
                    if (!safeInput(sub)) continue;

                    if (sub == 1) {
                        int itemId, qty;
                        std::cout << ">> 请输入商品编号（itemId）：";
                        if (!safeInput(itemId)) continue;
                        std::cout << ">> 请输入购买数量（qty）：";
                        if (!safeInput(qty)) continue;

                        int pay;
                        std::cout << ">> 支付方式：1现金 / 2人脸：";
                        if (!safeInput(pay)) continue;

                        PaymentType payType = (pay == 2) ? PAY_FACE : PAY_CASH;
                        double cashIn = 0.0;
                        if (payType == PAY_CASH) {
                            std::cout << ">> 请输入投币金额（cashIn）：";
                            if (!safeInput(cashIn)) continue;
                        }

                        auto res = service.purchase(cabinetId, itemId, qty, payType, cashIn);
                        std::cout << ">>> " << res.msg << "\n";

                        if (res.ok) {
                            std::cout << ">>> 出货数量=" << res.price.qty
                                      << "，买二赠一赠送=" << res.price.freeQty
                                      << "，计费数量=" << res.price.chargedQty << "\n";
                            std::cout << ">>> 费用明细：原价=" << res.price.base
                                      << " 夜间优惠=" << res.price.offNight
                                      << " 人脸立减=" << res.price.offFace
                                      << " 实付=" << res.price.finalPay << "\n";
                            if (payType == PAY_CASH) {
                                std::cout << ">>> 找零=" << std::fixed << std::setprecision(2) << res.change << " 元\n";
                            }
                        } else if (res.suggestion.ok) {
                            std::cout << ">>> 智能提示：最近有货货柜编号（cabinetId）=#" << res.suggestion.cabinetId
                                      << "，距离约 " << (int)std::round(res.suggestion.dist) << " 米\n";
                        }
                    } else {
                        inCab = false;
                    }
                }

            } else if (choice == 2) {
                std::string pwd;
                std::cout << ">> 请输入管理员密码：";
                std::cin >> pwd;
                if (pwd == "admin") { isAdmin = true; std::cout << ">>> 登录成功。\n"; }
                else { std::cout << ">>> 密码错误。\n"; }

            } else if (choice == 3) {
                running = false;
            } else {
                std::cout << ">>> 无效选项。\n";
            }

        } else {
            showAdminMenu();
            int cmd;
            if (!safeInput(cmd)) continue;

            if (cmd == 7) {
                isAdmin = false;
                std::cout << ">>> 已退出后台。\n";
                continue;
            }

            if (cmd == 1) {
                std::cout << "\n--- 调整库存（补货/减货）说明 ---\n";
                std::cout << "输入：货柜编号(cabinetId)、货道编号(channelId)、变化量(delta)\n";
                std::cout << "delta>0 表示补货，delta<0 表示减货。\n";
                std::cout << "如果补货导致功率超上限，系统会自动撤回“最后补进来的货”（后进先出）。\n\n";

                int cabinetId, channelId, delta;
                std::cout << ">> 货柜编号(cabinetId)："; if (!safeInput(cabinetId)) continue;
                std::cout << ">> 货道编号(channelId)："; if (!safeInput(channelId)) continue;
                std::cout << ">> 变化量(delta)："; if (!safeInput(delta)) continue;

                auto r = service.adminRestock(cabinetId, channelId, delta);
                std::cout << (r.nowOk ? ">>> 调整完成\n" : ">>> 调整失败/仍不合规\n");
                if (!r.message.empty()) std::cout << ">>> " << r.message << "\n";
                if (!r.finalStatus.ok) std::cout << ">>> 待调整原因：" << r.finalStatus.reason << "\n";
            }
            else if (cmd == 2) {
                std::cout << "\n--- 修改绑定（更换某货道卖什么商品）---\n";
                std::cout << "解释：货道是固定格子，但卖什么商品可以调整。\n";
                std::cout << "规则：冷链商品只能放冷链货道，常温商品只能放常温货道。\n";
                std::cout << "注意：修改绑定后该货道库存会清零（防止混货），需要你再补货。\n\n";

                int cabinetId, channelId, newItemId;
                std::cout << ">> 货柜编号(cabinetId)："; if (!safeInput(cabinetId)) continue;
                std::cout << ">> 货道编号(channelId)："; if (!safeInput(channelId)) continue;
                std::cout << ">> 新商品编号(newItemId)："; if (!safeInput(newItemId)) continue;

                auto r = service.adminRebind(cabinetId, channelId, newItemId);
                std::cout << (r.nowOk ? ">>> 修改完成\n" : ">>> 修改失败/仍不合规\n");
                if (!r.message.empty()) std::cout << ">>> " << r.message << "\n";
                if (!r.finalStatus.ok) std::cout << ">>> 待调整原因：" << r.finalStatus.reason << "\n";
            }
            else if (cmd == 3) {
                std::cout << "\n--- 重新读取商品配置 ---\n";
                std::cout << "如果你刚刚改了 items_config.txt（加新品/改价格），点这里让系统立刻生效，不用重启。\n\n";
                bool ok = service.reloadItems();
                std::cout << (ok ? ">>> 重新读取成功\n" : ">>> 重新读取失败\n");
            }
            else if (cmd == 4) {
                std::cout << "\n--- 查看功率与状态 ---\n";
                int cabinetId;
                std::cout << ">> 货柜编号(cabinetId)："; if (!safeInput(cabinetId)) continue;

                auto pi = service.queryPowerInfo(cabinetId);
                if (!pi.ok) { std::cout << ">>> 查询失败：货柜不存在\n"; continue; }

                std::cout << ">>> 货柜#" << pi.cabinetId
                          << " 状态=" << (pi.status == STATUS_NORMAL ? "正常" : "待调整") << "\n";
                std::cout << ">>> 总功率=" << pi.totalPower << "W"
                          << " 上限=" << pi.maxPower << "W"
                          << " 剩余=" << pi.remaining << "W\n";
                if (pi.status == STATUS_PENDING) std::cout << ">>> 待调整原因：" << pi.pendingReason << "\n";

                std::cout << ">>> 各货道功率明细：\n";
                for (const auto& s : pi.lines) std::cout << " - " << s << "\n";
            }
            else if (cmd == 5) {
                std::cout << "\n--- 查询统计（销售额/盈利）---\n";
                std::cout << "支持：按货柜/货道/商品/时间段查询。\n";
                std::cout << "时间格式：YYYY-MM-DD HH:MM:SS（不填表示不限制）\n\n";

                int type;
                std::cout << "1. 按货柜编号查询\n";
                std::cout << "2. 按货道编号查询（需要货柜编号+货道编号）\n";
                std::cout << "3. 按商品编号查询\n";
                std::cout << "4. 仅按时间段汇总\n";
                std::cout << ">> 选择查询类型：";
                if (!safeInput(type)) continue;

                std::string start, end;
                std::cout << ">> 起始时间(start，直接输入 0 表示不限制)：";
                std::cin >> start;
                if (start == "0") start.clear();
                std::cout << ">> 结束时间(end，直接输入 0 表示不限制)：";
                std::cin >> end;
                if (end == "0") end.clear();

                StatResult r;
                if (type == 1) {
                    int cabinetId;
                    std::cout << ">> 货柜编号(cabinetId)："; if (!safeInput(cabinetId)) continue;
                    r = service.queryByCabinet(cabinetId, start, end);
                } else if (type == 2) {
                    int cabinetId, channelId;
                    std::cout << ">> 货柜编号(cabinetId)："; if (!safeInput(cabinetId)) continue;
                    std::cout << ">> 货道编号(channelId)："; if (!safeInput(channelId)) continue;
                    r = service.queryByChannel(cabinetId, channelId, start, end);
                } else if (type == 3) {
                    int itemId;
                    std::cout << ">> 商品编号(itemId)："; if (!safeInput(itemId)) continue;
                    r = service.queryByItem(itemId, start, end);
                } else if (type == 4) {
                    r = service.queryByTimeRange(start, end);
                } else {
                    std::cout << ">>> 无效选项\n";
                    continue;
                }

                std::cout << ">>> 统计结果：销售额(实付)=" << std::fixed << std::setprecision(2) << r.revenue
                          << " 元，盈利=" << r.profit
                          << " 元，出货数量=" << r.soldQty << "\n";
            }
            else if (cmd == 6) {
                std::string msg;
                bool ok = service.adminUndoLast(msg);
                std::cout << (ok ? ">>> 撤销成功：" : ">>> 撤销失败：") << msg << "\n";
            }
            else {
                std::cout << ">>> 无效选项。\n";
            }
        }
    }

    std::cout << ">>> 系统已退出。\n";
    return 0;
}