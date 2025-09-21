#include <string>
#include <set>
#include <map>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <array>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <limits>

#include <fm/matrix_ops.h>
#include <fm/matrix_statistics.h>
#include <fm/matrix_io.h>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;
using json = nlohmann::json;
using namespace std;

std::vector<std::string> list_all_files(const std::string& dir) {
    std::vector<std::string> files;
    for (const auto& entry : fs::recursive_directory_iterator(dir)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path().string());
        }
    }
    return files;
}

void extract_tags_from_file(const std::string& filepath, std::set<std::string>& tags) {
    std::ifstream infile(filepath);
    if (!infile) {
        std::cerr << "Failed to open file: " << filepath << std::endl;
        return;
    }
    std::string tag;
    double score;
    while (infile >> tag >> score) {
        tags.insert(tag);
    }
}

// Function to verify the tag dictionary against all_tags.txt
void verify_tag_dictionary() {
    Matrix<std::string, 2> tag_dict;
    {
        std::ifstream infile("/mnt/shared/data/all_tags_jp.csv");
        if (!infile) {
            std::cerr << "Failed to open tag dictionary file." << std::endl;
            return;
        }
        infile >> tag_dict; // Assuming the file is formatted correctly for Matrix input
    }
    std::cout << "Tag dictionary loaded with " << tag_dict.extent(0) << " tags." << std::endl;

    std::set<std::string> tag_dict_set;
    for (size_t i = 0; i < tag_dict.extent(0); ++i) {
        const std::string& tag = tag_dict(i, 0);
        if (!tag.empty()) {
            tag_dict_set.insert(tag);
        }
    }

    std::set<std::string> tag_all;
    {
        std::ifstream infile("/mnt/shared/data/all_tags.txt");
        std::string tag;
        while (infile >> tag) {
            tag_all.insert(tag);
        }
    }
    std::cout << "Total tags in all_tags.txt: " << tag_all.size() << std::endl;

    std::set<std::string> missing_tags;
    for (const auto& tag : tag_all) {
        if (tag_dict_set.find(tag) == tag_dict_set.end()) {
            missing_tags.insert(tag);
        }
    }
    int count_missing = missing_tags.size();
    std::cout << "Number of missing tags: " << count_missing << std::endl;
    for (const auto& tag : missing_tags) {
        std::cout << "Missing tag: " << tag << std::endl;
    }

    std::set<std::string> extra_tags;
    for (const auto& tag : tag_dict_set) {
        if (tag_all.find(tag) == tag_all.end()) {
            extra_tags.insert(tag);
        }
    }
    std::cout << "-----------------------------------------" << std::endl;
    int count_extra = extra_tags.size();
    std::cout << "Number of extra tags in dictionary: " << count_extra << std::endl;
    for (const auto& tag : extra_tags) {
        std::cout << "Extra tag: " << tag << std::endl;
    }
}

struct Record {
    std::string tag_en; // English tag
    std::string tag_ja; // Japanese tag
    int count; // Count of occurrences
};

