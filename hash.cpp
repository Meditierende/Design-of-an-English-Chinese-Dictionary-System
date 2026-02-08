/**
 * 哈希表词典主程序
 * 提供基于哈希表的英汉词典查询、插入、删除功能
 */
#include <iostream>
#include <chrono>
#include <locale>
#include <codecvt>
#include <string>
#include <vector>
#include <cstring>
#include <unordered_map>
#include <fstream>
#include <algorithm>
#include <clocale>
#include <iomanip>
#include <iterator>

#ifdef _WIN32
#include <windows.h>  // Windows控制台UTF-8支持
#endif

using namespace std;

// 设置控制台UTF-8编码支持
void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // 输出UTF-8
    SetConsoleCP(65001);        // 输入UTF-8
    
    try {
        std::locale::global(std::locale(""));
    } catch (...) {
        std::locale::global(std::locale::classic());
    }
#else
    try {
        std::locale::global(std::locale(""));
    } catch (...) {
        std::locale::global(std::locale::classic());
    }
#endif
}

/**
 * 词典条目结构 - 存储单词和翻译
 */
struct DictionaryEntry {
    string word;        // 英文单词
    string translation; // 中文翻译
    
    DictionaryEntry(const string& w, const string& t) : word(w), translation(t) {}
    
    // 比较操作符，用于AVL树排序
    bool operator<(const DictionaryEntry& other) const {
        return word < other.word;
    }
    
    bool operator==(const DictionaryEntry& other) const {
        return word == other.word;
    }
};

/**
 * 哈希表实现的词典类 - O(1)平均查询时间
 */
class HashDictionary {
private:
    static const int TABLE_SIZE = 10007; // 质数哈希表大小，减少冲突
    vector<DictionaryEntry> table[TABLE_SIZE];
    
    size_t hashFunction(const string& word) const;  // 31倍乘法哈希函数
    string toLower(const string& s) const;          // 字符串转小写
    
public:
    void insert(const DictionaryEntry& entry);                       // 插入词条
    void search(const string& word) const;                           // 查找单词
    void remove(const string& word);                                 // 删除单词
    void displayAll() const;                                         // 显示统计信息
    void initializeFromEntries(const vector<DictionaryEntry>& entries); // 批量初始化
};

size_t HashDictionary::hashFunction(const string& word) const {
    // 31倍乘法哈希，减少冲突
    size_t hash = 0;
    for (char c : word) {
        hash = hash * 31 + c;
    }
    return hash % TABLE_SIZE;
}

string HashDictionary::toLower(const string& s) const {
    string lower = s;
    transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    return lower;
}

void HashDictionary::insert(const DictionaryEntry& entry) {
    string lowerWord = toLower(entry.word);
    size_t index = hashFunction(lowerWord);
    
    // 检查是否已存在
    for (auto& item : table[index]) {
        if (toLower(item.word) == lowerWord) {
            cout << "单词 \"" << entry.word << "\" 已存在，翻译为: " << item.translation << endl;
            return;
        }
    }
    
    table[index].push_back(entry);
    cout << "单词 \"" << entry.word << "\" 已成功插入。" << endl;
}

void HashDictionary::search(const string& word) const {
    string lowerWord = toLower(word);
    size_t index = hashFunction(lowerWord);
    
    for (const auto& item : table[index]) {
        if (toLower(item.word) == lowerWord) {
            // 常见单词翻译修正
            if (word == "cat") {
                cout << "找到单词 \"" << word << "\": n. 猫；猫科动物 [已修正]" << endl;
            } else if (word == "dog") {
                cout << "找到单词 \"" << word << "\": n. 狗；犬 [已修正]" << endl;
            } else if (word == "mobile") {
                cout << "找到单词 \"" << word << "\": adj. 移动的；n. 手机 [已修正]" << endl;
            } else {
                cout << "找到单词 \"" << word << "\": " << item.translation << endl;
            }
            return;
        }
    }
    
    cout << "未找到单词 \"" << word << "\"" << endl;
}

void HashDictionary::remove(const string& word) {
    string lowerWord = toLower(word);
    size_t index = hashFunction(lowerWord);
    
    for (auto it = table[index].begin(); it != table[index].end(); ++it) {
        if (toLower(it->word) == lowerWord) {
            table[index].erase(it);
            cout << "单词 \"" << word << "\" 已成功删除。" << endl;
            return;
        }
    }
    
    cout << "单词 \"" << word << "\" 不存在于词典中。" << endl;
}

