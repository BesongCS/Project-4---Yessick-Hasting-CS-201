#include "Visualizer.h"
#include <SFML/Config.hpp>

#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
const sf::Color background(18, 25, 38);
const sf::Color foreground(234, 241, 249);
const sf::Color muted(166, 187, 208);
const sf::Color accent(84, 205, 199);
const std::array<std::string, 4> tabs{"Waiting", "Doctors", "Lookup", "Statistics"};
}

Visualizer::Visualizer(Simulation& simulation, const std::string& fontPath)
    : simulation_(simulation), tab_(Tab::Waiting),
#if SFML_VERSION_MAJOR >= 3
      nextButton_({822, 99}, {150, 36}),
      tabButtons_{{{28, 99}, {130, 36}}, {{168, 99}, {130, 36}},
                  {{308, 99}, {130, 36}}, {{448, 99}, {130, 36}}} {
    if (!font_.openFromFile(fontPath)) throw std::runtime_error("Cannot load font: " + fontPath);
    window_.create(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Nota Hospital",
                   sf::Style::Titlebar | sf::Style::Close);
#else
      nextButton_(822, 99, 150, 36),
      tabButtons_{{28, 99, 130, 36}, {168, 99, 130, 36},
                  {308, 99, 130, 36}, {448, 99, 130, 36}} {
    if (!font_.loadFromFile(fontPath)) throw std::runtime_error("Cannot load font: " + fontPath);
    window_.create(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Nota Hospital",
                   sf::Style::Titlebar | sf::Style::Close);
#endif
    window_.setFramerateLimit(30);
}

void Visualizer::run() {
    while (window_.isOpen()) {
        handleEvents();
        if (window_.isOpen()) draw();
    }
}

void Visualizer::handleEvents() {
#if SFML_VERSION_MAJOR >= 3
    while (auto event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            return;
        }
        if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Escape) {
                window_.close();
                return;
            }
            if (key->code == sf::Keyboard::Key::Space && tab_ != Tab::Lookup) nextTick();
        }
        if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (click->button == sf::Mouse::Button::Left) {
                handleClick(click->position.x, click->position.y);
            }
        }
        if (const auto* input = event->getIf<sf::Event::TextEntered>()) {
            if (tab_ == Tab::Lookup) handleTextInput(input->unicode);
        }
    }
#else
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed ||
            (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)) {
            window_.close();
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            handleClick(event.mouseButton.x, event.mouseButton.y);
        }
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space && tab_ != Tab::Lookup) {
            nextTick();
        }
        if (event.type == sf::Event::TextEntered && tab_ == Tab::Lookup) {
            handleTextInput(event.text.unicode);
        }
    }
#endif
}

void Visualizer::handleClick(float x, float y) {
    if (nextButton_.contains({x, y})) nextTick();
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        if (tabButtons_[i].contains({x, y})) tab_ = static_cast<Tab>(i);
    }
}

void Visualizer::handleTextInput(unsigned codepoint) {
    if (codepoint == 13 || codepoint == 10) {
        performLookup();
    } else if (codepoint == 8 && !lookupInput_.empty()) {
        lookupInput_.pop_back();
    } else if (codepoint >= 32 && codepoint < 127 && lookupInput_.size() < 75) {
        lookupInput_.push_back(static_cast<char>(codepoint));
    }
}

void Visualizer::nextTick() {
    simulation_.step();
    if (tab_ == Tab::Lookup && !lookupResult_.empty()) performLookup();
}

