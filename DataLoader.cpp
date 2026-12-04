#include "DataLoader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}
}

// Reads doctors from a CSV (name,age,dob,skill,shift_start,shift_end) into the hospital; returns how many were added.
std::size_t DataLoader::loadDoctors(const std::string& path, Hospital& hospital) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open doctor file: " + path);
    }

    std::size_t added = 0;
    std::size_t lineNumber = 0;
    bool firstRow = true;
    std::string line;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (isSkippable(line)) {
            continue;
        }
        bool headerCandidate = firstRow;
        firstRow = false;
        try {
            std::vector<std::string> f = splitLine(line);
            if (f.size() != 6) {
                throw std::invalid_argument("expected 6 fields");
            }
            auto doctor = std::make_unique<Doctor>(f[0], std::stoi(f[1]), f[2], std::stoi(f[3]),
                                                   std::stoi(f[4]), std::stoi(f[5]));
            if (hospital.addDoctor(std::move(doctor))) {
                ++added;
            } else {
                std::cerr << "Skipping duplicate doctor on line " << lineNumber << " of " << path << "\n";
            }
        } catch (const std::exception& error) {
            if (headerCandidate) {
                continue;
            }
            throw std::runtime_error(path + " line " + std::to_string(lineNumber) + ": " + error.what());
        }
    }
    return added;
}

// Reads patients from a CSV (name,age,dob,condition,arrival_time,time_limit) and returns them sorted by arrival time.
std::vector<std::unique_ptr<Patient>> DataLoader::loadPatients(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open patient file: " + path);
    }

    std::vector<std::unique_ptr<Patient>> patients;
    std::size_t lineNumber = 0;
    bool firstRow = true;
    std::string line;
    while (std::getline(in, line)) {
        ++lineNumber;
        if (isSkippable(line)) {
            continue;
        }
        bool headerCandidate = firstRow;
        firstRow = false;
        try {
            std::vector<std::string> f = splitLine(line);
            if (f.size() != 6) {
                throw std::invalid_argument("expected 6 fields");
            }
            patients.push_back(std::make_unique<Patient>(f[0], std::stoi(f[1]), f[2], std::stoi(f[3]),
                                                         std::stoi(f[4]), std::stoi(f[5])));
        } catch (const std::exception& error) {
            if (headerCandidate) {
                continue;
            }
            throw std::runtime_error(path + " line " + std::to_string(lineNumber) + ": " + error.what());
        }
    }

    std::stable_sort(patients.begin(), patients.end(),
                     [](const std::unique_ptr<Patient>& a, const std::unique_ptr<Patient>& b) {
                         return a->getArrivalTime() < b->getArrivalTime();
                     });
    return patients;
}

// Splits one CSV line into trimmed fields.
std::vector<std::string> DataLoader::splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }
    return fields;
}

// Returns true for blank lines and lines starting with '#'.
bool DataLoader::isSkippable(const std::string& line) {
    std::string trimmed = trim(line);
    return trimmed.empty() || trimmed[0] == '#';
}