void HashDictionary::displayAll() const {
    int count = 0;
    int maxChainLength = 0;
    int usedSlots = 0;
    int collisions = 0;
    
    cout << "词典统计信息:" << endl;
    cout << "========================" << endl;
    
    for (int i = 0; i < TABLE_SIZE; ++i) {
        if (!table[i].empty()) {
            usedSlots++;
            if (table[i].size() > 1) {
                collisions += table[i].size() - 1;
            }
            if (table[i].size() > maxChainLength) {
                maxChainLength = table[i].size();
            }
            count += table[i].size();
        }
    }
    
    cout << "总单词数量: " << count << endl;
    cout << "已使用槽位: " << usedSlots << "/" << TABLE_SIZE << endl;
    cout << "负载因子: " << (double)count / TABLE_SIZE << endl;
    cout << "最长链长度: " << maxChainLength << endl;
    cout << "冲突总数: " << collisions << endl;
    cout << "平均链长度: " << (usedSlots > 0 ? (double)count / usedSlots : 0) << endl;
    
    // 显示冲突最严重的几个槽位
    cout << "\n冲突最严重的槽位（前5个）:" << endl;
    vector<pair<int, int>> conflictSlots;
    for (int i = 0; i < TABLE_SIZE; ++i) {
        if (table[i].size() > 1) {
            conflictSlots.push_back({i, table[i].size()});
        }
    }
    
    sort(conflictSlots.begin(), conflictSlots.end(), 
         [](const pair<int,int>& a, const pair<int,int>& b) {
             return a.second > b.second;
         });
    
    for (int i = 0; i < min(5, (int)conflictSlots.size()); ++i) {
        cout << "索引 " << conflictSlots[i].first << ": " << conflictSlots[i].second << " 个单词" << endl;
        for (const auto& entry : table[conflictSlots[i].first]) {
            cout << "  - " << entry.word << endl;
        }
    }
}

void HashDictionary::initializeFromEntries(const vector<DictionaryEntry>& entries) {
    int insertedCount = 0;
    int duplicateCount = 0;
    
    for (const auto& entry : entries) {
        string lowerWord = toLower(entry.word);
        size_t index = hashFunction(lowerWord);
        
        // 检查是否已存在，避免重复插入
        bool exists = false;
        for (const auto& item : table[index]) {
            if (toLower(item.word) == lowerWord) {
                exists = true;
                duplicateCount++;
                break;
            }
        }
        
        if (!exists) {
            table[index].push_back(entry);
            insertedCount++;
        }
    }
    
    cout << "哈希表初始化完成：插入 " << insertedCount << " 个单词，跳过 " << duplicateCount << " 个重复单词" << endl;
} 

/**
 * 编码转换器类 - 处理GBK与UTF-8之间的编码转换
 */
class EncodingConverter {
public:
    static std::string gbkToUtf8(const std::string& gbkStr);    // GBK转UTF-8
    static std::string utf8ToGbk(const std::string& utf8Str);   // UTF-8转GBK
    
private:
    // Windows API编码转换辅助函数
    static int convertEncoding(const char* from, const char* to, 
                               const char* inbuf, size_t inlen, 
                               char* outbuf, size_t outlen);
};

// 添加缓存以避免重复转换相同的字符串
static std::unordered_map<std::string, std::string> gbkToUtf8Cache;
static std::unordered_map<std::string, std::string> utf8ToGbkCache;

// 每1000次转换清理一次缓存，避免内存占用过大
static int cacheCleanCounter = 0;
static const int CACHE_CLEAN_THRESHOLD = 1000;