void Visualizer::performLookup() {
    std::istringstream request(lookupInput_);
    std::string name, ageText, dob;
    auto trim = [](std::string value) {
        const auto first = value.find_first_not_of(" \t");
        if (first == std::string::npos) return std::string{};
        return value.substr(first, value.find_last_not_of(" \t") - first + 1);
    };
    if (!std::getline(request, name, ',') || !std::getline(request, ageText, ',') ||
        !std::getline(request, dob) || trim(name).empty() || trim(dob).empty() ||
        dob.find(',') != std::string::npos) {
        lookupResult_ = "Enter name, age, date of birth.";
        return;
    }
    int age;
    try {
        std::size_t used;
        ageText = trim(ageText);
        age = std::stoi(ageText, &used);
        if (used != ageText.size() || age < 0) throw std::invalid_argument("age");
    } catch (const std::exception&) {
        lookupResult_ = "Enter a valid age.";
        return;
    }
    name = trim(name);
    dob = trim(dob);
    const Hospital& hospital = simulation_.hospital();
    const PatientKey patientKey(name, age, dob);
    lookupResult_.clear();
    if (const Patient* patient = hospital.findPatient(patientKey)) {
        lookupResult_ = "Patient: " + patient->statusString() +
                        " | Condition " + std::to_string(patient->getCondition());
    } else {
        const auto& history = hospital.dischargedPatients();
        auto match = std::find_if(history.rbegin(), history.rend(), [&](const Patient* patient) {
            return PatientKey(*patient) == patientKey;
        });
        if (match != history.rend()) {
            lookupResult_ = "Patient: Discharged at tick " + std::to_string((*match)->getDischargeTime());
        }
    }
    if (const Doctor* doctor = hospital.findDoctor(DoctorKey(name, age, dob))) {
        if (!lookupResult_.empty()) lookupResult_ += "\n";
        lookupResult_ += "Doctor: " + doctor->shiftString() + " | Skill " + std::to_string(doctor->getSkill());
    }
    if (lookupResult_.empty()) lookupResult_ = "No matching record.";
}

void Visualizer::draw() {
    window_.clear(background);
    drawHeader();
    switch (tab_) {
        case Tab::Waiting: drawWaitingTab(); break;
        case Tab::Doctors: drawDoctorsTab(); break;
        case Tab::Lookup: drawLookupTab(); break;
        case Tab::Statistics: drawStatisticsTab(); break;
    }
    drawLog();
    window_.display();
}

void Visualizer::drawHeader() {
    const auto& hospital = simulation_.hospital();
    drawText("Nota Hospital", 28, 16, 32, foreground);
    drawText("Tick " + std::to_string(simulation_.getTime()) +
             "   |   Waiting " + std::to_string(hospital.waitingCount()) +
             "   |   Discharged " + std::to_string(hospital.dischargedPatients().size()) +
             "   |   Upcoming " + std::to_string(simulation_.pendingArrivals()), 28, 60, 17, muted);
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        drawButton(tabButtons_[i], tabs[i], tab_ == static_cast<Tab>(i));
    }
    drawButton(nextButton_, simulation_.isFinished() ? "Finished" : "Next tick", !simulation_.isFinished());
}

void Visualizer::drawWaitingTab() {
    const auto waiting = simulation_.hospital().waitingPatients();
    if (waiting.empty()) drawText("No patients are waiting.", 28, 159, 18, muted);
    for (std::size_t i = 0; i < std::min<std::size_t>(waiting.size(), 11); ++i) {
        const Patient& patient = *waiting[i];
        drawText(patient.getName() + "   |   Condition " + std::to_string(patient.getCondition()) +
                 "   |   Wait " + std::to_string(patient.waitingTime(simulation_.getTime())) + " ticks",
                 28, 159 + 28 * i, 18, conditionColor(patient.getCondition()));
    }
    if (waiting.size() > 11) drawText("Showing the next 11 patients.", 28, 472, 15, muted);
}