void statistics_of_tags() {
    std::string directory = "/mnt/shared/data/tag";
    Matrix<std::string, 2> tag_matrix;
    {
        std::ifstream infile("/mnt/shared/data/all_tags_jp.csv");
        if (!infile) {
            std::cerr << "Failed to open tag dictionary file." << std::endl;
            return;
        }
        infile >> tag_matrix; // Assuming the file is formatted correctly for Matrix input
    }
    std::map<std::string, std::string> tag_dict;
    for (size_t i = 0; i < tag_matrix.extent(0); i++) {
        auto row = tag_matrix[i];
        tag_dict[row[0]] = row[1]; // Assuming the first column is English and the second is Japanese
    }
    std::cout << "Tag dictionary loaded with " << tag_dict.size() << " tags." << std::endl;

    std::map<std::string, int> tag_occurrences;
    auto files = list_all_files(directory);
    std::cout << "Found " << files.size() << " files in directory: " << directory << std::endl;
    int file_count = 0;
    for (const auto& file : files) {
        std::ifstream infile(file);
        if (!infile) {
            std::cerr << "Failed to open file: " << file << std::endl;
            continue;
        }
        std::string tag;
        double score;
        while (infile >> tag >> score) {
            if (tag_dict.find(tag) != tag_dict.end()) {
                tag_occurrences[tag]++;
            }
        }
        if (++file_count % 20000 == 0) {
            std::cout << "Processed " << file_count << " files..." << std::endl;
        }
    }
    std::cout << "Finished processing files." << std::endl;
    std::vector<Record> records;
    for (const auto& entry : tag_occurrences) {
        Record record;
        record.tag_en = entry.first;
        if (tag_dict.find(entry.first) == tag_dict.end()) {
            std::cerr << "Tag not found in dictionary: " << entry.first << std::endl;
        }
        record.tag_ja = tag_dict[entry.first];
        record.count = entry.second;
        records.push_back(record);
    }

    std::sort(records.begin(), records.end(), [](const Record& a, const Record& b) {
        return a.count > b.count; // Sort by count in descending order
    });

    // std::cout << "Tag(English)\tTag(Japanese)\tCount" << std::endl;
    // std::cout << "-----------------------------------------" << std::endl;
    // for (size_t i = 0; i < 10; i++) {
    //     std::cout << records[i].tag_en << "\t" 
    //               << records[i].tag_ja << "\t" 
    //               << records[i].count << std::endl;
    // }

    std::ofstream outfile("/mnt/shared/data/tag_statistics_250722.csv");
    if (!outfile) {
        std::cerr << "Failed to open output file for writing." << std::endl;
        return;
    }
    outfile << "Tag(English),Tag(Japanese),Count\n";
    for (const auto& record : records) {
        outfile << record.tag_en << "," 
                << record.tag_ja << "," 
                << record.count << "\n";
    }
    std::cout << "Statistics written to /mnt/shared/data/tag_statistics_250722.csv" << std::endl;
}

json load_json(const std::string& file_path) {
    std::ifstream ifs(file_path);
    if (!ifs) {
        std::cerr << "Failed to open JSON file." << std::endl;
        return json();
    }

    json j;
    ifs >> j;
    return j;
}

void statistics_of_tags_in_json() {
    std::string directory = "/mnt/shared/data/img2tags_json";
    Matrix<std::string, 2> tag_matrix;
    {
        std::ifstream infile("/mnt/shared/data/all_tags_ja.csv");
        if (!infile) {
            std::cerr << "Failed to open tag dictionary file." << std::endl;
            return;
        }
        infile >> tag_matrix; // Assuming the file is formatted correctly for Matrix input
    }
    std::map<std::string, std::string> tag_dict;
    for (size_t i = 0; i < tag_matrix.extent(0); i++) {
        auto row = tag_matrix[i];
        tag_dict[row[0]] = row[1]; // Assuming the first column is English and the second is Japanese
    }
    std::cout << "Tag dictionary loaded with " << tag_dict.size() << " tags." << std::endl;

    std::map<std::string, int> tag_occurrences;
    for (const auto& entry : tag_dict) {
        tag_occurrences[entry.first] = 0; // Initialize counts to 0
    }
    auto files = list_all_files(directory);
    std::cout << "Found " << files.size() << " files in directory: " << directory << std::endl;
    int file_count = 0;
    for (const auto& file : files) {
        auto j = load_json(file);
        if (j.is_null()) {
            std::cerr << "Failed to load JSON from file: " << file << std::endl;
            continue;
        }
        const auto& tags = j["tags"];
        for (auto& category_pair : tags.items()) {
            const auto& tag_group = category_pair.value();
            if (!tag_group.is_object()) continue;

            for (auto& tag : tag_group.items()) {
                const std::string& tag_name = tag.key();
                float score = tag.value().get<float>();
                if (tag_dict.find(tag_name) != tag_dict.end()) {
                    if (score > 0.5f) {
                        tag_occurrences[tag_name]++;
                    }
                } else {
                    std::cerr << "Tag not found in dictionary: " << tag_name << std::endl;
                }
            }
        }
        if (++file_count % 20000 == 0) {
            std::cout << "Processed " << file_count << " files..." << std::endl;
        }
    }
    std::cout << "Finished processing files." << std::endl;
    std::vector<Record> records;
    for (const auto& entry : tag_occurrences) {
        Record record;
        record.tag_en = entry.first;
        if (tag_dict.find(entry.first) == tag_dict.end()) {
            std::cerr << "Tag not found in dictionary: " << entry.first << std::endl;
        }
        record.tag_ja = tag_dict[entry.first];
        record.count = entry.second;
        records.push_back(record);
    }

    std::sort(records.begin(), records.end(), [](const Record& a, const Record& b) {
        return a.count > b.count; // Sort by count in descending order
    });

    // std::cout << "Tag(English)\tTag(Japanese)\tCount" << std::endl;
    // std::cout << "-----------------------------------------" << std::endl;
    // for (size_t i = 0; i < 10; i++) {
    //     std::cout << records[i].tag_en << "\t" 
    //               << records[i].tag_ja << "\t" 
    //               << records[i].count << std::endl;
    // }

    std::ofstream outfile("/mnt/shared/data/tag_statistics_250807.csv");
    if (!outfile) {
        std::cerr << "Failed to open output file for writing." << std::endl;
        return;
    }
    outfile << "Tag(English),Tag(Japanese),Count\n";
    for (const auto& record : records) {
        outfile << record.tag_en << "," 
                << record.tag_ja << "," 
                << record.count << "\n";
    }
    std::cout << "Statistics written to /mnt/shared/data/tag_statistics_250722.csv" << std::endl;
}