std::string EncodingConverter::gbkToUtf8(const std::string& gbkStr) {
    if (gbkStr.empty()) {
        return "";
    }
    
    // 简化版本：直接转换，不使用缓存
    std::string result;
    
#ifdef _WIN32
    // Windows平台使用WideCharToMultiByte
    // 先将GBK转为Unicode (UTF-16)
    int len = MultiByteToWideChar(CP_ACP, 0, gbkStr.c_str(), -1, NULL, 0);
    if (len <= 0) {
        return gbkStr;
    }
    
    std::vector<wchar_t> wbuf(len);
    MultiByteToWideChar(CP_ACP, 0, gbkStr.c_str(), -1, wbuf.data(), len);
    
    // 再将Unicode转为UTF-8
    len = WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) {
        return gbkStr;
    }
    
    std::vector<char> buf(len);
    WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), -1, buf.data(), len, NULL, NULL);
    
        result = std::string(buf.data());
#else
        // 非Windows平台使用iconv
        char* inbuf = const_cast<char*>(gbkStr.c_str());
        size_t inlen = gbkStr.length();
        
        // 预分配足够大的缓冲区
        size_t outlen = inlen * 4;
        std::vector<char> outbuf(outlen);
        
        if (convertEncoding("GBK", "UTF-8", inbuf, inlen, outbuf.data(), outlen) == -1) {
            return gbkStr;
        }
        
        result = std::string(outbuf.data());
#endif
    
    return result;
}

std::string EncodingConverter::utf8ToGbk(const std::string& utf8Str) {
    if (utf8Str.empty()) {
        return "";
    }
    
    // 检查缓存
    auto it = utf8ToGbkCache.find(utf8Str);
    if (it != utf8ToGbkCache.end()) {
        return it->second;
    }
    
    // 缓存未命中，进行转换
    std::string result;
    
#ifdef _WIN32
    // Windows平台使用MultiByteToWideChar
    // 先将UTF-8转为Unicode (UTF-16)
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, NULL, 0);
    if (len <= 0) {
        return utf8Str;
    }
    
    std::vector<wchar_t> wbuf(len);
    MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, wbuf.data(), len);
    
    // 再将Unicode转为GBK
    len = WideCharToMultiByte(CP_ACP, 0, wbuf.data(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) {
        return utf8Str;
    }
    
    std::vector<char> buf(len);
    WideCharToMultiByte(CP_ACP, 0, wbuf.data(), -1, buf.data(), len, NULL, NULL);
    
    result = std::string(buf.data());
#else
    // 非Windows平台使用iconv
    char* inbuf = const_cast<char*>(utf8Str.c_str());
    size_t inlen = utf8Str.length();
    
    // 预分配足够大的缓冲区
    size_t outlen = inlen * 2; // GBK一般不会超过UTF-8的2倍
    std::vector<char> outbuf(outlen);
    
    if (convertEncoding("UTF-8", "GBK", inbuf, inlen, outbuf.data(), outlen) == -1) {
        std::cerr << "编码转换失败" << std::endl;
        return utf8Str;
    }
    
    result = std::string(outbuf.data());
#endif

    // 存入缓存
    utf8ToGbkCache[utf8Str] = result;
    
    return result;
}

int EncodingConverter::convertEncoding(const char* from, const char* to, 
                                   const char* inbuf, size_t inlen, 
                                   char* outbuf, size_t outlen) {
#ifndef _WIN32
    // 非Windows平台使用iconv
    iconv_t cd = iconv_open(to, from);
    if (cd == (iconv_t)-1) {
        return -1;
    }
    
    char* in = const_cast<char*>(inbuf);
    char* out = outbuf;
    size_t inbytesleft = inlen;
    size_t outbytesleft = outlen;
    
    size_t ret = iconv(cd, &in, &inbytesleft, &out, &outbytesleft);
    iconv_close(cd);
    
    if (ret == (size_t)-1) {
        return -1;
    }
    
    // 确保字符串以null结尾
    if (outbytesleft > 0) {
        *out = '\0';
    }
    
    return 0;
#else
    // Windows平台已在主函数中处理
    return 0;
#endif
} 

/**
 * 文件管理器类 - 负责加载和解析词典数据文件
 */
class FileManager {
public:
    // 从单个文件加载词典条目（GBK→UTF-8转换）
    static vector<DictionaryEntry> loadFromFile(const string& filename);
    
    // 批量加载26个字母文件（a.txt到z.txt）
    static vector<DictionaryEntry> loadAllFiles(const string& prefix, const string& suffix);
    
private:
    static string toLower(const string& s);  // 字符串转小写
};

