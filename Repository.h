#ifndef REPOSITORY_H
#define REPOSITORY_H

#include "Entities.h"
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <string>

struct LogEntry {
    std::time_t ts = 0;        // 时间戳（本地时间解析）
    std::string tsText;        // 原始时间字符串
    std::string tag;           // 标签：系统/购买/补货/改绑定/自动回退/撤销/管理员...
    std::string message;       // key=value key=value ...
};

// 小工具：解析形如 "a=1 b=2 c=hello" 的键值对
inline std::map<std::string, std::string> parseKV(const std::string& msg) {
    std::map<std::string, std::string> kv;
    std::istringstream iss(msg);
    std::string token;
    while (iss >> token) {
        auto pos = token.find('=');
        if (pos == std::string::npos) continue;
        std::string k = token.substr(0, pos);
        std::string v = token.substr(pos + 1);
        kv[k] = v;
    }
    return kv;
}

class FileRepository {
private:
    std::string itemConfigPath_;
    std::string logPath_;

public:
    FileRepository(std::string itemPath, std::string logPath)
        : itemConfigPath_(std::move(itemPath)), logPath_(std::move(logPath)) {}

    // items_config.txt 格式：
    // ID 名称 成本 单价 功率 类型(0常温/1冷链)
    std::map<int, Item> loadItems() const {
        std::map<int, Item> items;
        std::ifstream file(itemConfigPath_);
        if (!file.is_open()) {
            std::cerr << "错误：无法打开商品配置文件 " << itemConfigPath_ << "\n";
            return items;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            if (!line.empty() && line[0] == '#') continue;

            std::stringstream ss(line);
            Item item;
            int typeInt = 0;

            if (ss >> item.id >> item.name >> item.cost >> item.price >> item.power >> typeInt) {
                item.type = static_cast<StorageType>(typeInt);

                // 常温商品功率必须为0（保护）
                if (item.type == NORMAL) item.power = 0.0;

                items[item.id] = item;
            }
        }
        return items;
    }

    static std::string nowTimeStr() {
        std::time_t now = std::time(nullptr);
        std::tm* ltm = std::localtime(&now);
        std::ostringstream oss;
        oss << std::put_time(ltm, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    // 写日志（统一格式）
    void logOperation(const std::string& tag, const std::string& message) const {
        std::ofstream file(logPath_, std::ios::app);
        if (!file.is_open()) return;
        file << "[" << nowTimeStr() << "] "
             << "[" << tag << "] "
             << message << "\n";
    }

    // 解析时间字符串为 time_t（本地时间）
    static bool parseTime(const std::string& ts, std::time_t& out) {
        std::tm tm{};
        std::istringstream iss(ts);
        iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
        if (iss.fail()) return false;
        out = std::mktime(&tm);
        return true;
    }

    // 读日志为结构化 LogEntry（用于回放和统计）
    std::vector<LogEntry> readAllLogEntries() const {
        std::vector<LogEntry> entries;
        std::ifstream in(logPath_);
        if (!in.is_open()) return entries;

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            if (!line.empty() && line[0] == '#') continue;

            // 期望格式：[time] [tag] message
            // 简单健壮解析：找前两个 [] 块
            auto a1 = line.find('[');
            auto b1 = line.find(']');
            if (a1 == std::string::npos || b1 == std::string::npos || b1 <= a1) continue;

            auto a2 = line.find('[', b1 + 1);
            auto b2 = line.find(']', b1 + 1);
            if (a2 == std::string::npos || b2 == std::string::npos || b2 <= a2) continue;

            LogEntry e;
            e.tsText = line.substr(a1 + 1, b1 - a1 - 1);
            e.tag = line.substr(a2 + 1, b2 - a2 - 1);

            std::string msg;
            if (b2 + 1 < line.size()) msg = line.substr(b2 + 1);
            // trim leading spaces
            while (!msg.empty() && (msg[0] == ' ' || msg[0] == '\t')) msg.erase(msg.begin());
            e.message = msg;

            std::time_t t{};
            if (parseTime(e.tsText, t)) e.ts = t;
            else e.ts = 0;

            entries.push_back(e);
        }
        return entries;
    }
};

#endif