std::string json_to_caption(const json& j) {
    std::string caption;

    const auto& tags = j["tags"];
    std::vector<std::pair<std::string,float>> tag_list;
    for (auto& category_pair : tags.items()) {
        const auto& tag_group = category_pair.value();
        if (!tag_group.is_object()) continue;
        if (category_pair.key() == "9") {
            for (auto& tag : tag_group.items()) {
                // if (tag.value().get<float>() > 0.6f) caption +=  tag.key() + ", ";
                if (tag.value().get<float>() > 0.6f) tag_list.emplace_back(tag.key(), tag.value().get<float>());
            }
        } else {
            for (auto& tag : tag_group.items()) {
                // caption += tag.key() + ", ";
                tag_list.emplace_back(tag.key(), tag.value().get<float>());
            }
        }
    }
    std::sort(tag_list.begin(), tag_list.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });
    for (const auto& tag : tag_list) {
        caption += tag.first + ", ";
    }
    caption = caption.substr(0, caption.size() - 2);  // Remove trailing comma and space
    std::replace(caption.begin(), caption.end(), '_', ' ');
    return caption;
}

std::vector<std::string> split(const std::string& tags, const char delimiter = ',') {
    std::vector<std::string> result;
    std::istringstream ss(tags);
    std::string tag;
    while (std::getline(ss, tag, delimiter)) {
        tag = tag.substr(0, tag.find_last_not_of(" \n\r\t") + 1); // Trim right
        tag = tag.substr(tag.find_first_not_of(" \n\r\t")); // Trim left
        // tag.erase(std::remove_if(tag.begin(), tag.end(), ::isspace), tag.end());
        if (!tag.empty()) result.push_back(tag);
    }
    return result;
}

std::string join(const std::vector<std::string>& tags, const char delimiter = ',') {
    std::ostringstream oss;
    for (size_t i = 0; i < tags.size(); ++i) {
        oss << tags[i];
        if (i < tags.size() - 1) oss << delimiter << " ";
    }
    return oss.str();
}