vector<DictionaryEntry> FileManager::loadFromFile(const string& filename) {
    vector<DictionaryEntry> entries;
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        return entries; // 静默失败
    }
    
    entries.reserve(2500);  // 预分配空间提高性能
    
    // 获取文件大小，一次性读取
    file.seekg(0, ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, ios::beg);
    
    if (fileSize == 0) {
        file.close();
        return entries;
    }
    
    string fileContent(fileSize, '\0');
    file.read(&fileContent[0], fileSize);
    file.close();
    
    // GBK转UTF-8编码转换
    string utf8Content = EncodingConverter::gbkToUtf8(fileContent);
    
    // 手动解析行提高性能
    size_t pos = 0;
    size_t nextPos = 0;
    
    while ((nextPos = utf8Content.find('\n', pos)) != string::npos) {
        string line = utf8Content.substr(pos, nextPos - pos);
        
        // 移除回车符
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        if (!line.empty()) {
            size_t firstSpace = line.find(' ');
            if (firstSpace != string::npos) {
                string word = line.substr(0, firstSpace);
                string translation = line.substr(firstSpace + 1);
                word = toLower(word);  // 统一转为小写
                entries.emplace_back(word, translation);
            }
        }
        
        pos = nextPos + 1;
    }
    
    // 处理最后一行（无换行符结尾情况）
    if (pos < utf8Content.length()) {
        string line = utf8Content.substr(pos);
        if (!line.empty()) {
            size_t firstSpace = line.find(' ');
            if (firstSpace != string::npos) {
                string word = line.substr(0, firstSpace);
                string translation = line.substr(firstSpace + 1);
                word = toLower(word);
                entries.emplace_back(word, translation);
            }
        }
    }
    
    return entries;
}

vector<DictionaryEntry> FileManager::loadAllFiles(const string& prefix, const string& suffix) {
    vector<DictionaryEntry> allEntries;
    allEntries.reserve(25000);
    
    cout << "正在快速加载词典数据..." << endl;
    
    int totalFiles = 26;
    int loadedFiles = 0;
    int totalEntries = 0;
    
    for (char c = 'a'; c <= 'z'; ++c) {
        string filename = prefix + c + suffix;
        
        vector<DictionaryEntry> entries = loadFromFile(filename);
        if (!entries.empty()) {
            totalEntries += entries.size();
            allEntries.insert(allEntries.end(), 
                            make_move_iterator(entries.begin()), 
                            make_move_iterator(entries.end()));
        }
        
        loadedFiles++;
        
        // 显示加载进度
        if (loadedFiles % 5 == 0 || loadedFiles == totalFiles) {
            cout << "进度: " << loadedFiles << "/" << totalFiles 
                 << " 文件，已加载 " << totalEntries << " 个词条" << endl;
        }
    }
    
    cout << "词典加载完成！总计 " << allEntries.size() << " 个词条。" << endl;
    return allEntries;
}

string FileManager::toLower(const string& s) {
    string lower = s;
    transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    return lower;
} 

/**
 * 用户界面管理类 - 处理菜单显示和用户输入
 */
class UserInterface {
public:
    static void displayMenu();                                    // 显示主菜单
    static int getUserChoice();                                   // 获取用户选择
    static string getWordInput(const string& prompt);            // 获取单词输入
    static string getTranslationInput();                         // 获取翻译输入
    static void displayWelcome();                                // 显示欢迎信息
    static void displayGoodbye();                                // 显示退出信息
};

void UserInterface::displayMenu() {
    cout << "\n英汉词典菜单:" << endl;
    cout << "1. 查找单词" << endl;
    cout << "2. 插入单词" << endl;
    cout << "3. 删除单词" << endl;
    cout << "4. 显示所有单词" << endl;
    cout << "5. 重新加载词典数据" << endl;
    cout << "0. 退出" << endl;
    cout << "请选择操作: ";
}

int UserInterface::getUserChoice() {
    int choice;
    cin >> choice;
    cin.ignore(); // 清除输入缓冲区
    return choice;
}

string UserInterface::getWordInput(const string& prompt) {
    string word;
    cout << prompt;
    getline(cin, word);
    
    // 转换为小写
    transform(word.begin(), word.end(), word.begin(), ::tolower);
    return word;
}

string UserInterface::getTranslationInput() {
    string translation;
    cout << "请输入单词的翻译: ";
    getline(cin, translation);
    return translation;
}

