#include <string>
#include <set>
#include <map>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#include <fm/matrix_ops.h>
#include <fm/matrix_statistics.h>
#include <fm/matrix_io.h>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;
using json = nlohmann::json;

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

int main(int argc, char* argv[]) {
    auto sd_data = generate_sd_data_csv();
    std::ofstream sd_data_out("sd_data.csv");
    if (!sd_data_out) {
        std::cerr << "Failed to open sd_data.csv for writing." << std::endl;
        return 1;
    }
    sd_data >> sd_data_out;
    return 0;

    // {
    //     Matrix<std::string, 2> cglist;
    //     {
    //         std::ifstream infile("/mnt/shared/data/cglist_250722.csv");
    //         if (!infile) {
    //             std::cerr << "Failed to open tag dictionary file." << std::endl;
    //             return 1;
    //         }
    //         infile >> cglist; // Assuming the file is formatted correctly for Matrix input
    //     }
    //     std::cout << "cglist loaded with " << cglist.extent(0) << " entries." << std::endl;
    //     std::cout << "cols: " << cglist.extent(1) << std::endl;
    // }
    // verify_tag_dictionary();
    // statistics_of_tags();
    statistics_of_tags_in_json();

    return 0;
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <directory> <output_file>" << std::endl;
        return 1;
    }

    std::string directory = argv[1];
    std::string output_file = argv[2];

    std::set<std::string> all_tags;

    auto files = list_all_files(directory);
    std::cout << "Found " << files.size() << " files in directory: " << directory << std::endl;
    int file_count = 0;
    for (const auto& file : files) {
        extract_tags_from_file(file, all_tags);
        if (++file_count % 20000 == 0) {
            std::cout << "Processed " << file_count << " files..." << std::endl;
        }
    }
    std::cout << "Finished processing files." << std::endl;
    std::ofstream outfile(output_file);
    if (!outfile) {
        std::cerr << "Failed to open output file: " << output_file << std::endl;
        return 1;
    }

    for (const auto& tag : all_tags) {
        outfile << tag << std::endl;
    }

    std::cout << "Extracted " << all_tags.size() << " unique tags." << std::endl;

    return 0;
}