// 全部转小写
static inline string to_lower_str(string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// 仅保留 [a-z0-9]，去掉其它字符（空格/下划线/标点/括号等）
static inline string keep_alnum_only(const string &s) {
    string t;
    t.reserve(s.size());
    for (char c : s) {
        unsigned char uc = (unsigned char)c;
        if ((uc >= 'a' && uc <= 'z') || (uc >= '0' && uc <= '9')) t.push_back((char)uc);
    }
    return t;
}

// 提取第一个 '(' 之前的“本名”(base)，并转成仅字母数字
static inline string extract_base_norm(const string &s) {
    string low = to_lower_str(s);
    size_t p = low.find('(');
    string base = (p == string::npos) ? low : low.substr(0, p);
    // 下划线与空白都不保留，最后都走 keep_alnum_only
    return keep_alnum_only(base);
}

// 提取所有括号内的片段，返回若干“别名”(alias) 的标准化形式
static vector<string> extract_aliases_norm(const string &s) {
    string low = to_lower_str(s);
    vector<string> res;
    size_t i = 0;
    while (true) {
        size_t l = low.find('(', i);
        if (l == string::npos) break;
        size_t r = low.find(')', l + 1);
        if (r == string::npos) break;
        string inside = low.substr(l + 1, r - l - 1);

        // 可能有多个别名用分隔符分开：逗号/斜杠/&/分号/“ and ”等
        // 这里先粗暴地按非字母数字做切分，再把片段拼回仅字母数字字符串；
        // 对于多词别名（如 "a la mode"）不切成多个别名，因为其 base 也会被压成 "alamode"。
        // 但若括号里存在多个别名如 "aka1, aka2" 也能分别提取到。
        string token;
        auto flush = [&](string &buf){
            string k = keep_alnum_only(buf);
            if (!k.empty()) res.push_back(k);
            buf.clear();
        };
        for (char c : inside) {
            if (isalnum((unsigned char)c)) token.push_back(c);
            else {
                // 遇到分隔就结束一个别名
                flush(token);
            }
        }
        flush(token);

        i = r + 1;
    }
    // 去重
    sort(res.begin(), res.end());
    res.erase(unique(res.begin(), res.end()), res.end());
    return res;
}

// “整体规范化”：去小写后，仅保留字母数字（把一切分隔符/括号都删掉）
static inline string normalize_combined(const string &s) {
    return keep_alnum_only(to_lower_str(s));
}

bool same_artist(const string &a, const string &b) {
    // 1) 完全组合一致：去除非字母数字后相同
    if (normalize_combined(a) == normalize_combined(b)) return true;

    // 2) base 相等
    string abase = extract_base_norm(a);
    string bbase = extract_base_norm(b);
    if (!abase.empty() && abase == bbase) return true;

    // 3) base 与对方 alias 互相匹配；或 alias 与 alias 匹配
    vector<string> aals = extract_aliases_norm(a);
    vector<string> bals = extract_aliases_norm(b);

    // 任意 a.alias == b.base
    for (const auto &x : aals) if (!bbase.empty() && x == bbase) return true;
    // 任意 b.alias == a.base
    for (const auto &y : bals) if (!abase.empty() && y == abase) return true;
    // 任意 a.alias == b.alias
    for (const auto &x : aals)
        for (const auto &y : bals)
            if (x == y) return true;

    return false;
}

std::vector<std::string> find_artist(const std::vector<std::string>& artist_hitomi, const std::vector<std::string>& artist_danbooru) {
    std::vector<std::string> result;
    for (const auto& a : artist_hitomi) {
        for (const auto& b : artist_danbooru) {
            if (same_artist(a, b)) {
                result.push_back(b);
                return result;
            }
        }
    }
    if (result.empty()) {
        if (!artist_danbooru.empty()) {
            result.push_back(artist_danbooru[0]);
        } else if (!artist_hitomi.empty()) {
            for (const auto& a : artist_hitomi) {
                result.push_back(a);
            }
        }
    }
    return result;
}

std::vector<std::string> find_artist(const std::vector<std::string>& artist_hitomi, const json& artist_danbooru) {
    std::vector<std::string> result;
    for (const auto& a : artist_hitomi) {
        for (const auto& b : artist_danbooru) {
            if (same_artist(a, b[0].get<std::string>())) {
                result.push_back(b[0].get<std::string>());
                return result;
            }
        }
    }
    if (result.empty()) {
        if (!artist_danbooru.empty() && artist_danbooru[0][1].get<float>() > 0.8f) {
            result.push_back(artist_danbooru[0][0].get<std::string>());
        } else if (!artist_hitomi.empty()) {
            for (const auto& a : artist_hitomi) {
                result.push_back(a);
            }
        }
    }
    return result;
}


std::string join_tags_with_scores(const std::string& key, const json& tags_array) {
    if (!tags_array.is_array()) {
        return "";
    }

    std::vector<std::pair<std::string, double>> entries;
    entries.reserve(tags_array.size());

    for (const auto& tag_entry : tags_array) {
        if (!tag_entry.is_array() || tag_entry.empty()) {
            continue;
        }

        if (!tag_entry[0].is_string()) {
            continue;
        }

        double score = std::numeric_limits<double>::lowest();
        if (tag_entry.size() > 1 && tag_entry[1].is_number()) {
            score = tag_entry[1].get<double>();
        }
        if (key == "character" && score < 0.75) {
            continue;
        } else if (key == "rating" && score < 0.6) {
            continue;
        }
        

        entries.emplace_back(tag_entry[0].get<std::string>(), score);
    }

    std::stable_sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    std::ostringstream joined;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (i > 0) {
            joined << ", ";
        }
        joined << entries[i].first;
    }

    return joined.str();
}