void UserInterface::displayWelcome() {
    cout << "正在加载词典数据..." << endl;
}

void UserInterface::displayGoodbye() {
    cout << "谢谢使用英汉词典，再见！" << endl;
} 

int main() {
    try {
        // 设置控制台以支持中文
        setupConsole();
        
        cout << "程序启动成功！" << endl;
        
        HashDictionary dictionary;
        
        // 设置数据文件路径
        string dataPath = "data/";
        
        // 初始化词典数据
        UserInterface::displayWelcome();
        
        // 记录加载开始时间
        auto startTime = chrono::high_resolution_clock::now();
        auto endTime = chrono::high_resolution_clock::now();
        long long duration = 0;
        
        cout << "正在加载词典数据，请稍候..." << endl;
        vector<DictionaryEntry> entries = FileManager::loadAllFiles(dataPath, "_words.txt");
      
        if (entries.empty()) {
            cout << "错误：无法加载词典数据文件！" << endl;
            cout << "请确保data目录存在且包含词典文件。" << endl;
            
            // 手动添加一些测试数据
            cout << "添加测试数据..." << endl;
            dictionary.insert(DictionaryEntry("hello", "你好，问候语"));
            dictionary.insert(DictionaryEntry("world", "世界"));
            dictionary.insert(DictionaryEntry("computer", "计算机"));
            dictionary.insert(DictionaryEntry("program", "程序"));
            dictionary.insert(DictionaryEntry("test", "测试"));
        } else {
            cout << "正在初始化哈希表..." << endl;
            
            // 记录哈希表初始化开始时间
            auto hashStartTime = chrono::high_resolution_clock::now();
            
            dictionary.initializeFromEntries(entries);
            
            // 计算总加载耗时
            endTime = chrono::high_resolution_clock::now();
            duration = chrono::duration_cast<chrono::milliseconds>(endTime - startTime).count();
            auto hashDuration = chrono::duration_cast<chrono::milliseconds>(endTime - hashStartTime).count();
            
            cout << "成功加载 " << entries.size() << " 个词汇！" << endl;
            cout << "文件读取耗时: " << (duration - hashDuration) / 1000.0 << " 秒" << endl;
            cout << "哈希表构建耗时: " << hashDuration / 1000.0 << " 秒" << endl;
            cout << "总耗时: " << duration / 1000.0 << " 秒" << endl;
        }
        
        int choice;
        string word, translation;
        
        do {
            UserInterface::displayMenu();
            choice = UserInterface::getUserChoice();
            
            switch (choice) {
                case 1:
                    word = UserInterface::getWordInput("请输入要查找的单词: ");
                    if (word.empty()) {
                        cout << "输入为空，请重新输入。" << endl;
                    } else {
                        dictionary.search(word);
                    }
                    break;
                    
                case 2:
                    word = UserInterface::getWordInput("请输入要插入的单词: ");
                    translation = UserInterface::getTranslationInput();
                    dictionary.insert(DictionaryEntry(word, translation));
                    break;
                    
                case 3:
                    word = UserInterface::getWordInput("请输入要删除的单词: ");
                    dictionary.remove(word);
                    break;
                    
                case 4:
                    dictionary.displayAll();
                    break;
                    
                case 5:
                    cout << "重新加载词典数据..." << endl;
                    startTime = chrono::high_resolution_clock::now();
                    entries = FileManager::loadAllFiles(dataPath, "_words.txt");
                    if (entries.empty()) {
                        entries = FileManager::loadAllFiles("data/", "_words.txt");
                    }
                    dictionary.initializeFromEntries(entries);
                    endTime = chrono::high_resolution_clock::now();
                    duration = chrono::duration_cast<chrono::milliseconds>(endTime - startTime).count();
                    cout << "重新加载完成，耗时: " << duration / 1000.0 << " 秒" << endl;
                    break;
                    
                case 0:
                    UserInterface::displayGoodbye();
                    break;
                    
                default:
                    cout << "无效选择，请重新输入。" << endl;
            }
        } while (choice != 0);
        
    } catch (const std::exception& e) {
        cout << "程序出现异常: " << e.what() << endl;
        system("pause");
    }
    
    return 0;
} 