void Visualizer::drawDoctorsTab() {
    const auto doctors = simulation_.hospital().allDoctors();
    if (doctors.empty()) drawText("No doctors loaded.", 28, 159, 18, muted);
    for (std::size_t i = 0; i < std::min<std::size_t>(doctors.size(), 11); ++i) {
        const Doctor& doctor = *doctors[i];
        std::string status = doctor.isOnShift(simulation_.getTime()) ? "Available" : "Off shift";
        if (doctor.isBusy()) status = doctor.getCurrentPatient()->getName() +
                                      " until tick " + std::to_string(doctor.getBusyUntil());
        drawText(doctor.getName() + "   |   " + doctor.shiftString() + "   |   Skill " +
                 std::to_string(doctor.getSkill()) + "   |   " + status, 28, 159 + 28 * i, 18, foreground);
    }
    if (doctors.size() > 11) drawText("Showing the first 11 doctors.", 28, 472, 15, muted);
}

void Visualizer::drawLookupTab() {
    drawText("Enter name, age, YYYY-MM-DD and press Enter", 28, 159, 18, muted);
    drawText("> " + lookupInput_, 28, 196, 20, foreground);
    drawText(lookupResult_, 28, 242, 19, accent);
}

void Visualizer::drawStatisticsTab() {
    const auto& hospital = simulation_.hospital();
    const auto& discharged = hospital.dischargedPatients();
    long long totalWait = 0;
    int longestWait = 0;
    for (const Patient* patient : discharged) {
        const int wait = patient->waitingTime(simulation_.getTime());
        totalWait += wait;
        longestWait = std::max(longestWait, wait);
    }
    std::ostringstream summary;
    summary << "Completed visits: " << discharged.size() << "   |   Average wait: ";
    if (discharged.empty()) {
        summary << "N/A   |   Longest wait: N/A";
    } else {
        summary << std::fixed << std::setprecision(1)
                << static_cast<double>(totalWait) / discharged.size()
                << " ticks   |   Longest wait: " << longestWait << " ticks";
    }
    drawText(summary.str(), 28, 159, 18, foreground);
    drawText("Waiting patients by condition", 28, 210, 20, muted);

    std::array<int, 11> counts{};
    for (const Patient* patient : hospital.waitingPatients()) ++counts[patient->getCondition()];
    const int maxCount = std::max(1, *std::max_element(counts.begin(), counts.end()));
    for (int level = 0; level <= Patient::CRITICAL; ++level) {
        float x = 46 + level * 83;
        float height = 140.f * counts[level] / maxCount;
        sf::RectangleShape bar({38.f, height});
        bar.setPosition({x, 425 - height});
        bar.setFillColor(conditionColor(level));
        window_.draw(bar);
        drawText(std::to_string(counts[level]), x, 401 - height, 16, foreground);
        drawText(std::to_string(level), x, 434, 16, muted);
    }
}

void Visualizer::drawLog() {
    drawText("Events this tick", 28, 505, 20, accent);
    const auto& events = simulation_.getLog();
    if (events.empty()) drawText("No events yet.", 28, 537, 16, muted);
    const std::size_t start = events.size() > 7 ? events.size() - 7 : 0;
    for (std::size_t i = start; i < events.size(); ++i) {
        drawText(events[i], 28, 537 + 21 * (i - start), 16, muted);
    }
}

void Visualizer::drawText(const std::string& text, float x, float y, unsigned size, sf::Color color) {
#if SFML_VERSION_MAJOR >= 3
    sf::Text label(font_, text, size);
#else
    sf::Text label(text, font_, size);
#endif
    label.setPosition({x, y});
    label.setFillColor(color);
    window_.draw(label);
}

void Visualizer::drawButton(const sf::FloatRect& rect, const std::string& label, bool active) {
#if SFML_VERSION_MAJOR >= 3
    sf::RectangleShape shape(rect.size);
    const auto position = rect.position;
#else
    sf::RectangleShape shape({rect.width, rect.height});
    const sf::Vector2f position{rect.left, rect.top};
#endif
    shape.setPosition(position);
    shape.setFillColor(active ? accent : sf::Color(39, 53, 73));
    window_.draw(shape);
    drawText(label, position.x + 12, position.y + 6, 18, active ? background : foreground);
}

sf::Color Visualizer::conditionColor(int condition) {
    return sf::Color(90 + 15 * condition, 224 - 12 * condition, 125);
}