Matrix<std::string, 2> generate_camie_tagger_metadata_csv(const std::string& jsonl_path) {
    static const std::array<std::string, 8> columns = {
        "path",
        "general",
        "rating",
        "meta",
        "year",
        "character",
        "artist",
        "copyright"
    };

    std::ifstream infile(jsonl_path);
    if (!infile) {
        std::cerr << "Failed to open metadata json file: " << jsonl_path << std::endl;
        return Matrix<std::string, 2>();
    }

    Matrix<std::string, 2> artists_csv;
    std::ifstream("/mnt/shared/data/artists.csv") >> artists_csv;
    std::cout << "artists loaded with " << artists_csv.extent(0) << " entries." << std::endl;
    std::map<std::string, std::vector<std::string>> artist_hitomi_map;
    for (size_t i = 0; i < artists_csv.extent(0); i++) {
        auto row = artists_csv[i];
        auto hitomi_artists = split(row[1], ',');
        artist_hitomi_map[row[0]] = hitomi_artists;
    }

    std::vector<std::string> data;
    data.reserve(1024);
    for (const auto& column : columns) {
        data.push_back(column);
    }

    std::string line;
    size_t line_number = 0;
    while (std::getline(infile, line)) {
        ++line_number;
        if (line_number % 100000 == 0) {
            std::cout << "Processing line " << line_number << "..." << std::endl;
        }
        if (line.empty() || std::all_of(line.begin(), line.end(), [](unsigned char ch) { return std::isspace(ch); })) {
            continue;
        }

        json record = json::parse(line, nullptr, false);
        if (record.is_discarded()) {
            std::cerr << "Failed to parse json line " << line_number << " in " << jsonl_path << std::endl;
            continue;
        }

        data.push_back(record.value("path", ""));

        for (size_t idx = 1; idx < columns.size(); ++idx) {
            const auto& key = columns[idx];
            auto it = record.find(key);
            if (it == record.end()) {
                data.emplace_back();
                continue;
            }

            if (it->is_array()) {
                if (key == "artist") {
                    std::string id = fs::path(record.value("path", "")).parent_path().filename().string();
                    if (artist_hitomi_map.find(id) != artist_hitomi_map.end()) {
                        auto matched_artists = find_artist(artist_hitomi_map[id], *it);
                        data.push_back(join(matched_artists, ','));
                    } else {
                        data.push_back(join_tags_with_scores(key, *it));
                    }
                } else {
                    data.push_back(join_tags_with_scores(key, *it));
                }
            } else if (it->is_string()) {
                data.push_back(it->get<std::string>());
            } else {
                data.push_back(it->dump());
            }
        }
    }

    const size_t rows = data.size() / columns.size();
    return Matrix<std::string, 2>(rows, columns.size()).reset(std::move(data));
}

Matrix<std::string, 2> generate_sd_data_csv() {
    std::vector<std::string> sd_data;
    sd_data.reserve(10000);
    sd_data.push_back("path");
    sd_data.push_back("caption");
    Matrix<std::string, 2> cglist;
    std::ifstream("/mnt/shared/data/cglist_250722.csv") >> cglist;
    std::cout << "cglist loaded with " << cglist.extent(0) << " entries." << std::endl;
    for (size_t i = 0; i < cglist.extent(0); i++) {
        if (i % 50000 == 0) {
            std::cout << "Processing entry " << i  << "/" << cglist.extent(0) << std::endl;
        }
        auto row = cglist[i];
        const std::string image_path = "/mnt/shared/data/webp/" + row[4] + "/image_" + row[5] + ".webp";
        const std::string tag_json_path = "/mnt/shared/data/img2tags_json/" + row[4] + "/image_" + row[5] + ".json";
        std::string caption = json_to_caption(load_json(tag_json_path));
        sd_data.push_back(image_path);
        sd_data.push_back(caption);
    }
    return Matrix<std::string, 2>(sd_data.size() / 2, 2).reset(std::move(sd_data));
}

Matrix<std::string, 2> generate_sd_data_artists_csv() {
    std::vector<std::string> sd_data;
    Matrix<std::string, 2> artists;
    std::ifstream("/mnt/shared/PythonScripts/artists.csv") >> artists;
    std::cout << "artists loaded with " << artists.extent(0) << " entries." << std::endl;
    std::map<std::string, std::string> artist_map;
    for (size_t i = 0; i < artists.extent(0); i++) {
        artist_map[artists(i, 0)] = artists(i, 1);
    }
    sd_data.reserve(10000);
    sd_data.push_back("path");
    sd_data.push_back("caption");
    sd_data.push_back("artists");
    Matrix<std::string, 2> cglist;
    std::ifstream("/mnt/shared/data/cglist_250722.csv") >> cglist;
    std::cout << "cglist loaded with " << cglist.extent(0) << " entries." << std::endl;
    for (size_t i = 0; i < cglist.extent(0); i++) {
        if (i % 50000 == 0) {
            std::cout << "Processing entry " << i  << "/" << cglist.extent(0) << std::endl;
        }
        auto row = cglist[i];
        const std::string image_path = "/mnt/shared/data/webp/" + row[4] + "/image_" + row[5] + ".webp";
        const std::string tag_json_path = "/mnt/shared/data/img2tags_json/" + row[4] + "/image_" + row[5] + ".json";
        std::string caption = json_to_caption(load_json(tag_json_path));
        sd_data.push_back(image_path);
        sd_data.push_back(caption);
        if (artist_map.find(row[4]) != artist_map.end()) {
            sd_data.push_back(artist_map[row[4]]);
        } else {
            std::cout << "Not found artist for: " << row[4] << std::endl;
        }
    }
    return Matrix<std::string, 2>(sd_data.size() / 3, 3).reset(std::move(sd_data));
}

int main(int argc, char* argv[]) {
    // vector<tuple<string,string,bool>> cases = {
    //     {"rihito_(usazukin)","rihito", true},
    //     {"rihito_(usazukin)","usazukin", true},
    //     {"rihito_(usazukin)","rihito(usazukin)", true},
    //     {"rikudou_inuhiko","rikudou inuhiko", true},
    //     {"purin_a_la_mode_(popup)","purin a la mode", true},
    //     {"purin_a_la_mode_(popup)","purin_a_la_mode", true},
    //     {"abc(def)","ghi", false},
    //     {"alpha(beta)","alphabeta", true}, // 组合一致规则
    //     {"alpha_beta","alpha  beta", true},
    //     {"alpha(beta)","alpha", true},
    //     {"alpha(beta)","beta", true},
    //     {"shiratama_(shiratamaco)","shiratama", true},
    //     {"shiratama_(shiratamaco)","shiratamako", false},
    // };
    // for (auto &[x,y,expect] : cases) {
    //     bool r = same_artist(x,y);
    //     cout << x << " vs " << y << " -> " << (r?"true":"false")
    //          << " (expect " << (expect?"true":"false") << ")\n";
    //     if (r != expect) return 1;
    // }
    // cout << fs::path("/data/webp/810328/image_79.webp").parent_path().filename().string() << endl;
    // return 0;
    if (argc == 3) {
        const std::string metadata_jsonl_path = argv[1];
        const std::string output_csv_path = argv[2];

        auto metadata = generate_camie_tagger_metadata_csv(metadata_jsonl_path);
        if (metadata.extent(0) == 0) {
            std::cerr << "No metadata rows generated from " << metadata_jsonl_path << std::endl;
            return 1;
        }

        std::ofstream metadata_out(output_csv_path);
        if (!metadata_out) {
            std::cerr << "Failed to open " << output_csv_path << " for writing." << std::endl;
            return 1;
        }

        metadata >> metadata_out;
        std::cout << "Metadata CSV written to " << output_csv_path << std::endl;
        return 0;
    }

    if (argc != 1) {
        std::cerr << "Usage: " << argv[0] << " [<metadata_jsonl> <output_csv>]" << std::endl;
        return 1;
    }

    auto sd_data = generate_sd_data_artists_csv();
    std::ofstream sd_data_out("sd_data_artists.csv");
    if (!sd_data_out) {
        std::cerr << "Failed to open sd_data_artists.csv for writing." << std::endl;
        return 1;
    }

    sd_data >> sd_data_out;
    std::cout << "SD data (artists) CSV written to sd_data_artists.csv" << std::endl;
    return 0;
}
